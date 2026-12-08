"""Tests for the root .htaccess RedirectMatch 404 denials.

The seam under test is URL classification: which URL paths the root
.htaccess answers with 404 (developer artifacts and dot-path interiors)
and which it keeps serving (published pages and their linked assets).
Patterns are parsed out of the file and applied with ``re`` the same way
mod_alias applies them to the URL path; live-Apache behaviour is checked
separately when the rules change.
"""

from pathlib import Path
import re
import unittest


ROOT = Path(__file__).resolve().parents[1]
HTACCESS = ROOT / ".htaccess"


def denial_patterns():
    patterns = []
    for raw_line in HTACCESS.read_text().splitlines():
        line = raw_line.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.split()
        if len(parts) == 3 and parts[0] == "RedirectMatch" and parts[1] == "404":
            patterns.append(re.compile(parts[2]))
    return patterns


PATTERNS = denial_patterns()


def is_denied(url_path):
    return any(pattern.search(url_path) for pattern in PATTERNS)


class DotPathDenials(unittest.TestCase):
    # <FilesMatch "^\."> only sees the final path segment, so without a
    # RedirectMatch these interiors would be served from the checkout.
    DENIED = (
        "/.git",
        "/.git/",
        "/.git/config",
        "/.git/HEAD",
        "/.git/logs/HEAD",
        "/.github/workflows/deploy.yml",
        "/.gitignore",
        "/.env",
        "/.notes",
        "/.notes/draft.md",
        "/.drafts/some-draft/index.html",
        "/.htpasswd-drafts",
        "/posts/some-post/.htaccess",
        "/.well-known-evil/secret",
    )

    def test_dot_paths_are_denied(self):
        for url in self.DENIED:
            with self.subTest(url=url):
                self.assertTrue(is_denied(url), url)

    def test_nested_well_known_is_not_exempt(self):
        self.assertTrue(is_denied("/posts/some-post/.well-known/secret.txt"))
        self.assertFalse(is_denied("/.well-known/security.txt"))

    def test_dot_segment_under_root_well_known_is_denied(self):
        self.assertTrue(is_denied("/.well-known/.git/config"))


class TrackedNonPageDenials(unittest.TestCase):
    DENIED = (
        "/tests",
        "/tests/",
        "/tools",
        "/tools/publish.py",
        "/posts.json",
        "/CONTEXT-MAP.md",
        "/posts/tigris-and-euphrates-scoring-rule/CONTEXT.md",
        "/README.md",
        "/CHANGELOG.md",
        "/LICENSE",
        "/style",
        "/style/DESIGN.md",
        "/style/stitch_design_improvements_style_guide.zip",
        "/style/the-living-manuscript-styleboard.png",
    )

    def test_tracked_non_page_paths_are_denied(self):
        for url in self.DENIED:
            with self.subTest(url=url):
                self.assertTrue(is_denied(url), url)

    def test_unlinked_build_script_is_denied(self):
        self.assertTrue(
            is_denied("/posts/tigris-and-euphrates-scoring-rule/build_chart_data.py"))

    def test_every_tracked_test_file_is_denied(self):
        for path in sorted((ROOT / "tests").iterdir()):
            if path.is_file():
                url = "/tests/" + path.name
                with self.subTest(url=url):
                    self.assertTrue(is_denied(url), url)

    def test_every_github_file_is_denied(self):
        for path in sorted((ROOT / ".github").rglob("*")):
            if path.is_file():
                url = "/" + path.relative_to(ROOT).as_posix()
                with self.subTest(url=url):
                    self.assertTrue(is_denied(url), url)


class PublishedPathsStillServe(unittest.TestCase):
    SERVED = (
        "/",
        "/index.html",
        "/404.html",
        "/about/",
        "/posts/",
        "/posts/bending-fire/",
        # Raw markdown linked from published posts (deliberate exception).
        "/posts/best-2-player-android-games/model-council/research.md",
        "/posts/pixel-10-pro-xl-case-choices/model-council/research.md",
        # Downloads linked from the Tigris post itself.
        "/posts/tigris-and-euphrates-scoring-rule/tigris_sim.py",
        "/posts/tigris-and-euphrates-scoring-rule/sim_results.json",
        # Site chrome: /styles/ (plural) is not the denied /style/.
        "/styles/style.css",
        "/styles/reset.css",
        "/styles/theme.js",
        "/fonts/merriweather-400.woff2",
        "/icons/icon-192x192.png",
        "/favicon-32x32.png",
        # Standard public metadata / ACME challenges live here.
        "/.well-known/security.txt",
        "/.well-known/acme-challenge/token",
    )

    def test_published_paths_are_not_denied(self):
        for url in self.SERVED:
            with self.subTest(url=url):
                self.assertFalse(is_denied(url), url)


if __name__ == "__main__":
    unittest.main()
