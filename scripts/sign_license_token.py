#!/usr/bin/env python3
"""Sign a Signal Studio license token (Ed25519, token v1). Dev/test publisher key only."""
from __future__ import annotations

import argparse
import base64
import json
import sys
import time
from pathlib import Path

from cryptography.hazmat.primitives.asymmetric.ed25519 import Ed25519PrivateKey
from cryptography.hazmat.primitives import serialization

# Dev/test private key — replace for production marketplace issuance.
DEV_PRIVATE_KEY_HEX = (
    "5f8aa74e08d636722738d8713393c3b86b693cd4285b7a7ec8db9bbf30c3023e"
)

TOKEN_VERSION = 1


def build_signing_payload(
    token_version: int,
    product_id: str,
    license_id: str,
    issued_at: int,
    expires_at: int,
) -> bytes:
    text = f"v{token_version}\n{product_id}\n{license_id}\n{issued_at}\n{expires_at}\n"
    return text.encode("utf-8")


def sign_token(
    product_id: str,
    license_id: str,
    *,
    issued_at: int | None = None,
    expires_at: int = 0,
) -> dict:
    issued = issued_at if issued_at is not None else int(time.time())
    payload = build_signing_payload(TOKEN_VERSION, product_id, license_id, issued, expires_at)
    priv = Ed25519PrivateKey.from_private_bytes(bytes.fromhex(DEV_PRIVATE_KEY_HEX))
    sig = priv.sign(payload)
    return {
        "token_version": TOKEN_VERSION,
        "product_id": product_id,
        "license_id": license_id,
        "issued_at": issued,
        "expires_at": expires_at,
        "signature_b64": base64.b64encode(sig).decode("ascii"),
    }


def main() -> int:
    ap = argparse.ArgumentParser(description="Sign a Signal Studio license token")
    ap.add_argument("product_id", help="product_id from card.json license block")
    ap.add_argument("--license-id", default="dev-001")
    ap.add_argument("--expires-at", type=int, default=0, help="Unix expiry (0 = perpetual)")
    ap.add_argument("-o", "--output", type=Path, help="Write token JSON to file")
    args = ap.parse_args()

    token = sign_token(args.product_id, args.license_id, expires_at=args.expires_at)
    text = json.dumps(token, indent=2)
    if args.output:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text + "\n", encoding="utf-8")
        print(f"Wrote {args.output}")
    else:
        print(text)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
