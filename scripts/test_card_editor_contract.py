#!/usr/bin/env python3
"""Validate card.json v1 reserved blocks (ui, license, author, marketplace, params by key)."""
from __future__ import annotations

import json
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
CARDS = REPO / "Resources" / "cards"


def validate_ui(manifest: dict, path: Path) -> list[str]:
    errs: list[str] = []
    ui = manifest.get("ui")
    if ui is None:
        errs.append(f"{path}: missing ui block")
        return errs
    if not isinstance(ui, dict):
        errs.append(f"{path}: ui must be object")
        return errs

    kind = ui.get("kind", "juce_generic")
    if kind not in ("juce_generic", "webview"):
        errs.append(f"{path}: ui.kind must be juce_generic or webview")

    if ui.get("bridge_version", 1) != 1:
        errs.append(f"{path}: unsupported bridge_version")

    if ui.get("params_binding", "by_key") != "by_key":
        errs.append(f"{path}: only params_binding=by_key supported in v1")

    if kind == "webview" and not ui.get("entry"):
        errs.append(f"{path}: webview ui requires entry (panel.html)")

    return errs


def validate_license(manifest: dict, path: Path) -> list[str]:
    errs: list[str] = []
    lic = manifest.get("license")
    if lic is None:
        errs.append(f"{path}: missing license block")
        return errs
    if not isinstance(lic, dict):
        errs.append(f"{path}: license must be object")
        return errs
    if "required" not in lic:
        errs.append(f"{path}: license.required missing")
    if "product_id" not in lic:
        errs.append(f"{path}: license.product_id missing")
    return errs


def validate_author(manifest: dict, path: Path) -> list[str]:
    errs: list[str] = []
    author = manifest.get("author")
    if author is None:
        errs.append(f"{path}: missing author block")
        return errs
    if not isinstance(author, dict):
        errs.append(f"{path}: author must be object")
        return errs
    for field in ("name", "contact", "url"):
        if field not in author:
            errs.append(f"{path}: author.{field} missing")
    return errs


def validate_marketplace(manifest: dict, path: Path) -> list[str]:
    errs: list[str] = []
    market = manifest.get("marketplace")
    if market is None:
        errs.append(f"{path}: missing marketplace block")
        return errs
    if not isinstance(market, dict):
        errs.append(f"{path}: marketplace must be object")
        return errs
    for field in ("listing_id", "url", "tier"):
        if field not in market:
            errs.append(f"{path}: marketplace.{field} missing")
    tier = market.get("tier", "")
    if tier and tier not in ("builtin", "free", "paid"):
        errs.append(f"{path}: marketplace.tier must be builtin|free|paid")
    return errs


def validate_params(manifest: dict, path: Path) -> list[str]:
    errs: list[str] = []
    params = manifest.get("params")
    if params is None:
        errs.append(f"{path}: missing params array")
        return errs
    if not isinstance(params, list):
        errs.append(f"{path}: params must be array")
        return errs
    seen: set[str] = set()
    for i, p in enumerate(params):
        if not isinstance(p, dict):
            continue
        key = p.get("key")
        if not key:
            errs.append(f"{path}: params[{i}] missing key")
            continue
        if key in seen:
            errs.append(f"{path}: duplicate param key '{key}'")
        seen.add(str(key))
    return errs


def main() -> int:
    errors: list[str] = []
    paths = sorted(CARDS.rglob("card.json"))
    for card_json in paths:
        data = json.loads(card_json.read_text(encoding="utf-8"))
        errors.extend(validate_ui(data, card_json))
        errors.extend(validate_license(data, card_json))
        errors.extend(validate_author(data, card_json))
        errors.extend(validate_marketplace(data, card_json))
        errors.extend(validate_params(data, card_json))

    if errors:
        for e in errors:
            print(e, file=sys.stderr)
        return 1

    print(f"OK: validated v1 manifest schema in {len(paths)} cards")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
