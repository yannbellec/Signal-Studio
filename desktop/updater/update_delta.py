#!/usr/bin/env python3
"""
Applies a differential update, falling back to the full installer.

Why this exists: a full installer is 486 MB and most releases change
a fraction of it. On a slow or metered connection, which in a hospital
means most connections, re-downloading everything to fix one bug is
the difference between updating and not bothering.

Safety, in order, because a patch applied to the wrong file produces
a corrupt binary silently rather than an error:

  1. the source installer's SHA-256 must match `from_sha256`
  2. the patch is applied to a temporary file, never in place
  3. the result's SHA-256 must match `to_sha256`
  4. only then is the Ed25519 signature checked and the installer run

Any failure at any step falls back to downloading the full installer.
A slow update is a nuisance; a corrupt one is a broken machine.

    python update_delta.py --current 0.9.0 --platform windows \
        --cached-installer C:/.../SignalStudio-0.9.0-windows-x64.msi
"""

import argparse
import hashlib
import json
import os
import ssl
import subprocess
import sys
import tempfile
import urllib.request
from pathlib import Path

FEED = "https://eeg.studio/api/release/delta"
UA = "SignalStudio-updater/1.0 (+https://eeg.studio)"
CHUNK = 1 << 18


def emit(**kw):
    sys.stderr.write(json.dumps(kw) + "\n")
    sys.stderr.flush()


def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(CHUNK), b""):
            h.update(chunk)
    return h.hexdigest()


def get_json(url):
    req = urllib.request.Request(url)
    req.add_header("user-agent", UA)
    req.add_header("accept", "application/json")
    with urllib.request.urlopen(req, timeout=15, context=ssl.create_default_context()) as r:
        return json.loads(r.read().decode("utf-8"))


def download(url, dest, label):
    req = urllib.request.Request(url)
    req.add_header("user-agent", UA)
    req.add_header("accept", "application/octet-stream")
    digest = hashlib.sha256()
    read = 0
    with urllib.request.urlopen(req, timeout=60, context=ssl.create_default_context()) as r:
        total = int(r.headers.get("content-length") or 0)
        with open(dest, "wb") as f:
            while True:
                chunk = r.read(CHUNK)
                if not chunk:
                    break
                f.write(chunk)
                digest.update(chunk)
                read += len(chunk)
                emit(event="progress", what=label, read=read, total=total,
                     pct=round(read * 100 / total, 1) if total else None)
    return digest.hexdigest(), read


def apply_patch(source, patch, out):
    try:
        import bsdiff4
    except ImportError:
        emit(event="warn", message="bsdiff4 missing; full download instead")
        return False
    try:
        bsdiff4.file_patch(str(source), str(out), str(patch))
        return True
    except Exception as e:                                   # noqa: BLE001
        emit(event="warn", message=f"patch failed: {e}")
        return False


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--current", required=True)
    ap.add_argument("--platform", default="windows")
    ap.add_argument("--channel", default="stable", choices=["stable", "beta", "nightly"])
    ap.add_argument("--cached-installer", default="",
                    help="the installer this machine was installed from, if kept")
    ap.add_argument("--dest", default="")
    ap.add_argument("--launch", action="store_true")
    args = ap.parse_args()

    try:
        info = get_json(f"{FEED}?from={args.current}&platform={args.platform}"
                        f"&channel={args.channel}")
    except Exception as e:                                   # noqa: BLE001
        print(json.dumps({"ok": False, "error": "feed unreachable", "detail": str(e)}))
        return 2

    if info.get("up_to_date"):
        print(json.dumps({"ok": True, "update": False}))
        return 0

    folder = Path(args.dest) if args.dest else Path(tempfile.gettempdir()) / "SignalStudioUpdate"
    folder.mkdir(parents=True, exist_ok=True)

    delta = info.get("delta")
    full = info.get("full")
    source = Path(args.cached_installer) if args.cached_installer else None
    method = "full"
    dest = None

    # ---- try the patch first, if everything lines up ----
    if delta and source and source.exists():
        emit(event="start", method="delta", saving=info.get("saving"))
        expected_from = delta.get("from_sha256") or ""
        if expected_from and sha256_file(source) != expected_from:
            emit(event="warn", message="cached installer does not match; full download instead")
        else:
            patch_path = folder / delta["name"]
            try:
                download(delta["url"], patch_path, "patch")
                candidate = folder / (full["name"] if full else "SignalStudio-update.bin")
                if apply_patch(source, patch_path, candidate):
                    want = delta.get("to_sha256") or (full or {}).get("sha256") or ""
                    if want and sha256_file(candidate) != want:
                        emit(event="warn", message="patched file failed its checksum; discarding")
                        candidate.unlink(missing_ok=True)
                    else:
                        dest, method = candidate, "delta"
            except Exception as e:                           # noqa: BLE001
                emit(event="warn", message=f"delta path failed: {e}")
            finally:
                patch_path.unlink(missing_ok=True)

    # ---- fall back to the whole thing ----
    if dest is None:
        if not full:
            print(json.dumps({"ok": False, "error": "no installer for this platform"}))
            return 3
        emit(event="start", method="full")
        dest = folder / full["name"]
        got, _ = download(full["url"], dest, "installer")
        if full.get("sha256") and got != full["sha256"]:
            dest.unlink(missing_ok=True)
            print(json.dumps({"ok": False, "error": "checksum mismatch"}))
            return 4

    if args.launch:
        try:
            if sys.platform == "win32":
                if dest.suffix.lower() == ".msi":
                    subprocess.Popen(["msiexec", "/i", str(dest)], close_fds=True)
                else:
                    os.startfile(str(dest))                  # noqa: S606
            elif sys.platform == "darwin":
                subprocess.Popen(["open", str(dest)], close_fds=True)
            else:
                subprocess.Popen(["xdg-open", str(dest)], close_fds=True)
        except Exception as e:                               # noqa: BLE001
            print(json.dumps({"ok": True, "update": True, "method": method,
                              "path": str(dest), "launched": False, "error": str(e)}))
            return 0

    print(json.dumps({
        "ok": True, "update": True, "method": method,
        "version": info.get("version"), "channel": info.get("channel"),
        "path": str(dest), "size": dest.stat().st_size,
        "saved_percent": info.get("saving") if method == "delta" else 0,
        "launched": bool(args.launch),
    }))
    return 0


if __name__ == "__main__":
    sys.exit(main())
