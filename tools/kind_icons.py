#!/usr/bin/env python3
"""Default icons for marketplace entries that have none: one small scientific figure per kind.

Same sober style as the paper icons (assets/img/papers): white, grey axes, one blue line.
Writes assets/img/kinds/<kind>.png (256 x 256).

    python tools/kind_icons.py
"""
from __future__ import annotations

import pathlib

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
from matplotlib.patches import FancyBboxPatch, Wedge, Circle  # noqa: E402

BLUE = "#0f62fe"
GREY = "#8d8d8d"
LIGHT = "#c6c6c6"
OUT = pathlib.Path(__file__).resolve().parent.parent / "assets" / "img" / "kinds"


def axes_fig(axes_on: bool = True):
    fig = plt.figure(figsize=(2.56, 2.56), dpi=100)
    ax = fig.add_axes([0.14, 0.14, 0.76, 0.76])
    ax.set_xticks([])
    ax.set_yticks([])
    for side in ("top", "right"):
        ax.spines[side].set_visible(False)
    for side in ("left", "bottom"):
        ax.spines[side].set_color(GREY)
        ax.spines[side].set_linewidth(2)
        ax.spines[side].set_visible(axes_on)
    return fig, ax


def save(fig, name: str) -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    fig.savefig(OUT / f"{name}.png", dpi=100, facecolor="white")
    plt.close(fig)


def card() -> None:
    # A card = one processing step: a band-pass filter response over a noisy spectrum.
    f = np.linspace(0, 1, 400)
    rng = np.random.default_rng(3)
    raw = 0.55 + 0.08 * rng.standard_normal(f.size).cumsum() / 8
    gain = 1 / (1 + ((f - 0.45) / 0.18) ** 8)
    fig, ax = axes_fig()
    ax.plot(f, raw, color=LIGHT, lw=2)
    ax.plot(f, gain, color=BLUE, lw=3.5)
    ax.set_xlim(0, 1)
    ax.set_ylim(-0.05, 1.15)
    save(fig, "card")


def workflow() -> None:
    # A workflow = cards linked one after the other.
    fig, ax = axes_fig(axes_on=False)
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 10)
    boxes = [(0.4, 6.2), (3.6, 6.2), (3.6, 1.8), (6.8, 4.0)]
    for i, (x, y) in enumerate(boxes):
        ax.add_patch(FancyBboxPatch((x, y), 2.6, 1.8, boxstyle="round,pad=0.05,rounding_size=0.25",
                                    fc="white", ec=BLUE if i == 3 else GREY, lw=2.5))
        ax.plot([x + 0.4, x + 2.0], [y + 1.15, y + 1.15], color=LIGHT, lw=2.5)
    links = [((3.0, 7.1), (3.6, 7.1)), ((3.0, 7.1), (3.6, 2.7)), ((6.2, 7.1), (6.8, 4.9)), ((6.2, 2.7), (6.8, 4.9))]
    for (x0, y0), (x1, y1) in links:
        xs = np.linspace(x0, x1, 30)
        t = (xs - x0) / max(1e-6, x1 - x0)
        ys = y0 + (y1 - y0) * (3 * t ** 2 - 2 * t ** 3)
        ax.plot(xs, ys, color=GREY, lw=2)
    save(fig, "workflow")


def extension() -> None:
    # An extension = a panel added to the app: a window with a live trace.
    fig, ax = axes_fig(axes_on=False)
    ax.set_xlim(0, 10)
    ax.set_ylim(0, 10)
    ax.add_patch(FancyBboxPatch((0.6, 1.0), 8.8, 8.0, boxstyle="round,pad=0.05,rounding_size=0.4",
                                fc="white", ec=GREY, lw=2.5))
    ax.plot([0.6, 9.4], [7.6, 7.6], color=GREY, lw=2)
    for i, x in enumerate((1.4, 2.2, 3.0)):
        ax.add_patch(Circle((x, 8.3), 0.22, color=LIGHT))
    t = np.linspace(1.2, 8.8, 300)
    ax.plot(t, 4.3 + 1.6 * np.sin(2.3 * t) * np.exp(-0.12 * (t - 1.2)), color=BLUE, lw=3)
    save(fig, "extension")


def model() -> None:
    # A model = a classifier: two classes and the line that separates them.
    rng = np.random.default_rng(7)
    a = rng.normal([0.32, 0.34], 0.1, (26, 2))
    b = rng.normal([0.68, 0.66], 0.1, (26, 2))
    fig, ax = axes_fig()
    ax.scatter(a[:, 0], a[:, 1], s=26, color=LIGHT, edgecolors=GREY, linewidths=1)
    ax.scatter(b[:, 0], b[:, 1], s=26, color=BLUE, alpha=0.85, linewidths=0)
    x = np.linspace(0, 1, 10)
    ax.plot(x, 1.0 - x, color=BLUE, lw=3, ls="--")
    ax.set_xlim(0, 1)
    ax.set_ylim(0, 1)
    save(fig, "model")


def skin() -> None:
    # A skin / instrument = a card dressed as hardware: a knob with its scale.
    fig, ax = axes_fig(axes_on=False)
    ax.set_xlim(-1.3, 1.3)
    ax.set_ylim(-1.3, 1.3)
    ax.set_aspect("equal")
    ax.add_patch(Wedge((0, 0), 1.05, -45, 225, width=0.14, color=LIGHT))
    ax.add_patch(Wedge((0, 0), 1.05, 90, 225, width=0.14, color=BLUE))
    ax.add_patch(Circle((0, 0), 0.68, fc="white", ec=GREY, lw=2.5))
    ang = np.deg2rad(90)
    ax.plot([0, 0.5 * np.cos(ang)], [0, 0.5 * np.sin(ang)], color=BLUE, lw=4, solid_capstyle="round")
    for d in np.linspace(-45, 225, 10):
        r = np.deg2rad(d)
        ax.plot([1.14 * np.cos(r), 1.26 * np.cos(r)], [1.14 * np.sin(r), 1.26 * np.sin(r)], color=GREY, lw=1.5)
    save(fig, "skin")


def paper() -> None:
    # A paper without its own figure: an ERP wave with its baseline.
    t = np.linspace(-0.2, 0.8, 400)
    erp = (-1.0 * np.exp(-((t - 0.10) / 0.035) ** 2) + 2.4 * np.exp(-((t - 0.35) / 0.09) ** 2)
           - 0.6 * np.exp(-((t - 0.6) / 0.08) ** 2))
    fig, ax = axes_fig()
    ax.axhline(0, color=LIGHT, lw=1.5)
    ax.axvline(0, color=LIGHT, lw=1.5, ls="--")
    ax.plot(t, erp, color=BLUE, lw=3.5)
    ax.set_xlim(-0.2, 0.8)
    ax.set_ylim(-1.6, 2.8)
    save(fig, "paper")


if __name__ == "__main__":
    for fn in (card, workflow, extension, model, skin, paper):
        fn()
    print("written:", ", ".join(sorted(p.name for p in OUT.glob("*.png"))))
