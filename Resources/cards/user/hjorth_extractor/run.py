#!/usr/bin/env python3
"""Third-party canary: Hjorth parameters (activity / mobility / complexity) per channel."""
from __future__ import annotations

import numpy as np

from signalstudio_sdk import CardContext, CardExecutionError
from signalstudio_sdk.context import ARTIFACT_MANIFEST


def _hjorth_triplet(signal: np.ndarray) -> tuple[float, float, float]:
    x = np.asarray(signal, dtype=np.float64)
    if x.size < 3:
        return 0.0, 0.0, 0.0
    activity = float(np.var(x, ddof=0))
    if activity <= 0.0:
        return activity, 0.0, 0.0
    d1 = np.diff(x)
    d2 = np.diff(d1)
    var_d1 = float(np.var(d1, ddof=0)) if d1.size else 0.0
    var_d2 = float(np.var(d2, ddof=0)) if d2.size else 0.0
    mobility = float(np.sqrt(var_d1 / activity)) if var_d1 > 0.0 else 0.0
    if mobility <= 0.0 or var_d1 <= 0.0:
        complexity = 0.0
    else:
        complexity = float(np.sqrt(var_d2 / var_d1) / mobility) if var_d2 > 0.0 else 0.0
    return activity, mobility, complexity


def _hjorth_matrix(epochs, *, activity: bool, mobility: bool, complexity: bool) -> np.ndarray:
    if not any((activity, mobility, complexity)):
        raise CardExecutionError("Enable at least one Hjorth parameter (activity / mobility / complexity).")
    data = epochs.get_data()
    n_epochs, n_channels, _n_times = data.shape
    n_per_channel = int(activity) + int(mobility) + int(complexity)
    out = np.zeros((n_epochs, n_channels * n_per_channel), dtype=np.float64)
    for epoch_idx in range(n_epochs):
        col = 0
        for ch in range(n_channels):
            act, mob, comp = _hjorth_triplet(data[epoch_idx, ch, :])
            if activity:
                out[epoch_idx, col] = act
                col += 1
            if mobility:
                out[epoch_idx, col] = mob
                col += 1
            if complexity:
                out[epoch_idx, col] = comp
                col += 1
    return out


def main(ctx: CardContext) -> None:
    epochs = ctx.load_epochs()
    epochs, class_pair, _resolution = ctx.subset_epochs_for_binary_classes(epochs)
    use_activity = bool(ctx.params.get("activity", True))
    use_mobility = bool(ctx.params.get("mobility", True))
    use_complexity = bool(ctx.params.get("complexity", True))
    x = _hjorth_matrix(
        epochs,
        activity=use_activity,
        mobility=use_mobility,
        complexity=use_complexity,
    )
    n_channels = int(epochs.get_data().shape[1])
    n_per_channel = int(use_activity) + int(use_mobility) + int(use_complexity)
    x_path = ctx.work_dir / "X.npy"
    np.save(x_path, x)
    manifest = {
        "kind": "data_matrix",
        "X": str(x_path),
        "n_samples": int(x.shape[0]),
        "n_features": int(x.shape[1]),
        "feature_type": "hjorth",
        "n_channels": n_channels,
        "hjorth_params": {
            "activity": use_activity,
            "mobility": use_mobility,
            "complexity": use_complexity,
        },
    }
    if class_pair is not None:
        manifest["class0"] = class_pair[0]
        manifest["class1"] = class_pair[1]
    ctx.write_artifact_manifest(manifest)
    summary = f"Hjorth {x.shape[0]} x {x.shape[1]} ({n_channels} ch x {n_per_channel} params)"
    if class_pair is not None:
        summary += f", classes {class_pair[0]}/{class_pair[1]}"
    ctx.write_result(
        True,
        summary=summary,
        manifest=ARTIFACT_MANIFEST,
        extra={"n_samples": int(x.shape[0]), "n_features": int(x.shape[1])},
    )


if __name__ == "__main__":
    CardContext.run_main(main)
