ALTER TABLE publishers ADD COLUMN org_id TEXT NOT NULL DEFAULT '';
ALTER TABLE publishers ADD COLUMN pronouns TEXT NOT NULL DEFAULT '';
ALTER TABLE publishers ADD COLUMN location TEXT NOT NULL DEFAULT '';
ALTER TABLE publishers ADD COLUMN updated_at TEXT;

CREATE TABLE IF NOT EXISTS api_tokens (
  id          TEXT PRIMARY KEY,
  user_id     TEXT NOT NULL,
  name        TEXT NOT NULL,
  prefix      TEXT NOT NULL,
  hash        TEXT NOT NULL,
  scopes      TEXT NOT NULL DEFAULT '["publish"]',
  created_at  TEXT NOT NULL DEFAULT (datetime('now')),
  last_used   TEXT,
  last_ip     TEXT NOT NULL DEFAULT '',
  expires_at  TEXT,
  revoked     INTEGER NOT NULL DEFAULT 0
);
CREATE UNIQUE INDEX IF NOT EXISTS api_tokens_hash ON api_tokens (hash);
CREATE INDEX IF NOT EXISTS api_tokens_user ON api_tokens (user_id, revoked, created_at DESC);

CREATE TABLE IF NOT EXISTS orgs (
  id           TEXT PRIMARY KEY,
  slug         TEXT UNIQUE NOT NULL,
  name         TEXT NOT NULL,
  bio          TEXT NOT NULL DEFAULT '',
  website      TEXT NOT NULL DEFAULT '',
  avatar       TEXT NOT NULL DEFAULT '',
  ror          TEXT NOT NULL DEFAULT '',
  verified     INTEGER NOT NULL DEFAULT 0,
  created_by   TEXT NOT NULL,
  created_at   TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS org_members (
  org_id    TEXT NOT NULL,
  user_id   TEXT NOT NULL,
  role      TEXT NOT NULL DEFAULT 'member',
  name      TEXT NOT NULL DEFAULT '',
  added_at  TEXT NOT NULL DEFAULT (datetime('now')),
  PRIMARY KEY (org_id, user_id)
);
CREATE INDEX IF NOT EXISTS org_members_user ON org_members (user_id);

CREATE TABLE IF NOT EXISTS org_invites (
  id         TEXT PRIMARY KEY,
  org_id     TEXT NOT NULL,
  email      TEXT NOT NULL,
  role       TEXT NOT NULL DEFAULT 'member',
  invited_by TEXT NOT NULL,
  created_at TEXT NOT NULL DEFAULT (datetime('now')),
  accepted   INTEGER NOT NULL DEFAULT 0
);
CREATE INDEX IF NOT EXISTS org_invites_email ON org_invites (email, accepted);

ALTER TABLE catalog ADD COLUMN org_slug TEXT NOT NULL DEFAULT '';
CREATE INDEX IF NOT EXISTS catalog_org_idx ON catalog (org_slug, approved);

CREATE TABLE IF NOT EXISTS account_events (
  id        TEXT PRIMARY KEY,
  user_id   TEXT NOT NULL,
  kind      TEXT NOT NULL,
  at        TEXT NOT NULL DEFAULT (datetime('now')),
  detail    TEXT NOT NULL DEFAULT ''
);
CREATE INDEX IF NOT EXISTS account_events_user ON account_events (user_id, at DESC);
