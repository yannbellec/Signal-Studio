-- ============================================================
-- migrate-010-cloud.sql: Signal Studio Cloud
--
-- Paid cloud machines that run Signal Studio for a user, billed
-- per minute from prepaid credits.
--
--   cloud_machine_types  what can be rented, its cost and its price
--   cloud_accounts       one row per user who opened the Cloud page
--   cloud_ledger         every credit movement, in cents. Rows are
--                        only ever added. The balance is the sum.
--   cloud_sessions       one rented machine, from start to stop
--   cloud_jobs           a workflow sent from the desktop app to run
--                        on a cloud machine without a screen
--   cloud_files          the files a user keeps in cloud storage
--   cloud_link_codes     one-time codes that link the desktop app
--   cloud_events         webhook events already handled (idempotency)
--   cloud_price_checks   provider prices read by the daily check
--
-- The API also creates these tables on first use, so a deploy
-- works before this file is applied. Apply with:
--   wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-010-cloud.sql
-- ============================================================

CREATE TABLE IF NOT EXISTS cloud_machine_types (
  id              TEXT PRIMARY KEY,          -- cpu, gpu-standard, gpu-pro ...
  label           TEXT NOT NULL,
  kind            TEXT NOT NULL,             -- cpu | gpu
  gpu_type_id     TEXT NOT NULL DEFAULT '',  -- provider GPU id, empty for cpu
  cpu_flavor      TEXT NOT NULL DEFAULT '',  -- provider CPU flavour, empty for gpu
  vcpu            INTEGER NOT NULL DEFAULT 0,
  ram_gb          INTEGER NOT NULL DEFAULT 0,
  vram_gb         INTEGER NOT NULL DEFAULT 0,
  cost_usd_h      REAL NOT NULL,             -- what the provider charges us
  price_cents_h   INTEGER NOT NULL,          -- what the user pays, EUR cents per hour
  image           TEXT NOT NULL DEFAULT 'cpu', -- cpu | gpu: which Docker image
  enabled         INTEGER NOT NULL DEFAULT 1,
  sort            INTEGER NOT NULL DEFAULT 0,
  note            TEXT NOT NULL DEFAULT '',
  updated_at      TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS cloud_accounts (
  user_id                  TEXT PRIMARY KEY,
  email                    TEXT NOT NULL DEFAULT '',
  billing_customer_id      TEXT NOT NULL DEFAULT '',
  card_verified            INTEGER NOT NULL DEFAULT 0,
  trial_granted            INTEGER NOT NULL DEFAULT 0,
  blocked                  INTEGER NOT NULL DEFAULT 0,
  blocked_reason           TEXT NOT NULL DEFAULT '',
  region                   TEXT NOT NULL DEFAULT 'eu',
  idle_minutes             INTEGER NOT NULL DEFAULT 30,
  auto_recharge_below      INTEGER NOT NULL DEFAULT 0,   -- cents, 0 = off
  auto_recharge_pack       TEXT NOT NULL DEFAULT '',
  plan                     TEXT NOT NULL DEFAULT '',     -- '' | plus
  plan_subscription_id     TEXT NOT NULL DEFAULT '',
  plan_until               TEXT,
  storage_mcents           INTEGER NOT NULL DEFAULT 0,   -- storage owed, thousandths of a cent
  storage_billed_day       TEXT NOT NULL DEFAULT '',     -- last day storage was counted
  created_at               TEXT NOT NULL DEFAULT (datetime('now')),
  updated_at               TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS cloud_ledger (
  id          TEXT PRIMARY KEY,
  user_id     TEXT NOT NULL,
  amount      INTEGER NOT NULL,             -- cents, + adds credit, - spends it
  kind        TEXT NOT NULL,                -- purchase | usage | storage | refund | gift | correction | plan
  ref         TEXT NOT NULL,                -- what caused it, unique per kind
  note        TEXT NOT NULL DEFAULT '',
  expires_at  TEXT,                         -- credits bought expire after 12 months
  created_at  TEXT NOT NULL DEFAULT (datetime('now'))
);
CREATE UNIQUE INDEX IF NOT EXISTS cloud_ledger_ref ON cloud_ledger (kind, ref);
CREATE INDEX IF NOT EXISTS cloud_ledger_user ON cloud_ledger (user_id, created_at DESC);

CREATE TABLE IF NOT EXISTS cloud_sessions (
  id                 TEXT PRIMARY KEY,
  user_id            TEXT NOT NULL,
  machine_type       TEXT NOT NULL,
  region             TEXT NOT NULL DEFAULT 'eu',
  mode               TEXT NOT NULL DEFAULT 'desktop',   -- desktop | browser | job
  state              TEXT NOT NULL DEFAULT 'starting',  -- starting | running | stopping | stopped | failed
  pod_id             TEXT NOT NULL DEFAULT '',
  agent_hash         TEXT NOT NULL DEFAULT '',
  connect_secret     TEXT NOT NULL DEFAULT '',
  price_cents_h      INTEGER NOT NULL,
  cost_usd_h         REAL NOT NULL,
  wait_for           TEXT NOT NULL DEFAULT '',          -- session that must save first (switch)
  replaced_by        TEXT NOT NULL DEFAULT '',
  busy               INTEGER NOT NULL DEFAULT 0,
  idle_seconds       INTEGER NOT NULL DEFAULT 0,
  created_at         TEXT NOT NULL DEFAULT (datetime('now')),
  ready_at           TEXT,
  last_heartbeat_at  TEXT,
  last_activity_at   TEXT,
  billed_until       TEXT,
  billed_cents       INTEGER NOT NULL DEFAULT 0,
  stop_requested_at  TEXT,
  stopped_at         TEXT,
  stop_reason        TEXT NOT NULL DEFAULT '',
  error              TEXT NOT NULL DEFAULT ''
);
CREATE INDEX IF NOT EXISTS cloud_sessions_user ON cloud_sessions (user_id, created_at DESC);
CREATE INDEX IF NOT EXISTS cloud_sessions_state ON cloud_sessions (state);

CREATE TABLE IF NOT EXISTS cloud_jobs (
  id            TEXT PRIMARY KEY,
  user_id       TEXT NOT NULL,
  session_id    TEXT NOT NULL DEFAULT '',
  machine_type  TEXT NOT NULL DEFAULT '',
  name          TEXT NOT NULL DEFAULT '',
  state         TEXT NOT NULL DEFAULT 'uploading',  -- uploading | queued | running | done | failed | cancelled
  spec          TEXT NOT NULL DEFAULT '{}',         -- graph and inputs, JSON
  progress      REAL NOT NULL DEFAULT 0,
  log           TEXT NOT NULL DEFAULT '',
  result_path   TEXT NOT NULL DEFAULT '',
  error         TEXT NOT NULL DEFAULT '',
  created_at    TEXT NOT NULL DEFAULT (datetime('now')),
  queued_at     TEXT,
  started_at    TEXT,
  finished_at   TEXT
);
CREATE INDEX IF NOT EXISTS cloud_jobs_user ON cloud_jobs (user_id, created_at DESC);
CREATE INDEX IF NOT EXISTS cloud_jobs_state ON cloud_jobs (state, queued_at);

CREATE TABLE IF NOT EXISTS cloud_files (
  user_id     TEXT NOT NULL,
  path        TEXT NOT NULL,
  size        INTEGER NOT NULL DEFAULT 0,
  updated_at  TEXT NOT NULL DEFAULT (datetime('now')),
  PRIMARY KEY (user_id, path)
);

CREATE TABLE IF NOT EXISTS cloud_link_codes (
  code_hash   TEXT PRIMARY KEY,
  user_id     TEXT NOT NULL,
  challenge   TEXT NOT NULL,
  created_at  TEXT NOT NULL DEFAULT (datetime('now')),
  used        INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS cloud_events (
  id          TEXT PRIMARY KEY,
  provider    TEXT NOT NULL,
  type        TEXT NOT NULL DEFAULT '',
  received_at TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS cloud_price_checks (
  machine_type  TEXT NOT NULL,
  cost_usd_h    REAL NOT NULL,
  available     INTEGER NOT NULL DEFAULT 1,
  checked_at    TEXT NOT NULL DEFAULT (datetime('now'))
);
