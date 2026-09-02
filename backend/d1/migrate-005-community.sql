ALTER TABLE posts ADD COLUMN pinned INTEGER NOT NULL DEFAULT 0;
ALTER TABLE posts ADD COLUMN locked INTEGER NOT NULL DEFAULT 0;
ALTER TABLE posts ADD COLUMN resolved INTEGER NOT NULL DEFAULT 0;
ALTER TABLE posts ADD COLUMN accepted_reply_id TEXT NOT NULL DEFAULT '';
ALTER TABLE posts ADD COLUMN merged_into TEXT NOT NULL DEFAULT '';
ALTER TABLE posts ADD COLUMN category TEXT NOT NULL DEFAULT 'general';
ALTER TABLE posts ADD COLUMN edited_at TEXT;
ALTER TABLE posts ADD COLUMN last_activity TEXT;

UPDATE posts SET last_activity = created_at WHERE last_activity IS NULL;

CREATE INDEX IF NOT EXISTS posts_pinned_idx   ON posts (hidden, pinned DESC, last_activity DESC);
CREATE INDEX IF NOT EXISTS posts_resolved_idx ON posts (hidden, resolved, created_at DESC);
CREATE INDEX IF NOT EXISTS posts_category_idx ON posts (hidden, category, last_activity DESC);

ALTER TABLE replies ADD COLUMN parent_id TEXT NOT NULL DEFAULT '';
ALTER TABLE replies ADD COLUMN depth INTEGER NOT NULL DEFAULT 0;
ALTER TABLE replies ADD COLUMN accepted INTEGER NOT NULL DEFAULT 0;
ALTER TABLE replies ADD COLUMN edited_at TEXT;
ALTER TABLE replies ADD COLUMN vote_count INTEGER NOT NULL DEFAULT 0;

CREATE INDEX IF NOT EXISTS replies_parent_idx ON replies (post_id, parent_id, created_at);

CREATE VIRTUAL TABLE IF NOT EXISTS posts_fts USING fts5(
  title, body, content='posts', content_rowid='rowid'
);
INSERT INTO posts_fts(rowid, title, body) SELECT rowid, title, body FROM posts;

CREATE TRIGGER IF NOT EXISTS posts_fts_ai AFTER INSERT ON posts BEGIN
  INSERT INTO posts_fts(rowid, title, body) VALUES (new.rowid, new.title, new.body);
END;
CREATE TRIGGER IF NOT EXISTS posts_fts_ad AFTER DELETE ON posts BEGIN
  INSERT INTO posts_fts(posts_fts, rowid, title, body) VALUES ('delete', old.rowid, old.title, old.body);
END;
CREATE TRIGGER IF NOT EXISTS posts_fts_au AFTER UPDATE ON posts BEGIN
  INSERT INTO posts_fts(posts_fts, rowid, title, body) VALUES ('delete', old.rowid, old.title, old.body);
  INSERT INTO posts_fts(rowid, title, body) VALUES (new.rowid, new.title, new.body);
END;

CREATE TRIGGER IF NOT EXISTS replies_activity AFTER INSERT ON replies BEGIN
  UPDATE posts SET last_activity = datetime('now') WHERE id = new.post_id;
END;

CREATE TABLE IF NOT EXISTS bans (
  user_id    TEXT PRIMARY KEY,
  reason     TEXT NOT NULL DEFAULT '',
  by_user    TEXT NOT NULL,
  at         TEXT NOT NULL DEFAULT (datetime('now')),
  until      TEXT,
  shadow     INTEGER NOT NULL DEFAULT 0
);

CREATE TABLE IF NOT EXISTS mentions (
  id         TEXT PRIMARY KEY,
  at         TEXT NOT NULL DEFAULT (datetime('now')),
  from_user  TEXT NOT NULL,
  from_name  TEXT NOT NULL DEFAULT '',
  to_user    TEXT NOT NULL,
  post_id    TEXT NOT NULL,
  reply_id   TEXT NOT NULL DEFAULT '',
  excerpt    TEXT NOT NULL DEFAULT ''
);
CREATE INDEX IF NOT EXISTS mentions_to_idx ON mentions (to_user, at DESC);

CREATE TABLE IF NOT EXISTS reply_votes (
  reply_id  TEXT NOT NULL,
  author_id TEXT NOT NULL,
  PRIMARY KEY (reply_id, author_id)
);

CREATE TABLE IF NOT EXISTS notify_prefs (
  user_id     TEXT PRIMARY KEY,
  email       TEXT NOT NULL DEFAULT '',
  digest      TEXT NOT NULL DEFAULT 'weekly',
  on_reply    INTEGER NOT NULL DEFAULT 1,
  on_mention  INTEGER NOT NULL DEFAULT 1,
  on_review   INTEGER NOT NULL DEFAULT 1,
  unsub_token TEXT NOT NULL DEFAULT '',
  updated_at  TEXT NOT NULL DEFAULT (datetime('now'))
);

CREATE TABLE IF NOT EXISTS rate_limits (
  key      TEXT PRIMARY KEY,
  count    INTEGER NOT NULL DEFAULT 0,
  window   TEXT NOT NULL
);

ALTER TABLE notifications ADD COLUMN link TEXT NOT NULL DEFAULT '';
