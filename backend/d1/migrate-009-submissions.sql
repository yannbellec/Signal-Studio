-- ============================================================
-- migrate-009-submissions.sql: the publishing pipeline
--
-- A submission is the private, editable side of a publication:
-- a draft saved on the server, step by step, that goes through
-- automated checks, then human review, and only then becomes (or
-- updates) a row of `catalog`. The catalogue row is the public
-- side; the submission keeps the history of how it got there.
--
-- States:
--   draft              being written, only the author sees it
--   in_review          submitted, checks passed, waiting for a moderator
--   changes_requested  a moderator asked for changes; editable again
--   rejected           refused; can be revised and sent again
--   withdrawn          the author pulled it back; editable again
--   approved           live in the marketplace; closed (a later
--                      change is a new version, a new submission)
--
-- The API also creates these tables on first use, so a deploy
-- works before this file is applied. Apply with:
--   wrangler d1 execute signalstudio --remote --file=backend/d1/migrate-009-submissions.sql
-- ============================================================

CREATE TABLE IF NOT EXISTS submissions (
  id           TEXT PRIMARY KEY,
  author_id    TEXT NOT NULL,
  author_name  TEXT NOT NULL DEFAULT '',
  kind         TEXT NOT NULL DEFAULT '',
  mode         TEXT NOT NULL DEFAULT 'new',      -- new | version
  base_item_id TEXT NOT NULL DEFAULT '',         -- the entry a new version extends
  item_id      TEXT NOT NULL DEFAULT '',         -- the catalogue row it created
  state        TEXT NOT NULL DEFAULT 'draft',
  step         TEXT NOT NULL DEFAULT 'type',
  data         TEXT NOT NULL DEFAULT '{}',       -- every field of the form, JSON
  checks       TEXT NOT NULL DEFAULT '[]',       -- last automated check report, JSON
  review_note  TEXT NOT NULL DEFAULT '',
  created_at   TEXT NOT NULL DEFAULT (datetime('now')),
  updated_at   TEXT NOT NULL DEFAULT (datetime('now')),
  submitted_at TEXT,
  decided_at   TEXT
);
CREATE INDEX IF NOT EXISTS submissions_author_idx ON submissions (author_id, updated_at DESC);
CREATE INDEX IF NOT EXISTS submissions_state_idx  ON submissions (state, submitted_at DESC);
CREATE INDEX IF NOT EXISTS submissions_item_idx   ON submissions (item_id);

-- The timeline of a submission: what happened, who did it, and
-- the messages between the author and the moderators.
CREATE TABLE IF NOT EXISTS submission_events (
  id            INTEGER PRIMARY KEY AUTOINCREMENT,
  submission_id TEXT NOT NULL,
  at            TEXT NOT NULL DEFAULT (datetime('now')),
  actor_id      TEXT NOT NULL DEFAULT '',
  actor_name    TEXT NOT NULL DEFAULT '',
  actor_role    TEXT NOT NULL DEFAULT 'author',  -- author | moderator | system
  kind          TEXT NOT NULL,                   -- created | submitted | checks | approved | rejected |
                                                 -- changes_requested | withdrawn | message
  note          TEXT NOT NULL DEFAULT ''
);
CREATE INDEX IF NOT EXISTS submission_events_idx ON submission_events (submission_id, at);
