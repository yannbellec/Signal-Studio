CREATE TABLE IF NOT EXISTS error_log (
  id         TEXT PRIMARY KEY,
  at         TEXT NOT NULL DEFAULT (datetime('now')),
  side       TEXT NOT NULL DEFAULT 'client',
  kind       TEXT NOT NULL DEFAULT 'error',
  message    TEXT NOT NULL,
  stack      TEXT NOT NULL DEFAULT '',
  page       TEXT NOT NULL DEFAULT '',
  release    TEXT NOT NULL DEFAULT '',
  ua_family  TEXT NOT NULL DEFAULT '',
  colo       TEXT NOT NULL DEFAULT '',
  fingerprint TEXT NOT NULL DEFAULT '',
  count      INTEGER NOT NULL DEFAULT 1,
  first_seen TEXT NOT NULL DEFAULT (datetime('now')),
  resolved   INTEGER NOT NULL DEFAULT 0
);
CREATE UNIQUE INDEX IF NOT EXISTS error_fp ON error_log (fingerprint);
CREATE INDEX IF NOT EXISTS error_recent ON error_log (resolved, at DESC);
CREATE INDEX IF NOT EXISTS error_count  ON error_log (resolved, count DESC);

CREATE TABLE IF NOT EXISTS uptime_log (
  id      TEXT PRIMARY KEY,
  at      TEXT NOT NULL DEFAULT (datetime('now')),
  overall TEXT NOT NULL,
  ms      INTEGER NOT NULL DEFAULT 0,
  detail  TEXT NOT NULL DEFAULT '{}'
);
CREATE INDEX IF NOT EXISTS uptime_time ON uptime_log (at DESC);
