#!/usr/bin/env python3
"""Default pictures for marketplace entries that have none: one real result per kind.

Every figure is computed from a real EEG recording (PhysioNet EEGBCI, subject 1, run 3:
open/close left or right fist), in the same sober style as the paper figures
(assets/img/papers): white, grey axes, blue data. Writes assets/img/kinds/<kind>.png (256 x 256).

    python tools/kind_icons.py path/to/S001R03.edf

Needs mne, numpy, scipy, matplotlib (the Signal Studio Python has them).
"""
from __future__ import annotations

import pathlib
import sys

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import mne  # noqa: E402
import numpy as np  # noqa: E402
from scipy.signal import welch, spectrogram  # noqa: E402

BLUE = "#0f62fe"
GREY = "#8d8d8d"
LIGHT = "#c6c6c6"
OUT = pathlib.Path(__file__).resolve().parent.parent / "assets" / "img" / "kinds"


def new_fig(axes_on: bool = True):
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


def main(edf: str) -> None:
    raw = mne.io.read_raw_edf(edf, preload=True, verbose="ERROR")
    raw.rename_channels(lambda c: c.strip(".").upper())
    sf = raw.info["sfreq"]
    pick = lambda name: raw.ch_names.index(name)  # noqa: E731

    # card: a card = one processing step. Spectrum of Cz before (grey) and after (blue) a 1-30 Hz band-pass.
    filt = raw.copy().filter(1.0, 30.0, verbose="ERROR")
    x_raw = raw.get_data(picks=[pick("CZ")])[0]
    x_f = filt.get_data(picks=[pick("CZ")])[0]
    f, p_raw = welch(x_raw, sf, nperseg=int(2 * sf))
    _, p_f = welch(x_f, sf, nperseg=int(2 * sf))
    keep = (f > 0.3) & (f < 70)
    fig, ax = new_fig()
    ax.plot(f[keep], 10 * np.log10(p_raw[keep]), color=LIGHT, lw=2)
    ax.plot(f[keep], 10 * np.log10(p_f[keep]), color=BLUE, lw=2.5)
    ax.set_xlim(0, 70)
    ax.set_ylim(10 * np.log10(p_raw[keep]).min() - 25, 10 * np.log10(p_raw[keep]).max() + 3)
    save(fig, "card")

    # workflow: a whole pipeline = raw signal in, clean signal out (4 s of C3, offset for clarity).
    seg = slice(int(20 * sf), int(24 * sf))
    t = np.arange(seg.stop - seg.start) / sf
    a = raw.get_data(picks=[pick("C3")])[0][seg] * 1e6
    b = filt.get_data(picks=[pick("C3")])[0][seg] * 1e6
    fig, ax = new_fig(axes_on=False)
    off = 3.5 * max(a.std(), b.std())
    ax.plot(t, a - a.mean() + off / 2, color=LIGHT, lw=1.6)
    ax.plot(t, b - b.mean() - off / 2, color=BLUE, lw=2)
    ax.set_xlim(t[0], t[-1])
    save(fig, "workflow")

    # extension: a panel of the app = several channels of the recording.
    chans = ["FC3", "C3", "CZ", "C4", "FC4"]
    seg = slice(int(40 * sf), int(43 * sf))
    t = np.arange(seg.stop - seg.start) / sf
    data = filt.get_data(picks=[pick(c) for c in chans])[:, seg] * 1e6
    fig, ax = new_fig(axes_on=False)
    off = 3.2 * data.std(axis=1).max()
    for i, row in enumerate(data):
        ax.plot(t, row - row.mean() + i * off, color=BLUE if i == 2 else GREY, lw=1.8 if i == 2 else 1.3)
    ax.set_xlim(t[0], t[-1])
    save(fig, "extension")

    events, ev_id = mne.events_from_annotations(raw, verbose="ERROR")
    moves = {k: v for k, v in ev_id.items() if k in ("T1", "T2")}

    # model: what a decoder reads = where the 8-13 Hz (alpha/mu) power is, over the scalp.
    topo = raw.copy().pick("eeg")
    topo.set_montage(mne.channels.make_standard_montage("standard_1005"), match_case=False, on_missing="ignore")
    f_, pxx = welch(topo.get_data(), sf, nperseg=int(2 * sf), axis=-1)
    band = (f_ >= 8) & (f_ <= 13)
    power = 10 * np.log10(pxx[:, band].mean(axis=1))
    fig = plt.figure(figsize=(2.56, 2.56), dpi=100)
    ax = fig.add_axes([0.04, 0.04, 0.92, 0.92])
    power = power - np.median(power)
    lim = np.percentile(np.abs(power), 95)
    mne.viz.plot_topomap(power, topo.info, axes=ax, show=False, cmap="RdBu_r", vlim=(-lim, lim), contours=4,
                         sensors=False, outlines="head")
    save(fig, "model")

    # skin: an instrument card = a live view; event-related power at C3 around the movement cues
    # (time-frequency, baseline -1..0 s): the 8-30 Hz drop while the fist moves.
    ep = mne.Epochs(raw, events, event_id=moves, tmin=-1.0, tmax=3.0, baseline=None, preload=True, verbose="ERROR")
    freqs = np.arange(4.0, 36.0, 1.0)
    tfr = mne.time_frequency.tfr_morlet(ep, freqs=freqs, n_cycles=freqs / 2.0, picks=["C3"], return_itc=False,
                                        average=True, verbose="ERROR")
    tfr.apply_baseline((-1.0, 0.0), mode="logratio", verbose="ERROR")
    z = tfr.data[0]
    fig, ax = new_fig()
    lim = np.percentile(np.abs(z), 97)
    ax.pcolormesh(tfr.times, freqs, z, cmap="RdBu_r", vmin=-lim, vmax=lim, shading="gouraud")
    ax.axvline(0, color=GREY, lw=1.5, ls="--")
    save(fig, "skin")

    # paper: a paper without its own figure = an event-related average (Cz, all movement cues).
    lp = raw.copy().filter(0.5, 8.0, verbose="ERROR")
    ep = mne.Epochs(lp, events, event_id=moves,
                    tmin=-0.2, tmax=0.8, baseline=(-0.2, 0), preload=True, verbose="ERROR")
    erp = ep.average(picks=["CZ"]).data[0] * 1e6
    tt = ep.times
    fig, ax = new_fig()
    ax.axhline(0, color=LIGHT, lw=1.5)
    ax.axvline(0, color=LIGHT, lw=1.5, ls="--")
    ax.plot(tt, erp, color=BLUE, lw=2.5)
    ax.set_xlim(tt[0], tt[-1])
    save(fig, "paper")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1])
    print("written:", ", ".join(sorted(p.name for p in OUT.glob("*.png"))))
