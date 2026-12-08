"""Check workflow contract: every push and pull request gets the draft guard.

The deploy workflow only runs on master, after a merge; without this
workflow a branch carrying readable draft content gets no automated draft
guard until it is already on master. The check job needs no credential:
it validates the pushed tree and runs the test suite.
"""

from pathlib import Path
import unittest


ROOT = Path(__file__).resolve().parents[1]
WORKFLOW = ROOT / ".github" / "workflows" / "check.yml"


class CheckWorkflowGuard(unittest.TestCase):
    def setUp(self):
        self.text = WORKFLOW.read_text(encoding="utf-8")

    def test_runs_on_push_and_pull_request(self):
        self.assertIn("push:", self.text)
        self.assertIn("pull_request:", self.text)

    def test_publisher_check_runs_after_checkout(self):
        checkout = self.text.index("actions/checkout")
        guard = self.text.index("python3 tools/publish.py check")
        self.assertLess(checkout, guard)

    def test_test_suite_runs(self):
        self.assertIn("python3 -m unittest discover -s tests", self.text)
        self.assertIn("node --test", self.text)

    def test_no_deploy_credential_is_touched(self):
        self.assertNotIn("secrets.", self.text)
        self.assertNotIn("JSNET_DEPLOY_KEY", self.text)
        self.assertNotIn("stephens.page deploy", self.text)
        self.assertNotIn("ssh ", self.text)

    def test_minimal_permissions_and_credentials(self):
        self.assertIn("permissions:\n  contents: read", self.text)
        self.assertIn("persist-credentials: false", self.text)


if __name__ == "__main__":
    unittest.main()
