#!/usr/bin/env python3
"""Regression tests for card param merge and binary class resolution."""
from __future__ import annotations

import sys
from pathlib import Path

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from ml_pipeline_run import binary_class_params_from_dict, resolve_binary_class_labels


def test_manual_class0_class1_overrides_classes_array() -> None:
    params = {
        "classes": ["1", "2"],
        "class0": "T1",
        "class1": "T2",
        "auto_classes_from_file": False,
        "cutoff_mode": "Drop other",
    }
    c0, c1, auto, _, _ = binary_class_params_from_dict(params)
    assert c0 == "T1" and c1 == "T2", (c0, c1)
    assert not auto


def test_classes_array_when_no_explicit_class0() -> None:
    params = {"classes": ["T1", "T2"], "auto_classes_from_file": False}
    c0, c1, _, _, _ = binary_class_params_from_dict(params)
    assert c0 == "T1" and c1 == "T2"


def test_physionet_t1_t2_resolvable(tmp_path: Path) -> None:
    import mne
    import numpy as np
    from reject_common import save_epochs_bundle

    tmp_path.mkdir(parents=True, exist_ok=True)
    events = np.array([[100, 0, 7159], [200, 0, 9540], [300, 0, 4778]], dtype=int)
    data = np.random.randn(3, 64, 2).astype(np.float64)
    info = mne.create_info(64, 160.0, "eeg")
    epochs = mne.EpochsArray(data, info, events=events, event_id={"T1": 7159, "T2": 9540, "T0": 4778})
    save_epochs_bundle(tmp_path, epochs)
    meta = __import__("json").loads((tmp_path / "epochs_meta.json").read_text())
    meta["marker_ids"] = ["T0", "T1", "T2"]
    meta["marker_to_event"] = {"T0": "4778", "T1": "7159", "T2": "9540"}
    (tmp_path / "epochs_meta.json").write_text(__import__("json").dumps(meta))

    r = resolve_binary_class_labels(
        epochs, tmp_path, "T1", "T2", auto_classes_from_file=False, user_auto_enabled=False
    )
    assert r.class0 == "T1" and r.class1 == "T2"


def test_physionet_1_2_not_resolvable(tmp_path: Path) -> None:
    import mne
    import numpy as np
    from reject_common import save_epochs_bundle

    tmp_path.mkdir(parents=True, exist_ok=True)
    events = np.array([[100, 0, 7159], [200, 0, 9540]], dtype=int)
    data = np.random.randn(2, 64, 2).astype(np.float64)
    info = mne.create_info(64, 160.0, "eeg")
    epochs = mne.EpochsArray(data, info, events=events, event_id={"T1": 7159, "T2": 9540})
    save_epochs_bundle(tmp_path, epochs)

    try:
        resolve_binary_class_labels(
            epochs, tmp_path, "1", "2", auto_classes_from_file=False, user_auto_enabled=False
        )
        raise AssertionError("expected ValueError for 1/2 on PhysioNet-style ids")
    except ValueError as exc:
        assert "1" in str(exc) or "could not be resolved" in str(exc)


def main() -> int:
    test_manual_class0_class1_overrides_classes_array()
    test_classes_array_when_no_explicit_class0()
    test_physionet_t1_t2_resolvable(Path("/tmp/ss_test_epochs"))
    test_physionet_1_2_not_resolvable(Path("/tmp/ss_test_epochs2"))
    print("test_card_params_upstream: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
