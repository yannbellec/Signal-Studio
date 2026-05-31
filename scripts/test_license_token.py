#!/usr/bin/env python3
"""Roundtrip test for license token signing (matches LicenseValidator v1 payload)."""
from __future__ import annotations

import base64
import subprocess
import sys
from pathlib import Path

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey, Ed25519PublicKey
from cryptography.hazmat.primitives import serialization

REPO = Path(__file__).resolve().parent.parent
SIGN = REPO / "scripts" / "sign_license_token.py"

DEV_PRIVATE_KEY_HEX = (
    "5f8aa74e08d636722738d8713393c3b86b693cd4285b7a7ec8db9bbf30c3023e"
)
DEV_PUBLIC_KEY_HEX = (
    "43fd9e2d48d4e1261e6f398b382e05336fda168419fa08af35f43975cd6de3e7"
)


def build_payload(token: dict) -> bytes:
    return (
        f"v{token['token_version']}\n"
        f"{token['product_id']}\n"
        f"{token['license_id']}\n"
        f"{token['issued_at']}\n"
        f"{token['expires_at']}\n"
    ).encode("utf-8")


def main() -> int:
    out = subprocess.check_output(
        [sys.executable, str(SIGN), "com.signalstudio.test.product", "--license-id", "pytest-1"],
        text=True,
    )
    import json

    token = json.loads(out)
    payload = build_payload(token)
    sig = base64.b64decode(token["signature_b64"])
    pub = Ed25519PublicKey.from_public_bytes(bytes.fromhex(DEV_PUBLIC_KEY_HEX))
    pub.verify(sig, payload)
    print("test_license_token: OK")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
