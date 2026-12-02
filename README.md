# Signal Studio: website

Static site (Cloudflare Pages). There is no build step: what is in the
repository is what is served. Everything public is in English only.

## Structure

```
/
├── index.html              home
├── download/               downloads per platform
├── docs/                   documentation (one page per component, side rail)
├── faq/                    FAQ by category
├── changelog/              release notes + roadmap (#roadmap)
├── software/               product overview
├── workflows/              workflow gallery
├── extensions/             extensions / modules
├── instruments/            skins marketplace
├── validation/             C++ against MNE-Python comparisons, test results, PDF reports
├── benchmarks/             execution time per card and engine
├── datasets/               openly licensed example recordings
├── community/              forum
├── account/                user profile (Clerk)
│
├── assets/
│   ├── css/                modules, loaded in order (see below)
│   ├── js/
│   │   ├── auth.js         Clerk integration
│   │   └── vendor/         third party dependencies (gpu-io)
│   └── img/                logo
│
├── functions/              Cloudflare Pages Functions (the /api)
├── backend/                database schema and migrations
│
└── _redirects              old .html URLs -> clean URLs
```

## CSS

`styles.css` (1,296 lines) was split into modules. **The load order
matters**: concatenated in this order, they reproduce the original file
byte for byte, so the cascade is identical.

| Module | Role |
|---|---|
| `tokens.css` | design variables, foundations |
| `nav.css` | navigation bar, nav buttons |
| `base.css` | global layout, typography |
| `hero.css` | hero, WebGL canvas, mobile hero |
| `sections.css` | content sections, cards, FAQ |
| `utilities.css` | responsive, animations, effects |
| `auth.css` | auth modal, user widget, account |

Every page loads them in order. To add one: insert it at the right rank
in **every** page.

## Conventions

- **Root relative paths** (`/download/`, `/assets/css/nav.css`). They
  work whatever the depth of the page.
- **One page = one folder + `index.html`**, hence URLs without `.html`.
- Links still to be filled carry `data-todo="..."`. To list them:

```bash
grep -rn 'data-todo' --include='*.html' .
```

## Generated pages

The validation, benchmarks, datasets, formats and roadmap pages, the small
validation table of the home page, and the documentation are generated from
`docs/_data/*.json`. The validation numbers come from the reports written by
the application's own harness (see `SCIENCE.md`):

```bash
python3 tools/import_engine_parity.py out/recording/engine_parity.json out/simulated/engine_parity.json --suite out/test_suite.json
python3 tools/build_science.py
python3 tools/build_docs.py
```

## Local preview

Root relative paths require a server (opening with `file://` does not work):

```bash
python3 -m http.server 8000
# http://localhost:8000
```

## Integrity check

`check_site.py` checks that every internal link, every anchor and every asset
resolves to a real file, and that the CSS files are linked everywhere.

```bash
python3 check_site.py
```
