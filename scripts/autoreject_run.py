#!/usr/bin/env python3
"""
BUILDER AutoReject (Smart Cleaning) — autoreject package on MNE Epochs.

Requires epochs.fif from an Epoching Run upstream (no implicit epoching).
Writes cleaned eeg.f32, reject_log.json, epochs_clean.fif, result.json
"""
from __future__ import annotations

import sys
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from signalstudio_sdk.reject_io import load_run_params
from reject_common import (
    build_raw_from_workdir,
    load_epochs_bundle,
    load_meta,
    read_json,
    save_epochs_bundle,
    stitch_epochs_to_continuous,
    volts_to_uv,
    write_eeg_f32,
    write_json,
    write_reject_log,
)


def _normalize_consensus(value) -> np.ndarray:
    """autoreject.AutoReject expects an array; UI sends a single fraction."""
    if value is None:
        return np.linspace(0.0, 1.0, 11)
    if isinstance(value, (list, tuple)):
        arr = np.asarray([float(x) for x in value], dtype=float)
    else:
        c = max(0.0, min(1.0, float(value)))
        arr = np.asarray([c], dtype=float)
    return np.clip(arr, 0.0, 1.0)


def _normalize_n_interpolate(value, *, interpolate: bool) -> np.ndarray:
    if not interpolate:
        return np.asarray([0], dtype=int)
    if value is None:
        return np.asarray([1, 4, 8], dtype=int)
    if isinstance(value, (list, tuple)):
        vals = [max(0, int(x)) for x in value]
    else:
        vals = [max(0, int(value))]
    out = sorted({v for v in vals})
    if not out or out == [0]:
        out = [1, 4, 8]
    return np.asarray(out, dtype=int)


def _ensure_autoreject():
    try:
        from autoreject import AutoReject  # noqa: F401
    except ImportError as exc:
        raise RuntimeError(
            "autoreject is not installed. pip install autoreject (MNE ecosystem)."
        ) from exc


def _load_epochs(work_dir: Path):
    if (work_dir / "epochs.fif").exists():
        return load_epochs_bundle(work_dir)
    raise FileNotFoundError(
        "Missing Epoching upstream. Run Epoching before AutoReject (epochs.fif required)."
    )


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: autoreject_run.py <work_dir>", file=sys.stderr)
        return 2
    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        _ensure_autoreject()
        from autoreject import AutoReject, read_auto_reject

        params = load_run_params(work_dir)
        meta = load_meta(work_dir)
        n_ch = int(meta["n_channels"])
        n_samp = int(meta["n_samples"])

        epochs = _load_epochs(work_dir)
        n_before = len(epochs)

        consensus = _normalize_consensus(params.get("consensus", 0.5))
        interpolate = bool(params.get("interpolate", True))
        n_interpolate = _normalize_n_interpolate(
            params.get("nInterpolate"), interpolate=interpolate
        )

        cv = int(params.get("cv", 10))
        cv = max(2, min(cv, 50))
        mode = (params.get("mode") or "fast").strip().lower()
        n_jobs = int(params.get("nJobs", 1))
        random_state = int(params.get("randomState", 42))

        ar_kwargs: dict = {
            "n_interpolate": n_interpolate,
            "consensus": consensus,
            "cv": cv,
            "random_state": random_state,
            "n_jobs": n_jobs,
            "picks": "eeg",
        }
        if mode in ("exhaustive", "bayesian", "bayes"):
            ar_kwargs["thresh_method"] = "bayesian_optimization"
        else:
            ar_kwargs["thresh_method"] = "random_search"

        ar_kwargs["consensus"] = np.atleast_1d(np.asarray(ar_kwargs["consensus"], dtype=float))
        ar_kwargs["n_interpolate"] = np.atleast_1d(
            np.asarray(ar_kwargs["n_interpolate"], dtype=int)
        )

        ar = AutoReject(**ar_kwargs)
        epochs_clean, reject_log = ar.fit_transform(epochs, return_log=True)

        n_after = len(epochs_clean)
        n_dropped = n_before - n_after

        save_epochs_bundle(work_dir, epochs_clean)
        epochs_clean.save(work_dir / "epochs_clean.fif", overwrite=True)
        write_reject_log(work_dir, reject_log)

        sfreq = float(meta["sfreq"])
        concat_v = stitch_epochs_to_continuous(epochs_clean, n_samp, sfreq)
        write_eeg_f32(work_dir, volts_to_uv(concat_v))

        n_interp_str = ",".join(str(x) for x in n_interpolate)
        summary = (
            f"AutoReject: {n_after}/{n_before} epochs kept"
            + (f", {n_dropped} dropped" if n_dropped else "")
            + f", cv={cv}, n_interpolate=[{n_interp_str}]"
        )
        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs_before": n_before,
                "n_epochs_after": n_after,
                "n_epochs_dropped": n_dropped,
                "consensus": consensus.tolist(),
                "interpolate": interpolate,
                "cv": cv,
                "n_interpolate": n_interpolate.tolist(),
                "mode": mode,
                "message": summary,
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(f"autoreject_run: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())