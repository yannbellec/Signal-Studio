#!/usr/bin/env python3
"""
BUILDER Basic Stats (T-Test) — scipy ttest_ind / ttest_rel on trial mean amplitudes.

Reads epochs_inputs/epochs_input_0.fif (cond A) and epochs_input_1.fif (cond B).
For one channel and a time window (ms), computes per-epoch mean amplitude in the window,
then runs Student's t-test (independent or paired).
"""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

import numpy as np

from reject_common import read_json, write_basic_stats_monitor_json, write_json
from signalstudio_sdk.reject_io import load_run_params


def _collect_epoch_inputs(work_dir: Path) -> list[Path]:
    inputs_dir = work_dir / "epochs_inputs"
    if not inputs_dir.is_dir():
        return []
    return sorted(inputs_dir.glob("epochs_input_*.fif"))


def _align_epochs(epochs_a, epochs_b):
    if list(epochs_a.ch_names) != list(epochs_b.ch_names):
        common = [c for c in epochs_a.ch_names if c in epochs_b.ch_names]
        if len(common) < 1:
            raise RuntimeError("IN A and IN B need at least one matching channel name.")
        epochs_a = epochs_a.copy().pick(common)
        epochs_b = epochs_b.copy().pick(common)

    if len(epochs_a.times) != len(epochs_b.times):
        tmin = max(float(epochs_a.tmin), float(epochs_b.tmin))
        tmax = min(float(epochs_a.times[-1]), float(epochs_b.times[-1]))
        if tmax <= tmin:
            raise RuntimeError("IN A and IN B epochs must overlap in time.")
        epochs_a = epochs_a.copy().crop(tmin=tmin, tmax=tmax)
        epochs_b = epochs_b.copy().crop(tmin=tmin, tmax=tmax)

    return epochs_a, epochs_b


def _trial_means_in_window(epochs, channel: str, tmin_ms: float, tmax_ms: float) -> np.ndarray:
    if channel not in epochs.ch_names:
        raise RuntimeError(f"Channel '{channel}' not found in epochs.")
    ch_idx = epochs.ch_names.index(channel)
    tmin_s = float(tmin_ms) / 1000.0
    tmax_s = float(tmax_ms) / 1000.0
    times = np.asarray(epochs.times, dtype=np.float64)
    mask = (times >= tmin_s) & (times <= tmax_s)
    if not np.any(mask):
        raise RuntimeError(
            f"Time window {tmin_ms:.0f}–{tmax_ms:.0f} ms has no samples "
            f"(epoch range {times[0]*1000:.0f}–{times[-1]*1000:.0f} ms)."
        )
    data = epochs.get_data()[:, ch_idx, :][:, mask]
    return np.mean(data, axis=1)


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: basic_stats_ttest_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        from scipy import stats

        params = load_run_params(work_dir)
        channel = str(params.get("channel", "")).strip()
        tmin_ms = float(params.get("tminMs", params.get("tmin_ms", 250)))
        tmax_ms = float(params.get("tmaxMs", params.get("tmax_ms", 350)))
        if tmax_ms <= tmin_ms:
            raise RuntimeError("tmax (ms) must be greater than tmin (ms).")
        test_type = str(params.get("testType", params.get("test_type", "independent"))).strip().lower()
        paired = test_type in ("paired", "rel", "related", "apparie", "apparié")
        alpha = float(params.get("alpha", 0.05))

        paths = _collect_epoch_inputs(work_dir)
        if len(paths) < 2:
            raise RuntimeError(
                "Need epochs_input_0.fif and epochs_input_1.fif (connect IN A and IN B with Epoching)."
            )

        import mne

        epochs_a = mne.read_epochs(str(paths[0]), preload=True, verbose=False)
        epochs_b = mne.read_epochs(str(paths[1]), preload=True, verbose=False)
        epochs_a, epochs_b = _align_epochs(epochs_a, epochs_b)

        if not channel:
            eeg = [c for c in epochs_a.ch_names if c.upper() not in ("STI", "STATUS", "MISC")]
            channel = eeg[0] if eeg else epochs_a.ch_names[0]

        amps_a = _trial_means_in_window(epochs_a, channel, tmin_ms, tmax_ms)
        amps_b = _trial_means_in_window(epochs_b, channel, tmin_ms, tmax_ms)

        n_a = int(len(amps_a))
        n_b = int(len(amps_b))
        if n_a < 2 or n_b < 2:
            raise RuntimeError(f"Need >=2 trials per condition (A={n_a}, B={n_b}).")

        if paired:
            n = min(n_a, n_b)
            if n_a != n_b:
                amps_a = amps_a[:n]
                amps_b = amps_b[:n]
            res = stats.ttest_rel(amps_a, amps_b)
            test_label = "paired"
            df = float(n - 1)
        else:
            res = stats.ttest_ind(amps_a, amps_b, equal_var=False)
            test_label = "independent"
            df = float(n_a + n_b - 2)

        t_stat = float(res.statistic)
        p_val = float(res.pvalue)
        if hasattr(res, "df") and res.df is not None:
            try:
                df = float(res.df)
            except (TypeError, ValueError):
                pass

        significant = p_val < alpha
        cond_a = paths[0].stem.replace("epochs_input_", "cond_")
        cond_b = paths[1].stem.replace("epochs_input_", "cond_")

        write_basic_stats_monitor_json(
            work_dir,
            channel=channel,
            tmin_ms=tmin_ms,
            tmax_ms=tmax_ms,
            test_type=test_label,
            n_epochs_a=n_a,
            n_epochs_b=n_b,
            mean_a=float(np.mean(amps_a)),
            mean_b=float(np.mean(amps_b)),
            std_a=float(np.std(amps_a, ddof=1)) if n_a > 1 else 0.0,
            std_b=float(np.std(amps_b, ddof=1)) if n_b > 1 else 0.0,
            t_statistic=t_stat,
            p_value=p_val,
            df=df,
            alpha=alpha,
            significant=significant,
            condition_a=cond_a,
            condition_b=cond_b,
        )

        write_json(
            result_path,
            {
                "ok": True,
                "message": (
                    f"t={t_stat:.3f}, p={p_val:.4g}, df={df:.0f} "
                    f"({'sig' if significant else 'ns'} @ {alpha})"
                ),
                "epochs_before": n_a,
                "epochs_after": n_b,
                "t": t_stat,
                "p": p_val,
                "df": df,
            },
        )
        print(result_path.read_text(encoding="utf-8"))
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())