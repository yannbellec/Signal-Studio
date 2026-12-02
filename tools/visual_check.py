#!/usr/bin/env python3
"""
Visual regression: screenshots compared against a committed baseline.

Catches the class of breakage nobody notices in review — a CSS change
that only affects one page, a layout that collapses at one width.

Compares pixel by pixel with a tolerance, because font rendering and
antialiasing differ slightly between machines and a strict comparison
would fail on every run for no reason.

    python3 tools/visual_check.py --base http://localhost:8080 \
        --baseline tests/visual/baseline --out tests/visual/current

    # to accept the current look as the new baseline:
    python3 tools/visual_check.py --update
"""

import argparse
import pathlib
import sys

PAGES = [
    ("home",        "/"),
    ("download",    "/download/"),
    ("extensions",  "/extensions/"),
    ("docs",        "/docs/"),
    ("docs-card",   "/docs/card/band-pass/"),
    ("validation",  "/validation/"),
    ("community",   "/community/"),
    ("publish",     "/publish/"),
    ("account",     "/account/"),
    ("privacy",     "/privacy/"),
    ("roadmap",     "/roadmap/"),
    ("status",      "/status/"),
]

WIDTHS = [("desktop", 1440), ("mobile", 390)]

# A pixel differs if it deviates by more than this threshold, and the page fails
# if more than MAX_RATIO of the pixels differ. Font rendering varies
# from one machine to another; a strict comparison would always fail.
PIXEL_TOLERANCE = 12
MAX_RATIO = 0.004          # 0.4 % of the pixels


def shots(base_url, out_dir):
    from playwright.sync_api import sync_playwright

    out_dir.mkdir(parents=True, exist_ok=True)
    made = []
    with sync_playwright() as p:
        browser = p.chromium.launch()
        for label, width in WIDTHS:
            page = browser.new_page(viewport={"width": width, "height": 1000},
                                    device_scale_factor=1)
            # Le mouvement rend toute comparaison inutile.
            page.emulate_media(reduced_motion="reduce")
            for name, path in PAGES:
                page.goto(base_url + path, wait_until="networkidle", timeout=30000)
                page.wait_for_timeout(600)
                dest = out_dir / f"{name}-{label}.png"
                page.screenshot(path=str(dest), full_page=False)
                made.append(dest)
            page.close()
        browser.close()
    return made


def compare(a, b):
    from PIL import Image, ImageChops

    ia, ib = Image.open(a).convert("RGB"), Image.open(b).convert("RGB")
    if ia.size != ib.size:
        return 1.0, f"size changed: {ib.size} vs baseline {ia.size}"

    diff = ImageChops.difference(ia, ib)
    pixels = diff.getdata()
    changed = sum(1 for px in pixels if max(px) > PIXEL_TOLERANCE)
    return changed / len(pixels), None


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--base", default="http://localhost:8080")
    ap.add_argument("--baseline", default="tests/visual/baseline")
    ap.add_argument("--out", default="tests/visual/current")
    ap.add_argument("--update", action="store_true",
                    help="accept the current look as the new baseline")
    args = ap.parse_args()

    baseline = pathlib.Path(args.baseline)
    out = pathlib.Path(args.out)

    if args.update:
        made = shots(args.base, baseline)
        print(f"baseline updated: {len(made)} screenshots")
        return 0

    made = shots(args.base, out)

    if not any(baseline.glob("*.png")):
        print("no baseline yet; creating one from this run")
        baseline.mkdir(parents=True, exist_ok=True)
        for f in made:
            (baseline / f.name).write_bytes(f.read_bytes())
        print(f"{len(made)} screenshots stored. Commit tests/visual/baseline/.")
        return 0

    failures = []
    for f in made:
        ref = baseline / f.name
        if not ref.exists():
            print(f"  NEW      {f.name} (no baseline; will be added on next --update)")
            continue
        ratio, note = compare(ref, f)
        if note:
            failures.append((f.name, note))
            print(f"  CHANGED  {f.name}: {note}")
        elif ratio > MAX_RATIO:
            failures.append((f.name, f"{ratio*100:.2f}% of pixels differ"))
            print(f"  CHANGED  {f.name}: {ratio*100:.2f}% of pixels differ")
        else:
            print(f"  ok       {f.name} ({ratio*100:.3f}%)")

    if failures:
        print(f"\n{len(failures)} page(s) changed visually.")
        print("If the change is intended, run with --update and commit the baseline.")
        return 1

    print(f"\nAll {len(made)} screenshots match the baseline.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
