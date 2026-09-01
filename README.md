# Signal Studio — site

Static site on Cloudflare Pages, plus a small API in
`functions/`. No build step for the pages: what is in the
repository is what is served.

## Read first

| | |
|---|---|
| [`DESIGN.md`](DESIGN.md) | the design contract. Read before changing anything visual. |
| [`AUDIT.md`](AUDIT.md) | why the site was redesigned, with the measurements. |
| [`DATABASE.md`](DATABASE.md) | the move off Supabase, and how to run the migration. |
| [`RELEASES.md`](RELEASES.md) | publishing installers and updating installed ones. |

## Structure

```
/
├── index.html              home
├── download/               installers, read live from the release feed
├── docs/                   documentation, single page with a side index
├── faq/  changelog/  software/  publications/
├── cards/ workflows/ extensions/ instruments/   catalogue pages
├── community/              forum
├── account/                the signed-in user's publications
│
├── assets/
│   ├── css/                8 modules, load order matters (below)
│   ├── js/
│   │   ├── catalog.js      drives every catalogue page
│   │   ├── releases.js     reads the release manifest
│   │   ├── status.js       the status bar
│   │   ├── hero-signal.js  the hero traces
│   │   ├── hero-fluid.js   the WebGL fluid, currently off (see below)
│   │   ├── pgrest-shim.js  Supabase-shaped client, backed by /api
│   │   └── auth.js         Clerk
│   └── img/                logo, icons, social card, shots/
│
├── functions/              Cloudflare Pages Functions — the API
├── backend/d1/             schema and the Supabase migration
├── desktop/updater/        the app-side update scripts
├── tools/                  manifest, signing, shell propagation
├── releases.json           written by CI, the offline fallback
└── wrangler.toml           D1 and R2 bindings
```

## CSS

Eight modules, loaded in this order on every page. The order is
the cascade, so a new one has to be inserted at the right rank in
**all** pages — which is what `tools/apply_shell.py` is for.

| Module | Holds |
|---|---|
| `tokens.css` | colours, type, geometry, the reset |
| `nav.css` | menu bar, status bar, buttons |
| `base.css` | layout, typography, the `.pane` primitive |
| `hero.css` | the home hero |
| `sections.css` | content components |
| `utilities.css` | helpers |
| `auth.css` | Clerk modal, account |
| `catalog.css` | catalogue pages only |

## The shell

Head, menu bar, status bar and footer are identical on all
thirteen pages and are generated:

```bash
python3 tools/apply_shell.py           # rewrite in place
python3 tools/apply_shell.py --check   # exit 1 if a page has drifted
```

Page titles and descriptions live in the `PAGES` table at the top
of that script. Edit them there, not in the HTML.

## Screenshots

Seven slots are waiting in the markup, each with the `<img>`
already written in a comment. Drop files into
`assets/img/shots/`, swap the block for the tag. The list is at
the end of `DESIGN.md`.

## The hero fluid

`hero-fluid.js` (gpu-io, Navier–Stokes) still works and is still
here. It is off because inside a framed pane its particle field
reads as noise over the signal traces. To bring it back: set
`data-fluid="on"` on `.hero-bg` in `index.html` and uncomment the
two script tags at the bottom of that file.

## Local preview

Root-relative paths mean it needs a server, not `file://`:

```bash
python3 -m http.server 8000
```

The API is not running under that server, so the catalogue shows
its offline state and the status bar reads **catalog offline**.
That is correct behaviour, and worth seeing at least once. For
the API too:

```bash
npx wrangler pages dev .
```

## Checks

```bash
python3 tools/apply_shell.py --check
python3 check_site.py            # links, anchors, assets resolve
node --check assets/js/*.js
```
