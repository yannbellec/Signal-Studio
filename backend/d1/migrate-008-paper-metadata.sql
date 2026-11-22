-- Papers (2026-11-22): citation and step list of a reproduced paper.
-- JSON object, read by /papers/ and by the app's Papers tab.
ALTER TABLE catalog ADD COLUMN metadata TEXT NOT NULL DEFAULT '{}';
