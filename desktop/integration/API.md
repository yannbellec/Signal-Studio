# Signal Studio API: contract for the desktop application

Everything is served from **https://eeg.studio/api** (Cloudflare Pages
Functions, D1 + R2). No authentication is required to read; publishing
from the app is not planned for now.

The application keeps going through its child Python processes
(`market_search.py`, `market_install.py`, `update_check.py`), as today:
the build has `JUCE_USE_CURL=0` and no native HTTP call. Only the base
URL changes.

## Base

    https://eeg.studio/api

Replaces the former Supabase base
`https://rzhvbfkppvzynfescydf.supabase.co/rest/v1` wherever it appears.
There is no `apikey` key and no `Authorization` header to send for
reading anymore.

## Search / list the catalogue

    GET /api/catalog?kind=<type>&q=<text>&sort=<order>&limit=<n>

- `kind`: `card` | `workflow` | `extension` | `model` | `skin` (optional)
- `q`: full text search (optional)
- `sort`: `downloads` (default) | `recent`
- `limit`: default 200, max 500

Response:

    { "ok": true, "items": [ <entry>, ... ] }

An entry:

    {
      "id": "uuid",
      "kind": "card",
      "slug": "band-pass",
      "version": "1.0.0",
      "name": "Band Pass",
      "summary": "...",
      "description": "...",
      "readme": "...markdown...",
      "tags": ["filter","temporal"],
      "categories": ["preprocessing"],
      "author_name": "...",
      "display_name": "...",
      "publisher": "yann-bellec",
      "unique_id": "yann-bellec.band-pass",
      "icon_url": "/api/files/..."    or an absolute URL, or null,
      "url": "/api/files/..."         the file to download,
      "file_name": "band-pass.zip",
      "file_size": 12345,
      "sha256": "...",
      "downloads": 42,
      "rating": 4.5,               or null,
      "rating_count": 8,
      "min_app": "0.9.0",
      "platforms": ["windows","macos"],
      "dependencies": ["signalstudio.notch>=1.0"],
      "version_from": "...", "updated_at": "...", "created_at": "..."
    }

IMPORTANT: `url` and `icon_url` can be **relative**
(`/api/files/...`). The client must prefix them with
`https://eeg.studio` when they start with `/`.

Only approved entries (approved = 1) are returned here.

## Get one entry

    GET /api/catalog/<id>
    -> { "ok": true, "item": <entry> }

## Download a file

The entry already carries `url`. Follow it (prefixing the domain if it
is relative). The file arrives with a `content-disposition: attachment`.

To count the installation (optional, no consequence if omitted):

    POST /api/catalog/<id>/download
    -> { "ok": true }

## Check integrity

Every entry carries `sha256`. After download, the app recomputes the
checksum of the file and compares it. If they differ, do not install.

## Software updates

    GET /api/release/latest
    -> { "ok": true, "version": "0.9.2", "assets": [ ... ], ... }

See `desktop/updater/README.md` for the details. `update_check.py` and
`update_download.py` are already written.

## What changed compared with Supabase

| Before (Supabase) | Now (eeg.studio) |
|---|---|
| `...supabase.co/rest/v1/cards?select=*` | `/api/catalog?kind=card` |
| header `apikey: <key>` | nothing |
| `.../storage/v1/object/public/cards/<path>` | `url` field of the entry |
| filter `?kind=eq.card` (PostgREST) | `?kind=card` |
| sort `?order=downloads.desc` | `?sort=downloads` |

The PostgREST endpoint stays available for compatibility under
`/api/db/<table>` if some code still depends on it, but new code should
target `/api/catalog`.
