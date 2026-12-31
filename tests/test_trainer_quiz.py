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
        probe = """
Math.random = () => 0;
document.getElementById("quiz-d4-btn").click();
const selectedTitle = document.querySelector('#drill-list [aria-current="true"] .item-head span');
result.textContent = document.getElementById('drill-title').textContent.startsWith('Mystery Dad Line')
  ? (selectedTitle?.checkVisibility() ? 'visible-title: ' + selectedTitle.textContent : 'hidden-title')
  : 'quiz-did-not-start';
"""
        self.assertEqual(self.run_probe(probe), "hidden-title")

    def test_restarting_a_completed_quiz_hides_the_title_and_keeps_the_streak(self):
        clock = """
const pendingDadMoves = [];
const browserSetTimeout = window.setTimeout.bind(window);
window.setTimeout = (callback, delay, ...args) => {
  if (delay !== 340) return browserSetTimeout(callback, delay, ...args);
  pendingDadMoves.push(callback);
  return -1;
};
"""
        probe = """
Math.random = () => 0;
document.getElementById('quiz-d4-btn').click();
for (const [from, to] of [['d2', 'd4'], ['c2', 'c4'], ['e2', 'e3'],
                         ['a2', 'a4'], ['a4', 'b5'], ['d1', 'f3']]) {
  for (const square of [from, to]) {
    document.querySelector('#drill-board [aria-label="' + square + '"]').dispatchEvent(
      new PointerEvent('pointerdown', { bubbles: true, cancelable: true })
    );
    window.dispatchEvent(new PointerEvent('pointerup'));
  }
  pendingDadMoves.shift()?.();
}
const status = document.getElementById('quiz-status-text');
const completed = status.textContent.includes('Streak: 1') && status.textContent.includes('Line revealed:');
document.getElementById('drill-reset-btn').click();
const hiddenFirstMove = document.querySelector('#drill-moves .move-chip').textContent === '1.?';
result.textContent = completed && hiddenFirstMove ? status.textContent : 'quiz-probe-setup-failed';
"""
        self.assertEqual(self.run_probe(probe, clock), "Quiz Mode (1.d4 Gauntlet) · Streak: 1")

    def run_probe(self, probe, setup=""):
        html = (POST / "trainer.html").read_text(encoding="utf-8")
        if setup:
            html = html.replace("</head>", f"<script>{setup}</script></head>")
        probe_script = f"""
<script>
const result = document.createElement('output');
result.id = 'probe-result';
{probe}
document.body.append(result);
</script>
"""
        with tempfile.TemporaryDirectory() as tmp:
            page = Path(tmp) / "probe.html"
            shutil.copyfile(POST / "trainer-progression.js", page.with_name("trainer-progression.js"))
            page.write_text(html.replace("</body>", probe_script + "</body>"), encoding="utf-8")
            result = subprocess.run(
                [
                    CHROME, "--headless", "--disable-gpu", "--no-first-run",
                    "--disable-background-networking", "--disable-component-update",
                    "--host-resolver-rules=MAP analytics.stephens.page ~NOTFOUND",
                    f"--user-data-dir={tmp}/profile", "--dump-dom", page.as_uri(),
                ],
                text=True, capture_output=True, check=True,
                timeout=120,  # the first Chrome start on a CI machine has taken from 1 to over 30 seconds
            )

        match = re.search(r'<output id="probe-result">([^<]*)</output>', result.stdout)
        self.assertIsNotNone(match, "Quiz probe did not run")
        return match[1]
