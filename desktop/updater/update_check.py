#!/usr/bin/env python3
"""
update_check.py — ask the site whether a newer build exists.

Runs as a child process of the application, the same way
market_search.py already does. The application builds with
JUCE_USE_CURL=0 and has no native HTTP call sites, so every
network call stays on this side of the boundary.

Prints one JSON object on stdout and nothing else, so the C++
side can parse it without scraping logs:

    {"ok": true, "update": true, "current": "0.9.2",
     "latest": "0.9.3", "asset": {...}, "notes_url": "..."}

Exit codes:
    0  answered (whether or not an update exists)
    2  could not reach the feed
    3  the feed answered but made no sense

Usage:
    python update_check.py --current 0.9.2 [--channel stable]
"""

import argparse
import json
import platform
import ssl
import sys
import urllib.error
import urllib.request

FEED = "https://eeg.studio/api/release/latest"
FALLBACK = "https://eeg.studio/releases.json"
TIMEOUT = 12


def parse_version(v):
    """Compare versions numerically. '0.10.0' is newer than '0.9.2';
    a string comparison would get that backwards."""
    out = []
    for part in str(v).lstrip("vV").split("."):
        digits = ""
        for ch in part:
            if ch.isdigit():
                digits += ch
            else:
                break
        out.append(int(digits) if digits else 0)
    while len(out) < 3:
        out.append(0)
    return tuple(out[:4])


def detect_platform():
    system = platform.system().lower()
    machine = platform.machine().lower()
    if system == "windows":
        return "windows", ("arm64" if "arm" in machine else "x64")
    if system == "darwin":
        return "macos", ("arm64" if machine in ("arm64", "aarch64") else "x64")
    if system == "linux":
        return "linux", ("arm64" if machine in ("aarch64", "arm64") else "x64")
    return system or "unknown", machine or "unknown"


def get_json(url, channel):
    sep = "&" if "?" in url else "?"
    req = urllib.request.Request(url + sep + "channel=" + channel)
    req.add_header("accept", "application/json")
    req.add_header("user-agent", "SignalStudio-updater")
    ctx = ssl.create_default_context()
    with urllib.request.urlopen(req, timeout=TIMEOUT, context=ctx) as r:
        return json.loads(r.read().decode("utf-8"))


def pick_asset(manifest, plat, arch):
    """Prefer an exact architecture match, then a universal build,
    then anything for the platform. A macOS universal .dmg is a
    valid answer for both arm64 and x64."""
    candidates = [a for a in manifest.get("assets", []) if a.get("platform") == plat]
    if not candidates:
        return None
    for want in (arch, "universal", None):
        for a in candidates:
            if want is None or a.get("arch") == want:
                return a
    return candidates[0]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--current", required=True, help="the running version, e.g. 0.9.2")
    ap.add_argument("--channel", default="stable", choices=["stable", "beta"])
    args = ap.parse_args()

    manifest = None
    errors = []
    for url in (FEED, FALLBACK):
        try:
            manifest = get_json(url, args.channel)
            break
        except Exception as e:                      # noqa: BLE001
            errors.append(f"{url}: {e}")

    if manifest is None:
        print(json.dumps({
            "ok": False,
            "error": "release feed unreachable",
            "detail": errors,
        }))
        return 2

    latest = manifest.get("version")
    if not latest:
        print(json.dumps({"ok": False, "error": "feed has no version"}))
        return 3

    plat, arch = detect_platform()
    asset = pick_asset(manifest, plat, arch)

    has_update = parse_version(latest) > parse_version(args.current)

    print(json.dumps({
        "ok": True,
        "update": bool(has_update and asset),
        "current": args.current,
        "latest": latest,
        "channel": manifest.get("channel", args.channel),
        "platform": plat,
        "arch": arch,
        "asset": asset,
        "notes": (manifest.get("notes") or "")[:4000],
        "notes_url": manifest.get("notes_url"),
        "published_at": manifest.get("published_at"),
        "signature": (manifest.get("signatures") or {}).get(asset["name"]) if asset else None,
        "source": manifest.get("source"),
    }))
    return 0


if __name__ == "__main__":
    sys.exit(main())
