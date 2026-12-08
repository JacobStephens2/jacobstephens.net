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
        # Command claims must not be satisfiable by a comment: drop
        # comment lines and anchor each claim to its run: step below.
        self.code = "\n".join(
            line for line in self.text.splitlines()
            if not line.lstrip().startswith("#"))

    def test_runs_on_every_push_and_pull_request(self):
        # The exact unfiltered trigger block: a branch filter would leave
        # some pushed trees without the draft guard.
        self.assertIn("on:\n  push:\n  pull_request:", self.text)
        self.assertNotIn("branches:", self.text)

    def test_publisher_check_runs_after_checkout(self):
        self.assertIn("run: python3 tools/publish.py check", self.code)
        checkout = self.code.index("uses: actions/checkout")
        guard = self.code.index("run: python3 tools/publish.py check")
        self.assertLess(checkout, guard)

    def test_test_suite_runs(self):
        self.assertIn("run: python3 -m unittest discover -s tests", self.code)
        self.assertIn("run: node --test", self.code)

    def test_node_step_runs_every_node_test_file(self):
        node_tests = sorted(path.name for path in (ROOT / "tests").glob("*.cjs"))
        self.assertTrue(node_tests, "expected Node test files under tests/")
        node_steps = [line for line in self.code.splitlines()
                      if line.lstrip().startswith("run: node --test")]
        self.assertEqual(len(node_steps), 1, node_steps)
        for name in node_tests:
            with self.subTest(name=name):
                self.assertIn(f"tests/{name}", node_steps[0])

    def test_no_deploy_credential_is_touched(self):
        self.assertNotIn("secrets.", self.code)
        self.assertNotIn("JSNET_DEPLOY_KEY", self.code)
        self.assertNotIn("stephens.page deploy", self.code)
        self.assertNotIn("ssh ", self.code)

    def test_minimal_permissions_and_credentials(self):
        self.assertIn("permissions:\n  contents: read", self.text)
        self.assertIn("persist-credentials: false", self.text)


if __name__ == "__main__":
    unittest.main()
