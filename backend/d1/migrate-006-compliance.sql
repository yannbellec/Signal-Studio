CREATE TABLE IF NOT EXISTS incidents (
  id         TEXT PRIMARY KEY,
  title      TEXT NOT NULL,
  severity   TEXT NOT NULL DEFAULT 'minor',
  component  TEXT NOT NULL DEFAULT 'site',
  started_at TEXT NOT NULL,
  ended_at   TEXT,
  summary    TEXT NOT NULL DEFAULT '',
  cause      TEXT NOT NULL DEFAULT '',
  fix        TEXT NOT NULL DEFAULT '',
  state      TEXT NOT NULL DEFAULT 'open'
);
CREATE INDEX IF NOT EXISTS incidents_time_idx ON incidents (started_at DESC);

INSERT OR IGNORE INTO incidents
  (id, title, severity, component, started_at, ended_at, summary, cause, fix, state)
VALUES
 ('inc-2026-08-supabase',
  'Catalogue and forum unreachable, repeatedly',
  'outage', 'database',
  '2026-08-01T00:00:00Z', '2026-09-01T00:00:00Z',
  'Over several weeks the catalogue and the forum became unreachable every few days. The desktop application reported getaddrinfo failures; the site reported a network error.',
  'The backend ran on a free-tier Supabase project, which is paused after roughly a week without enough database activity. A paused project stops resolving in DNS, so the failure looked like a network fault rather than a suspended service.',
  'Migrated to Cloudflare D1 and R2 behind our own domain. Neither has a paused state, and there is no third-party subdomain in the DNS path.',
  'resolved');
