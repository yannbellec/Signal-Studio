#!/usr/bin/env python3
"""
BUILDER Cluster Permutation Stats — MNE spatio_temporal_cluster_test.

Reads epochs_inputs/epochs_input_0.fif (cond A) and epochs_input_1.fif (cond B).
Writes cluster_permutation_monitor.json (diff ERP + stat_mask), cluster_permutation_mask.json, result.json.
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
    write_cluster_permutation_monitor_json,
    write_json,
)


def _collect_epoch_inputs(work_dir: Path) -> list[Path]:
    inputs_dir = work_dir / "epochs_inputs"
    if not inputs_dir.is_dir():
        return []
    return sorted(inputs_dir.glob("epochs_input_*.fif"))


def _align_epochs(epochs_a, epochs_b):
    import mne

    if list(epochs_a.ch_names) != list(epochs_b.ch_names):
        common = [c for c in epochs_a.ch_names if c in epochs_b.ch_names]
        if len(common) < 3:
            raise RuntimeError("IN A and IN B need at least 3 matching channel names.")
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


def main() -> int:
    if len(sys.argv) < 2:
        print("usage: cluster_permutation_run.py <work_dir>", file=sys.stderr)
        return 2

    work_dir = Path(sys.argv[1])
    result_path = work_dir / "result.json"
    try:
        import mne
        from mne import combine_evoked
        from mne.stats import spatio_temporal_cluster_test

        params = load_run_params(work_dir)
        p_thresh = float(params.get("pValueThreshold", 0.05))
        n_perm = int(params.get("nPermutations", 1000))
        n_perm = max(100, min(10000, n_perm))

        paths = _collect_epoch_inputs(work_dir)
        if len(paths) < 2:
            raise RuntimeError(
                "Need epochs_input_0.fif and epochs_input_1.fif (connect IN A and IN B with Epoching)."
            )

        epochs_a = mne.read_epochs(str(paths[0]), preload=True, verbose=False)
        epochs_b = mne.read_epochs(str(paths[1]), preload=True, verbose=False)
        epochs_a, epochs_b = _align_epochs(epochs_a, epochs_b)

        n_a = len(epochs_a)
        n_b = len(epochs_b)
        if n_a < 2 or n_b < 2:
            raise RuntimeError(f"Need >=2 epochs per condition (A={n_a}, B={n_b}).")

        data_a = epochs_a.get_data()
        data_b = epochs_b.get_data()
        if data_a.shape[1:] != data_b.shape[1:]:
            raise RuntimeError("Aligned epochs must share n_channels and n_times.")

        X = [data_a, data_b]
        n_channels, n_times = data_a.shape[1], data_a.shape[2]

        F_obs, clusters, cluster_p_values, _H0 = spatio_temporal_cluster_test(
            X,
            n_permutations=n_perm,
            tail=0,
            n_jobs=1,
            seed=42,
            verbose=False,
        )

        mask = np.zeros((n_channels, n_times), dtype=np.int8)
        n_sig = 0
        for cl, pval in zip(clusters, cluster_p_values):
            if float(pval) < p_thresh:
                n_sig += 1
                if len(cl) >= 2:
                    t_inds = np.asarray(cl[0], dtype=np.intp)
                    ch_inds = np.asarray(cl[1], dtype=np.intp)
                    mask[np.ix_(ch_inds, t_inds)] = 1
                elif len(cl) == 1:
                    t_inds = np.asarray(cl[0], dtype=np.intp)
                    mask[:, t_inds] = 1

        ev_a = epochs_a.average()
        ev_b = epochs_b.average()
        ev_diff = combine_evoked([ev_a, ev_b], weights=[1, -1])

        cond_a = paths[0].stem.replace("epochs_input_", "cond_")
        cond_b = paths[1].stem.replace("epochs_input_", "cond_")

        write_cluster_permutation_monitor_json(
            work_dir,
            evoked_diff=ev_diff,
            stat_mask=mask,
            n_epochs_a=n_a,
            n_epochs_b=n_b,
            condition_a=cond_a,
            condition_b=cond_b,
            p_value_threshold=p_thresh,
            n_permutations=n_perm,
            n_significant_clusters=n_sig,
        )

        mask_list = mask.astype(int).tolist()
        write_json(
            work_dir / "cluster_permutation_mask.json",
            {
                "valid": True,
                "shape": [int(n_channels), int(n_times)],
                "mask": mask_list,
                "p_value_threshold": p_thresh,
            },
        )

        coverage = float(np.mean(mask)) if mask.size else 0.0
        write_json(
            result_path,
            {
                "ok": True,
                "n_epochs_before": n_a,
                "n_epochs_after": n_b,
                "n_significant_clusters": n_sig,
                "mask_coverage": coverage,
                "message": (
                    f"Cluster permutation: {n_sig} sig. clusters (p<{p_thresh:g}), "
                    f"mask coverage {coverage * 100:.1f}%"
                ),
            },
        )
        return 0
    except Exception as exc:
        write_json(result_path, {"ok": False, "error": str(exc)})
        print(str(exc), file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())