#!/usr/bin/env python3
"""
Builds differential update patches between two releases.

A full installer is 486 MB. Most releases change a fraction of
that, so sending the whole thing again is wasteful for anyone on a
slow or metered connection, which in practice means anyone in a
hospital.

Uses bsdiff4, which produces a binary patch and needs the exact
source file to apply it. That is why the manifest carries the
SHA-256 of both ends: applying a patch to the wrong build produces
a corrupt binary rather than an error, and that must be impossible.

    python3 tools/make_delta.py old.msi new.msi --out dist/

Names the output so the API can parse it:
    SignalStudio-<from>-to-<to>-<platform>.patch
"""

import argparse
import hashlib
import json
import pathlib
import re
import sys

try:
    import bsdiff4
except ImportError:
    print("pip install bsdiff4", file=sys.stderr)
    raise


def sha256(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def parse(name):
    """SignalStudio-0.9.0-windows-x64.msi -> ('0.9.0', 'windows')"""
    m = re.search(r"-(\d+\.\d+\.\d+)-(\w+)", name)
    if not m:
        raise SystemExit(f"cannot read version and platform from {name}")
    return m.group(1), m.group(2)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("old")
    ap.add_argument("new")
    ap.add_argument("--out", default="dist")
    args = ap.parse_args()

    old, new = pathlib.Path(args.old), pathlib.Path(args.new)
    v_old, plat = parse(old.name)
    v_new, plat_new = parse(new.name)
    if plat != plat_new:
        raise SystemExit(f"platforms differ: {plat} and {plat_new}")

    out_dir = pathlib.Path(args.out)
    out_dir.mkdir(parents=True, exist_ok=True)
    patch = out_dir / f"SignalStudio-{v_old}-to-{v_new}-{plat}.patch"

    print(f"diffing {old.name} -> {new.name} ...")
    bsdiff4.file_diff(str(old), str(new), str(patch))

    full = new.stat().st_size
    delta = patch.stat().st_size
    saving = round(100 - (delta / full) * 100)

    meta = {
        "from": v_old, "to": v_new, "platform": plat,
        "patch": patch.name,
        "patch_size": delta, "full_size": full, "saving_percent": saving,
        # Both ends are hashed: a patch applied to the wrong source
        # produces a corrupt binary silently, so the updater must be
        # able to refuse before it starts.
        "from_sha256": sha256(old),
        "to_sha256": sha256(new),
        "algorithm": "bsdiff4",
    }
    (out_dir / (patch.stem + ".json")).write_text(json.dumps(meta, indent=2), encoding="utf-8")

    print(f"{patch.name}: {delta/1048576:.1f} MB vs {full/1048576:.1f} MB full "
          f"({saving}% smaller)")
    if saving < 30:
        print("warning: under 30% saved. Serving the full installer may be simpler.",
              file=sys.stderr)
    return 0


if __name__ == "__main__":
    sys.exit(main())
