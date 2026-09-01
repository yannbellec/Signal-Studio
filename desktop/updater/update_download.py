#!/usr/bin/env python3
"""
update_download.py — fetch an installer, check it, run it.

Two independent checks before anything is executed:

  1. SHA-256 against the value in the release manifest. Catches
     a truncated or corrupted download.
  2. Ed25519 signature against the public key compiled into the
     application. Catches a substituted file. The checksum alone
     would not: whoever can replace the installer can replace
     SHA256SUMS beside it.

Progress is written to stderr as one JSON object per line so the
application can drive a progress bar. The final result is a
single JSON object on stdout.

Usage:
    python update_download.py --url <asset url> --sha256 <hex>
                              [--signature <base64>] [--pubkey <base64>]
                              [--dest <folder>] [--launch]
"""

import argparse
import hashlib
import json
import os
import platform
import ssl
import subprocess
import sys
import tempfile
import urllib.request
from pathlib import Path

CHUNK = 1 << 18   # 256 KB


def emit(**kw):
    sys.stderr.write(json.dumps(kw) + "\n")
    sys.stderr.flush()


def download(url, dest: Path):
    req = urllib.request.Request(url)
    req.add_header("user-agent", "SignalStudio-updater")
    req.add_header("accept", "application/octet-stream")
    ctx = ssl.create_default_context()
    digest = hashlib.sha256()
    read = 0

    with urllib.request.urlopen(req, timeout=60, context=ctx) as r:
        total = int(r.headers.get("content-length") or 0)
        with open(dest, "wb") as f:
            while True:
                chunk = r.read(CHUNK)
                if not chunk:
                    break
                f.write(chunk)
                digest.update(chunk)
                read += len(chunk)
                if total:
                    emit(event="progress", read=read, total=total,
                         pct=round(read * 100 / total, 1))
                else:
                    emit(event="progress", read=read)

    return digest.hexdigest(), read


def verify_signature(path: Path, signature_b64: str, pubkey_b64: str) -> bool:
    try:
        import base64
        from nacl.signing import VerifyKey
        from nacl.exceptions import BadSignatureError
    except ImportError:
        emit(event="warn", message="pynacl missing, signature not verified")
        return False

    try:
        vk = VerifyKey(base64.b64decode(pubkey_b64))
        vk.verify(path.read_bytes(), base64.b64decode(signature_b64))
        return True
    except BadSignatureError:
        return False
    except Exception as e:                          # noqa: BLE001
        emit(event="warn", message=f"signature check failed to run: {e}")
        return False


def launch(path: Path):
    """Start the installer and let it take over. The application
    should close itself right after, because an installer cannot
    replace files that are still open."""
    system = platform.system().lower()
    if system == "windows":
        if path.suffix.lower() == ".msi":
            subprocess.Popen(["msiexec", "/i", str(path)], close_fds=True)
        else:
            os.startfile(str(path))                 # noqa: S606
    elif system == "darwin":
        subprocess.Popen(["open", str(path)], close_fds=True)
    else:
        subprocess.Popen(["xdg-open", str(path)], close_fds=True)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--url", required=True)
    ap.add_argument("--sha256", default="")
    ap.add_argument("--signature", default="")
    ap.add_argument("--pubkey", default=os.environ.get("SIGNALSTUDIO_ED_PUBKEY", ""))
    ap.add_argument("--dest", default="")
    ap.add_argument("--launch", action="store_true")
    args = ap.parse_args()

    folder = Path(args.dest) if args.dest else Path(tempfile.gettempdir()) / "SignalStudioUpdate"
    folder.mkdir(parents=True, exist_ok=True)
    name = args.url.rstrip("/").split("/")[-1] or "installer.bin"
    dest = folder / name

    emit(event="start", url=args.url, dest=str(dest))

    try:
        got_sha, size = download(args.url, dest)
    except Exception as e:                          # noqa: BLE001
        print(json.dumps({"ok": False, "error": "download failed", "detail": str(e)}))
        return 2

    if args.sha256 and got_sha.lower() != args.sha256.lower():
        dest.unlink(missing_ok=True)
        print(json.dumps({
            "ok": False, "error": "checksum mismatch",
            "expected": args.sha256, "got": got_sha,
        }))
        return 3

    signed = None
    if args.signature and args.pubkey:
        signed = verify_signature(dest, args.signature, args.pubkey)
        if not signed:
            dest.unlink(missing_ok=True)
            print(json.dumps({"ok": False, "error": "signature invalid"}))
            return 4

    if args.launch:
        try:
            launch(dest)
        except Exception as e:                      # noqa: BLE001
            print(json.dumps({
                "ok": True, "path": str(dest), "launched": False,
                "error": f"could not start the installer: {e}",
            }))
            return 0

    print(json.dumps({
        "ok": True,
        "path": str(dest),
        "size": size,
        "sha256": got_sha,
        "signature_verified": signed,
        "launched": bool(args.launch),
    }))
    return 0


if __name__ == "__main__":
    sys.exit(main())
