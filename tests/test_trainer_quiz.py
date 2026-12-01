"""Check the published trainer's mystery-line controls in Chromium."""

from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest


POST = Path(__file__).resolve().parents[1] / "posts/scouting-my-dad-on-chess-com"
CHROME = shutil.which("google-chrome") or shutil.which("chromium")


@unittest.skipUnless(CHROME, "requires Chrome or Chromium")
class TrainerQuiz(unittest.TestCase):
    def test_opening_quiz_hides_the_current_drill_title_during_play(self):
        html = (POST / "trainer.html").read_text(encoding="utf-8")
        script_url = (POST / "trainer-progression.js").as_uri()
        html = html.replace('src="trainer-progression.js"', f'src="{script_url}"')
        probe = """
<script>
Math.random = () => 0;
document.getElementById("quiz-d4-btn").click();
const selectedTitle = document.querySelector('#drill-list [aria-current="true"] .item-head span');
const result = document.createElement('output');
result.id = 'probe-result';
result.textContent = document.getElementById('drill-title').textContent.startsWith('Mystery Dad Line')
  ? (selectedTitle?.checkVisibility() ? 'visible-title: ' + selectedTitle.textContent : 'hidden-title')
  : 'quiz-did-not-start';
document.body.append(result);
</script>
"""
        with tempfile.TemporaryDirectory() as tmp:
            page = Path(tmp) / "probe.html"
            page.write_text(html.replace("</body>", probe + "</body>"), encoding="utf-8")
            result = subprocess.run(
                [
                    CHROME, "--headless", "--disable-gpu",
                    "--host-resolver-rules=MAP analytics.stephens.page ~NOTFOUND",
                    f"--user-data-dir={tmp}/profile", "--dump-dom", page.as_uri(),
                ],
                text=True, capture_output=True, check=True, timeout=30,
            )

        match = re.search(r'<output id="probe-result">([^<]*)</output>', result.stdout)
        self.assertIsNotNone(match, "Quiz probe did not run")
        self.assertEqual(match[1], "hidden-title")
