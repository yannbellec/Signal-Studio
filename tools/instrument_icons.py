#!/usr/bin/env python3
"""Marketplace pictures of the instruments: a square view of each instrument's own window
(assets/img/instruments/<slug>.png, the real instrument on a real EEG recording), cropped on
its main display. Writes assets/img/instruments/icon-<slug>.png (256 x 256).

    python tools/instrument_icons.py
"""
import pathlib

from PIL import Image

DIR = pathlib.Path(__file__).resolve().parent.parent / "assets" / "img" / "instruments"
# Crop box (left, top, right, bottom) on the 1200 px window shot: the response curve, the band
# above its threshold, the head map of channel quality, the gate on the signal and its envelope.
CROPS = {
    "frequency-filter": (220, 70, 720, 570),
    "band-dynamics": (540, 40, 1060, 560),
    "signal-quality": (700, 250, 1080, 630),
    "burst-gate": (40, 60, 540, 560),
}

if __name__ == "__main__":
    for slug, box in CROPS.items():
        img = Image.open(DIR / f"{slug}.png").convert("RGB").crop(box).resize((256, 256), Image.LANCZOS)
        img.save(DIR / f"icon-{slug}.png")
        print("written", f"icon-{slug}.png")
