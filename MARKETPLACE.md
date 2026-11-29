# The marketplace

## Pages

| Path | Role |
|---|---|
| `/extensions/` | Faceted browse: type, category, tags, author, compatibility, four sorts, editorial collections |
| `/extensions/item/?id=` | Full entry: five tabs, version history, compatibility matrix, dependencies, reviews, related entries |
| `/extensions/authoring/` | How to write an extension |
| `/publisher/?slug=` | Everything one author has published, with the verified badge |
| `/publish/` | Submission form, including visibility |
| `/admin/` | Review queue, reports, audit log, static analysis reports |
| `/account/` | Your publications, visibility and deprecation controls |
| `/api/feed.xml`, `/api/feed.atom` | New entries, both feed formats |

## Faceted search

Facet counts are computed on the result set and returned with it, so the
sidebar cannot disagree with the list and needs no second request. The
active filters are written to the URL, which makes a filtered view
shareable.

Four sorts: most installed, recently updated, highest rated,
alphabetical. The alphabetical sort is case-insensitive, otherwise
"Zeta" would come before "alpha".

The compatibility filter hides entries whose `min_app` is above the
current release, or whose `max_app` is below it.

## Reviews, and the "installed it" marker

A review is marked verified when the person has actually installed the
entry. The client cannot claim it: the flag is read from the `installs`
table, which is written when a signed-in user downloads. Verified reviews
sort first.

## Version history and deprecation

Every version of a slug is listed with its date, size, minimum app
version and status. The one you are viewing is highlighted, the newest
is marked, and deprecated versions carry a label.

An author can deprecate a version from their account, with a note that
is shown to anyone who opens it. If a replacement exists, the banner
links to it.

## Visibility

Three states, set at publication and changeable later:

- **public** — listed in the catalogue and in search
- **unlisted** — reachable by direct link, never appears in a list
- **draft** — visible only to its author

The filtering is in the SQL, not in the display.

## Static analysis

`tools/scan_package.py` walks the Python AST of an uploaded package
before review. It is not a sandbox and does not make anything safe, but
it catches the obvious cases and gives the reviewer a report instead of
a wall of code.

```bash
python3 tools/scan_package.py package.zip --json
```

Four verdicts: **clean**, **review**, **flagged**, **blocked**. What
raises them:

| Severity | Examples |
|---|---|
| critical | `eval`, `exec`, `os.system`, shipped executables, zip-slip paths |
| high | `subprocess`, `os`, `ctypes`, `pickle`, `getattr` with a computed name |
| medium | reads environment variables, which may hold credentials |
| info | network imports and calls |

It works on the AST rather than on regular expressions, so
`getattr(os, 'system')` and string-built imports are seen for what they
are. The report is stored on the entry and shown in the review queue.

**This does not replace reading the code.** It tells you where to look.

## Reporting and moderation

Anyone signed in can report an entry from its page. Reports land in
`/admin/` under Reports, with the reason and the detail. Resolving or
dismissing writes to the audit log, which is visible under Audit log
with the actor, the action, the target and the note.

## Collections

Editorial rows on the browse page, seeded with three: getting started
with CCEP, iEEG preprocessing, and data sources. Entries are added by an
administrator through `POST /api/collections` with a `collection_slug`
and an `item_id`.

## Feeds

`/api/feed.xml` (RSS) and `/api/feed.atom` (Atom), both filterable by
`?kind=`. Discovery links are in the head of every page, so a reader
finds them without being told.

## Package signature

The schema carries `signature` and `signature_key` columns, and the
detail page shows the SHA-256. Signing packages with the release key is
prepared but not yet wired: today integrity rests on the checksum and on
review.

## Migration

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-003-marketplace-depth.sql
```

## Team cards (AI cards)

Cards made by the Signal Studio team are put on the marketplace with
`tools/publish_card.py`. It zips each card folder of the app repository
(the zip holds `card.json` at its root, as the app's installer expects),
stores it in R2 and writes an approved `card` row in the catalog.

```bash
# test on the local wrangler state
python tools/publish_card.py ../signalstudio/Resources/cards/signalstudio/ai_claude --local --persist-to .wrangler/state
# production
python tools/publish_card.py ../signalstudio/Resources/cards/signalstudio/ai_{claude,chatgpt,gemini,ollama} --remote --min-app 0.9.0
```

The four AI cards (Claude, ChatGPT, Gemini, Ollama) open a chat tab in the
app. The user connects their own account with an API key (Ollama runs on
their computer and needs none). The zip is deterministic, so republishing
an unchanged card gives the same SHA-256.

## Official instruments

Kind `instrument`: signed, encrypted `.ssinstrument` packages made by the Signal Studio team
(Frequency Filter, Band Dynamics, Signal Quality, Burst Gate). They are listed on
`/instruments/` and in the marketplace under "Instruments".

The package is built in the app repository (`tools/pack_instrument.py`) and uploaded unchanged:
its signature covers every file inside, so the site never repacks it.

```bash
python tools/publish_instrument.py path/to/*.ssinstrument --local --persist-to ../state   # test
python tools/publish_instrument.py path/to/*.ssinstrument --remote                        # production
```

The file goes to R2 at `instruments/<slug>/<version>/<file>` (the link the Instruments page
uses) and an approved, public row goes to the D1 catalog. The screenshot shown with the entry
is `assets/img/instruments/<slug>.png`.

An instrument opens only with a `.sslicense` made for the buyer's computer (machine code), which
also carries the key that decrypts that instrument. Licenses are issued from the app repository
with `tools/make_license.py`; the signing keys never leave the publisher's computer.
