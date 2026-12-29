# Threat model

This states what jacobstephens.net protects, who can reach it, and which risks are accepted, so a security review rates findings against a stated scope instead of assuming the worst. Read it before rating a finding.

## What this protects

- **The live site at https://jacobstephens.net.** Static HTML, CSS, JS and media served by Apache from `/var/www/jacobstephens.net`, which is a git checkout of `master` on Jacob's host (stephens.page). Apache honors `.htaccess` there (`AllowOverride All`), so the root `.htaccess` is part of the serving config. There is no server-side application code: the one tracked PHP file sits under `archived-posts/`, which `archived-posts/.htaccess` denies.
- **Unpublished drafts.** Draft prose and assets live in `.drafts/<slug>/`, git-ignored and local to the machine that wrote them. The committed tree holds only a generated `.htaccess` gate for each draft (`tools/publish.py`).
- **Repository-only files** that must not be served: `posts.json`, `tools/`, `tests/`, `style/`, `README.md`, `CHANGELOG.md`, `THREAT_MODEL.md`, `GLOSSARY.md`, `LICENSE`, `CONTEXT*.md` and any dot-path such as `.git/` and `.github/`.
- **Secrets, by name only.** `JSNET_DEPLOY_KEY` (GitHub Actions secret, an SSH key for the deploy), `/var/www/.htpasswd-drafts` (draft gate credentials, on the server only, never in the repo), and the optional `DRAFT_PREVIEW_PASSWORD` environment variable for local preview.
- **No visitor data.** The site has no forms, accounts or database. Pages load analytics and a newsletter widget from Jacob's own hosts (`analytics.stephens.page`, `stephens.page`); whatever those collect is stored and governed by those services, not this repo.

## Who can supply input, and how far each is trusted

| Principal | Trust | Reaches the code through |
|---|---|---|
| Jacob Stephens (sole maintainer) | Full. The only account with write access, the only release approver and the only deployer. | Commits, tags, workflow dispatch, repository settings |
| thirdshift agents running as Jacob's account | Full, the same as the maintainer (unattended Harness sessions are trusted by design). | Pull requests reviewed by CI and the Security review |
| Site visitors and crawlers | Untrusted | HTTP requests to Apache, resolved against the checkout and the root `.htaccess`; client-side scripts in their own browser (`styles/theme.js`, `posts/us-divorce-and-marriage-rates-since-1980/*.js`, `posts/scouting-my-dad-on-chess-com/trainer-progression.js`) |
| Draft preview readers | Partly trusted. Anyone given the shared preview password may read gated drafts and nothing else. | HTTP Basic Auth on `posts/<slug>/.htaccess`, or the loopback preview server in `tools/publish.py` |
| Other GitHub users | Untrusted | Issues and pull requests from forks, which run `.github/workflows/check.yml` with `contents: read` and no secrets |
| Upstream GitHub-owned actions (`actions/checkout`) | Trusted platform. A compromise of these is out of scope except as defence in depth. | CI and deploy workflows |
| Third-party actions and dependencies | None at present. There is no package install; the publisher and tests use only the Python and Node standard libraries. | - |

## Boundaries this project enforces

- **Repository files stay unserved.** The root `.htaccess` returns 404 for the repository-only paths listed above and for any dot-segment except a root `/.well-known/`. `tests/test_htaccess.py` pins those rules, and the preview server mirrors them in `_PreviewHandler._preview_denied` in `tools/publish.py`.
- **Drafts never enter the pushed tree.** `python3 tools/publish.py check` fails on a `.drafts/` path, on anything under `posts/<draft-slug>/` besides its gate, or on a tracked `.env`, `.env.*` or `.htpasswd*` file, at HEAD, in the index and in commits no remote has seen. It runs in three places: the opt-in `.githooks/pre-push` hook, `check.yml` on every push and pull request, and `deploy.yml` before the deploy key is installed.
- **Drafts on the server are gated.** Each draft directory holds only the generated `.htaccess`, which requires a user from `/var/www/.htpasswd-drafts` and sends `X-Robots-Tag: noindex, nofollow`.
- **Post assets stay inside their post.** `PostBoundaryValidator` in `tools/publish.py` rejects links that traverse outside `posts/<slug>/`, point at `/static/`, or reach another post's assets.
- **The deploy key can only deploy master.** `deploy.yml` runs only on `refs/heads/master`. On the host the key is `restrict`ed to the forced command `/usr/local/bin/deploy-jacobstephens-net` (outside this repo), which refuses any other command, requires a clean checkout on `master` and a fast-forward, and re-runs `publish.py check` on the incoming tree in a temporary worktree before merging. SSH pins the host key in the workflow.
- **Local preview stays local.** `publish.py preview` binds `127.0.0.1`, gates draft paths with Basic Auth compared by `secrets.compare_digest`, and assembles its copy outside the repository.

## Accepted risks (rate low or informational)

- **Single-maintainer release path.** A finding that requires a second account with write access who is not the release approver has no crossed boundary while Jacob is the only writer. Rate it low and note that it becomes relevant if a collaborator is added.
- **Upstream platform compromise.** A finding whose only path is a compromised or re-pointed GitHub-owned action tag is defence in depth. Rate it low.
- **Scripts from Jacob's own hosts.** Pages load `https://analytics.stephens.page/script.js`, `recorder.js` and `https://stephens.page/blog/newsletter-widget.js` without Subresource Integrity. Those hosts are Jacob's; a finding that needs one of them compromised belongs to that service, not this repo.
- **Draft gate strength.** The gate keeps unpublished prose out of search engines and casual readers. It is one shared Basic Auth password, not per-reader access control, and drafts hold nothing more sensitive than prose.
- **Public draft metadata.** The repository is public, so a draft's slug, title and categories in `posts.json` are visible on GitHub even though the site serves neither the manifest nor the draft. Only draft content is protected.
- **Published downloads.** Files linked from published posts, such as `posts/tigris-and-euphrates-scoring-rule/tigris_sim.py` and `model-council/research.md`, are served on purpose.

## Out of scope

- Vendored and third-party code, including the self-hosted fonts and the Meyer reset in `styles/reset.css`.
- The Apache vhost, TLS and other configuration on the host outside this repository.
- Denial of service by volume against shared hosting.
- Attacks that need access to Jacob's own devices or GitHub account.
