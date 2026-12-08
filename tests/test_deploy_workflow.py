"""Deployment workflow contract: the draft guard runs before any SSH deploy."""

from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = ROOT / ".github" / "workflows" / "deploy.yml"


class DeployWorkflowGuard(unittest.TestCase):
    def setUp(self):
        self.text = WORKFLOW.read_text(encoding="utf-8")

    def test_deploy_triggers_only_on_master_pushes(self):
        self.assertIn("branches:\n      - master", self.text)

    def test_publisher_check_runs_before_ssh_deploy(self):
        checkout = self.text.index("actions/checkout")
        guard = self.text.index("python3 tools/publish.py check")
        deploy = self.text.index("jacob@stephens.page deploy")
        self.assertLess(checkout, guard)
        self.assertLess(guard, deploy)

    def test_checkout_does_not_persist_credentials(self):
        self.assertIn("persist-credentials: false", self.text)


if __name__ == "__main__":
    unittest.main()
