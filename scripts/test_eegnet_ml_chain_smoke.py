#!/usr/bin/env python3
"""Smoke test: tensor3d X + label y -> train_test_split (EEGNet chain)."""
from __future__ import annotations

import json
import sys
import tempfile
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
sys.path.insert(0, str(_SCRIPT_DIR))

from ml_pipeline_run import step_train_test_split  # noqa: E402


def main() -> int:
    with tempfile.TemporaryDirectory() as td:
        root = Path(td)
        x_dir = root / "tensor"
        y_dir = root / "labels"
        split_dir = root / "split"
        x_dir.mkdir()
        y_dir.mkdir()
        split_dir.mkdir()

        n, ch, t = 29, 64, 128
        X = np.random.randn(n, ch, t).astype(np.float32)
        x_path = x_dir / "X.npy"
        np.save(x_path, X)
        man_x = {
            "kind": "tensor3d",
            "X": str(x_path),
            "n_samples": n,
            "n_channels": ch,
            "n_times": t,
            "n_dims": 3,
        }
        (x_dir / "artifact_manifest.json").write_text(json.dumps(man_x), encoding="utf-8")

        y = np.array([0] * 8 + [1] * 21, dtype=np.int32)
        y_path = y_dir / "y.npy"
        np.save(y_path, y)
        man_y = {"kind": "target_vector", "y": str(y_path), "n_samples": n}
        (y_dir / "artifact_manifest.json").write_text(json.dumps(man_y), encoding="utf-8")

        result = step_train_test_split(
            split_dir,
            x_dir / "artifact_manifest.json",
            y_dir / "artifact_manifest.json",
            test_size=0.2,
            shuffle=True,
        )
        assert result["ok"]
        man_split = json.loads((split_dir / "artifact_manifest.json").read_text())
        assert man_split.get("tensor_kind") == "tensor3d"
        assert man_split["n_train"] + man_split["n_test"] == n
        print("OK train_test_split 3D:", result["summary"])
    return 0


if __name__ == "__main__":
    sys.exit(main())
