# Operations

## Migration

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-007-operations.sql
```

Adds `error_log` and `uptime_log`.

## Error tracking

**Client side.** `assets/js/errors.js` catches uncaught errors, rejected
promises, and resources that fail to load. On every page.

**Worker side.** `functions/_middleware.js` wraps every handler. Anything
thrown becomes a logged error and a readable response instead of a blank
page. A handler returning 5xx is logged too.

What is deliberately **not** recorded: no IP, no account, no full user
agent, no query string. An error exists to be fixed, not to identify who
hit it. Only the browser family is kept, because "only on Safari" is
diagnostic and the full string is surprisingly identifying.

Identical errors are **counted on a fingerprint**, not duplicated. A bug
on the home page would otherwise fill the table within the hour. There is
also a cap of 8 reports per page load, a per-IP rate limit, and a list of
known noise (browser extensions, `ResizeObserver loop`, aborted fetches)
that is dropped before sending.

`/admin/` gains an **Errors** tab, sorted by occurrence count, with a
Mark fixed button.

## Analytics

**Cloudflare Web Analytics**, added to every page. No cookie, no
identifier, no cross-site profile, no Google. That is precisely why the
consent banner still does not appear: with nothing to consent to, a
banner would only train people to click without reading.

Replace `REPLACE_WITH_CF_ANALYTICS_TOKEN` with the token from the
Cloudflare dashboard. Until then the beacon loads and reports nothing.

## Uptime monitoring

`.github/workflows/uptime.yml`, every ten minutes.

**It runs from GitHub, not from Cloudflare, on purpose.** A check running
on the infrastructure it is checking reports "up" right until the moment
it stops reporting at all.

Five endpoints, and each is checked **for content, not just status**. A
page returning 200 with an empty body is down without saying so, and that
is the failure mode a naive monitor misses.

Alerting has a lifecycle: a failure opens a labelled issue, further
failures comment on it rather than opening more, and recovery closes it
with a note suggesting a status page write-up.

## Rate limiting on /api

In the middleware, before any handler touches the database.

| Rule | Limit |
|---|---|
| File upload (PUT) | 20 per 10 min |
| Writes (non-GET) | 60 per min |
| Error reports | 30 per min |
| Reads | 300 per min |

Uploads are separated because one legitimate 200 MB upload should not
count as sixty requests. Responses carry `x-ratelimit-remaining` and
`retry-after`.

**If the limiter itself fails, requests are let through.** A broken
counter must not close the site.

## Backups

Time Travel gives 30 days of point-in-time restore and is the fastest
route back from a bad migration. **It is not a backup on its own**, for
two reasons stated in the script itself: it lives in the same account as
the database it protects, and a restore nobody has run is a hope rather
than a plan.

```bash
./tools/backup_d1.sh export          # to a local file
./tools/backup_d1.sh verify FILE     # restore into a throwaway database
./tools/backup_d1.sh restore FILE    # into production, with confirmation
./tools/backup_d1.sh timetravel      # show the window
```

`verify` creates a temporary database, restores into it, prints the row
counts, and asks whether they look right. That is the step that makes it
a backup rather than a file.

`.github/workflows/backup.yml` exports weekly and **verifies the restore
monthly, automatically**. Both fail loudly: an export under ten lines is
treated as an error, and a restore producing an empty database fails the
run. An export that silently produces nothing would give the illusion of
safety for months.

Failure opens an issue, because a backup that fails quietly is worse than
none.

## Staging and previews

| Branch | Goes to | Database |
|---|---|---|
| `main` | eeg.studio | production |
| `staging` | staging.eeg.studio | staging |
| any branch | a preview URL | staging |

Previews use the **staging** database. A preview writing to the real
catalogue is not a preview, it is production with a different address.
The pull request comment says so explicitly.

Every deployment runs `check_site.py` first and **refuses to deploy a
site with dead links**, then smoke-tests what it just published by
fetching the home page and checking the content is there.

One-time setup:

```bash
wrangler d1 create signalstudio-staging
wrangler r2 bucket create signalstudio-files-staging
wrangler d1 execute signalstudio-staging --remote --file=backend/d1/schema.sql
# then every migration, in order
```

Then put the database id into `[env.staging]` in `wrangler.toml`.

## CI

`.github/workflows/ci.yml`, four jobs.

**Links and anchors** rebuilds the generated pages, runs `check_site.py`
over all 12,408 references, and **fails if a generated page was committed
stale**, which catches someone editing a generated page by hand instead
of its source.

**HTML validation** on one page per family, since generated pages share a
template and validating all 154 would be slow and redundant.

**Lighthouse budget** on five pages, with hard thresholds:

| Metric | Threshold |
|---|---|
| Performance | >= 0.90 |
| Accessibility | >= 0.95 |
| Largest contentful paint | <= 2500 ms |
| Cumulative layout shift | <= 0.05 |
| Script bytes | <= 180 KB |
| Stylesheet bytes | <= 120 KB |

The byte budgets are the ones that matter over time. Performance decays
one convenience library at a time, and a number in CI is the only thing
that notices.

**Visual regression** captures 12 pages at desktop and mobile widths and
compares to a committed baseline. Tolerance is 0.4% of pixels, because
font rendering differs between machines and a strict comparison would
fail every run for no reason.

```bash
python3 tools/visual_check.py --update   # accept the current look
```

## What still needs you

1. **The Cloudflare Analytics token**, replacing the placeholder.
2. **Repository secrets**: `CLOUDFLARE_API_TOKEN`, `CLOUDFLARE_ACCOUNT_ID`,
   `MONITOR_KEY`.
3. **Create the staging database and bucket**, then fill its id in
   `wrangler.toml`.
4. **Generate the visual baseline once** and commit it, or the first CI
   run creates it from whatever the site looks like that day.
5. **Run `backup_d1.sh verify` by hand once**, before trusting the
   automated one. The point of this whole section is not trusting a
   restore you have never watched work.
