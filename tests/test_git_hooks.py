"""Tracked git hook contract: the local guard runs the publisher check.

The pre-push hook is the local leg of the draft guard. It is inert until
a clone enables it with `git config core.hooksPath .githooks`; these
tests pin the shipped script and prove an enabled clone refuses to push
guarded content to a local bare remote - including a draft branch that
is not checked out, which a HEAD-only check would wave through.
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
EXEC_LINE = 'exec python3 "$top/tools/publish.py" check'


def publish_fixtures():
    # Load the sibling test module by path: plain `import test_publish`
    # only resolves under `unittest discover -s tests`, not under the
    # documented `python3 -m unittest tests.test_git_hooks` from the root.
    spec = importlib.util.spec_from_file_location(
        "test_publish_fixtures", ROOT / "tests" / "test_publish.py")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module.ARCHIVE, module.POST, module.git_env


ARCHIVE, POST, git_env = publish_fixtures()


class PrePushHook(unittest.TestCase):
    def setUp(self):
        git = shutil.which("git")
        if git is None:
            self.skipTest("requires git")
        self.git = git
        archive, post, self.env_for = ARCHIVE, POST, git_env
        temporary = tempfile.TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        self.base = Path(temporary.name)
        self.root = self.base / "site"
        (self.root / "tools").mkdir(parents=True)
        shutil.copyfile(SCRIPT, self.root / "tools" / "publish.py")
        (self.root / "posts").mkdir()
        (self.root / ".gitignore").write_text(".drafts/\n", encoding="utf-8")
        self.data = {
            "categories": {"general": "General", "essay": "Essay"},
            "posts": [
                {"slug": "first", "title": "First", "date": "Older date",
                 "categories": ["general"], "status": "draft"},
                {"slug": "second", "title": "Second", "date": "Newer date",
                 "categories": ["essay"], "status": "published"},
            ],
        }
        (self.root / "posts.json").write_text(
            json.dumps(self.data, indent=2) + "\n", encoding="utf-8")
        (self.root / "posts/index.html").write_text(archive, encoding="utf-8")
        (self.root / "posts/second").mkdir()
        (self.root / "posts/second/index.html").write_text(post, encoding="utf-8")
        (self.root / ".drafts/first").mkdir(parents=True)
        (self.root / ".drafts/first/index.html").write_text(post, encoding="utf-8")
        (self.root / ".githooks").mkdir()
        hook = self.root / ".githooks/pre-push"
        shutil.copyfile(HOOK, hook)
        hook.chmod(0o755)
        build = subprocess.run(
            [sys.executable, str(self.root / "tools/publish.py"), "build"],
            cwd=self.root, capture_output=True, text=True, env=self.env_for())
        self.assertEqual(build.returncode, 0, build.stdout + build.stderr)
        self.remote = self.base / "remote.git"
        self.execute(self.git, "init", "--bare", "-q", self.remote, cwd=self.base)
        self.git_run("init", "-q", "-b", "main")
        self.git_run("config", "user.email", "tests@example.invalid")
        self.git_run("config", "user.name", "Publishing Tests")
        self.git_run("config", "core.hooksPath", ".githooks")
        self.git_run("remote", "add", "origin", self.remote)
        self.git_run("add", "-A")
        self.git_run("commit", "-qm", "gate only")

    def execute(self, *args, cwd=None, check=True):
        result = subprocess.run(
            [str(arg) for arg in args], cwd=cwd or self.root,
            capture_output=True, text=True, env=self.env_for())
        if check:
            self.assertEqual(result.returncode, 0,
                             result.stdout + result.stderr)
        return result

    def git_run(self, *args, check=True):
        return self.execute(self.git, "-C", self.root, *args, check=check)

    def remote_ref(self, branch):
        result = self.execute(self.git, "--git-dir", self.remote, "rev-parse",
                          f"refs/heads/{branch}", cwd=self.base, check=False)
        return result.stdout.strip() if result.returncode == 0 else None

    def test_hook_is_an_executable_script_running_publisher_check(self):
        self.assertTrue(HOOK.is_file(), "tracked pre-push hook is missing")
        self.assertTrue(HOOK.stat().st_mode & stat.S_IXUSR,
                        "pre-push hook must be executable")
        text = HOOK.read_text(encoding="utf-8")
        self.assertIn(EXEC_LINE, text.splitlines())

    def test_enabled_hook_refuses_to_push_tracked_draft_content(self):
        # The gate-only tree pushes cleanly through the hook.
        self.git_run("push", "-q", "origin", "main")
        pushed = self.remote_ref("main")
        self.assertIsNotNone(pushed)
        # A committed draft source must never leave this machine.
        self.git_run("add", "-f", ".drafts/first/index.html")
        self.git_run("commit", "-qm", "force-add the draft store")
        rejected = self.git_run("push", "origin", "main", check=False)
        self.assertNotEqual(rejected.returncode, 0,
                            rejected.stdout + rejected.stderr)
        self.assertIn(".drafts/first/index.html",
                      rejected.stdout + rejected.stderr)
        self.assertEqual(self.remote_ref("main"), pushed)

    def test_hook_refuses_branch_that_is_not_checked_out(self):
        self.git_run("push", "-q", "origin", "main")
        self.git_run("checkout", "-qb", "drafty")
        self.git_run("add", "-f", ".drafts/first/index.html")
        self.git_run("commit", "-qm", "force-add the draft store")
        self.git_run("checkout", "-q", "main")
        # HEAD is clean here; the pushed tree is not. The hook must not
        # bless a ref it did not validate.
        rejected = self.git_run("push", "origin", "drafty", check=False)
        self.assertNotEqual(rejected.returncode, 0,
                            rejected.stdout + rejected.stderr)
        self.assertIn("check out that branch",
                      rejected.stdout + rejected.stderr)
        self.assertIsNone(self.remote_ref("drafty"))

    def test_hook_allows_branch_deletion(self):
        self.git_run("push", "-q", "origin", "main")
        self.git_run("push", "-q", "origin", "main:refs/heads/temp-cleanup")
        self.assertIsNotNone(self.remote_ref("temp-cleanup"))
        # Even with a draft source staged locally, deleting a remote
        # branch pushes no tree - and it is the checklist's cleanup move.
        self.git_run("add", "-f", ".drafts/first/index.html")
        self.git_run("push", "-q", "origin", ":refs/heads/temp-cleanup")
        self.assertIsNone(self.remote_ref("temp-cleanup"))


if __name__ == "__main__":
    unittest.main()
