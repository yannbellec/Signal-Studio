# Migration, from nothing to everything

Run these in order, from the repository root. Each one depends on the
one before it.

If a migration has already been applied, SQLite reports `duplicate
column` and stops without damage. Skip it and continue.

## 0. The schema, if the database is empty

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/schema.sql
```

## 1 to 7. The migrations, in order

```bash
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-002-marketplace.sql
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-003-marketplace-depth.sql
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-004-accounts.sql
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-005-community.sql
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-006-compliance.sql
wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-007-operations.sql
```

| File | Adds |
|---|---|
| `002-marketplace` | Approval flow, reviews, publishers, full entry fields |
| `003-marketplace-depth` | Installs, collections, reports, visibility, deprecation, scan results |
| `004-accounts` | API tokens, organisations, account events |
| `005-community` | Nested replies, forum FTS, bans, mentions, notification prefs, rate limits |
| `006-compliance` | Incidents |
| `007-operations` | Error log, uptime log |

## Check it worked

```bash
wrangler d1 execute signalstudio --remote --command "
  SELECT name FROM sqlite_master WHERE type='table' ORDER BY name;"
```

You should see, among others: `api_tokens`, `bans`, `catalog`,
`collections`, `error_log`, `incidents`, `installs`, `item_reports`,
`mentions`, `notify_prefs`, `orgs`, `posts_fts`, `publishers`,
`rate_limits`, `reviews`, `uptime_log`.

And that the new columns are there:

```bash
wrangler d1 execute signalstudio --remote --command "
  SELECT name FROM pragma_table_info('catalog')
  WHERE name IN ('approved','visibility','deprecated','org_slug','scan_status');"
```

Five rows means everything applied.

## If wrangler crashes on Windows

Some versions of Node crash on larger `.sql` files with
`Fatal error / unreachable code`. That is wrangler, not your database,
and nothing is written. Update and retry:

```bash
npm install -g wrangler@latest
```

## Variables and secrets

In the Cloudflare dashboard, or by command line:

```bash
# Required
wrangler pages secret put CLERK_ISSUER    --project-name signastudio
# GITHUB_REPO must read NeuraCrypt/signalstudio-releases

# Anti-spam. Without it the check is skipped and writing still works.
wrangler pages secret put TURNSTILE_SECRET --project-name signastudio

# Uptime monitoring writes its results back
wrangler pages secret put MONITOR_KEY      --project-name signastudio
```

`ADMIN_IDS` is already a secret and holds your two accounts. Do not also
put it in `wrangler.toml`: the deployment fails with "Binding name
already in use".

## Bindings

Workers & Pages -> signastudio -> Settings -> Bindings:

| Type | Variable | Points at |
|---|---|---|
| D1 | `DB` | signalstudio |
| R2 | `FILES` | signalstudio-files |

## Staging, when you want it

```bash
wrangler d1 create signalstudio-staging
wrangler r2 bucket create signalstudio-files-staging
wrangler d1 execute signalstudio-staging --remote --file=backend/d1/schema.sql
# then migrations 002 to 007, same order
```

Put the returned database id into `[env.staging]` in `wrangler.toml`.

## GitHub secrets

For the workflows: `CLOUDFLARE_API_TOKEN`, `CLOUDFLARE_ACCOUNT_ID`,
`MONITOR_KEY`. Optionally `MAIL_API_KEY` and `DIGEST_API_KEY` for
digests, which do nothing without them rather than failing.

## Before trusting the backups

```bash
./tools/backup_d1.sh export
./tools/backup_d1.sh verify backups/signalstudio-*.sql.gz
```

Watch a restore work once. That is the whole point of the section.
