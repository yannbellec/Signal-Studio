#!/usr/bin/env python3
"""
Sign release installers with the EdDSA key that Sparkle (macOS)
and WinSparkle (Windows) both verify.

Both frameworks share the appcast format and the same signature
scheme: Ed25519, with the public key embedded in the application
and the signature attached to each enclosure in the feed. So one
key and one feed cover both platforms.

    python3 tools/sign_release.py dist --out dist/signatures.json

The private key comes from SPARKLE_ED_PRIVATE_KEY (base64), and
should exist only as a CI secret. Keep it off the machine that
hosts the downloads: if that host is compromised, an attacker
who also has the key can serve a signed malicious update.

Generate a key pair once:
    python3 tools/sign_release.py --generate-key
"""

import argparse
import base64
import json
import os
import sys
from pathlib import Path

try:
    from nacl.signing import SigningKey
except ImportError:
    print("pip install pynacl", file=sys.stderr)
    raise

INSTALLER_SUFFIXES = {".msi", ".exe", ".dmg", ".pkg", ".appimage", ".deb", ".rpm", ".zip", ".tar.xz"}


def generate_key():
    sk = SigningKey.generate()
    priv = base64.b64encode(bytes(sk)).decode()
    pub = base64.b64encode(bytes(sk.verify_key)).decode()
    print("Private key (store as the SPARKLE_ED_PRIVATE_KEY secret, never commit it):")
    print(priv)
    print()
    print("Public key (embed in the app):")
    print(pub)
    print()
    print("macOS  — Info.plist:   <key>SUPublicEDKey</key><string>%s</string>" % pub)
    print("Windows — at startup:  win_sparkle_set_eddsa_public_key(\"%s\");" % pub)


def sign_dir(directory: Path, out_path: Path):
    raw = os.environ.get("SPARKLE_ED_PRIVATE_KEY", "").strip()
    if not raw:
        print("SPARKLE_ED_PRIVATE_KEY is not set", file=sys.stderr)
        sys.exit(1)

    sk = SigningKey(base64.b64decode(raw))
    signatures = {}

    for path in sorted(directory.iterdir()):
        if not path.is_file():
            continue
        if path.suffix.lower() not in INSTALLER_SUFFIXES:
            continue
        data = path.read_bytes()
        sig = sk.sign(data).signature
        signatures[path.name] = base64.b64encode(sig).decode()
        print(f"signed {path.name} ({len(data)} bytes)")

    if not signatures:
        print("nothing to sign in %s" % directory, file=sys.stderr)

    out_path.write_text(json.dumps(signatures, indent=2) + "\n", encoding="utf-8")
    print(f"wrote {out_path}")


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("directory", nargs="?", help="folder holding the installers")
    ap.add_argument("--out", default="signatures.json")
    ap.add_argument("--generate-key", action="store_true")
    args = ap.parse_args()

    if args.generate_key:
        generate_key()
        return
    if not args.directory:
        ap.error("give a directory, or use --generate-key")

    sign_dir(Path(args.directory), Path(args.out))


if __name__ == "__main__":
    main()
