#!/usr/bin/env python3
"""Put one .sspaper on the site: file in R2, row in the D1 catalog (kind 'paper', approved).

Used for papers made by the Signal Studio team (the example papers). A paper from
someone else goes through /publish/ and moderation like any other item.

    python tools/publish_paper.py path/to/paper.sspaper --local  [--persist-to DIR]
    python tools/publish_paper.py path/to/paper.sspaper --remote

--local writes to the local wrangler state (for `wrangler pages dev`).
--remote writes to production (eeg.studio). Nothing is sent unless --remote is given.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import pathlib
import subprocess
import sys
import tempfile
import uuid

BUCKET = "signalstudio-files"
DATABASE = "signalstudio"
OWNER_ID = "signalstudio-team"
OWNER_NAME = "Signal Studio"


def sql_str(v: str) -> str:
    return "'" + str(v).replace("'", "''") + "'"


def run(cmd: list[str]) -> None:
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, check=True, shell=(sys.platform == "win32"))


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("paper")
    where = ap.add_mutually_exclusive_group(required=True)
    where.add_argument("--local", action="store_true")
    where.add_argument("--remote", action="store_true")
    ap.add_argument("--persist-to", default="")
    args = ap.parse_args()

    path = pathlib.Path(args.paper)
    raw = path.read_bytes()
    doc = json.loads(raw.decode("utf-8"))
    if doc.get("format") != "signal-studio.paper":
        print("not a .sspaper file", file=sys.stderr)
        return 1

    slug = doc["slug"]
    version = str(doc.get("version_label") or "1.0.0")
    paper = doc.get("paper") or {}
    meta = {
        "paper": paper,
        "dataset": doc.get("dataset") or {},
        "summary": doc.get("summary") or "",
        "steps": doc.get("steps") or [],
    }
    sha = hashlib.sha256(raw).hexdigest()
    key = f"papers/{slug}/{version}/{path.name}"
    tags = json.dumps(["paper", paper.get("topic", "")][: 2 if paper.get("topic") else 1])

    flag = ["--local"] if args.local else ["--remote"]
    persist = ["--persist-to", args.persist_to] if args.local and args.persist_to else []

    run(["npx", "wrangler", "r2", "object", "put", f"{BUCKET}/{key}", f"--file={path}",
         "--content-type=application/json", *flag, *persist])

    row_id = str(uuid.uuid4())
    sql = (
        "DELETE FROM catalog WHERE kind = 'paper' AND slug = " + sql_str(slug)
        + " AND version = " + sql_str(version) + ";\n"
        "INSERT INTO catalog (id, kind, slug, version, name, summary, description, tags, author_id, "
        "author_name, storage_path, file_name, file_size, sha256, display_name, publisher, unique_id, "
        "categories, repo_url, homepage, license, visibility, scan_status, metadata, approved, submitted_at) VALUES ("
        + ", ".join([
            sql_str(row_id), "'paper'", sql_str(slug), sql_str(version),
            sql_str(paper.get("short_title") or paper.get("title") or slug),
            sql_str((doc.get("summary") or "")[:400]),
            sql_str(doc.get("summary") or ""),
            sql_str(tags), sql_str(OWNER_ID), sql_str(OWNER_NAME), sql_str(key), sql_str(path.name),
            str(len(raw)), sql_str(sha), sql_str(OWNER_NAME), "'signal-studio'",
            sql_str("signal-studio." + slug), sql_str(json.dumps([paper.get("topic") or "Paper"])),
            sql_str(paper.get("code_url") or ""), sql_str(paper.get("url") or ""), "'CC-BY-4.0'",
            "'public'", "'clean'", sql_str(json.dumps(meta, ensure_ascii=False)), "1", "datetime('now')",
        ])
        + ");\n"
    )
    with tempfile.NamedTemporaryFile("w", suffix=".sql", delete=False, encoding="utf-8") as f:
        f.write(sql)
        sql_path = f.name
    run(["npx", "wrangler", "d1", "execute", DATABASE, *flag, *persist, f"--file={sql_path}"])
    print(f"published {slug} {version} -> {key} ({len(raw)} bytes, sha256 {sha[:12]})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
