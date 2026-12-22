"""Reconcile registered posts with posts.json, validating before any write.

    python3 tools/publish.py list                 show every post and status
    python3 tools/publish.py status <slug>        show one post
    python3 tools/publish.py draft <slug>         unpublish
    python3 tools/publish.py publish <slug>       publish
    python3 tools/publish.py build                repair generated output
    python3 tools/publish.py check                read-only validation and drift check
    python3 tools/publish.py preview [slug] [--port N]
                                                  serve local drafts behind a password gate
    python3 tools/publish.py preview [slug] --output DIR
                                                  write an Apache-ready preview tree

The manifest owns post order and status. The publisher owns archive list contents,
post robots directives and draft password gates; all other HTML remains authored.
Every reconciliation command reads and validates the managed tree—including
post-local asset and link boundaries across all HTML files under each registered
post directory—before computing the same desired-file plan. Application creates
gates first and removes them last. An OS write failure may leave a partial
application; rerun build after repair.

Draft source HTML and colocated assets live outside the committable site tree in
.drafts/<slug>/ (git-ignored, local to this machine). In posts/<slug>/ a draft may
carry only its generated .htaccess gate; any other file there fails every
reconciliation command before writes. Drafting moves a post's files into
.drafts/<slug>/ and publishing moves them back, so a status change never leaves
readable draft content where git would pick it up. A draft with no local
.drafts/<slug>/ source (for example on a fresh clone or the server) still gets
its gate and stays out of the listings; only publishing requires the source.

Every reconciliation command also inspects the tracked tree at HEAD, the
staged index and commits no remote-tracking ref has seen when run inside
a git worktree: a .drafts/ path at any of those points, anything under
posts/ beyond the regular files index.html and .htaccess, a published
post's tree and a draft's lone gate, or a local credential file (.env, .env.* or .htpasswd*) fails
before writes, because pushing would hand the draft or the credential to
every repository reader - history included, not just the tip tree. Staged
paths fail while they can still be unstaged.
Deployment runs check on the pushed master tree, so a draft-state push
cannot deploy; the CI check workflow runs it on every push and pull
request, so a draft-state branch fails before it can merge; and the tracked
pre-push hook (.githooks/pre-push) runs it locally once enabled.

Preview never writes the site tree and never needs a push. It assembles a
disposable copy of the built site outside the repository with each selected
draft materialized beside its generated .htaccess gate, then either serves it
on loopback with equivalent Basic Auth (same realm and X-Robots-Tag; the
password is generated unless DRAFT_PREVIEW_PASSWORD is set, and the username
defaults to "preview" unless DRAFT_PREVIEW_USERNAME is set) or, with
--output, leaves the tree for Apache to serve under the existing
/var/www/.htpasswd-drafts gate. Production draft directories stay gate-only.
"""

import base64
from dataclasses import dataclass, field
from html import escape
from html.parser import HTMLParser
import http.server
import json
import os
from pathlib import Path
import re
import secrets
import shutil
import signal
import stat
import subprocess
import sys
import tempfile
from urllib.parse import unquote, urlsplit


ROOT = Path(__file__).resolve().parent.parent
MANIFEST = ROOT / "posts.json"
ARCHIVE = ROOT / "posts" / "index.html"
POSTS = ROOT / "posts"
DRAFTS = ROOT / ".drafts"
# The only files allowed directly under posts/ beside registered posts.
POSTS_LOOSE_FILES = frozenset({"index.html", ".htaccess"})
# Git tree and index modes for regular files, not links or gitlinks.
REGULAR_GIT_MODES = frozenset({"100644", "100755"})
ROBOTS = '<meta name="robots" content="noindex, nofollow">'
IDENTIFIER = re.compile(r"[a-z0-9]+(?:-[a-z0-9]+)*")
SAME_SITE_HOSTS = frozenset({"jacobstephens.net", "www.jacobstephens.net", "blog.stephens.page"})
ALLOWED_SCHEMES = frozenset({"http", "https", "mailto", "tel", "sms", "data"})
SITE_ROUTES = frozenset({
    "/", "/index.html",
    "/posts", "/posts/", "/posts/index.html",
    "/about", "/about/", "/about/index.html",
    "/projects", "/projects/", "/projects/index.html",
    "/message", "/message/", "/message/index.html",
    "/privacy-policy", "/privacy-policy/", "/privacy-policy/index.html",
    "/categories", "/categories/", "/categories/index.html",
})
SHARED_CHROME_FILES = frozenset({"/favicon-32x32.png"})
SHARED_CHROME_PREFIXES = ("/styles/", "/fonts/", "/icons/")
URL_META_KEYS = frozenset({
    "og:image", "og:image:url", "og:image:secure_url",
    "twitter:image", "twitter:image:src", "twitter:image:url", "twitter:player",
    "og:url", "twitter:url",
    "og:audio", "og:audio:url", "og:audio:secure_url",
    "og:video", "og:video:url", "og:video:secure_url",
})
PAGE_META_KEYS = frozenset({"og:url", "twitter:url"})
CSS_ESCAPE_RE = re.compile(r"\\(?:([0-9a-fA-F]{1,6})(?:\r\n|[ \t\n\r\f])?|(\r\n|[\n\r\f])|(.))", re.DOTALL)
CSS_WS = " \t\n\r\f"
REFRESH_URL_PREFIX = re.compile(r"url\s*=\s*", re.IGNORECASE)
ABRUPT_COMMENT_CLOSE = re.compile(r"-?>")
COMMENT_CLOSE = re.compile(r"--!?>")
HTML_RAWTEXT_TAGS = frozenset({"style", "script", "xmp", "iframe", "noembed", "noframes", "plaintext"})
HTML_RCDATA_TAGS = frozenset({"textarea", "title"})
SVG_HTML_INTEGRATION_TAGS = frozenset({"foreignobject", "desc", "title"})
MATHML_TEXT_INTEGRATION_TAGS = frozenset({"mi", "mo", "mn", "ms", "mtext"})
FOREIGN_BREAKOUT_TAGS = frozenset({
    "b", "big", "blockquote", "body", "br", "center", "code", "dd", "div", "dl", "dt",
    "em", "embed", "h1", "h2", "h3", "h4", "h5", "h6", "head", "hr", "i", "img", "li",
    "listing", "menu", "meta", "nobr", "ol", "p", "pre", "ruby", "s", "small", "span",
    "strong", "strike", "sub", "sup", "table", "tt", "u", "ul", "var",
})
MAX_SRCDOC_DEPTH = 16
SPECIAL_SCHEME_PREFIX = re.compile(r"^(?:https?|ftp|ws|wss|file):", re.IGNORECASE)
URL_STRIP_CHARS = "".join(chr(code) for code in range(0x21))
URL_TAB_NL_REMOVE = str.maketrans("", "", "\t\n\r")
FORBIDDEN_HOST_CHARS = frozenset("/\\?#@% ")

# This public configuration contains only the location of the server's password
# file. If the file is missing, Apache refuses access to the draft.
DRAFT_HTPASSWD = "/var/www/.htpasswd-drafts"
DRAFT_HTACCESS = (
    "# Generated by tools/publish.py - do not edit.\n"
    "# This post is a draft. Publishing it removes this file.\n"
    "AuthType Basic\n"
    'AuthName "jacobstephens.net draft preview"\n'
    f"AuthUserFile {DRAFT_HTPASSWD}\n"
    "Require valid-user\n"
    "<IfModule mod_headers.c>\n"
    '    Header always set X-Robots-Tag "noindex, nofollow"\n'
    "</IfModule>\n"
)


class InvalidSite(ValueError):
    """An actionable manifest or managed-HTML validation failure."""


@dataclass
class FileSnapshot:
    path: Path
    contents: bytes | None
    mode: int | None

    @classmethod
    def read(cls, path, optional=False):
        try:
            metadata = path.lstat()
        except FileNotFoundError:
            if optional:
                return cls(path, None, None)
            raise InvalidSite(f"{path}: required file is missing")
        if not stat.S_ISREG(metadata.st_mode):
            raise InvalidSite(f"{path}: expected a readable regular file")
        return cls(path, path.read_bytes(), stat.S_IMODE(metadata.st_mode))

    def text(self):
        try:
            return self.contents.decode("utf-8")
        except UnicodeError as error:
            raise InvalidSite(f"{self.path}: expected UTF-8 text: {error}") from error


@dataclass
class Change:
    original: FileSnapshot
    desired: bytes | None

    def apply(self):
        path = self.original.path
        if self.desired is None:
            path.unlink()
            return
        temporary = path.with_name(f".{path.name}.{secrets.token_hex(8)}.tmp")
        try:
            # New gates use ordinary creation permissions: 0666 and the umask.
            descriptor = os.open(temporary, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o666)
            with os.fdopen(descriptor, "wb") as output:
                output.write(self.desired)
                if self.original.mode is not None:
                    os.fchmod(output.fileno(), self.original.mode)
            os.replace(temporary, path)
        finally:
            temporary.unlink(missing_ok=True)


def changed_files(desired_files):
    return [Change(original, desired) for original, desired in desired_files
            if original.contents != desired]


@dataclass
class Move:
    """Move validated post entries between posts/<slug>/ and .drafts/<slug>/."""

    source: Path
    destination: Path
    names: list
    remove_source_dir: bool

    def apply(self):
        self.destination.mkdir(parents=True, exist_ok=True)
        for name in self.names:
            os.rename(self.source / name, self.destination / name)
        if self.remove_source_dir:
            self.source.rmdir()


@dataclass(frozen=True)
class _StatusRequest:
    slug: str
    status: str


@dataclass
class _ReconciliationResult:
    updated_paths: list[Path]
    moved_paths: list[tuple[Path, Path]]


@dataclass
class _ReconciliationPlan:
    """Validated operations shared by readiness checks and publishing commands."""

    _directories: list[Path]
    _writes: list[Change]
    _moves: list[Move]
    _removals: list[Change]

    def _updated_paths(self):
        return [change.original.path.relative_to(ROOT)
                for change in self._writes + self._removals]

    def _moved_paths(self):
        return [(move.source.relative_to(ROOT), move.destination.relative_to(ROOT))
                for move in self._moves]

    def pending_paths(self) -> list[Path]:
        # A directory creation always has a corresponding gate write.
        return self._updated_paths() + [path for pair in self._moved_paths() for path in pair]

    def apply(self) -> _ReconciliationResult:
        for directory in self._directories:
            directory.mkdir(parents=True, exist_ok=True)
        for change in self._writes:
            change.apply()
        for move in self._moves:
            move.apply()
        for change in self._removals:
            change.apply()
        return _ReconciliationResult(self._updated_paths(), self._moved_paths())


def directory_state(directory):
    """Entry names of a real directory, None when absent, InvalidSite otherwise."""
    try:
        metadata = directory.lstat()
    except FileNotFoundError:
        return None
    if stat.S_ISLNK(metadata.st_mode) or not stat.S_ISDIR(metadata.st_mode):
        raise InvalidSite(f"{directory}: expected a real directory")
    try:
        with os.scandir(directory) as entries:
            return sorted(entry.name for entry in entries)
    except OSError as error:
        raise InvalidSite(f"{directory}: cannot inspect directory: {error}") from error


def draft_source_entries(slug):
    """Entry names under .drafts/<slug>/, or None when this machine has no source."""
    if directory_state(DRAFTS) is None:
        return None
    return directory_state(DRAFTS / slug)


def has_committable_content(path):
    """True unless path is a directory tree of only empty directories (git tracks none)."""
    if path.is_symlink() or not path.is_dir():
        return True

    def raise_walk_error(error):
        raise InvalidSite(f"{error.filename or path}: cannot inspect directory: {error}") from error

    for dirpath, dirnames, filenames in os.walk(path, onerror=raise_walk_error):
        if filenames or any((Path(dirpath) / name).is_symlink() for name in dirnames):
            return True
    return False


def require_gate_only(directory, slug, entries):
    if entries is None:
        return
    extras = [name for name in entries
              if name != ".htaccess" and has_committable_content(directory / name)]
    if extras:
        raise InvalidSite(
            f"{directory}: draft file {extras[0]!r} belongs in .drafts/{slug}/, "
            f"not the committable site tree posts/{slug}/"
        )


def _git_bytes(*args):
    try:
        result = subprocess.run(
            ["git", "-C", str(ROOT), *args], capture_output=True, timeout=30,
        )
    except (OSError, subprocess.SubprocessError):
        return None
    return result.stdout if result.returncode == 0 else None


def _in_git_worktree():
    return any((parent / ".git").exists() for parent in (ROOT, *ROOT.parents))


@dataclass(frozen=True)
class _TrackedViolation:
    path: str
    kind: str
    slug: str | None


def _guarded_path_kind(
    path: str, status_by_slug: dict[str, str] | None, mode: str,
) -> tuple[str, str | None] | None:
    """Return the guarded class and slug, if any, for a site-relative path.

    With no manifest, fail closed on post files beyond the allowed loose
    files and gate-shaped paths. The git mode judges the entry type: an
    allowed loose name carried as a link or gitlink is not the regular
    file it names and fails too.
    """
    if path == ".drafts" or path.startswith(".drafts/"):
        return ("drafts-store", None)
    name = path.rsplit("/", 1)[-1]
    if name == ".env" or name.startswith((".env.", ".htpasswd")):
        return ("credential", None)
    parts = path.split("/")
    if parts[0] != "posts" or len(parts) < 2:
        return None
    if len(parts) == 2:
        if parts[1] in POSTS_LOOSE_FILES:
            if mode not in REGULAR_GIT_MODES:
                return ("posts-loose-type", None)
            return None
        return ("posts-loose", None)
    slug = parts[1]
    if path == f"posts/{slug}/.htaccess":
        # With a manifest, only registered posts may track a gate.
        if status_by_slug is None or slug in status_by_slug:
            return None
        return ("posts-unregistered", slug)
    if status_by_slug is None:
        return ("posts-unknown", slug)
    status = status_by_slug.get(slug)
    if status == "published":
        return None
    if status == "draft":
        return ("draft-post-content", slug)
    return ("posts-unregistered", slug)


_TRACKED_VIOLATION_MESSAGES = {
    "drafts-store": {
        "HEAD": (
            "{path}: tracked draft file in HEAD would be pushed to "
            "repository readers; keep draft sources in the local, ignored "
            ".drafts/ store and remove this path from the pushed tree"
        ),
        "index": (
            "{path}: staged draft file would be committed to the "
            "pushed tree; keep draft sources in the local, ignored "
            ".drafts/ store and unstage this path"
        ),
    },
    "credential": {
        "HEAD": (
            "{path}: tracked credential file in HEAD would be "
            "pushed to repository readers; credentials stay local "
            "(see .gitignore) and the draft password file stays on "
            "the server; remove this path from the pushed tree"
        ),
        "index": (
            "{path}: staged credential file would be committed "
            "to the pushed tree; credentials stay local (see "
            ".gitignore) and the draft password file stays on "
            "the server; unstage this path"
        ),
        "history": (
            "{path}: credential file in unpushed commit {commit} would be pushed to repository "
            "readers; remove it from that history before pushing"
        ),
    },
    "draft-post-content": {
        "HEAD": (
            "{path}: tracked draft file in HEAD would be pushed to "
            "repository readers; in the pushed tree a draft's "
            "posts/{slug}/ may track only its .htaccess gate"
        ),
        "index": (
            "{path}: staged draft file would be committed to "
            "the pushed tree; in the pushed tree a draft's "
            "posts/{slug}/ may track only its .htaccess "
            "gate; unstage this path"
        ),
    },
    "posts-unregistered": {
        "HEAD": (
            "{path}: tracked file in HEAD under posts/{slug}/ would "
            "be pushed to repository readers, but no registered post "
            "has that slug at HEAD; register the post or keep its "
            "source in .drafts/{slug}/ and remove this path from "
            "the pushed tree"
        ),
        "index": (
            "{path}: staged file under posts/{slug}/ would be "
            "committed to the pushed tree, but no registered post "
            "has that slug in the index manifest; register the "
            "post or keep its source in .drafts/{slug}/ and "
            "unstage this path"
        ),
    },
    "posts-loose": {
        "HEAD": (
            "{path}: tracked file in HEAD directly under posts/ "
            "would be pushed to repository readers; posts/ may carry "
            "only index.html, .htaccess and registered post files; "
            "remove this path from the pushed tree"
        ),
        "index": (
            "{path}: staged file directly under posts/ would be "
            "committed to the pushed tree; posts/ may carry only "
            "index.html, .htaccess and registered post files; "
            "unstage this path"
        ),
        "history": (
            "{path}: loose file directly under posts/ in unpushed commit {commit} would be pushed to repository "
            "readers; posts/ may carry only index.html, .htaccess and registered post files; "
            "remove it from that history before pushing"
        ),
    },
    "posts-loose-type": {
        "HEAD": (
            "{path}: tracked entry in HEAD directly under posts/ "
            "is not a regular file; posts/ may carry only the regular "
            "files index.html and .htaccess beside registered post "
            "files; replace it with a regular file in the pushed tree"
        ),
        "index": (
            "{path}: staged entry directly under posts/ is not a "
            "regular file; posts/ may carry only the regular files "
            "index.html and .htaccess beside registered post files; "
            "unstage this path"
        ),
        "history": (
            "{path}: entry directly under posts/ in unpushed commit {commit} is not a regular file; "
            "posts/ may carry only the regular files index.html and .htaccess beside registered post files; "
            "remove it from that history before pushing"
        ),
    },
    "posts-unknown": {
        "index": (
            "{path}: staged file has no manifest in the index or HEAD to name its draft status; "
            "refusing to validate"
        ),
        "history": (
            "{path}: file in unpushed commit {commit} has "
            "no manifest in that commit to name its draft "
            "status; refusing to validate"
        ),
    },
    "head-manifest-missing": {
        "HEAD": (
            "HEAD:{path}: tracked site files have no manifest "
            "at HEAD to name their draft status; refusing to validate"
        ),
    },
}
_UNPUSHED_DRAFT_MESSAGE = (
    "{path}: draft file in unpushed commit {commit} would be pushed to repository "
    "readers, even though the tip tree is clean; "
    "remove it from that history before pushing"
)


def _format_tracked_violation(source: str, violation: _TrackedViolation) -> str:
    messages = _TRACKED_VIOLATION_MESSAGES[violation.kind]
    if source in ("HEAD", "index"):
        message = messages[source]
    else:
        message = messages.get("history", _UNPUSHED_DRAFT_MESSAGE)
    return message.format(path=violation.path, slug=violation.slug, commit=source[:12])


def _inspect_tracked_snapshot(
    source: str, prefix: str, path_bytes: bytes, manifest_bytes: bytes | None,
) -> None:
    """Validate the paths and effective manifest for HEAD, index, or a commit SHA."""
    statuses = None
    if manifest_bytes is not None:
        manifest = load_manifest(FileSnapshot(MANIFEST, manifest_bytes, None))
        statuses = {post["slug"]: post["status"] for post in manifest["posts"]}

    missing_head_manifest = source == "HEAD" and manifest_bytes is None
    # Records are git's "<mode> ...\t<path>" (ls-tree, ls-files -s); a
    # record without the mode cannot vouch for an entry's type, so it
    # fails closed like any other uninspectable tracked tree.
    entries = []
    for record in path_bytes.split(b"\0"):
        if not record:
            continue
        metadata, separator, raw_path = record.partition(b"\t")
        if not separator:
            raise InvalidSite(
                "cannot inspect the tracked tree; refusing to validate"
            )
        entries.append((raw_path, os.fsdecode(metadata.split(b" ", 1)[0])))
    violations = []
    for raw_path, mode in sorted(entries, key=lambda entry: entry[0]):
        path = os.fsdecode(raw_path)
        if not path.startswith(prefix):
            continue
        path = path[len(prefix):]
        if missing_head_manifest:
            if path.startswith(("posts/", ".drafts/")):
                violation = _TrackedViolation(
                    f"{prefix}posts.json", "head-manifest-missing", None,
                )
                raise InvalidSite(_format_tracked_violation(source, violation))
            continue
        found = _guarded_path_kind(path, statuses, mode)
        if found is not None:
            kind, slug = found
            violations.append(_TrackedViolation(path, kind, slug))
    if violations:
        raise InvalidSite("; ".join(
            _format_tracked_violation(source, violation) for violation in violations
        ))


def require_no_tracked_private_files():
    """Fail when HEAD, the index or unpushed history would distribute drafts.

    Guarded content is readable draft material (the .drafts/ store and,
    judged as an allowlist, anything under posts/ that is not
    posts/index.html or posts/.htaccess as a regular file, a published
    post's tree or a draft's lone .htaccess gate) and local credential files (.env,
    .env.* and .htpasswd* at any depth, mirroring .gitignore). The
    filesystem rules cannot see this: a force-added .drafts/ file looks
    like an ordinary local source, and a staged file deleted from disk
    still sits in the next commit. Staged violations fail while the
    operator can still unstage them, judged against the index manifest
    so a staged publish stays legitimate; tracked violations fail
    because pushing HEAD hands them to every repository reader.
    Commits no remote-tracking ref has seen are scanned the same way,
    each against its own manifest, because a push distributes history,
    not just the tip tree; history a remote already carries cannot be
    un-pushed and is not rescanned. Outside a git worktree there is no
    tracked tree to guard, and before the first commit only the index
    can carry guarded content into a push. Inside a worktree, a missing
    git or an uninspectable tracked tree or index fails closed. Each
    scan reports every violation it finds, so one run names all the
    paths to fix.
    """
    if not _in_git_worktree():
        return
    if shutil.which("git") is None:
        raise InvalidSite(
            "git is required to inspect the tracked tree in this worktree; "
            "refusing to validate"
        )
    prefix_bytes = _git_bytes("rev-parse", "--show-prefix")
    if prefix_bytes is None:
        raise InvalidSite("cannot inspect the tracked tree at HEAD; refusing to validate")
    prefix = os.fsdecode(prefix_bytes).strip()

    head_bytes = _git_bytes("rev-parse", "--verify", "HEAD")
    if head_bytes is None:
        if _git_bytes("rev-parse", "--git-dir") is None:
            raise InvalidSite(
                "cannot inspect the tracked tree at HEAD; refusing to validate"
            )
    else:
        tracked_bytes = _git_bytes("ls-tree", "-r", "-z", "HEAD")
        if tracked_bytes is None:
            raise InvalidSite("cannot inspect the tracked tree at HEAD; refusing to validate")
        head_manifest = _git_bytes("show", f"HEAD:{prefix}posts.json")
        _inspect_tracked_snapshot("HEAD", prefix, tracked_bytes, head_manifest)

    # Judge staged paths against staged statuses, including a staged publish.
    staged_bytes = _git_bytes("ls-files", "--cached", "--full-name", "-s", "-z")
    if staged_bytes is None:
        raise InvalidSite("cannot inspect the staged tree; refusing to validate")
    staged_manifest = _git_bytes("show", f":{prefix}posts.json")
    if staged_manifest is None:
        staged_manifest = _git_bytes("show", f"HEAD:{prefix}posts.json")
    _inspect_tracked_snapshot("index", prefix, staged_bytes, staged_manifest)

    if head_bytes is None:
        return  # No commits yet: only the index can carry guarded paths.
    head_sha = os.fsdecode(head_bytes).strip()
    # Scan only history that no remote-tracking ref already carries.
    commits_bytes = _git_bytes("rev-list", "HEAD", "--not", "--remotes")
    if commits_bytes is None:
        raise InvalidSite("cannot inspect unpushed history; refusing to validate")
    for raw_sha in commits_bytes.splitlines():
        sha = os.fsdecode(raw_sha).strip()
        if not sha or sha == head_sha:
            continue
        tree_bytes = _git_bytes("ls-tree", "-r", "-z", sha)
        if tree_bytes is None:
            raise InvalidSite("cannot inspect unpushed history; refusing to validate")
        commit_manifest = _git_bytes("show", f"{sha}:{prefix}posts.json")
        _inspect_tracked_snapshot(sha, prefix, tree_bytes, commit_manifest)


def unique_json_object(pairs):
    result = {}
    for key, value in pairs:
        if key in result:
            raise InvalidSite(f"posts.json: duplicate key {key!r}")
        result[key] = value
    return result


def load_manifest(snapshot):
    try:
        data = json.loads(snapshot.text(), object_pairs_hook=unique_json_object)
    except json.JSONDecodeError as error:
        raise InvalidSite(f"posts.json: {error}") from error

    def require(condition, location, expectation):
        if not condition:
            raise InvalidSite(f"posts.json: {location}: {expectation}")

    def identifier(value):
        return isinstance(value, str) and IDENTIFIER.fullmatch(value) is not None

    def text(value):
        return isinstance(value, str) and bool(value.strip())

    require(isinstance(data, dict), "root", "expected an object")
    labels = data.get("categories")
    require(isinstance(labels, dict), "categories", "expected an id-to-label object")
    for category, label in labels.items():
        require(identifier(category), f"categories.{category}", "expected a lowercase hyphenated identifier")
        require(text(label), f"categories.{category}", "expected a nonempty text label")
    posts = data.get("posts")
    require(isinstance(posts, list), "posts", "expected a list")
    slugs = set()
    for index, post in enumerate(posts):
        location = f"posts[{index}]"
        require(isinstance(post, dict), location, "expected an object")
        slug = post.get("slug")
        require(identifier(slug), f"{location}.slug", "expected a lowercase hyphenated single-segment slug")
        require(slug not in slugs, f"{location}.slug", f"duplicate slug {slug!r}")
        slugs.add(slug)
        for key in ("title", "date"):
            require(text(post.get(key)), f"{location}.{key} ({slug})", "expected nonempty text")
        require(post.get("status") in ("draft", "published"), f"{location}.status ({slug})",
                "expected exactly 'draft' or 'published'")
        categories = post.get("categories")
        require(isinstance(categories, list), f"{location}.categories ({slug})", "expected a list")
        seen = set()
        for category in categories:
            require(identifier(category), f"{location}.categories ({slug})", "expected category identifiers")
            require(category in labels, f"{location}.categories ({slug})", f"undeclared category {category!r}")
            require(category not in seen, f"{location}.categories ({slug})", f"duplicate category {category!r}")
            seen.add(category)
    return data


@dataclass(eq=False)
class Element:
    tag: str
    attrs: dict
    start: int
    start_end: int
    parent: "Element | None"
    children: list = field(default_factory=list)
    end_start: int | None = None

    def has_class(self, name):
        return name in (self.attrs.get("class") or "").split()


class Document(HTMLParser):
    """Index source spans; never serialize authored HTML through a DOM."""

    VOID_TAGS = set("area base br col embed hr img input link meta param source track wbr".split())

    def __init__(self, html, path):
        super().__init__(convert_charrefs=True)
        self.html = html
        self.path = path
        self.elements = []
        self.stack = []
        self.unmatched_heads = 0
        self.head_has_text = False
        self.lines = [0]
        # HTMLParser counts only LF, whereas splitlines also splits prose at
        # Unicode separators and bare CR, moving source spans into authored text.
        self.lines.extend(match.end() for match in re.finditer("\n", html))
        self.feed(html)
        self.close()

    def fail(self, message):
        raise InvalidSite(f"{self.path}: {message}")

    def source_offset(self):
        line, column = self.getpos()
        return self.lines[line - 1] + column

    def handle_starttag(self, tag, attrs):
        for key in ("id", "class", "name"):
            if sum(name == key for name, _ in attrs) > 1:
                self.fail(f"ambiguous duplicate {key} attribute on <{tag}>")
        start = self.source_offset()
        parent = self.stack[-1] if self.stack else None
        element = Element(tag, dict(attrs), start, start + len(self.get_starttag_text()), parent)
        self.elements.append(element)
        if parent:
            parent.children.append(element)
        if tag not in self.VOID_TAGS:
            self.stack.append(element)

    def handle_startendtag(self, tag, attrs):
        self.handle_starttag(tag, attrs)
        if tag not in self.VOID_TAGS:
            self.stack.pop()

    def handle_endtag(self, tag):
        for index in range(len(self.stack) - 1, -1, -1):
            element = self.stack[index]
            if element.tag == tag:
                element.end_start = self.source_offset()
                del self.stack[index:]
                return
        if tag == "head":
            self.unmatched_heads += 1

    def handle_data(self, data):
        if self.stack and self.stack[-1].tag == "head" and data.strip(" \t\n\f\r"):
            self.head_has_text = True

    def require_closed(self, element, description):
        if element.end_start is None:
            self.fail(f"{description}: missing closing </{element.tag}>")
        return element

    def target(self, identifier, tag, class_name):
        matches = [node for node in self.elements if node.attrs.get("id") == identifier]
        if len(matches) != 1:
            self.fail(f"{identifier}: expected exactly one target, found {len(matches)}")
        node = matches[0]
        if node.tag != tag or not node.has_class(class_name):
            self.fail(f"{identifier}: expected <{tag}> with class {class_name}")
        return self.require_closed(node, identifier)

    def replace(self, spans):
        ordered = sorted(spans)
        if any(right[0] < left[1] for left, right in zip(ordered, ordered[1:])):
            self.fail("overlapping owned HTML targets; archive lists must be separate")
        result = self.html
        for start, end, replacement in reversed(ordered):
            result = result[:start] + replacement + result[end:]
        return result


def entry(post, labels, skip=None):
    tail = "".join(f' &middot; <a href="#{category}">{escape(labels[category])}</a>'
                   for category in post["categories"] if category != skip)
    return (
        "                <li>\n"
        f'                    <a href="/posts/{post["slug"]}/">{escape(post["title"])}</a><br>\n'
        f'                    {escape(post["date"])}{tail}\n'
        "                </li>\n"
    )


def archive_html(snapshot, data):
    document = Document(snapshot.text(), snapshot.path)
    chronological = document.target("chronological", "section", "archive-view-chrono")
    category_view = document.target("by-category", "section", "archive-view-category")
    chronological_lists = [node for node in chronological.children
                           if node.tag == "ul" and node.has_class("archive-list")]
    if len(chronological_lists) != 1:
        document.fail(f"chronological: expected exactly one archive-list, found {len(chronological_lists)}")
    targets = [(chronological_lists[0], None)]
    for category in data["categories"]:
        heading = document.target(category, "h3", "archive-category-heading")
        if heading.parent is not category_view:
            document.fail(f"{category}: heading must be directly inside by-category")
        siblings = category_view.children
        index = siblings.index(heading) + 1
        following = siblings[index] if index < len(siblings) else None
        if following is None or following.tag != "ul" or not following.has_class("archive-list"):
            document.fail(f"{category}: heading must be followed by its archive-list")
        targets.append((following, category))
    category_lists = [node for node in category_view.children
                      if node.tag == "ul" and node.has_class("archive-list")]
    if set(category_lists) != {node for node, category in targets if category is not None}:
        document.fail("by-category: ambiguous archive-list without a declared category heading")

    published = [post for post in data["posts"] if post["status"] == "published"]
    spans = []
    for listing, category in targets:
        document.require_closed(listing, category or "chronological")
        items = "".join(entry(post, data["categories"], category) for post in published
                        if category is None or category in post["categories"])
        spans.append((listing.start_end, listing.end_start, "\n" + items + "            "))
    return document.replace(spans).encode("utf-8")


def post_html(snapshot, draft):
    document = Document(snapshot.text(), snapshot.path)
    heads = [node for node in document.elements if node.tag == "head"]
    if len(heads) != 1 or document.unmatched_heads:
        document.fail(f"expected exactly one head with one closing tag, found {len(heads)} heads")
    head = document.require_closed(heads[0], "head")
    if head.parent is not None and head.parent.tag != "html":
        document.fail("head must be directly inside html")
    # Body content implicitly closes a browser's head, even when a later literal
    # </head> appears. Do not insert robots after that implicit closing point.
    metadata_tags = {"base", "link", "meta", "title", "style", "script", "noscript", "template"}
    if document.head_has_text or any(child.tag not in metadata_tags for child in head.children):
        document.fail("head must contain only metadata, comments and whitespace")
    for child in head.children:
        if child.tag not in document.VOID_TAGS:
            document.require_closed(child, f"head <{child.tag}>")
    if any(node.tag == "body" and node.start < head.end_start for node in document.elements):
        document.fail("head must end before body content starts")
    robots = [node for node in document.elements if node.tag == "meta"
              and (node.attrs.get("name") or "").strip().lower() == "robots"]
    if len(robots) > 1:
        document.fail("expected at most one robots meta tag")
    spans = []
    if robots:
        robot = robots[0]
        if robot.parent is not head:
            document.fail("robots meta tag must be directly inside head")
        spans.append((robot.start, robot.start_end, ROBOTS if draft else ""))
    elif draft:
        spans.append((head.end_start, head.end_start, ROBOTS))
    return document.replace(spans).encode("utf-8")


def parse_srcset(value):
    """Extract candidate URLs using the HTML5 srcset parsing algorithm."""
    urls = []
    pos = 0
    length = len(value)
    ascii_ws = " \t\n\f\r"
    while pos < length:
        while pos < length and (value[pos] in ascii_ws or value[pos] == ","):
            pos += 1
        if pos >= length:
            break
        start = pos
        while pos < length and value[pos] not in ascii_ws:
            pos += 1
        url = value[start:pos]
        if url.endswith(","):
            url = url.rstrip(",")
            if url:
                urls.append(url)
            continue
        if url:
            urls.append(url)
        in_parens = False
        while pos < length:
            ch = value[pos]
            pos += 1
            if ch == "(":
                in_parens = True
            elif ch == ")":
                in_parens = False
            elif ch == "," and not in_parens:
                break
    return urls


def parse_refresh_url(content):
    """Extract a redirect target from an HTML5 meta refresh content value."""
    text = content.strip(" \t\n\f\r")
    if not text:
        return None
    index = 0
    while index < len(text) and text[index].isdigit():
        index += 1
    if index == 0:
        if text[0] not in (";", ","):
            return None
    elif index < len(text) and text[index] == ".":
        index += 1
        while index < len(text) and (text[index].isdigit() or text[index] == "."):
            index += 1
    if index >= len(text) or text[index] not in ";, \t\n\f\r":
        return None
    saw_separator = False
    while index < len(text) and text[index] in " \t\n\f\r":
        index += 1
        saw_separator = True
    if index < len(text) and text[index] in (";", ","):
        index += 1
        saw_separator = True
        while index < len(text) and text[index] in " \t\n\f\r":
            index += 1
    if not saw_separator or index >= len(text):
        return None
    rest = text[index:]
    match = REFRESH_URL_PREFIX.match(rest)
    if match:
        rest = rest[match.end():]
    if not rest:
        return None
    if rest[0] in ("'", '"'):
        end = rest.find(rest[0], 1)
        return rest[1:end] if end != -1 else rest[1:]
    return rest.rstrip(" \t\n\f\r")


def decode_css_escapes(text):
    """Decode CSS backslash escapes per CSS Syntax Level 3."""
    def replace(match):
        hex_digits, line_break, escaped = match.groups()
        if hex_digits is not None:
            code = int(hex_digits, 16)
            if code == 0 or code > 0x10FFFF or 0xD800 <= code <= 0xDFFF:
                return "\ufffd"
            return chr(code)
        if line_break is not None:
            return ""
        return escaped

    return CSS_ESCAPE_RE.sub(replace, text)


def _skip_css_ws_and_comments(css_text, pos):
    length = len(css_text)
    while pos < length:
        if css_text[pos] in CSS_WS:
            pos += 1
        elif css_text.startswith("/*", pos):
            end = css_text.find("*/", pos + 2)
            pos = length if end == -1 else end + 2
        else:
            break
    return pos


def _advance_css_escape(css_text, pos, allow_newline=False):
    """Return index after a CSS backslash escape, or None if not a valid escape."""
    if pos + 1 >= len(css_text):
        return pos + 1 if allow_newline else None
    if not allow_newline and css_text[pos + 1] in "\n\r\f":
        return None
    match = CSS_ESCAPE_RE.match(css_text, pos)
    return match.end() if match else pos + 1


def _consume_css_string(css_text, pos):
    quote = css_text[pos]
    pos += 1
    start = pos
    length = len(css_text)
    while pos < length:
        ch = css_text[pos]
        if ch == "\\":
            pos = _advance_css_escape(css_text, pos, allow_newline=True)
        elif ch == quote:
            raw = css_text[start:pos]
            return decode_css_escapes(raw), pos + 1
        elif ch in "\n\r\f":
            return None, pos
        else:
            pos += 1
    return decode_css_escapes(css_text[start:pos]), pos


def _consume_css_unquoted_url(css_text, pos):
    start = pos
    length = len(css_text)
    while pos < length:
        ch = css_text[pos]
        if ch == "\\":
            next_pos = _advance_css_escape(css_text, pos)
            pos = next_pos if next_pos is not None else pos + 1
        elif ch == ")":
            return decode_css_escapes(css_text[start:pos]), pos + 1, True
        elif ch in CSS_WS:
            raw = css_text[start:pos]
            pos = _skip_css_ws_and_comments(css_text, pos)
            closed = pos < length and css_text[pos] == ")"
            if closed:
                pos += 1
            return decode_css_escapes(raw), pos, closed
        else:
            pos += 1
    return decode_css_escapes(css_text[start:pos]), pos, False


def _consume_css_ident(css_text, pos):
    start = pos
    length = len(css_text)
    while pos < length:
        ch = css_text[pos]
        if ch == "\\":
            next_pos = _advance_css_escape(css_text, pos)
            if next_pos is None:
                break
            pos = next_pos
            continue
        if ch.isalnum() or ch in "_-" or ord(ch) >= 0x80:
            pos += 1
        else:
            break
    return decode_css_escapes(css_text[start:pos]).lower(), pos


def extract_css_urls(css_text):
    """Yield URLs from CSS url()/src(), @import, and image-set() rules."""
    pos = 0
    length = len(css_text)
    expect_import_url = False
    paren_depth = 0
    image_set_depths = []

    while pos < length:
        pos = _skip_css_ws_and_comments(css_text, pos)
        if pos >= length:
            break
        ch = css_text[pos]
        if ch in ("'", '"'):
            val, pos = _consume_css_string(css_text, pos)
            if val is not None and (expect_import_url or (image_set_depths and paren_depth == image_set_depths[-1])):
                yield val
            expect_import_url = False
        elif ch == "@":
            pos += 1
            ident, pos = _consume_css_ident(css_text, pos)
            expect_import_url = ident == "import"
        elif ch == "(":
            paren_depth += 1
            pos += 1
            expect_import_url = False
        elif ch == ")":
            if image_set_depths and paren_depth == image_set_depths[-1]:
                image_set_depths.pop()
            paren_depth = max(0, paren_depth - 1)
            pos += 1
            expect_import_url = False
        elif ch in ";{}":
            expect_import_url = False
            pos += 1
        elif ch.isalpha() or ch in "_-" or ord(ch) >= 0x80 or (
            ch == "\\" and _advance_css_escape(css_text, pos) is not None
        ):
            ident, pos = _consume_css_ident(css_text, pos)
            expect_import_url = False
            if pos < length and css_text[pos] == "(":
                if ident in ("url", "src"):
                    paren_depth += 1
                    pos = _skip_css_ws_and_comments(css_text, pos + 1)
                    if pos < length and css_text[pos] in ("'", '"'):
                        val, pos = _consume_css_string(css_text, pos)
                        pos = _skip_css_ws_and_comments(css_text, pos)
                        if pos < length and css_text[pos] == ")":
                            paren_depth -= 1
                            pos += 1
                        if val is not None:
                            yield val
                    else:
                        val, pos, closed = _consume_css_unquoted_url(css_text, pos)
                        if closed:
                            paren_depth -= 1
                        yield val
                elif ident in ("image-set", "-webkit-image-set"):
                    paren_depth += 1
                    image_set_depths.append(paren_depth)
                    pos += 1
        else:
            pos += 1
            expect_import_url = False


@dataclass(frozen=True)
class Reference:
    url: str
    is_page_link: bool
    allow_local_dir: bool


class _ReferenceHTMLParser(HTMLParser):
    """HTML5-aligned tag, foreign-content, comment, and style extractor."""

    def __init__(self, html, path=None, depth=0, scripting=False, seen_srcdocs=None):
        super().__init__(convert_charrefs=True)
        self.CDATA_CONTENT_ELEMENTS = ()
        self.RCDATA_CONTENT_ELEMENTS = ()
        self.references = []
        self.saw_html_noscript = False
        self._path = path
        self._depth = depth
        self._scripting = scripting
        self._seen_srcdocs = seen_srcdocs
        self._allow_cdata_mode = False
        self._open_elements = []
        self._in_style = False
        self._style_chunks = []
        self.feed(html)
        self.close()
        self._flush_style()

    def set_cdata_mode(self, elem, *args, **kwargs):
        if self._allow_cdata_mode:
            super().set_cdata_mode(elem, *args, **kwargs)

    def _enter_html_cdata_mode(self, tag):
        self._allow_cdata_mode = True
        try:
            self.set_cdata_mode(tag)
        finally:
            self._allow_cdata_mode = False

    def _in_foreign_content(self, start_tag=None):
        if not self._open_elements:
            return False
        _, namespace, is_html_int, is_math_text_int = self._open_elements[-1]
        if namespace == "html" or is_html_int:
            return False
        if is_math_text_int and start_tag is not None and start_tag not in ("mglyph", "malignmark"):
            return False
        return True

    def _in_foreign_namespace(self):
        return bool(self._open_elements and self._open_elements[-1][1] in ("svg", "math"))

    def _breakout_foreign_content(self):
        while self._open_elements:
            el_tag, namespace, is_html_int, is_math_text_int = self._open_elements[-1]
            if namespace == "html" or is_html_int or is_math_text_int:
                break
            if el_tag == "style":
                self._flush_style()
            self._open_elements.pop()

    def parse_comment(self, i, report=True):
        rawdata = self.rawdata
        if rawdata.startswith("<!--", i):
            abrupt = ABRUPT_COMMENT_CLOSE.match(rawdata, i + 4)
            if abrupt:
                if report:
                    self.handle_comment("")
                return abrupt.end()
            close = COMMENT_CLOSE.search(rawdata, i + 4)
            if not close:
                return -1
            if report:
                self.handle_comment(rawdata[i + 4:close.start()])
            return close.end()
        return super().parse_comment(i, report=report)

    def parse_html_declaration(self, i):
        rawdata = self.rawdata
        if rawdata.startswith("<![CDATA[", i):
            if self._in_foreign_namespace():
                end = rawdata.find("]]>", i + 9)
                if end < 0:
                    return -1
                if self._in_style:
                    self._style_chunks.append(rawdata[i + 9:end])
                return end + 3
            return self.parse_bogus_comment(i)
        return super().parse_html_declaration(i)

    def unknown_decl(self, data):
        if self._in_style and self._in_foreign_namespace() and data.startswith("CDATA["):
            self._style_chunks.append(data[6:])

    def _add(self, url, is_page_link=False, allow_local_dir=False):
        self.references.append(Reference(url, is_page_link, allow_local_dir))

    def _add_css(self, css_text):
        for url in extract_css_urls(css_text):
            self._add(url)

    def _flush_style(self):
        if self._in_style:
            self._add_css("".join(self._style_chunks))
            self._in_style = False
            self._style_chunks = []

    def _extract_tag_urls(self, tag, first_attrs):
        if tag == "base" and first_attrs.get("href") is not None:
            raise InvalidSite(f"{self._path or 'html'}: <base href> is not allowed inside post HTML")
        rel_tokens = (first_attrs.get("rel") or "").lower().split()
        for name, value in first_attrs.items():
            if value is None:
                continue
            if name in ("href", "xlink:href"):
                page_link = tag in ("a", "area") or (tag == "link" and "canonical" in rel_tokens)
                self._add(value, is_page_link=page_link, allow_local_dir=page_link)
            elif name == "src":
                self._add(value, allow_local_dir=(tag == "iframe"))
            elif name in ("poster", "data", "background"):
                self._add(value)
            elif name in ("action", "formaction"):
                self._add(value, is_page_link=True, allow_local_dir=True)
            elif name == "ping":
                for target in value.split():
                    self._add(target)
            elif name in ("srcset", "imagesrcset"):
                for url in parse_srcset(value):
                    self._add(url)
            elif name == "style":
                self._add_css(value)
        if tag == "iframe":
            srcdoc = first_attrs.get("srcdoc")
            if srcdoc is not None:
                if self._depth >= MAX_SRCDOC_DEPTH:
                    raise InvalidSite(f"{self._path or 'html'}: nested iframe srcdoc exceeds maximum depth")
                if self._seen_srcdocs is None or srcdoc not in self._seen_srcdocs:
                    if self._seen_srcdocs is not None:
                        self._seen_srcdocs.add(srcdoc)
                    self.references.extend(
                        ReferenceParser(srcdoc, self._path, self._depth + 1, self._seen_srcdocs).references
                    )
        elif tag == "meta":
            self._handle_meta(first_attrs)

    def _process_starttag(self, tag, attrs, self_closing):
        # HTML5 keeps the first occurrence of duplicate attributes on an element.
        first_attrs = {}
        for name, value in attrs:
            first_attrs.setdefault(name, value)

        if self._in_foreign_content(tag):
            is_breakout = (
                tag in FOREIGN_BREAKOUT_TAGS
                or (tag == "font" and any(key in first_attrs for key in ("color", "face", "size")))
            )
            if not is_breakout:
                self._extract_tag_urls(tag, first_attrs)
                if not self_closing:
                    namespace = self._open_elements[-1][1]
                    is_html_int = (
                        (namespace == "svg" and tag in SVG_HTML_INTEGRATION_TAGS)
                        or (
                            namespace == "math"
                            and tag == "annotation-xml"
                            and (first_attrs.get("encoding") or "").strip().lower()
                            in ("text/html", "application/xhtml+xml")
                        )
                    )
                    is_math_text_int = namespace == "math" and tag in MATHML_TEXT_INTEGRATION_TAGS
                    self._open_elements.append((tag, namespace, is_html_int, is_math_text_int))
                    if tag == "style":
                        self._flush_style()
                        self._in_style = True
                        self._style_chunks = []
                return
            self._breakout_foreign_content()

        if tag in ("svg", "math"):
            self._extract_tag_urls(tag, first_attrs)
            if not self_closing:
                self._open_elements.append((tag, tag, False, False))
            return

        self._extract_tag_urls(tag, first_attrs)
        if tag == "noscript":
            self.saw_html_noscript = True
        if tag in HTML_RAWTEXT_TAGS or (self._scripting and tag == "noscript"):
            if tag == "style":
                self._in_style = True
                self._style_chunks = []
            self._enter_html_cdata_mode(tag)
        elif tag in HTML_RCDATA_TAGS:
            self._enter_html_cdata_mode(tag)
        elif not self_closing and tag not in Document.VOID_TAGS:
            self._open_elements.append((tag, "html", False, False))

    def handle_starttag(self, tag, attrs):
        self._process_starttag(tag, attrs, self_closing=False)

    def handle_startendtag(self, tag, attrs):
        self._process_starttag(tag, attrs, self_closing=True)

    def _handle_meta(self, attr_map):
        content = attr_map.get("content")
        if content is None:
            return
        seen_keys = set()
        for attr in ("property", "name"):
            key = (attr_map.get(attr) or "").strip().lower()
            if key in URL_META_KEYS and key not in seen_keys:
                seen_keys.add(key)
                page_link = key in PAGE_META_KEYS
                self._add(content, is_page_link=page_link, allow_local_dir=page_link)
        if (attr_map.get("http-equiv") or "").strip().lower() == "refresh":
            target = parse_refresh_url(content)
            if target is not None:
                self._add(target, is_page_link=True, allow_local_dir=True)

    def handle_endtag(self, tag):
        if tag == "style" and not self._in_foreign_content():
            self._flush_style()
        in_foreign_el = bool(self._open_elements and self._open_elements[-1][1] != "html")
        if self._in_foreign_content() and tag in ("br", "p"):
            self._breakout_foreign_content()
            return
        for index in range(len(self._open_elements) - 1, -1, -1):
            el_tag, namespace, _, _ = self._open_elements[index]
            if el_tag == tag:
                if any(item[0] == "style" and item[1] != "html" for item in self._open_elements[index:]):
                    self._flush_style()
                del self._open_elements[index:]
                return
            if in_foreign_el:
                if namespace == "html":
                    break
            elif namespace != "html":
                break

    def handle_data(self, data):
        if self._in_style:
            self._style_chunks.append(data)


class ReferenceParser:
    """Extract asset and link references from a post HTML file."""

    def __init__(self, html, path=None, depth=0, _seen_srcdocs=None):
        seen_srcdocs = _seen_srcdocs if _seen_srcdocs is not None else set()
        scanner = _ReferenceHTMLParser(
            html, path=path, depth=depth, scripting=False, seen_srcdocs=seen_srcdocs,
        )
        references = list(scanner.references)
        if scanner.saw_html_noscript:
            scripted = _ReferenceHTMLParser(
                html, path=path, depth=depth, scripting=True, seen_srcdocs=seen_srcdocs,
            )
            references.extend(scripted.references)
        self.references = list(dict.fromkeys(references))


def preprocess_url(html_path, raw_url):
    """Trim C0/space edges, remove ASCII tab/newline, and reject remaining controls."""
    url = raw_url.strip(URL_STRIP_CHARS).translate(URL_TAB_NL_REMOVE)
    if any(ord(ch) < 0x20 or ord(ch) == 0x7F for ch in url):
        raise InvalidSite(f"{html_path}: invalid control character in URL {raw_url!r}")
    return url


def canonicalize_host(html_path, raw_url, parsed):
    """Percent-decode and IDNA-canonicalize a parsed host, stripping one trailing dot."""
    raw_host = parsed.hostname
    if not raw_host:
        return ""
    host = unquote(raw_host)
    if (
        any(ch in FORBIDDEN_HOST_CHARS or ord(ch) < 0x20 or ord(ch) == 0x7F for ch in host)
        or (":" in host and "[" not in parsed.netloc)
    ):
        raise InvalidSite(f"{html_path}: malformed URL {raw_url!r}")
    if not host.isascii():
        try:
            host = host.encode("idna").decode("ascii")
        except UnicodeError as error:
            raise InvalidSite(f"{html_path}: malformed URL {raw_url!r}: {error}") from error
    host = host.lower()
    if host.endswith("."):
        host = host[:-1]
    if not host or host.endswith("."):
        raise InvalidSite(f"{html_path}: malformed URL {raw_url!r}")
    return host


def normalize_authority_url(url):
    """Normalize backslashes to slashes before '?'/'#' for special schemes and '//'."""
    if not (url.startswith("//") or SPECIAL_SCHEME_PREFIX.match(url)):
        return url
    for index, ch in enumerate(url):
        if ch in ("?", "#"):
            return url[:index].replace("\\", "/") + url[index:]
    return url.replace("\\", "/")


def is_shared_chrome(parts, is_dir):
    if is_dir:
        return False
    normalized = "/" + "/".join(parts)
    if normalized in SHARED_CHROME_FILES:
        return True
    return len(parts) >= 2 and any(f"/{parts[0]}/" == prefix for prefix in SHARED_CHROME_PREFIXES)


def post_html_files(post_dir):
    """Collect regular HTML files under post_dir without skipping directory errors."""
    if post_dir.is_symlink():
        raise InvalidSite(f"{post_dir}: expected a real post directory, not a symlink")

    def raise_walk_error(error):
        raise InvalidSite(f"{error.filename or post_dir}: cannot inspect directory: {error}") from error

    files = []
    for dirpath, dirnames, filenames in os.walk(post_dir, followlinks=False, onerror=raise_walk_error):
        current = Path(dirpath)
        dirnames.sort()
        for dirname in dirnames:
            if (current / dirname).is_symlink():
                raise InvalidSite(f"{current / dirname}: symlinked directory inside post is not allowed")
        for filename in sorted(filenames):
            if filename.lower().endswith((".html", ".htm")):
                files.append(current / filename)
    return files


class PostBoundaryValidator:
    """Validate all HTML asset and link references in a registered post's tree."""

    def __init__(self, post_dir, registered_slugs, split_dir=None):
        self.post_dir = post_dir
        self.split_dir = split_dir
        self.resolved_dirs = {post_dir: post_dir.resolve()}
        if split_dir is not None:
            self.resolved_dirs[split_dir] = split_dir.resolve()
        self.slug = post_dir.name
        self.registered_slugs = registered_slugs

    def validate(self, root_page):
        for document_dir in self.resolved_dirs:
            for html_path in post_html_files(document_dir):
                snapshot = root_page if html_path == root_page.path else FileSnapshot.read(html_path)
                for ref in ReferenceParser(snapshot.text(), html_path).references:
                    self.validate_reference(html_path, document_dir, ref)

    def _resolve_segments(self, html_path, raw_url, raw_path, initial_parts=(), allow_escape=False):
        decoded = unquote(raw_path)
        if "\\" in raw_path or "\\" in decoded or "\x00" in decoded:
            raise InvalidSite(f"{html_path}: invalid character in path {raw_url!r}")
        parts = list(initial_parts)
        for segment in decoded.split("/"):
            if segment in ("", "."):
                continue
            if segment == "..":
                if not allow_escape or not parts:
                    raise InvalidSite(f"{html_path}: path traversal outside /posts/{self.slug}/ in {raw_url!r}")
                parts.pop()
            else:
                parts.append(segment)
        is_dir = decoded.endswith("/") or decoded in (".", "..") or decoded.endswith(("/.", "/.."))
        return parts, is_dir

    def _verify_post_target(self, html_path, parts, is_dir, allow_local_dir, raw_url):
        post_dir = self.post_dir
        if self.split_dir is not None and parts and parts[0] != ".htaccess":
            # Split moves merge whole top-level entries after checking collisions.
            try:
                (self.split_dir / parts[0]).lstat()
            except FileNotFoundError:
                pass
            else:
                post_dir = self.split_dir
        candidate = post_dir
        for part in parts:
            candidate = candidate / part
            if candidate.is_symlink():
                raise InvalidSite(f"{html_path}: symlink target {raw_url!r} escapes post boundary rules")
        try:
            resolved_candidate = candidate.resolve()
        except OSError as error:
            raise InvalidSite(f"{html_path}: invalid local target {raw_url!r}: {error}") from error
        if not resolved_candidate.is_relative_to(self.resolved_dirs[post_dir]):
            raise InvalidSite(f"{html_path}: target {raw_url!r} escapes /posts/{self.slug}/")

        try:
            metadata = candidate.lstat()
        except FileNotFoundError:
            raise InvalidSite(f"{html_path}: missing post-local target {raw_url!r}")

        if stat.S_ISDIR(metadata.st_mode):
            if not allow_local_dir:
                raise InvalidSite(f"{html_path}: asset reference {raw_url!r} points to a directory, not a file")
            index_file = candidate / "index.html"
            try:
                index_meta = index_file.lstat()
            except FileNotFoundError:
                raise InvalidSite(f"{html_path}: missing directory index for {raw_url!r}")
            if not stat.S_ISREG(index_meta.st_mode):
                raise InvalidSite(f"{html_path}: directory index for {raw_url!r} must be a regular file")
            return

        if is_dir:
            raise InvalidSite(f"{html_path}: directory reference {raw_url!r} does not resolve to a directory")
        if not stat.S_ISREG(metadata.st_mode):
            raise InvalidSite(f"{html_path}: post-local target {raw_url!r} must be a regular file")

    def _validate_root_relative(self, html_path, raw_path, ref):
        parts, is_dir = self._resolve_segments(html_path, ref.url, raw_path)
        if parts and parts[0] == "static":
            raise InvalidSite(f"{html_path}: disallowed /static/ reference {ref.url!r}")

        if parts[:2] == ["posts", self.slug]:
            self._verify_post_target(
                html_path, parts[2:], is_dir=(is_dir or len(parts) == 2),
                allow_local_dir=ref.allow_local_dir, raw_url=ref.url,
            )
            return

        if is_shared_chrome(parts, is_dir):
            return

        normalized = "/" + "/".join(parts) + ("/" if is_dir and parts else "")
        if normalized in SITE_ROUTES:
            if not ref.is_page_link:
                raise InvalidSite(f"{html_path}: asset reference {ref.url!r} cannot target site route")
            return

        if parts[:1] == ["posts"] and len(parts) >= 2:
            is_registered_post_page = (
                ref.is_page_link
                and parts[1] in self.registered_slugs
                and (len(parts) == 2 or (len(parts) == 3 and parts[2] == "index.html" and not is_dir))
            )
            if is_registered_post_page:
                return
        raise InvalidSite(f"{html_path}: reference {ref.url!r} escapes /posts/{self.slug}/")

    def _validate_document_relative(self, html_path, document_dir, raw_path, ref):
        initial_parts = html_path.parent.relative_to(document_dir).parts
        parts, is_dir = self._resolve_segments(
            html_path, ref.url, raw_path, initial_parts=initial_parts, allow_escape=True,
        )
        self._verify_post_target(html_path, parts, is_dir, ref.allow_local_dir, ref.url)

    def validate_reference(self, html_path, document_dir, ref):
        url = preprocess_url(html_path, ref.url)
        if not url:
            if not ref.is_page_link:
                raise InvalidSite(f"{html_path}: empty asset reference")
            return
        if url.startswith("#"):
            return
        try:
            parsed = urlsplit(normalize_authority_url(url))
            host = canonicalize_host(html_path, url, parsed)
        except ValueError as error:
            raise InvalidSite(f"{html_path}: malformed URL {url!r}: {error}") from error

        scheme = parsed.scheme.lower()
        if scheme and scheme not in ALLOWED_SCHEMES:
            raise InvalidSite(f"{html_path}: disallowed URL scheme in {url!r}")
        if scheme and scheme not in ("http", "https"):
            return

        if parsed.netloc or scheme in ("http", "https"):
            if not host:
                raise InvalidSite(f"{html_path}: malformed URL {url!r}")
            if host in SAME_SITE_HOSTS:
                self._validate_root_relative(html_path, parsed.path or "/", ref)
            elif not scheme and "." not in host:
                raise InvalidSite(f"{html_path}: disallowed protocol-relative target {url!r}")
            return

        if not parsed.path:
            return
        if parsed.path.startswith("/"):
            self._validate_root_relative(html_path, parsed.path, ref)
        else:
            self._validate_document_relative(html_path, document_dir, parsed.path, ref)


def _prepare_reconciliation(
    original_manifest, manifest_snapshot: FileSnapshot, request: _StatusRequest | None = None,
) -> _ReconciliationPlan:
    # All reads, validation and rendering finish before a caller can apply changes.
    require_no_tracked_private_files()
    desired_manifest = original_manifest
    if request is not None:
        desired_posts = [
            {**post, "status": request.status} if post["slug"] == request.slug else post
            for post in original_manifest["posts"]
        ]
        if desired_posts != original_manifest["posts"]:
            desired_manifest = {**original_manifest, "posts": desired_posts}
    status_changed = desired_manifest is not original_manifest

    archive = FileSnapshot.read(ARCHIVE)
    pages = [(archive, archive_html(archive, desired_manifest))]
    registered_slugs = {post["slug"] for post in desired_manifest["posts"]}
    directories = []
    gates = []
    moves = []
    removals = []
    for post in desired_manifest["posts"]:
        slug = post["slug"]
        directory = POSTS / slug
        draft_dir = DRAFTS / slug
        draft = post["status"] == "draft"
        gate = FileSnapshot.read(directory / ".htaccess", optional=True)
        post_entries = directory_state(directory)
        draft_entries = draft_source_entries(slug)
        has_posts_page = post_entries is not None and "index.html" in post_entries
        has_draft_page = draft_entries is not None and "index.html" in draft_entries
        relocating = request is not None and request.slug == slug
        # The gate survives until relocation finishes. With the requested
        # status already saved, either half may hold the root page.
        retrying_move = relocating and not status_changed and gate.contents is not None
        move = None
        if relocating and draft and (has_posts_page or has_draft_page):
            # Finish a fresh move or one interrupted entry-by-entry: the
            # entries still beside the gate merge into .drafts/ unless a
            # name survived on both sides. With a fresh status change,
            # existing files in a draft directory without a page are
            # unrelated local files the move must not absorb.
            remaining = [name for name in (post_entries or [])
                         if name != ".htaccess"]
            if remaining:
                if draft_entries and not has_draft_page and not retrying_move:
                    raise InvalidSite(
                        f"{draft_dir}: .drafts/{slug}/ already contains files; "
                        "refusing to overwrite an existing draft source"
                    )
                collisions = sorted(set(remaining) & set(draft_entries or []))
                if collisions:
                    raise InvalidSite(
                        f"{draft_dir}: interrupted move left "
                        f"{collisions[0]!r} in both posts/{slug}/ and "
                        f".drafts/{slug}/; refusing to overwrite either copy"
                    )
                move = Move(directory, draft_dir, remaining,
                            remove_source_dir=False)
            source_dir = directory if has_posts_page else draft_dir
        elif relocating and not draft and (
            has_draft_page or not has_posts_page
            or (retrying_move and draft_entries is not None)
        ):
            # Entries already beside the gate are the moved half of an
            # interrupted publish; merge the rest unless a name survived
            # on both sides.
            remaining = list(draft_entries or [])
            existing = [name for name in (post_entries or [])
                        if name != ".htaccess"]
            collisions = sorted(set(remaining) & set(existing))
            if collisions:
                raise InvalidSite(
                    f"{directory}: interrupted move left "
                    f"{collisions[0]!r} in both .drafts/{slug}/ and "
                    f"posts/{slug}/; refusing to overwrite either copy"
                )
            source_dir = draft_dir if has_draft_page or not has_posts_page else directory
            move = Move(draft_dir, directory, remaining, remove_source_dir=True)
        elif draft:
            require_gate_only(directory, slug, post_entries)
            # An empty .drafts/<slug>/ holds no source; a nonempty one must
            # carry a readable index.html or the read below fails.
            source_dir = draft_dir if draft_entries else None
        else:
            if has_draft_page:
                raise InvalidSite(
                    f"{draft_dir}: published post keeps a draft source in "
                    f".drafts/{slug}/; publish from it or remove it"
                )
            source_dir = directory
        if source_dir is not None:
            split_dir = None
            if move is not None and post_entries is not None and draft_entries is not None:
                split_dir = draft_dir if source_dir == directory else directory
            if draft_dir in (source_dir, split_dir) and ".htaccess" in (draft_entries or []):
                raise InvalidSite(
                    f"{draft_dir}: draft gates are generated in posts/{slug}/; "
                    f"remove .drafts/{slug}/.htaccess"
                )
            page = FileSnapshot.read(source_dir / "index.html")
            PostBoundaryValidator(source_dir, registered_slugs, split_dir).validate(page)
            pages.append((page, post_html(page, draft)))
        if move is not None:
            moves.append(move)
        if draft:
            gates.append((gate, DRAFT_HTACCESS.encode("utf-8")))
            if post_entries is None:
                directories.append(directory)
        else:
            removals.append((gate, None))
    for name in directory_state(POSTS) or []:
        candidate = POSTS / name
        if name in registered_slugs:
            continue
        if name in POSTS_LOOSE_FILES:
            if not stat.S_ISREG(candidate.lstat().st_mode):
                raise InvalidSite(
                    f"{candidate}: entry directly under posts/ is not a "
                    "regular file; posts/ may carry only the regular "
                    "files index.html and .htaccess beside registered "
                    "post files - replace links and special files with "
                    "the real file"
                )
            continue
        if (stat.S_ISDIR(candidate.lstat().st_mode)
                or (candidate.is_symlink() and candidate.is_dir())):
            raise InvalidSite(
                f"{candidate}: unregistered post directory in the committable "
                f"site tree; register it in posts.json or keep its source "
                f"in .drafts/{name}/"
            )
        raise InvalidSite(
            f"{candidate}: loose file directly under posts/ in the "
            "committable site tree; posts/ may carry only index.html, "
            ".htaccess and registered post files - register the post "
            "in posts.json or keep its source in .drafts/"
        )
    manifest_writes = []
    if status_changed:
        serialized = json.dumps(desired_manifest, indent=2, ensure_ascii=False) + "\n"
        manifest_writes.append((manifest_snapshot, serialized.encode("utf-8")))
    return _ReconciliationPlan(
        _directories=directories,
        _writes=changed_files(gates + pages + manifest_writes),
        _moves=moves,
        _removals=changed_files(removals),
    )


PREVIEW_EXCLUDED_DIRS = frozenset({".git", ".drafts", "__pycache__"})


def _gitignore_regex(pattern):
    """Translate one gitignore glob to a regex (git's wildmatch rules).

    ``*`` and ``?`` never match ``/``; a ``**`` that forms a whole path
    component matches across directories, including zero directories
    for ``**/`` and ``/**/``.
    """
    out = []
    index = 0
    while index < len(pattern):
        if pattern.startswith("**/", index) and index == 0:
            out.append("(?:[^/]+/)*")
            index += 3
        elif pattern.startswith("/**/", index):
            out.append("/(?:[^/]+/)*")
            index += 4
        elif pattern.startswith("/**", index) and index + 3 == len(pattern):
            out.append("(?:/.*)?")
            index += 3
        elif pattern == "**":
            out.append(".*")
            index += 2
        else:
            char = pattern[index]
            if char == "*":
                out.append("[^/]*")
                index += 1
            elif char == "?":
                out.append("[^/]")
                index += 1
            elif char == "[":
                closing = pattern.find("]", index + 1)
                if closing == -1:
                    out.append(re.escape(char))
                    index += 1
                else:
                    body = pattern[index + 1:closing]
                    if body.startswith("!"):
                        body = "^" + body[1:] + "/"
                    else:
                        body = body.replace("/", "")
                    out.append(f"[{body}]" if body not in ("", "^/") else "(?!)")
                    index = closing + 1
            elif char == "\\" and index + 1 < len(pattern):
                out.append(re.escape(pattern[index + 1]))
                index += 2
            else:
                out.append(re.escape(char))
                index += 1
    return re.compile("".join(out))


def _load_ignore_patterns(path, base):
    """One .gitignore file's rules as (base, negated, dir_only, anchored, regex)."""
    try:
        lines = path.read_text(encoding="utf-8").splitlines()
    except OSError:
        return []
    patterns = []
    for line in lines:
        text = line.rstrip()
        if not text or text.startswith("#"):
            continue
        negated = text.startswith("!")
        if negated:
            text = text[1:]
        dir_only = text.endswith("/")
        if dir_only:
            text = text[:-1]
        anchored = "/" in text
        if text.startswith("/"):
            text = text[1:]
        if not text:
            continue
        patterns.append(
            (base, negated, dir_only, anchored, _gitignore_regex(text)))
    return patterns


def _preview_shared_ignore_patterns():
    """Ignore rules git applies repo-wide beyond .gitignore files.

    $GIT_DIR/info/exclude and the excludes file (core.excludesFile,
    default $XDG_CONFIG_HOME/git/ignore) mark files local-only exactly
    like a .gitignore does, so a preview tree must skip those files
    too. Git gives both sources lower precedence than any .gitignore
    file, with info/exclude above the excludes file; loading them
    first keeps that order in the last-match-wins scan. Outside a git
    worktree neither source applies.
    """
    if not _in_git_worktree() or shutil.which("git") is None:
        return []
    configured = _git_bytes("config", "--path", "--get", "core.excludesFile")
    configured_text = os.fsdecode(configured).strip() if configured else ""
    if configured_text:
        excludes = Path(configured_text).expanduser()
    else:
        xdg = os.environ.get("XDG_CONFIG_HOME")
        config_home = Path(xdg).expanduser() if xdg else Path.home() / ".config"
        excludes = config_home / "git" / "ignore"
    patterns = _load_ignore_patterns(excludes, "")
    info = _git_bytes("rev-parse", "--git-path", "info/exclude")
    info_text = os.fsdecode(info).strip() if info else ""
    if info_text:
        info_path = Path(info_text)
        if not info_path.is_absolute():
            info_path = ROOT / info_path
        patterns.extend(_load_ignore_patterns(info_path, ""))
    return patterns


def _preview_patterns_for(source, relative_dir, cache):
    """.gitignore rules for a preview-copy directory, so local-only files
    never enter a preview tree. Matching follows git's wildmatch rules
    (deeper files and later lines win): production is a git checkout
    and can never contain ignored files, so preview assembly skips
    them too.
    """
    key = relative_dir.as_posix()
    if key in cache:
        return cache[key]
    if relative_dir == Path("."):
        ancestors = [Path(".")]
    else:
        parts = relative_dir.parts
        ancestors = [Path(".")] + [
            Path(*parts[: index + 1]) for index in range(len(parts))
        ]
    if "\0shared" not in cache:
        cache["\0shared"] = _preview_shared_ignore_patterns()
    patterns = list(cache["\0shared"])
    for ancestor in ancestors:
        base = "" if ancestor == Path(".") else ancestor.as_posix()
        patterns.extend(
            _load_ignore_patterns(source / ancestor / ".gitignore", base))
    cache[key] = patterns
    return patterns


def _preview_ignored(relative, is_dir, patterns):
    ignored = False
    for base, negated, dir_only, anchored, regex in patterns:
        if dir_only and not is_dir:
            continue
        if base:
            if relative == base or not relative.startswith(base + "/"):
                continue
            sub = relative[len(base) + 1:]
        else:
            sub = relative
        target = sub if anchored else sub.rsplit("/", 1)[-1]
        if regex.fullmatch(target):
            ignored = not negated
    return ignored


def _require_preview_gate(gate):
    try:
        gate_bytes = gate.read_bytes()
    except OSError:
        gate_bytes = None
    if gate_bytes != DRAFT_HTACCESS.encode("utf-8"):
        raise InvalidSite(
            f"{gate}: preview draft is missing its generated password "
            "gate; run python3 tools/publish.py build"
        )


def _validate_preview_sources(preview_slugs):
    """Check gates and draft trees before preview writes anything."""
    for slug in preview_slugs:
        _require_preview_gate(POSTS / slug / ".htaccess")
        for dirpath, dirnames, filenames in os.walk(DRAFTS / slug):
            current = Path(dirpath)
            for name in (*dirnames, *filenames):
                child = current / name
                if child.is_symlink() or not (child.is_file() or child.is_dir()):
                    raise InvalidSite(
                        f"{child}: only regular files are previewed; "
                        "copy the real file into the draft"
                    )


def _copy_preview_tree(source, destination, excluded_dirs, refuse_symlinks,
                       use_gitignore=False):
    pattern_cache = {}
    for dirpath, dirnames, filenames in os.walk(source):
        current = Path(dirpath)
        relative = current.relative_to(source)
        ignore_patterns = (
            _preview_patterns_for(source, relative, pattern_cache)
            if use_gitignore else ()
        )
        kept = []
        for name in sorted(dirnames):
            child = current / name
            if child.is_symlink():
                if refuse_symlinks:
                    raise InvalidSite(
                        f"{child}: symlinks are not previewed; "
                        "copy the real file into the draft"
                    )
                continue
            if relative == Path(".") and name in excluded_dirs:
                continue
            if ignore_patterns and _preview_ignored(
                (relative / name).as_posix(), True, ignore_patterns,
            ):
                continue
            kept.append(name)
        dirnames[:] = kept
        target_dir = destination / relative
        target_dir.mkdir(parents=True, exist_ok=True)
        for name in sorted(filenames):
            child = current / name
            if child.is_symlink() or not child.is_file():
                if refuse_symlinks:
                    raise InvalidSite(
                        f"{child}: only regular files are previewed; "
                        "copy the real file into the draft"
                    )
                continue
            if ignore_patterns and _preview_ignored(
                (relative / name).as_posix(), False, ignore_patterns,
            ):
                continue
            shutil.copy2(child, target_dir / name)


def assemble_preview(destination, preview_slugs):
    resolved = destination.resolve()
    if resolved == ROOT or resolved.is_relative_to(ROOT):
        raise InvalidSite(
            f"{destination}: preview tree must be outside the site tree"
        )
    _validate_preview_sources(preview_slugs)
    _copy_preview_tree(
        ROOT, destination, PREVIEW_EXCLUDED_DIRS, refuse_symlinks=False,
        use_gitignore=True,
    )
    for slug in preview_slugs:
        _copy_preview_tree(
            DRAFTS / slug, destination / "posts" / slug,
            frozenset(), refuse_symlinks=True,
        )
        _require_preview_gate(destination / "posts" / slug / ".htaccess")


class _PreviewHandler(http.server.SimpleHTTPRequestHandler):
    """Serve a preview tree, gating draft paths like the Apache gate does."""

    # Defence in depth behind the copy-time excludes: mirror of the root
    # .htaccess RedirectMatch 404 denials for developer artifacts. Keep the
    # two lists in step; .htaccess stays authoritative for Apache serving.
    # tests/test_htaccess.py pins this classification to the .htaccess lists.
    @staticmethod
    def _preview_denied(normalized, segments):
        if normalized == "/posts.json" or normalized in (
            "/README.md", "/CHANGELOG.md", "/THREAT_MODEL.md", "/LICENSE",
            "/posts/tigris-and-euphrates-scoring-rule/build_chart_data.py",
        ):
            return True
        if segments and segments[0] in ("tests", "tools", "style"):
            return True
        if segments and segments[-1] in ("CONTEXT.md", "CONTEXT-MAP.md"):
            return True
        for position, segment in enumerate(segments):
            if segment.startswith(".") and not (
                position == 0 and segment == ".well-known"
            ):
                return True
        return False

    def _handle_preview(self, method):
        # Classify by the filesystem path the server will actually serve:
        # translate_path performs the one decoding/normalization pass that
        # serving uses, so repeated encodings cannot classify as one path
        # and serve as another.
        raw_path = urlsplit(self.path).path or "/"
        served = Path(self.translate_path(raw_path)).resolve()
        base = Path(self.directory).resolve()
        try:
            relative = served.relative_to(base)
        except ValueError:
            self.send_error(404)
            return
        segments = [] if relative == Path(".") else list(relative.parts)
        normalized = "/" + "/".join(segments)
        if self._preview_denied(normalized, segments):
            self.send_error(404)
            return
        is_draft = (
            len(segments) >= 2 and segments[0] == "posts"
            and segments[1] in self.server.preview_drafts
        )
        if is_draft:
            provided = self.headers.get("Authorization") or ""
            if not secrets.compare_digest(provided, self.server.preview_auth):
                body = b"Draft preview requires the preview password.\n"
                self.send_response(401)
                self.send_header(
                    "WWW-Authenticate",
                    'Basic realm="jacobstephens.net draft preview"',
                )
                self.send_header("X-Robots-Tag", "noindex, nofollow")
                self.send_header("Content-Type", "text/plain; charset=utf-8")
                self.send_header("Content-Length", str(len(body)))
                self.end_headers()
                if method == "GET":
                    self.wfile.write(body)
                return
        self._preview_robots = is_draft
        if method == "GET":
            super().do_GET()
        else:
            super().do_HEAD()

    def do_GET(self):
        self._handle_preview("GET")

    def do_HEAD(self):
        self._handle_preview("HEAD")

    def end_headers(self):
        if getattr(self, "_preview_robots", False):
            self.send_header("X-Robots-Tag", "noindex, nofollow")
            self._preview_robots = False
        super().end_headers()

    def list_directory(self, path):
        self.send_error(404)
        return None


def serve_preview(destination, preview_slugs, port):
    username = os.environ.get("DRAFT_PREVIEW_USERNAME") or "preview"
    password = os.environ.get("DRAFT_PREVIEW_PASSWORD") or ""
    generated = not password
    if generated:
        password = secrets.token_urlsafe(12)
    credentials = base64.b64encode(f"{username}:{password}".encode("utf-8"))

    def handler(*args, **kwargs):
        return _PreviewHandler(*args, directory=str(destination), **kwargs)

    server = http.server.ThreadingHTTPServer(("127.0.0.1", port), handler)
    server.preview_drafts = frozenset(preview_slugs)
    server.preview_auth = "Basic " + credentials.decode("ascii")
    actual_port = server.server_address[1]
    print(f"Preview tree: {destination}", flush=True)
    print(f"Preview URL: http://127.0.0.1:{actual_port}/", flush=True)
    for slug in preview_slugs:
        print(f"Draft URL: http://127.0.0.1:{actual_port}/posts/{slug}/", flush=True)
    print(f"Username: {username}", flush=True)
    if generated:
        print(f"Password: {password}", flush=True)
    print("Serving preview on loopback; Ctrl-C stops it.", flush=True)

    def stop_on_sigterm(signum, frame):
        raise KeyboardInterrupt

    signal.signal(signal.SIGTERM, stop_on_sigterm)
    try:
        server.serve_forever()
    finally:
        server.server_close()


def run_preview(data, manifest, index, slug, output, port):
    if _prepare_reconciliation(data, manifest).pending_paths():
        raise InvalidSite(
            "preview needs a built site; run python3 tools/publish.py build first"
        )

    def has_source(name):
        return bool(draft_source_entries(name))

    if slug is not None:
        post = index[slug]
        if post["status"] != "draft":
            raise InvalidSite(f"{slug}: not a draft; preview only serves drafts")
        if not has_source(slug):
            raise InvalidSite(
                f".drafts/{slug}/: no local draft source on this machine to preview"
            )
        preview_slugs = [slug]
    else:
        preview_slugs = [
            post["slug"] for post in data["posts"]
            if post["status"] == "draft" and has_source(post["slug"])
        ]
        if not preview_slugs:
            raise InvalidSite(
                "no draft with a local .drafts/ source to preview on this machine"
            )
    if output is not None:
        destination = Path(output).resolve()
        if destination == ROOT or destination.is_relative_to(ROOT):
            raise InvalidSite(
                f"{destination}: preview output must be outside the site tree"
            )
        if destination.exists() and (
            not destination.is_dir() or any(destination.iterdir())
        ):
            raise InvalidSite(
                f"{destination}: preview output directory must be empty or absent"
            )
        # Assemble in a staging sibling and rename, so a rejected preview
        # never leaves a partial tree (with materialized drafts) behind.
        destination.parent.mkdir(parents=True, exist_ok=True)
        staging = Path(tempfile.mkdtemp(
            prefix=".publish-preview-", dir=destination.parent,
        ))
        try:
            assemble_preview(staging, preview_slugs)
            os.rename(staging, destination)
        except BaseException:
            shutil.rmtree(staging, ignore_errors=True)
            raise
        print(f"Preview tree: {destination}")
        for name in preview_slugs:
            print(f"  draft posts/{name}/ (gate posts/{name}/.htaccess)")
        print(
            "Serve this tree with Apache to enforce the existing draft "
            "password gate, or run preview without --output for a local server."
        )
        return
    destination = Path(tempfile.mkdtemp(prefix="publish-preview-"))
    if destination.resolve().is_relative_to(ROOT):
        # A TMPDIR inside the site tree would make assembling the copy walk
        # into its own destination; park the tree beside the site instead.
        shutil.rmtree(destination, ignore_errors=True)
        destination = Path(tempfile.mkdtemp(
            prefix="publish-preview-", dir=ROOT.parent,
        ))
    try:
        assemble_preview(destination, preview_slugs)
        serve_preview(destination, preview_slugs, port)
    except KeyboardInterrupt:
        print("Preview stopped.")
    finally:
        shutil.rmtree(destination, ignore_errors=True)


def main():
    cmd = sys.argv[1] if len(sys.argv) > 1 else "list"
    slug = sys.argv[2] if len(sys.argv) > 2 else None
    manifest = FileSnapshot.read(MANIFEST)
    data = load_manifest(manifest)
    index = {post["slug"]: post for post in data["posts"]}

    if cmd == "list":
        drafts = [post for post in data["posts"] if post["status"] == "draft"]
        print(f"{len(data['posts'])} posts, {len(drafts)} draft\n")
        for post in data["posts"]:
            mark = "DRAFT " if post["status"] == "draft" else "      "
            print(f"  {mark}{post['date']:<20} {post['title'][:52]}")
            print(f"        /posts/{post['slug']}/")
        return

    request = None
    if cmd in ("status", "draft", "publish"):
        if slug is None or slug not in index:
            raise InvalidSite(f"unknown slug: {slug}")
        if cmd == "status":
            print(json.dumps(index[slug], indent=2))
            return
        request = _StatusRequest(slug, "draft" if cmd == "draft" else "published")
    if cmd == "preview":
        preview_slug = None
        output = None
        port = 0
        arguments = sys.argv[2:]
        position = 0
        while position < len(arguments):
            argument = arguments[position]
            if argument in ("--output", "--port"):
                if position + 1 >= len(arguments):
                    raise InvalidSite(f"preview: {argument} needs a value")
                value = arguments[position + 1]
                if argument == "--output":
                    output = value
                else:
                    try:
                        port = int(value)
                    except ValueError:
                        raise InvalidSite(
                            f"preview: --port expected a port number, got {value!r}"
                        ) from None
                    if not 0 <= port <= 65535:
                        raise InvalidSite(
                            f"preview: --port expected 0-65535, got {port}"
                        )
                position += 2
            elif argument.startswith("-"):
                raise InvalidSite(f"preview: unknown option {argument!r}")
            elif preview_slug is None:
                preview_slug = argument
                position += 1
            else:
                raise InvalidSite("preview: expected at most one slug")
        if preview_slug is not None and preview_slug not in index:
            raise InvalidSite(f"unknown slug: {preview_slug}")
        run_preview(data, manifest, index, preview_slug, output, port)
        return
    if cmd not in ("build", "check", "draft", "publish"):
        sys.exit(__doc__)

    plan = _prepare_reconciliation(data, manifest, request)
    if cmd == "check":
        stale = plan.pending_paths()
        if stale:
            raise InvalidSite(
                "STALE: the site does not match posts.json:\n"
                + "\n".join(f"  {path}" for path in stale)
                + "\nRun: python3 tools/publish.py build"
            )
        print("site matches posts.json")
        return

    result = plan.apply()
    lines = [f"  updated {path}" for path in result.updated_paths]
    lines.extend(f"  moved {source} -> {destination}"
                 for source, destination in result.moved_paths)
    print("\n".join(lines) or "  already up to date")
    if request is not None:
        print(f"{request.slug} is now {request.status}")


if __name__ == "__main__":
    try:
        main()
    except (InvalidSite, OSError) as error:
        sys.exit(f"ERROR: {error}")
