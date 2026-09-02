ALTER TABLE catalog ADD COLUMN visibility TEXT NOT NULL DEFAULT 'public';
ALTER TABLE catalog ADD COLUMN deprecated INTEGER NOT NULL DEFAULT 0;
ALTER TABLE catalog ADD COLUMN deprecated_note TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN superseded_by TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN max_app TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN signature TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN signature_key TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN scan_status TEXT NOT NULL DEFAULT 'pending';
ALTER TABLE catalog ADD COLUMN scan_report TEXT NOT NULL DEFAULT '{}';
ALTER TABLE catalog ADD COLUMN scan_at TEXT;
ALTER TABLE catalog ADD COLUMN report_count INTEGER NOT NULL DEFAULT 0;

CREATE INDEX IF NOT EXISTS catalog_visibility_idx ON catalog (visibility, approved, kind);
CREATE INDEX IF NOT EXISTS catalog_rating_idx ON catalog (approved, rating_count DESC);
CREATE INDEX IF NOT EXISTS catalog_name_idx ON catalog (approved, name COLLATE NOCASE);

CREATE TABLE IF NOT EXISTS installs (
  id         TEXT PRIMARY KEY,
  item_id    TEXT NOT NULL,
  slug       TEXT NOT NULL DEFAULT '',
  kind       TEXT NOT NULL DEFAULT '',
  user_id    TEXT NOT NULL,
  version    TEXT NOT NULL DEFAULT '',
  at         TEXT NOT NULL DEFAULT (datetime('now'))
);
CREATE UNIQUE INDEX IF NOT EXISTS installs_unique ON installs (item_id, user_id);
CREATE INDEX IF NOT EXISTS installs_user_idx ON installs (user_id, at DESC);
CREATE INDEX IF NOT EXISTS installs_slug_idx ON installs (slug, user_id);

ALTER TABLE reviews ADD COLUMN verified INTEGER NOT NULL DEFAULT 0;
ALTER TABLE reviews ADD COLUMN app_version TEXT NOT NULL DEFAULT '';
ALTER TABLE reviews ADD COLUMN helpful INTEGER NOT NULL DEFAULT 0;

CREATE TABLE IF NOT EXISTS collections (
  id          TEXT PRIMARY KEY,
  slug        TEXT UNIQUE NOT NULL,
  title       TEXT NOT NULL,
  subtitle    TEXT NOT NULL DEFAULT '',
  body        TEXT NOT NULL DEFAULT '',
  position    INTEGER NOT NULL DEFAULT 100,
  published   INTEGER NOT NULL DEFAULT 1,
  created_at  TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS collection_items (
  collection_id TEXT NOT NULL,
  item_id       TEXT NOT NULL,
  position      INTEGER NOT NULL DEFAULT 100,
  note          TEXT NOT NULL DEFAULT '',
  PRIMARY KEY (collection_id, item_id)
);
CREATE INDEX IF NOT EXISTS collection_items_idx ON collection_items (collection_id, position);

CREATE TABLE IF NOT EXISTS item_reports (
  id          TEXT PRIMARY KEY,
  created_at  TEXT NOT NULL DEFAULT (datetime('now')),
  item_id     TEXT NOT NULL,
  reporter_id TEXT NOT NULL,
  reason      TEXT NOT NULL,
  detail      TEXT NOT NULL DEFAULT '',
  state       TEXT NOT NULL DEFAULT 'open',
  resolved_by TEXT NOT NULL DEFAULT '',
  resolved_at TEXT,
  resolution  TEXT NOT NULL DEFAULT ''
);
CREATE INDEX IF NOT EXISTS item_reports_open_idx ON item_reports (state, created_at DESC);
CREATE INDEX IF NOT EXISTS item_reports_item_idx ON item_reports (item_id);

CREATE TRIGGER IF NOT EXISTS item_reports_ai AFTER INSERT ON item_reports BEGIN
  UPDATE catalog SET report_count = report_count + 1 WHERE id = new.item_id;
END;

ALTER TABLE publishers ADD COLUMN verified_note TEXT NOT NULL DEFAULT '';
ALTER TABLE publishers ADD COLUMN github TEXT NOT NULL DEFAULT '';

INSERT OR IGNORE INTO collections (id, slug, title, subtitle, position) VALUES
 ('col-ccep', 'getting-started-ccep', 'Getting started with CCEP', 'Everything needed to go from a stimulation recording to a connectivity result.', 10),
 ('col-ieeg', 'ieeg-preprocessing', 'iEEG preprocessing', 'Re-referencing, artefact removal and filtering for intracranial recordings.', 20),
 ('col-sources', 'data-sources', 'Data sources', 'Extensions that bring external archives into the application.', 30);
