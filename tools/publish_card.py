#!/usr/bin/env python3
"""Put Signal Studio cards on the site: zip in R2, row in the D1 catalog (kind 'card', approved).

Used for cards made by the Signal Studio team (for example the AI cards: Claude, ChatGPT,
Gemini, Ollama). A card from someone else goes through /publish/ and moderation.

    python tools/publish_card.py CARD_DIR [CARD_DIR ...] --local [--persist-to DIR]
    python tools/publish_card.py CARD_DIR [CARD_DIR ...] --remote [--min-app 0.9.0]

CARD_DIR is a card folder of the app repository (it holds card.json), for example
signalstudio/Resources/cards/signalstudio/ai_claude. The zip holds the folder's files at its
root, which is what the app's market installer expects.

--local writes to the local wrangler state (for `wrangler pages dev`).
--remote writes to production (eeg.studio). Nothing is sent unless --remote is given.
"""
from __future__ import annotations

import argparse
import hashlib
import io
import json
import pathlib
import subprocess
import sys
import tempfile
import uuid
import zipfile

BUCKET = "signalstudio-files"
DATABASE = "signalstudio"
OWNER_ID = "signalstudio-team"
OWNER_NAME = "Signal Studio"

CATEGORY_NAMES = {
    "assistant": "AI assistants",
}


def sql_str(v: str) -> str:
    return "'" + str(v).replace("'", "''") + "'"


def run(cmd: list[str]) -> None:
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, check=True, shell=(sys.platform == "win32"))


def zip_card(folder: pathlib.Path) -> bytes:
    """Deterministic zip (sorted names, fixed dates) so the same card gives the same SHA-256."""
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w", zipfile.ZIP_DEFLATED) as zf:
        for path in sorted(p for p in folder.rglob("*") if p.is_file()):
            rel = path.relative_to(folder).as_posix()
            if "__pycache__" in rel or rel.endswith(".pyc"):
                continue
            info = zipfile.ZipInfo(rel, date_time=(2026, 1, 1, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            zf.writestr(info, path.read_bytes())
    return buf.getvalue()


def publish_one(folder: pathlib.Path, flag: list[str], persist: list[str], min_app: str,
                icon_dir: pathlib.Path | None = None) -> None:
    manifest = json.loads((folder / "card.json").read_text(encoding="utf-8"))
    card_id = manifest["id"]                      # signalstudio.ai_claude
    slug = card_id.split(".", 1)[-1].replace("_", "-")  # ai-claude
    version = str(manifest.get("version") or "1.0.0")
    name = manifest.get("display_name") or slug
    description = manifest.get("description") or ""
    category = manifest.get("category") or ""
    raw = zip_card(folder)
    sha = hashlib.sha256(raw).hexdigest()
    file_name = f"{folder.name}-{version}.zip"
    key = f"cards/{slug}/{version}/{file_name}"

    with tempfile.NamedTemporaryFile(suffix=".zip", delete=False) as f:
        f.write(raw)
        zip_path = f.name
    run(["npx", "wrangler", "r2", "object", "put", f"{BUCKET}/{key}", f"--file={zip_path}",
         "--content-type=application/zip", *flag, *persist])

    icon_key = ""
    if icon_dir is not None:
        for ext, ctype in ((".webp", "image/webp"), (".png", "image/png"), (".svg", "image/svg+xml")):
            icon = icon_dir / (slug + ext)
            if icon.is_file():
                icon_key = f"cards/{slug}/{version}/icon-{slug}{ext}"
                run(["npx", "wrangler", "r2", "object", "put", f"{BUCKET}/{icon_key}", f"--file={icon}",
                     f"--content-type={ctype}", *flag, *persist])
                break

    tags = json.dumps(["ai", "assistant", "chat"] if category == "assistant" else [category])
    categories = json.dumps([CATEGORY_NAMES.get(category, category or "Card")])
    row_id = str(uuid.uuid4())
    sql = (
        "DELETE FROM catalog WHERE kind = 'card' AND slug = " + sql_str(slug)
        + " AND version = " + sql_str(version) + ";\n"
        "INSERT INTO catalog (id, kind, slug, version, name, summary, description, tags, author_id, "
        "author_name, storage_path, file_name, file_size, sha256, display_name, publisher, unique_id, "
        "categories, license, min_app, icon_path, visibility, scan_status, approved, submitted_at) VALUES ("
        + ", ".join([
            sql_str(row_id), "'card'", sql_str(slug), sql_str(version), sql_str(name),
            sql_str(description[:400]), sql_str(description), sql_str(tags), sql_str(OWNER_ID),
            sql_str(OWNER_NAME), sql_str(key), sql_str(file_name), str(len(raw)), sql_str(sha),
            sql_str(OWNER_NAME), "'signal-studio'", sql_str(card_id), sql_str(categories),
            "''", sql_str(min_app), sql_str(icon_key), "'public'", "'clean'", "1", "datetime('now')",
        ])
        + ");\n"
    )
    with tempfile.NamedTemporaryFile("w", suffix=".sql", delete=False, encoding="utf-8") as f:
        f.write(sql)
        sql_path = f.name
    run(["npx", "wrangler", "d1", "execute", DATABASE, *flag, *persist, f"--file={sql_path}"])
    print(f"published {card_id} {version} -> {key} ({len(raw)} bytes, sha256 {sha[:12]})")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("cards", nargs="+", help="card folders (each holds card.json)")
    where = ap.add_mutually_exclusive_group(required=True)
    where.add_argument("--local", action="store_true")
    where.add_argument("--remote", action="store_true")
    ap.add_argument("--persist-to", default="")
    ap.add_argument("--min-app", default="", help="lowest app version that runs these cards")
    ap.add_argument("--icon-dir", default="", help="folder with <slug>.webp/.png/.svg icons (slug: ai-claude...)")
    args = ap.parse_args()

    flag = ["--local"] if args.local else ["--remote"]
    persist = ["--persist-to", args.persist_to] if args.local and args.persist_to else []
    for c in args.cards:
        folder = pathlib.Path(c)
        if not (folder / "card.json").is_file():
            print(f"no card.json in {folder}", file=sys.stderr)
            return 1
        publish_one(folder, flag, persist, args.min_app, pathlib.Path(args.icon_dir) if args.icon_dir else None)
    return 0


if __name__ == "__main__":
    sys.exit(main())
