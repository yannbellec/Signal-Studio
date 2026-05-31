#!/usr/bin/env python3
"""
BUILDER Source Estimate (LORETA) — MNE minimum_norm.apply_inverse.

Reads evoked.fif + forward.fif from work_dir.
Writes inverse_operator.fif, stc-lh.stc / stc-rh.stc, source_estimate_monitor.json,
optional brain PNG, result.json.
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

import numpy as np

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    read_json,
    render_source_estimate_brain_plot,
    write_json,
    write_source_estimate_monitor_json,
)

_METHODS = ("sLORETA", "eLORETA", "dSPM")


def _load_evoked(work_dir: Path):
    import mne

    for name in ("evoked.fif", "evoked-ave.fif", "evoked-diff.fif"):
        p = work_dir / name
        if p.exists():
            evoked = mne.read_evokeds(str(p), verbose=False)
            if not evoked:
                raise RuntimeError(f"Empty evoked in {name}")
            return evoked[0], name
    raise RuntimeError(
        "No evoked file in work dir (expected evoked.fif from IN A: Averaging or Channel Math)."
    )


def _load_forward(work_dir: Path):
    import mne

    p = work_dir / "forward.fif"
    if not p.exists():
        raise RuntimeError(
            "No forward.fif in work dir (connect IN B to Forward Model and Run it first)."
        )
    return mne.read_forward_solution(str(p), verbose=False)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: source_estimate_loreta_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        params = load_run_params(work_dir)
        method = (params.get("method") or "sLORETA").strip()
        if method not in _METHODS:
            method = "sLORETA"
        snr = float(params.get("snr", 3.0))
        if snr <= 0:
            snr = 3.0
        plot_brain = bool(params.get("plotBrain", True))

        import mne
        from mne.minimum_norm import apply_inverse, make_inverse_operator

        evoked, evoked_name = _load_evoked(work_dir)
        forward = _load_forward(work_dir)

        noise_cov = mne.make_ad_hoc_cov(
            evoked.info,
            std=dict(eeg=3e-6, mag=3e-6, eog=3e-4),
        )
        inv = make_inverse_operator(
            evoked.info,
            forward,
            noise_cov,
            loose=0.2,
            depth=0.8,
            verbose=False,
        )
        inv_path = work_dir / "inverse_operator.fif"
        inv.save(str(inv_path), overwrite=True)

        lambda2 = 1.0 / (snr**2)
        stc = apply_inverse(
            evoked,
            inv,
            lambda2=lambda2,
            method=method,
            pick_ori=None,
            verbose=False,
        )

        stc_base = work_dir / "stc"
        stc.save(str(stc_base), overwrite=True)

        data = np.asarray(stc.data)
        n_times = int(data.shape[1]) if data.ndim == 2 else 0
        n_vertices = int(data.shape[0]) if data.ndim == 2 else 0
        peak_amp = float(np.max(np.abs(data))) if data.size else 0.0
        peak_t_idx = int(np.argmax(np.abs(data).mean(axis=0))) if n_times > 0 else 0
        peak_time_s = float(stc.times[peak_t_idx]) if n_times > 0 else 0.0

        brain_png = work_dir / "source_estimate_brain.png"
        brain_ok = False
        if plot_brain:
            brain_ok = render_source_estimate_brain_plot(
                stc,
                method=method,
                snr=snr,
                peak_time_s=peak_time_s,
                out_png=brain_png,
            )

        write_source_estimate_monitor_json(
            work_dir,
            method=method,
            snr=snr,
            lambda2=lambda2,
            evoked_file=evoked_name,
            n_vertices=n_vertices,
            n_times=n_times,
            peak_amp=peak_amp,
            peak_time_s=peak_time_s,
            peak_t_idx=peak_t_idx,
            plot_png="source_estimate_brain.png" if brain_ok else "",
            plot_ok=brain_ok,
        )

        write_json(
            result_path,
            {
                "ok": True,
                "n_channels_before": int(evoked.info.get("nchan", 0)),
                "n_channels_after": n_vertices,
                "n_sources": n_vertices,
                "message": (
                    f"Source estimate ({method}, SNR={snr:g}): "
                    f"peak {peak_amp * 1e9:.1f} nAm at {peak_time_s * 1000:.0f} ms"
                ),
            },
        )
        return 0
    except Exception as exc:
        write_json(
            result_path,
            {"ok": False, "error": str(exc)},
        )
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())