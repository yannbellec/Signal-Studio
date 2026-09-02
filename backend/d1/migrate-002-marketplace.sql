-- ============================================================
-- Migration 002 — marketplace complet (corrigee)
--
-- SQLite refuse ADD COLUMN ... DEFAULT (datetime('now')) : une
-- valeur par defaut doit etre constante. submitted_at est donc
-- ajoutee sans defaut, puis remplie par un UPDATE.
--
--   wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-002-marketplace.sql
-- ============================================================

ALTER TABLE catalog ADD COLUMN icon_path    TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN display_name TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN publisher    TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN unique_id    TEXT NOT NULL DEFAULT '';

ALTER TABLE catalog ADD COLUMN readme       TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN changelog    TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN screenshots  TEXT NOT NULL DEFAULT '[]';
ALTER TABLE catalog ADD COLUMN categories   TEXT NOT NULL DEFAULT '[]';

ALTER TABLE catalog ADD COLUMN repo_url     TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN homepage     TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN issues_url   TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN license      TEXT NOT NULL DEFAULT '';

ALTER TABLE catalog ADD COLUMN min_app      TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN platforms    TEXT NOT NULL DEFAULT '[]';
ALTER TABLE catalog ADD COLUMN dependencies TEXT NOT NULL DEFAULT '[]';

ALTER TABLE catalog ADD COLUMN approved     INTEGER NOT NULL DEFAULT 0;
ALTER TABLE catalog ADD COLUMN review_note  TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN reviewed_by  TEXT NOT NULL DEFAULT '';
ALTER TABLE catalog ADD COLUMN reviewed_at  TEXT;

-- submitted_at : pas de defaut fonction. Colonne nullable, puis remplie.
ALTER TABLE catalog ADD COLUMN submitted_at TEXT;
UPDATE catalog SET submitted_at = COALESCE(created_at, datetime('now')) WHERE submitted_at IS NULL;

-- Les entrees deja presentes etaient publiques avant ce circuit :
-- on les approuve d'office.
UPDATE catalog SET approved = 1 WHERE approved = 0;

ALTER TABLE catalog ADD COLUMN rating_sum   INTEGER NOT NULL DEFAULT 0;
ALTER TABLE catalog ADD COLUMN rating_count INTEGER NOT NULL DEFAULT 0;

CREATE TABLE IF NOT EXISTS reviews (
  id          TEXT PRIMARY KEY,
  created_at  TEXT NOT NULL DEFAULT (datetime('now')),
  item_id     TEXT NOT NULL REFERENCES catalog(id) ON DELETE CASCADE,
  author_id   TEXT NOT NULL,
  author_name TEXT NOT NULL DEFAULT 'Anonymous',
  rating      INTEGER NOT NULL,
  body        TEXT NOT NULL DEFAULT '',
  hidden      INTEGER NOT NULL DEFAULT 0,
  UNIQUE (item_id, author_id)
);
CREATE INDEX IF NOT EXISTS reviews_item_idx ON reviews (item_id, hidden, created_at DESC);

CREATE TRIGGER IF NOT EXISTS reviews_ai AFTER INSERT ON reviews BEGIN
  UPDATE catalog SET rating_sum = rating_sum + new.rating,
                     rating_count = rating_count + 1 WHERE id = new.item_id;
END;
CREATE TRIGGER IF NOT EXISTS reviews_ad AFTER DELETE ON reviews BEGIN
  UPDATE catalog SET rating_sum = MAX(0, rating_sum - old.rating),
                     rating_count = MAX(0, rating_count - 1) WHERE id = old.item_id;
END;
CREATE TRIGGER IF NOT EXISTS reviews_au AFTER UPDATE OF rating ON reviews BEGIN
  UPDATE catalog SET rating_sum = rating_sum - old.rating + new.rating WHERE id = new.item_id;
END;

CREATE TABLE IF NOT EXISTS publishers (
  id           TEXT PRIMARY KEY,
  slug         TEXT UNIQUE NOT NULL,
  display_name TEXT NOT NULL,
  bio          TEXT NOT NULL DEFAULT '',
  affiliation  TEXT NOT NULL DEFAULT '',
  website      TEXT NOT NULL DEFAULT '',
  orcid        TEXT NOT NULL DEFAULT '',
  avatar       TEXT NOT NULL DEFAULT '',
  verified     INTEGER NOT NULL DEFAULT 0,
  created_at   TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE INDEX IF NOT EXISTS catalog_approved_idx ON catalog (approved, kind, downloads DESC);
CREATE INDEX IF NOT EXISTS catalog_pending_idx  ON catalog (approved, submitted_at DESC);
