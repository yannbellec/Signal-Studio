"""Draw the data figures used on the home and software pages.

Every figure on those pages is computed from a public recording, not
drawn by hand: the PhysioNet EEG Motor Movement/Imagery dataset
(Schalk et al., 2004; Goldberger et al., 2000), fetched by MNE-Python.

    python tools/make_site_figures.py

writes the SVGs into assets/fig/ and pastes them between the
<!-- fig:NAME --> ... <!-- /fig:NAME --> markers of the pages, so they
are inline and follow the light and dark themes (colours come from the
page's CSS variables, never from the SVG).

Needs mne, numpy and scipy. The first run downloads about 20 MB.
"""
from __future__ import annotations

import pathlib
import re

import mne
import numpy as np

ROOT = pathlib.Path(__file__).resolve().parents[1]
OUT = ROOT / "assets" / "fig"
SUBJECTS = list(range(1, 9))  # S001..S008
mne.set_log_level("ERROR")


def load(subject: int, run: int) -> mne.io.Raw:
    path = mne.datasets.eegbci.load_data(subject, [run], update_path=False)[0]
    raw = mne.io.read_raw_edf(path, preload=True)
    mne.datasets.eegbci.standardize(raw)
    return raw


def poly(xs, ys) -> str:
    return " ".join(f"{x:.1f},{y:.1f}" for x, y in zip(xs, ys))


def decimate_minmax(y: np.ndarray, n_px: int) -> tuple[np.ndarray, np.ndarray]:
    """Keep the min and max of each pixel column so peaks survive."""
    edges = np.linspace(0, len(y), n_px + 1).astype(int)
    xs, ys = [], []
    for i in range(n_px):
        seg = y[edges[i]:edges[i + 1]]
        if not len(seg):
            continue
        a, b = int(np.argmin(seg)), int(np.argmax(seg))
        for j in sorted((a, b)):
            xs.append(edges[i] + j)
            ys.append(seg[j])
    return np.asarray(xs), np.asarray(ys)


# --------------------------------------------------------------------------
# 1. Hero: eight channels of S001 run 3, raw and after Band Pass + CAR
# --------------------------------------------------------------------------
def fig_traces() -> str:
    raw = load(1, 3)
    sf = raw.info["sfreq"]
    picks = ["Fz", "FC3", "C3", "Cz", "C4", "Pz", "O1", "O2"]
    filt = raw.copy().filter(1.0, 40.0, fir_design="firwin")
    filt.set_eeg_reference("average")
    # a 5 s window that starts 1.5 s before the first movement cue after 30 s
    cue = min(a["onset"] for a in raw.annotations if a["description"] in ("T1", "T2") and a["onset"] > 30)
    t0, dur = round(cue - 1.5, 2), 5.0
    a, b = int(t0 * sf), int((t0 + dur) * sf)
    W, H, left, top, right, bottom = 720, 400, 46, 14, 12, 34
    pw, ph = W - left - right, H - top - bottom
    row = ph / len(picks)
    uv_per_row = 140.0  # µV spanned by one row
    g = []
    for k, ch in enumerate(picks):
        y0 = top + row * (k + 0.5)
        r = raw.get_data(picks=[ch])[0, a:b] * 1e6
        f = filt.get_data(picks=[ch])[0, a:b] * 1e6
        r = r - np.median(r)
        f = f - np.median(f)
        for sig, cls in ((r, "fg-raw"), (f, "fg-filt")):
            xi, yi = decimate_minmax(sig, 230)
            xs = left + xi / (b - a) * pw
            ys = y0 - np.clip(yi, -uv_per_row, uv_per_row) / uv_per_row * row * 0.95
            extra = " pathLength=\"1\"" if cls == "fg-filt" else ""
            g.append(f'<polyline class="{cls}"{extra} points="{poly(xs, ys)}"/>')
        g.append(f'<text class="fg-lab" x="{left - 8}" y="{y0 + 4:.1f}" text-anchor="end">{ch}</text>')
    # event markers from the recording's own annotations
    for ann in raw.annotations:
        if t0 <= ann["onset"] <= t0 + dur and ann["description"] in ("T0", "T1", "T2"):
            x = left + (ann["onset"] - t0) / dur * pw
            g.append(f'<line class="fg-evt" x1="{x:.1f}" y1="{top}" x2="{x:.1f}" y2="{top + ph}"/>')
            g.append(f'<text class="fg-evt-lab" x="{x + 4:.1f}" y="{top + 10}">{ann["description"]}</text>')
    # time axis
    for s in range(int(dur) + 1):
        x = left + s / dur * pw
        g.append(f'<line class="fg-tick" x1="{x:.1f}" y1="{top + ph}" x2="{x:.1f}" y2="{top + ph + 5}"/>')
        g.append(f'<text class="fg-lab" x="{x:.1f}" y="{top + ph + 18}" text-anchor="middle">{t0 + s:.1f}</text>')
    g.append(f'<text class="fg-lab" x="{W - right}" y="{H - 2}" text-anchor="end">time (s)</text>')
    # scale bar: 50 µV
    sb = 50.0 / uv_per_row * row * 0.95
    x = W - right - 2
    g.append(f'<line class="fg-axis" x1="{x}" y1="{top + 4}" x2="{x}" y2="{top + 4 + sb:.1f}"/>')
    g.append(f'<text class="fg-lab" x="{x - 5}" y="{top + 4 + sb / 2 + 4:.1f}" text-anchor="end">50 µV</text>')
    return svg(W, H, "".join(g), "fig-traces",
               "Eight EEG channels of PhysioNet subject S001, run 3: the raw signal in grey, "
               "the same signal after a 1 to 40 Hz band-pass and a common average reference in colour. "
               "The dashed line is a cue stored in the file.")


# --------------------------------------------------------------------------
# 2. Eyes open vs eyes closed: occipital PSD over eight subjects
# --------------------------------------------------------------------------
def group_psd(run: int, picks: list[str]) -> tuple[np.ndarray, np.ndarray]:
    out, freqs = [], None
    for s in SUBJECTS:
        raw = load(s, run)
        sp = raw.compute_psd(method="welch", fmin=1, fmax=40, n_fft=320, picks=picks)
        p, freqs = sp.get_data(return_freqs=True)
        out.append(10 * np.log10(p.mean(axis=0) * 1e12))  # dB re 1 µV^2/Hz
    return freqs, np.asarray(out)


def fig_alpha() -> str:
    picks = ["O1", "Oz", "O2"]
    f, eo = group_psd(1, picks)
    _, ec = group_psd(2, picks)
    W, H, left, top, right, bottom = 560, 300, 50, 16, 16, 40
    pw, ph = W - left - right, H - top - bottom
    lo = np.floor(min(eo.mean(0).min(), ec.mean(0).min()) / 5) * 5 - 5
    hi = np.ceil(max(eo.mean(0).max(), ec.mean(0).max()) / 5) * 5 + 5
    X = lambda v: left + (v - 1) / 39 * pw
    Y = lambda v: top + ph - (v - lo) / (hi - lo) * ph
    g = [f'<rect class="fg-band" x="{X(8):.1f}" y="{top}" width="{X(13) - X(8):.1f}" height="{ph}"/>',
         f'<text class="fg-lab" x="{(X(8) + X(13)) / 2:.1f}" y="{top + 12}" text-anchor="middle">alpha</text>']
    for v in np.arange(lo, hi + 0.1, 10):
        g.append(f'<line class="fg-grid" x1="{left}" y1="{Y(v):.1f}" x2="{left + pw}" y2="{Y(v):.1f}"/>')
        g.append(f'<text class="fg-lab" x="{left - 6}" y="{Y(v) + 4:.1f}" text-anchor="end">{v:.0f}</text>')
    for v in (1, 10, 20, 30, 40):
        g.append(f'<text class="fg-lab" x="{X(v):.1f}" y="{top + ph + 16}" text-anchor="middle">{v}</text>')
    for data, cls in ((eo, "fg-b"), (ec, "fg-a")):
        m = data.mean(0)
        sem = data.std(0, ddof=1) / np.sqrt(len(data))
        up = poly(X(f), Y(m + sem))
        dn = poly(X(f[::-1]), Y((m - sem)[::-1]))
        g.append(f'<polygon class="{cls}-area" points="{up} {dn}"/>')
        g.append(f'<polyline class="{cls}" points="{poly(X(f), Y(m))}"/>')
    g.append(f'<line class="fg-axis" x1="{left}" y1="{top + ph}" x2="{left + pw}" y2="{top + ph}"/>')
    g.append(f'<text class="fg-lab" x="{left + pw}" y="{H - 4}" text-anchor="end">frequency (Hz)</text>')
    g.append(f'<text class="fg-lab" x="12" y="{top + ph / 2:.0f}" text-anchor="middle" '
             f'transform="rotate(-90 12 {top + ph / 2:.0f})">power (dB µV²/Hz)</text>')
    k = int(np.argmin(np.abs(f - 25)))
    g.append(f'<text class="fg-key-a" x="{X(15):.1f}" y="{Y(ec.mean(0)[int(np.argmin(np.abs(f - 10)))]) - 4:.1f}">eyes closed</text>')
    g.append(f'<text class="fg-key-b" x="{X(25):.1f}" y="{Y(eo.mean(0)[k]) - 10:.1f}">eyes open</text>')
    return svg(W, H, "".join(g), "fig-alpha",
               "Power spectrum over O1, Oz and O2, mean of eight subjects with the standard error shaded. "
               "With the eyes closed, power rises around 10 Hz: the alpha rhythm.")


# --------------------------------------------------------------------------
# 3. What a filter did: PSD of Cz before and after Band Pass 1-40 Hz
# --------------------------------------------------------------------------
def fig_filter() -> str:
    raw = load(1, 3)
    filt = raw.copy().filter(1.0, 40.0, fir_design="firwin")
    kw = dict(method="welch", fmin=0.2, fmax=80, n_fft=640, picks=["Cz"])
    p0, f = raw.compute_psd(**kw).get_data(return_freqs=True)
    p1, _ = filt.compute_psd(**kw).get_data(return_freqs=True)
    d0, d1 = 10 * np.log10(p0[0] * 1e12), 10 * np.log10(p1[0] * 1e12)
    W, H, left, top, right, bottom = 560, 300, 50, 16, 16, 40
    pw, ph = W - left - right, H - top - bottom
    lo, hi = np.floor(d1.min() / 10) * 10, np.ceil(d0.max() / 10) * 10 + 5
    X = lambda v: left + v / 80 * pw
    Y = lambda v: top + ph - (np.clip(v, lo, hi) - lo) / (hi - lo) * ph
    g = [f'<rect class="fg-band" x="{X(1):.1f}" y="{top}" width="{X(40) - X(1):.1f}" height="{ph}"/>',
         f'<text class="fg-lab" x="{X(20.5):.1f}" y="{top + 12}" text-anchor="middle">passband 1 to 40 Hz</text>']
    for v in np.arange(lo, hi + 0.1, 20):
        g.append(f'<line class="fg-grid" x1="{left}" y1="{Y(v):.1f}" x2="{left + pw}" y2="{Y(v):.1f}"/>')
        g.append(f'<text class="fg-lab" x="{left - 6}" y="{Y(v) + 4:.1f}" text-anchor="end">{v:.0f}</text>')
    for v in (0, 20, 40, 60, 80):
        g.append(f'<text class="fg-lab" x="{X(v):.1f}" y="{top + ph + 16}" text-anchor="middle">{v}</text>')
    g.append(f'<polyline class="fg-b" points="{poly(X(f), Y(d0))}"/>')
    g.append(f'<polyline class="fg-a" points="{poly(X(f), Y(d1))}"/>')
    g.append(f'<line class="fg-axis" x1="{left}" y1="{top + ph}" x2="{left + pw}" y2="{top + ph}"/>')
    g.append(f'<text class="fg-lab" x="{left + pw}" y="{H - 4}" text-anchor="end">frequency (Hz)</text>')
    g.append(f'<text class="fg-lab" x="12" y="{top + ph / 2:.0f}" text-anchor="middle" '
             f'transform="rotate(-90 12 {top + ph / 2:.0f})">power (dB µV²/Hz)</text>')
    k = int(np.argmin(np.abs(f - 62)))
    g.append(f'<text class="fg-key-b" x="{X(62):.1f}" y="{Y(d0[k]) - 10:.1f}">before</text>')
    k = int(np.argmin(np.abs(f - 55)))
    g.append(f'<text class="fg-key-a" x="{X(50):.1f}" y="{Y(d1[k]) + 18:.1f}">after</text>')
    return svg(W, H, "".join(g), "fig-filter",
               "Power spectrum of channel Cz, subject S001 run 3, before and after a 1 to 40 Hz band-pass. "
               "Inside the passband the two curves overlap; outside it the power drops.")


def svg(w: int, h: int, body: str, cls: str, desc: str) -> str:
    return (f'<svg class="fig {cls}" viewBox="0 0 {w} {h}" role="img" aria-label="{desc}" '
            f'preserveAspectRatio="xMidYMid meet" xmlns="http://www.w3.org/2000/svg">{body}</svg>')


def paste(page: pathlib.Path, name: str, content: str) -> None:
    text = page.read_text(encoding="utf-8")
    pat = re.compile(rf"(<!-- fig:{name} -->).*?(<!-- /fig:{name} -->)", re.S)
    if not pat.search(text):
        return
    text = pat.sub(lambda m: m.group(1) + content + m.group(2), text)
    page.write_text(text, encoding="utf-8")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    figs = {"traces": fig_traces(), "alpha": fig_alpha(), "filter": fig_filter()}
    pages = [ROOT / "index.html", ROOT / "software" / "index.html"]
    for name, s in figs.items():
        (OUT / f"{name}.svg").write_text(s, encoding="utf-8")
        for p in pages:
            paste(p, name, s)
        print(f"{name}: {len(s) / 1024:.0f} kB")


if __name__ == "__main__":
    main()
