#!/usr/bin/env python3
"""
Build releases.json from a repository's latest GitHub release.

This is the same shape the Pages Function returns, so the site
behaves identically whether it reads the API or the static file.
That is the point: one schema, two delivery paths, no drift.

    python3 tools/make_manifest.py --repo owner/name --out releases.json

Reads GH_TOKEN from the environment if present. A public repo
does not need one, but an unauthenticated caller is limited to
60 requests an hour per address, so CI should always pass it.
"""

import argparse
import json
import os
import re
import sys
import urllib.error
import urllib.request

API = "https://api.github.com"


def gh(url):
    req = urllib.request.Request(url)
    req.add_header("accept", "application/vnd.github+json")
    req.add_header("user-agent", "signal-studio-manifest")
    req.add_header("x-github-api-version", "2022-11-28")
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if token:
        req.add_header("authorization", "Bearer " + token)
    with urllib.request.urlopen(req, timeout=30) as r:
        return json.loads(r.read().decode("utf-8"))


def fetch_text(url):
    req = urllib.request.Request(url)
    req.add_header("user-agent", "signal-studio-manifest")
    req.add_header("accept", "application/octet-stream")
    token = os.environ.get("GH_TOKEN") or os.environ.get("GITHUB_TOKEN")
    if token:
        req.add_header("authorization", "Bearer " + token)
    with urllib.request.urlopen(req, timeout=60) as r:
        return r.read().decode("utf-8", "replace")


def classify(name):
    """Work out the platform from the filename.

    Assets are expected to be named like
        SignalStudio-0.9.2-windows-x64.msi
        SignalStudio-0.9.2-macos-universal.dmg
    but the extension alone is enough to place them, so an
    oddly named file is still usable rather than dropped.
    """
    n = name.lower()
    platform = arch = ext = None

    if n.endswith(".msi"):
        platform, ext = "windows", ".msi"
    elif n.endswith(".exe"):
        platform, ext = "windows", ".exe"
    elif n.endswith(".dmg"):
        platform, ext = "macos", ".dmg"
    elif n.endswith(".pkg"):
        platform, ext = "macos", ".pkg"
    elif n.endswith(".appimage"):
        platform, ext = "linux", ".AppImage"
    elif n.endswith(".deb") or n.endswith(".rpm"):
        platform, ext = "linux", n[n.rfind("."):]

    if re.search(r"arm64|aarch64|apple[-_]?silicon", n):
        arch = "arm64"
    elif "universal" in n:
        arch = "universal"
    elif re.search(r"x64|x86[-_]?64|amd64", n):
        arch = "x64"

    return platform, arch, ext


def build(repo, channel="stable"):
    if channel == "stable":
        rel = gh(f"{API}/repos/{repo}/releases/latest")
    else:
        rels = gh(f"{API}/repos/{repo}/releases?per_page=10")
        rel = next((r for r in rels if r.get("prerelease")), rels[0] if rels else None)
        if rel is None:
            raise SystemExit("no release found")

    assets = rel.get("assets", [])

    # SHA256SUMS and signatures.json are metadata, not downloads
    sums = {}
    sigs = {}
    for a in assets:
        if re.match(r"^SHA256SUMS", a["name"], re.I):
            for line in fetch_text(a["browser_download_url"]).splitlines():
                m = re.match(r"^([0-9a-fA-F]{64})\s+\*?(.+)$", line.strip())
                if m:
                    sums[m.group(2).strip()] = m.group(1).lower()
        elif a["name"] == "signatures.json":
            try:
                sigs = json.loads(fetch_text(a["browser_download_url"]))
            except Exception:
                sigs = {}

    out_assets = []
    for a in assets:
        if re.match(r"^SHA256SUMS", a["name"], re.I) or a["name"] == "signatures.json":
            continue
        platform, arch, ext = classify(a["name"])
        out_assets.append({
            "name": a["name"],
            "url": a["browser_download_url"],
            "size": a.get("size", 0),
            "platform": platform,
            "arch": arch,
            "ext": ext,
            "sha256": sums.get(a["name"], ""),
            "updated_at": a.get("updated_at"),
        })

    # a stable order so the committed file does not churn
    out_assets.sort(key=lambda a: (a["platform"] or "zz", a["name"]))

    return {
        "ok": True,
        "version": str(rel.get("tag_name", "")).lstrip("v"),
        "tag": rel.get("tag_name"),
        "channel": "beta" if rel.get("prerelease") else "stable",
        "name": rel.get("name") or rel.get("tag_name"),
        "notes": rel.get("body") or "",
        "notes_url": rel.get("html_url"),
        "published_at": rel.get("published_at"),
        "assets": out_assets,
        "signatures": sigs,
        "source": "static",
    }


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--repo", required=True, help="owner/name of the releases repository")
    ap.add_argument("--out", default="releases.json")
    ap.add_argument("--channel", default="stable", choices=["stable", "beta"])
    args = ap.parse_args()

    try:
        manifest = build(args.repo, args.channel)
    except urllib.error.HTTPError as e:
        if e.code == 404:
            print(
                f"No release found on {args.repo}.\n"
                "If that repository is private, GitHub returns 404 rather than 403.\n"
                "Release assets on a private repo cannot be downloaded by a browser,\n"
                "so the releases repository has to be public.",
                file=sys.stderr,
            )
        raise

    with open(args.out, "w", encoding="utf-8") as f:
        json.dump(manifest, f, indent=2, ensure_ascii=False)
        f.write("\n")

    kinds = ", ".join(sorted({a["platform"] or "unknown" for a in manifest["assets"]}))
    print(f"{args.out}: {manifest['version']} — {len(manifest['assets'])} assets ({kinds})")


if __name__ == "__main__":
    main()
