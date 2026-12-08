"""Tracked git hook contract: the local guard runs the publisher check.

The pre-push hook is the local leg of the draft guard. It is inert until
a clone enables it with `git config core.hooksPath .githooks`; these
tests pin the shipped script and prove an enabled clone refuses to push
a tree carrying readable draft content to a local bare remote.
"""

import importlib.util
import json
from pathlib import Path
import shutil
import stat
import subprocess
import sys
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]
HOOK = ROOT / ".githooks" / "pre-push"
SCRIPT = ROOT / "tools" / "publish.py"


def publish_fixtures():
    spec = importlib.util.spec_from_file_location(
        "test_publish_fixtures", ROOT / "tests" / "test_publish.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.ARCHIVE, module.POST


class PrePushHook(unittest.TestCase):
    def test_hook_is_an_executable_script_running_publisher_check(self):
        self.assertTrue(HOOK.is_file(), "tracked pre-push hook is missing")
        self.assertTrue(HOOK.stat().st_mode & stat.S_IXUSR,
                        "pre-push hook must be executable")
        text = HOOK.read_text(encoding="utf-8")
        self.assertIn("tools/publish.py", text)
        self.assertIn("check", text)

    def test_enabled_hook_refuses_to_push_tracked_draft_content(self):
        git = shutil.which("git")
        if git is None:
            self.skipTest("requires git")
        archive, post = publish_fixtures()
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        base = Path(temporary.name)
        root = base / "site"
        (root / "tools").mkdir(parents=True)
        shutil.copyfile(SCRIPT, root / "tools" / "publish.py")
        (root / "posts").mkdir()
        (root / ".gitignore").write_text(".drafts/\n", encoding="utf-8")
        data = {
            "categories": {"general": "General", "essay": "Essay"},
            "posts": [
                {"slug": "first", "title": "First", "date": "Older date",
                 "categories": ["general"], "status": "draft"},
                {"slug": "second", "title": "Second", "date": "Newer date",
                 "categories": ["essay"], "status": "published"},
            ],
        }
        (root / "posts.json").write_text(
            json.dumps(data, indent=2) + "\n", encoding="utf-8")
        (root / "posts/index.html").write_text(archive, encoding="utf-8")
        (root / "posts/second").mkdir()
        (root / "posts/second/index.html").write_text(post, encoding="utf-8")
        (root / ".drafts/first").mkdir(parents=True)
        (root / ".drafts/first/index.html").write_text(post, encoding="utf-8")
        (root / ".githooks").mkdir()
        hook = root / ".githooks/pre-push"
        shutil.copyfile(HOOK, hook)
        hook.chmod(0o755)

        def run(*args, cwd=root, check=True):
            result = subprocess.run(
                [str(arg) for arg in args],
                cwd=cwd, capture_output=True, text=True)
            if check:
                self.assertEqual(
                    result.returncode, 0, result.stdout + result.stderr)
            return result

        build = subprocess.run(
            [sys.executable, str(root / "tools/publish.py"), "build"],
            cwd=root, capture_output=True, text=True)
        self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
        remote = base / "remote.git"
        run(git, "init", "--bare", "-q", remote, cwd=base)
        run(git, "init", "-q")
        run(git, "config", "user.email", "tests@example.invalid")
        run(git, "config", "user.name", "Publishing Tests")
        run(git, "config", "core.hooksPath", ".githooks")
        run(git, "remote", "add", "origin", remote)
        run(git, "add", "-A")
        run(git, "commit", "-qm", "gate only")
        branch = run(git, "branch", "--show-current").stdout.strip()
        # The gate-only tree pushes cleanly through the hook.
        run(git, "push", "-q", "origin", branch)
        pushed = run(git, "--git-dir", remote, "rev-parse",
                     f"refs/heads/{branch}", cwd=base).stdout.strip()
        # A committed draft source must never leave this machine.
        run(git, "add", "-f", ".drafts/first/index.html")
        run(git, "commit", "-qm", "force-add the draft store")
        rejected = run(git, "push", "origin", branch, check=False)
        self.assertNotEqual(rejected.returncode, 0,
                            rejected.stdout + rejected.stderr)
        self.assertIn(".drafts/first/index.html",
                      rejected.stdout + rejected.stderr)
        still = run(git, "--git-dir", remote, "rev-parse",
                    f"refs/heads/{branch}", cwd=base).stdout.strip()
        self.assertEqual(still, pushed)


if __name__ == "__main__":
    unittest.main()
