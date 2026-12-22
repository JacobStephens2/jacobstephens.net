# jacobstephens.net

Personal website of Jacob Stephens (https://jacobstephens.net). A lightweight, static HTML site with a standard-library Python post publisher and self-hosted fonts. Theme follows the OS light/dark preference by default; a fixed toggle in the top-right pins an explicit choice.

## Structure

```
├── index.html              # Homepage
├── posts.json              # Post manifest: order, metadata and draft/published status
├── posts/                  # Blog posts and colocated post-local assets
│   ├── index.html          # Posts listing
│   ├── bending-fire/
│   ├── on-sexuality-and-criminality/
│   ├── why-anti-cyrillic-croats-attack-serbian-language/
│   ├── two-natures-one-being/
│   ├── finding-greener-alternatives-to-ap-chromatography-lab/
│   └── the-heart-fragile-as-glass/
├── .drafts/                # Draft sources: local only, git-ignored, never pushed
├── .githooks/pre-push      # Local draft guard (enable: git config core.hooksPath .githooks)
├── tools/publish.py        # Post publisher: build, check, preview, draft gates
├── tests/                  # Python and Node test suites (standard libraries only)
├── about/                  # About page
├── message/                # Contact page
├── privacy-policy/         # Privacy policy
├── styles/                 # CSS
│   ├── reset.css           # Meyer CSS reset
│   ├── style.css           # Site styles
│   └── theme.js            # Theme preference, initialization and toggle
├── fonts/                  # Self-hosted web fonts (Merriweather, Playfair Display)
├── static/                 # Legacy unmigrated media (registered posts use posts/<slug>/)
└── .htaccess               # Apache rewrites and redirects
```

## Theme authoring

Every HTML page using `/styles/style.css` includes the theme script exactly once,
synchronously in the head after charset/viewport metadata and before stylesheets:

```html
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <script src="/styles/theme.js"></script>
    <meta name="theme-color" content="#fef9ee">
    <link rel="stylesheet" href="/styles/reset.css">
    <link rel="stylesheet" href="/styles/style.css?v=23">
</head>
```

Keep preference logic in `styles/theme.js`; do not add an inline initializer or
`defer`, `async` or `type="module"` to the include. This applies to the archive,
drafts and model-council pages as well as published posts. Historical pages using
their own styles stay outside this contract.

The script reads the existing `theme` storage key once. Stored `light` or `dark`
pins override the system before styles apply; missing, invalid or inaccessible
storage follows the system. The in-page preference owns subsequent clicks and
events. Storage is best-effort: blocked or silently discarded writes cannot undo
a choice on the current page, though that choice may not survive navigation.
System changes apply in system mode; a storage event for `theme` accepts a new
pin or returns to system mode on removal/invalid values. Once the document is
ready, the script mounts the fixed accessible toggle and refreshes optional
theme-color metadata, then enables transitions on the next animation frame.

The synchronous classic script blocks rendering while its small asset loads on a
cold visit. This accepted trade-off applies stored pins before styled rendering
and keeps all preference policy in one place. If it fails to load, CSS still
follows the system, without a scripted toggle; add no copied fallback.

Theme tests require Node.js 18+ and Python 3.10+, using only their standard
libraries. There is no package install or production build step:

```sh
node --test tests/test_theme.cjs
python3 -m unittest discover -s tests -p test_theme.py -v
python3 -m unittest discover -s tests -v
python3 tools/publish.py check
```

## Adding a new post

1. Create `.drafts/my-new-post/index.html` using an existing post as a template.
   Draft sources live in `.drafts/<slug>/`, which is git-ignored and stays on
   this machine; readable draft HTML and assets never enter the committable
   site tree under `posts/`. Use a unique lowercase hyphenated slug and exactly
   one complete `<head>`.
   Include at most one robots meta tag, directly inside the head; the publisher
   handles its contents and can insert it without a theme-color anchor.
   Colocate all post-specific images, PDFs, scripts, data files, and nested pages
   (such as `model-council/` and `model-council/sources/`) inside
   `.drafts/my-new-post/` (published: `posts/my-new-post/`) rather than
   `/static/`, so draft gates protect every
   post asset alongside the post HTML. Reference post-local targets using
   relative paths inside `posts/my-new-post/`, root-relative
   `/posts/my-new-post/...` paths, or same-site
   `https://jacobstephens.net/posts/my-new-post/...` URLs (for example in
   `og:image` / `twitter:image`). Relative `..` segments may navigate within
   `posts/my-new-post/` (such as `../` from a nested page) but may not traverse
   outside the post directory. Shared site chrome (`/styles/...`, `/fonts/...`,
   `/icons/...`, `/favicon-32x32.png`), site routes (`/`, `/posts/`, `/about/`,
   `/projects/`, `/categories/`, `/message/`, `/privacy-policy`, and their
   no-trailing-slash / `index.html` variants), external URLs, and page links
   to registered `/posts/<other-slug>/` pages are allowed; `/static/` links,
   missing post-local targets, cross-post non-page assets, and path traversal
   outside `posts/my-new-post/` fail validation.
2. Register the post in `posts.json` with `slug`, nonempty `title` and `date`
   strings, a `categories` list of unique declared category ids, and `status`
   set to `draft`. An empty category list is valid. The array order controls
   listing order; display dates are preserved as text.
3. Run `python3 tools/publish.py build`, then `python3 tools/publish.py check`.
   Commit the manifest and generated changes together; the draft source under
   `.drafts/` is git-ignored and is not committed. In the committable tree a
   draft's `posts/my-new-post/` holds only its generated `.htaccess`; any other
   file there fails `check`, `build` and the status commands before writes.
   Drafts are omitted from listings, carry `noindex, nofollow` (managed in the
   `.drafts/` source), and get a generated `.htaccess`
   requiring the shared preview password via HTTP Basic Auth plus
   `<IfModule mod_headers.c>` `Header always set X-Robots-Tag "noindex, nofollow"`.
   Its credential file remains `/var/www/.htpasswd-drafts` on the server; never
   commit credentials. A draft with no local `.drafts/<slug>/` source (a fresh
   clone, the server) still passes `check`; only `publish` needs the source.
4. To publish, run `python3 tools/publish.py publish my-new-post`: it moves the
   post tree from `.drafts/my-new-post/` into `posts/my-new-post/`, removes the
   gate, then `check` again and commit the changes. To return a post to draft,
   run `python3 tools/publish.py draft my-new-post`, which moves the tree back
   into `.drafts/`, and check/commit again. The status commands also perform
   the relocation when the manifest status and the file location disagree
   (a hand-edited manifest or an interrupted move); `check` and `build`
   report that state instead of moving authored trees.

`python3 tools/publish.py` (or `list`) shows all registered posts;
`python3 tools/publish.py status my-new-post` shows one record. These commands
validate only the manifest, so they remain usable while repairing site markup.

To preview a draft, run `python3 tools/publish.py preview my-new-post` (omit
the slug to preview every draft with a local source; add `--port N` to pin
the loopback port instead of an ephemeral one). Preview requires a built
site, never writes the site tree and never needs a commit or push: it
assembles a disposable copy of the site outside the repository - skipping
files git's ignore rules mark local-only - with the draft
materialized beside its generated `.htaccess` gate, serves it on loopback
with equivalent Basic Auth (same realm and `X-Robots-Tag`), and deletes the
copy when stopped. It prints a generated password unless
`DRAFT_PREVIEW_PASSWORD` pins one; the username defaults to `preview` unless
`DRAFT_PREVIEW_USERNAME` is set.
`python3 tools/publish.py preview my-new-post --output DIR` instead writes
the assembled tree to `DIR` (which must be outside the site tree) for Apache
to serve under the existing `/var/www/.htpasswd-drafts` gate. Draft
directories on production stay gate-only; readable draft content is no longer
pushed to `master` to obtain a preview.

Keep drafts off GitHub entirely. This repository is public, so every pushed
branch and commit is readable by anyone, and the draft password gate protects
only the deployed URL, never the pushed tree. Do not commit draft work on a
branch and push it (the old `draft-*` branch workflow is retired), and never
force-add a draft source with `git add -f .drafts/...`. Before pushing, run
`python3 tools/publish.py check`, confirm `git ls-files .drafts` prints
nothing, and read the staged diff (`git diff --cached`): a draft commit may
carry only the `posts.json` entry, generated listing changes and the
generated `posts/<slug>/.htaccess` gate. `check` enforces it against staged,
tracked and not-yet-pushed-history `.drafts/` paths, anything under `posts/`
beyond the regular files `index.html` and `.htaccess`, a published post's tree and a draft's gate,
and local credential files: `.env`, `.env.*` and `.htpasswd*` are git-ignored and
rejected by the same guard, and the live draft password file stays at
`/var/www/.htpasswd-drafts` on the server. The tracked pre-push hook in
`.githooks/` runs that check for you once enabled with
`git config core.hooksPath .githooks`.

Do not manually edit generated listing contents, robots directives or post gates.
Category headings and navigation remain authored. When adding a category, add its
safe id and nonempty label to the manifest's `categories` mapping, then add its
navigation link and a heading/list pair to the category view in `posts/index.html`:

```html
<section class="archive-view archive-view-category" id="by-category">
    <!-- Existing navigation and other category pairs stay here. -->
    <h3 class="archive-category-heading" id="new-category">New category</h3>
    <ul class="archive-list"></ul>
</section>
```

Keep exactly one `by-category` section, with each declared category heading and
its following list as direct children. Keep exactly one
`<section class="archive-view archive-view-chrono" id="chronological">` with
one direct `<ul class="archive-list">`. Attribute order, quoting and whitespace
may vary. The publisher replaces only list interiors and managed robots tags;
headings, navigation, prose and styling stay authored. Unregistered directories
and loose files under `posts/` fail every reconciliation command, and the two
loose files allowed there (`index.html` and `.htaccess`) must be regular files,
not links or special files: readable post content belongs either to a
registered post or in `.drafts/`, never loose in the committable tree.

All reconciliation commands validate every registered post—including all HTML
files and post-local asset and link boundaries under each registered post
directory—alongside archive targets and existing gates before writing anything.
`check` is read-only and fails on invalid
input or stale output. `build` repairs drift; repeating it leaves files untouched.
Status changes reconcile the whole site in the same plan, creating draft gates
first, updating HTML and the manifest next, moving the post tree between
`posts/<slug>/` and `.drafts/<slug>/` after the manifest, and removing
published gates last.
Replacements are atomic per file and retain existing permissions. An operating
system write failure returns nonzero but may leave partial changes; repair the
reported cause, then run `build` and `check`. There is no multi-file rollback or
coordination with concurrent writers.

## Publishing tests

Python 3.10+ is required. The archive navigation test also uses Node.js.
Tests use only standard libraries and disposable sites:

```sh
python3 -m unittest discover -s tests -v
python3 -m unittest discover -s tests -p test_publish.py -k transitions -v
python3 -m py_compile tools/publish.py tests/test_publish.py tests/test_post_assets.py tests/test_git_hooks.py tests/test_check_workflow.py tests/test_deploy_workflow.py
node --test tests/test_theme.cjs tests/test_archive.cjs tests/test_chart_lightbox.cjs tests/test_trainer_progression.cjs
python3 tools/publish.py build
python3 tools/publish.py check
```

`.github/workflows/check.yml` runs `python3 tools/publish.py check` and both
test suites on every push and pull request, with no deploy credential.

## Deployment

Every push to `master` triggers `.github/workflows/deploy.yml`. Before it
touches any deploy credential, the workflow checks out the pushed tree and
runs `python3 tools/publish.py check`. Inside a git worktree, `check` also
inspects the tracked tree at `HEAD` (plus the staged index and commits no
remote has seen) and fails when it carries readable draft content - a
`.drafts/` path or anything under `posts/` beyond the regular files `index.html` and `.htaccess`,
a published post's tree and a draft's lone gate - so a draft-state push to
`master` fails in Actions instead of deploying. The workflow then connects to the production server with a
deploy-only SSH key whose server-side entry is restricted to one forced
command. That command validates the incoming tree, fast-forwards the clean
live checkout at `/var/www/jacobstephens.net`, and runs
`python3 tools/publish.py check` again after deployment.

The server-side command and its Ansible installation playbook live in the
`stephens-page-infra` repository. If a deployment fails, inspect the repository's
Actions tab; the deployer prints the failed safety check or command there.

The deploy guard protects production, not confidentiality: rejecting a
draft-state push to `master` stops it deploying, but the pushed commits have
still been readable on GitHub since the moment they were pushed. Keeping
drafts private is the pre-push discipline above, backed by the same `check`
at three points: locally by the tracked pre-push hook (`.githooks/pre-push`,
active after `git config core.hooksPath .githooks`; it validates pushes of
the checked-out branch - staged, tracked and not-yet-pushed-history draft
and credential paths fail - and refuses other refs until they are checked out), in `check.yml`
on every push and pull request (tracked draft content at `HEAD` fails
before a branch can merge),
and in `deploy.yml` on `master` before any deploy credential is touched.
A direct push to `master` skips pull-request review; route site changes
through a pull request so the CI guard runs before the merge.

## Draft operator checklist

Code cannot finish the move to local-only drafts: branch deletion, history
and access decisions belong to the repository and server operator. Work this
list once, then re-check the access items whenever access changes.

Local guard setup (each clone):

- [ ] Enable the tracked pre-push hook: `git config core.hooksPath .githooks`,
  then confirm `git config --get core.hooksPath` prints `.githooks`. Hooks
  are per-clone config, so a fresh clone has no local guard until this runs.
  The hook validates the checked-out branch and refuses pushes of other
  refs, so check a branch out before pushing it; branch deletions pass.

Existing draft branches:

- [ ] List them: `git ls-remote --heads origin 'draft-*'`. The branches left
  from the pre-`.drafts/` workflow are `draft-choosing-a-baby-monitor` and
  `draft-choosing-a-pack-n-play`.
- [ ] For each branch, confirm its post needs nothing from it: the branch tip
  is merged (`git merge-base --is-ancestor origin/<branch> origin/master`
  succeeds) and the slug is `published` in `posts.json` - or, for a post
  still in draft, copy `posts/<slug>/` from the branch into the local
  `.drafts/<slug>/` store and delete `.htaccess` from the copy if it came
  along (the gate belongs in `posts/`, the source does not).
- [ ] Delete each drained branch, remote and local:
  `git push origin --delete <branch>` and `git branch -D <branch>`.
  Deleting the branch stops advertising the draft state; it does not erase
  the commits - see the next group.
- [ ] Do not create `draft-*` branches again; drafts stay in `.drafts/` and
  previews stay local (see Adding a new post).

Prior pushes and history:

- [ ] Audit what history carries: `git log --all --oneline -- .drafts` must
  print nothing (the local store has never been tracked), and
  `git log --all --oneline -G '"draft"' -- posts.json` lists every commit
  that touched a draft status. That finds the status changes only: for each
  slug that was ever a draft, also run
  `git log --all --oneline -- posts/<slug>/` and inspect every commit before
  its publish commit with `git show <commit>` - content-only commits (the
  normal shape of old `draft-*` branch work after the first commit) carry
  draft revisions without touching `posts.json`.
- [ ] Treat every pushed draft revision as read by the public: removing a
  file or deleting a branch does not unpublish commits, and GitHub can keep
  objects reachable through pull-request refs, forks and caches. If a still-
  sensitive draft was ever pushed, rewriting history is a separate operator
  decision, not part of routine publishing: coordinate it deliberately,
  rotate any credential the pushed tree exposed, and assume the text is out.

Repository and server access:

- [ ] Confirm who can read and push: repository visibility
  (`gh repo view --json visibility`) and collaborators
  (`gh api repos/JacobStephens2/jacobstephens.net/collaborators`).
  A public repository makes every pushed branch world-readable - the draft
  gate never applies to GitHub.
- [ ] Protect `master`: require a pull request and the `check.yml` status
  check before merging, so a draft-state tree cannot reach `master` without
  the guard running first.
- [ ] Confirm the deploy path stays narrow: the `JSNET_DEPLOY_KEY` Actions
  secret is deploy-only, its server-side entry is restricted to the one
  forced command, and `deploy.yml` still runs `check` before installing it.
- [ ] Confirm the gate credential stays server-side: `/var/www/.htpasswd-drafts`
  exists only on the server, no copy is tracked (`git ls-files | grep htpasswd`
  prints nothing), and the shared preview password is rotated if it was ever
  committed, pasted into an issue or shared beyond its readers.
