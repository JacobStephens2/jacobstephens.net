"""Deployment workflow contract: the draft guard runs before any SSH deploy."""

from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = ROOT / ".github" / "workflows" / "deploy.yml"


class DeployWorkflowGuard(unittest.TestCase):
    def setUp(self):
        self.text = WORKFLOW.read_text(encoding="utf-8")
        # Ordering claims must not be satisfiable by a comment: drop
        # comment lines and anchor the guard to its run: step below.
        self.code = "\n".join(
            line for line in self.text.splitlines()
            if not line.lstrip().startswith("#"))

    def test_push_trigger_is_master_only(self):
        self.assertIn("branches:\n      - master", self.text)

    def test_publisher_check_runs_before_ssh_deploy(self):
        self.assertIn("run: python3 tools/publish.py check", self.code)
        checkout = self.code.index("uses: actions/checkout")
        guard = self.code.index("run: python3 tools/publish.py check")
        credential = self.code.index("secrets.JSNET_DEPLOY_KEY")
        deploy = self.code.index("jacob@stephens.page deploy")
        self.assertLess(checkout, guard)
        self.assertLess(guard, credential)
        self.assertLess(guard, deploy)

    def test_guard_cannot_be_bypassed_by_dispatch_ref(self):
        self.assertIn("if: github.ref == 'refs/heads/master'", self.text)
        self.assertIn("ref: master", self.text)

    def test_checkout_does_not_persist_credentials(self):
        self.assertIn("persist-credentials: false", self.text)


if __name__ == "__main__":
    unittest.main()
