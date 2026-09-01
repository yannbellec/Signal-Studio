# The catalogue backend: what broke, and the move off it

## The diagnosis

Two symptoms, one cause.

- In the browser: `NetworkError when attempting to fetch resource`
- In the desktop app: `<urlopen error [Errno 11001] getaddrinfo failed>`

`11001` on Windows is `WSAHOST_NOT_FOUND`. That is not "the
server answered badly". It is **the hostname does not exist**.
`rzhvbfkppvzynfescydf.supabase.co` had stopped resolving.

Why: a Supabase project on the free plan is treated as inactive
if it does not receive enough database activity over the previous
week — a few user requests a day is roughly the bar. Inactive
projects are paused, and a paused project's subdomain stops
resolving. Projects on a paid plan are never paused for
inactivity.

Which explains the shape of the problem exactly: you restore it
from the dashboard, it works while there is traffic, the site
does not have enough visitors to clear the threshold, and it
sleeps again about a week later. It was never a bug to fix. It
was a cycle.

## The options

1. **Cloudflare D1 + R2 behind Pages Functions** — the site is
   already on Cloudflare Pages. D1 has no paused state, no cold
   start that removes a DNS record, and everything runs on
   `eeg.studio`: no third-party subdomain in the path, and no
   CORS. This is the structural fix, and it is what was built.
2. **Supabase Pro**, about $25/month. One line on a bill, no
   migration, and paid projects are not paused.
3. **A keep-alive**, a scheduled job pinging the REST API every
   few hours. Free, but it only counts if it genuinely touches
   the database, and if the job breaks you find out when the
   outage returns.

Option 1, with option 3 as a net during the migration.

---

## What was built

```
functions/
  _middleware.js          security headers, CORS, JSON errors
  api/[[route]].js        the whole API
backend/d1/
  schema.sql              tables, indexes, FTS5, triggers
  migrate-from-supabase.mjs
assets/js/
  pgrest-shim.js          lets Supabase-shaped code talk to /api
wrangler.toml             bindings
```

### Endpoints

| Route | Does |
|---|---|
| `GET /api/catalog/health` | `{ok, items}` — what the status bar reads |
| `GET /api/catalog?kind=&q=&sort=` | list, with FTS5 search |
| `POST /api/catalog` | publish (signed in) |
| `PATCH/DELETE /api/catalog/:id` | edit, remove (owner or admin) |
| `GET/PUT /api/files/*` | R2 objects |
| `GET /api/release/latest` | the release manifest, cached |
| `GET /api/release/appcast.xml` | Sparkle/WinSparkle feed |
| `GET/POST /api/forum/posts…` | forum |
| `GET/POST/PATCH/DELETE /api/db/:table` | PostgREST-shaped, for the community page |
| `POST /api/rpc/:name` | the four stored procedures the pages call |
| `GET /api/me` | the verified session |

### Two things fixed along the way

**Identity.** The old policies allowed any insert, so `author_id`
was whatever the browser sent. Now the Clerk JWT is verified
against the JWKS with WebCrypto, and `author_id` is taken from
the verified `sub`. It cannot be set from the client at all.

**Upload paths.** Keys are namespaced `u/<user id>/…` and the
server refuses any other prefix, so one author cannot overwrite
another's file.

### Improvements in the schema

- **FTS5** — catalogue search runs server-side instead of a
  `LIKE` scan in the browser.
- **`reply_count` by trigger** — no second query per read.
- **notifications by trigger** — a reply on your post creates the
  notification in the database, so a client cannot skip it.
- **a `releases` table** — a copy of the last manifest, so a
  GitHub outage is invisible to the download page.

### The compatibility shim

The community page is about five hundred lines written against
`supabase-js`. Rewriting it to escape a backend that keeps
pausing would have been a large change with a large blast radius
and no behavioural gain.

`assets/js/pgrest-shim.js` presents the same shape —
`from(...).select().eq().order()` — and sends it to `/api/db/…`
on this origin. It implements only what the page uses, and throws
loudly on anything else rather than failing quietly. `cards.js`
and `publications.js` were repointed directly, since they used
raw PostgREST URLs.

There is no reference to `supabase.co` left anywhere in the site.

### The error state

The old code did `grid.innerHTML = esc(e.message)`, which is how
`NetworkError when attempting to fetch resource` ended up
rendered in red in the middle of the catalogue. That is a stack
trace, not an interface.

It is now a proper failure state: a plain sentence, reassurance
that nothing was lost, and a **Try again** button — plus one
automatic retry after a short pause, since a cold worker or a
dropped mobile connection recovers on the second attempt and a
real outage does not.

---

## Running the migration

**1. Create the resources.**

```bash
wrangler d1 create signalstudio          # copy the database_id
wrangler r2 bucket create signalstudio-files
```

Paste the id into `wrangler.toml`.

**2. Apply the schema.**

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/schema.sql
```

**3. Export from Supabase.** Wake the project in the dashboard
first — a paused project does not resolve, which is the whole
reason you are here.

```bash
export SUPABASE_URL=https://rzhvbfkppvzynfescydf.supabase.co
export SUPABASE_KEY=<service_role key>
node backend/d1/migrate-from-supabase.mjs > backend/d1/seed.sql
```

Row counts go to stderr so you can check them against the
dashboard before importing. The shell commands for copying
storage objects into R2 are printed at the end.

**4. Import.**

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/seed.sql
```

**5. Secrets.**

```bash
wrangler pages secret put ADMIN_IDS      # your Clerk user id
wrangler pages secret put GITHUB_TOKEN   # only if the releases repo stays private
```

**6. Verify**, in this order:

```bash
curl https://eeg.studio/api/catalog/health     # {"ok":true,"items":N}
curl https://eeg.studio/api/release/latest     # the manifest
curl https://eeg.studio/api/db/posts?limit=1   # the forum
```

Then load `/community/` and `/cards/` and watch the status bar.
It should read **catalog · N items**.

**7. Keep Supabase for a fortnight**, read-only, in case a count
turns out wrong. Then delete the project — leaving it there is
how you end up debugging the old one by accident.

---

## What to watch

The free D1 tier is generous for this workload, but it is not
unlimited: reads are metered per day. If the catalogue ever grows
past that, the fix is caching at the edge — most of these
responses already carry `cache-control` — before it is a bigger
plan.

The one thing that cannot silently regress: the status bar polls
`/api/catalog/health` on every page load. If the catalogue is
down you will see it from anywhere on the site, which is not
something the old setup ever offered.
