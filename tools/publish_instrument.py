#!/usr/bin/env python3
"""Put official Signal Studio instruments on the site: package in R2, row in the D1 catalog
(kind 'instrument', approved, public).

    python tools/publish_instrument.py PACK.ssinstrument [PACK ...] --local [--persist-to DIR]
    python tools/publish_instrument.py PACK.ssinstrument [PACK ...] --remote [--min-app 0.9.1]

PACK is a signed instrument package made by the app repository's tools/pack_instrument.py. It is
uploaded unchanged (its signature covers every file inside), at
    instruments/<slug>/<version>/<file name>
which is the link the Instruments page uses. The screenshot shown with the entry is
/assets/img/instruments/<slug>.png in this repository.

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
import zipfile

BUCKET = "signalstudio-files"
DATABASE = "signalstudio"
OWNER_ID = "signalstudio-team"
OWNER_NAME = "Signal Studio"

TAGS = {
    "frequency-filter": ["filter", "eq", "erp", "mains"],
    "band-dynamics": ["dynamics", "artefacts", "multiband"],
    "signal-quality": ["quality", "bad-channels", "prep"],
    "burst-gate": ["bursts", "markers", "beta", "spindles"],
}


def sql_str(v: str) -> str:
    return "'" + str(v).replace("'", "''") + "'"


def run(cmd: list[str]) -> None:
    print("+", " ".join(cmd), flush=True)
    subprocess.run(cmd, check=True, shell=(sys.platform == "win32"))


def read_pack(path: pathlib.Path) -> dict:
    with zipfile.ZipFile(path) as z:
        names = z.namelist()
        manifest_name = next(n for n in names if n.split("/")[-1] == "instrument.json")
        if not any(n.split("/")[-1] == "signature.json" for n in names):
            raise SystemExit(f"{path.name}: not a signed package (no signature.json)")
        return json.loads(z.read(manifest_name))


def publish_one(pack: pathlib.Path, flag: list[str], persist: list[str], min_app: str) -> None:
    m = read_pack(pack)
    iid = m["id"]                                            # org.signalstudio.burst_gate
    slug = iid.rsplit(".", 1)[-1].replace("_", "-")          # burst-gate
    version = str(m["version"])
    name = m["name"]
    description = m.get("description", "")
    raw = pack.read_bytes()
    sha = hashlib.sha256(raw).hexdigest()
    key = f"instruments/{slug}/{version}/{pack.name}"

    run(["npx", "wrangler", "r2", "object", "put", f"{BUCKET}/{key}", f"--file={pack}",
         "--content-type=application/octet-stream", *flag, *persist])

    tags = json.dumps(["instrument", *TAGS.get(slug, [])])
    categories = json.dumps(["Instruments"])
    platforms = json.dumps(sorted(m.get("platforms", {}).keys()))
    screenshots = json.dumps([f"/assets/img/instruments/{slug}.png"])
    readme = (description + "\n\nSigned and encrypted package. It opens only on a computer that holds "
              "its license (.sslicense). See https://eeg.studio/instruments/#get-a-license")
    sql = (
        "DELETE FROM catalog WHERE kind = 'instrument' AND slug = " + sql_str(slug)
        + " AND version = " + sql_str(version) + ";\n"
        "INSERT INTO catalog (id, kind, slug, version, name, summary, description, tags, author_id, "
        "author_name, storage_path, file_name, file_size, sha256, display_name, publisher, unique_id, "
        "categories, platforms, screenshots, readme, license, min_app, visibility, scan_status, approved, "
        "submitted_at) VALUES ("
        + ", ".join([
            sql_str(str(uuid.uuid4())), "'instrument'", sql_str(slug), sql_str(version), sql_str(name),
            sql_str(description[:400]), sql_str(description), sql_str(tags), sql_str(OWNER_ID),
            sql_str(OWNER_NAME), sql_str(key), sql_str(pack.name), str(len(raw)), sql_str(sha),
            sql_str(OWNER_NAME), "'signal-studio'", sql_str(iid), sql_str(categories), sql_str(platforms),
            sql_str(screenshots), sql_str(readme), "'Commercial, one license per computer'",
            sql_str(min_app), "'public'", "'clean'", "1", "datetime('now')",
        ])
        + ");\n"
    )
    with tempfile.NamedTemporaryFile("w", suffix=".sql", delete=False, encoding="utf-8") as f:
        f.write(sql)
        sql_path = f.name
    run(["npx", "wrangler", "d1", "execute", DATABASE, *flag, *persist, f"--file={sql_path}"])
    print(f"published {iid} {version} -> {key} ({len(raw)} bytes, sha256 {sha[:12]})")


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("packs", nargs="+", help=".ssinstrument files")
    where = ap.add_mutually_exclusive_group(required=True)
    where.add_argument("--local", action="store_true")
    where.add_argument("--remote", action="store_true")
    ap.add_argument("--persist-to", default="")
    ap.add_argument("--min-app", default="", help="lowest app version that opens these packages")
    args = ap.parse_args()

    flag = ["--local"] if args.local else ["--remote"]
    persist = ["--persist-to", args.persist_to] if args.local and args.persist_to else []
    for p in args.packs:
        publish_one(pathlib.Path(p), flag, persist, args.min_app)
    return 0


if __name__ == "__main__":
    sys.exit(main())
