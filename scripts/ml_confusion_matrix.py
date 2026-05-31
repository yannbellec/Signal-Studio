#!/usr/bin/env python3
"""Build Confusion Matrix Monitor JSON from y_pred and y_test manifests (sklearn)."""
from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

import numpy as np


def write_json(path: Path, obj: dict) -> None:
    path.write_text(json.dumps(obj, indent=2), encoding="utf-8")


def load_manifest(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def load_y_from_manifest(man: dict, *, prefer_test: bool = False) -> np.ndarray:
    kind = str(man.get("kind", ""))
    if kind in ("split", "scaled_split"):
        key = "y_test" if prefer_test else "y_train"
        if key not in man:
            key = "y_test" if "y_test" in man else "y_train"
        return np.load(man[key]).reshape(-1)
    if "y" not in man or not man["y"]:
        raise ValueError(f"Manifest kind={kind} has no 'y' vector.")
    return np.load(man["y"]).reshape(-1)


def step_confusion_matrix(
    work_dir: Path,
    pred_manifest: Path,
    truth_manifest: Path,
    normalize: bool,
) -> dict[str, Any]:
    from sklearn.metrics import (
        accuracy_score,
        confusion_matrix,
        precision_recall_fscore_support,
    )

    pred_man = load_manifest(pred_manifest)
    truth_man = load_manifest(truth_manifest)

    y_pred = load_y_from_manifest(pred_man, prefer_test=False)
    y_true = load_y_from_manifest(truth_man, prefer_test=True)

    if y_pred.shape[0] != y_true.shape[0]:
        raise ValueError(
            f"PRED has {y_pred.shape[0]} samples but TRUTH has {y_true.shape[0]}. "
            "Link Model Predict (X_test) to PRED and Split y_test to TRUTH."
        )

    class_ids = sorted(set(int(x) for x in np.concatenate([y_true, y_pred])))
    if len(class_ids) < 2:
        raise ValueError("Need at least 2 distinct class labels for confusion matrix.")

    cm = confusion_matrix(y_true, y_pred, labels=class_ids)
    row_sums = cm.sum(axis=1, keepdims=True).astype(np.float64)
    cm_row_norm = np.divide(
        cm.astype(np.float64),
        np.maximum(row_sums, 1.0),
        where=row_sums > 0,
    )
    if normalize:
        cm_display = cm_row_norm
    else:
        cm_display = cm.astype(np.float64)

    prec, rec, f1, support = precision_recall_fscore_support(
        y_true, y_pred, labels=class_ids, zero_division=0
    )
    accuracy = float(accuracy_score(y_true, y_pred))
    macro_f1 = float(np.mean(f1)) if len(f1) else 0.0

    per_class: list[dict[str, Any]] = []
    for i, cid in enumerate(class_ids):
        tp = int(cm[i, i])
        fn = int(np.sum(cm[i, :]) - tp)
        fp = int(np.sum(cm[:, i]) - tp)
        tn = int(np.sum(cm) - tp - fn - fp)
        sup = int(support[i]) if i < len(support) else tp + fn
        per_class.append(
            {
                "class_id": int(cid),
                "class_index": int(i),
                "tp": tp,
                "fp": fp,
                "fn": fn,
                "tn": tn,
                "support": sup,
                "precision": float(prec[i]) if i < len(prec) else 0.0,
                "recall": float(rec[i]) if i < len(rec) else 0.0,
                "f1": float(f1[i]) if i < len(f1) else 0.0,
            }
        )

    out = {
        "ok": True,
        "normalize": bool(normalize),
        "n_eval_epochs": int(len(y_true)),
        "accuracy": accuracy,
        "accuracy_pct": float(accuracy * 100.0),
        "macro_f1": macro_f1,
        "class_labels": class_ids,
        "matrix_counts": cm.astype(int).tolist(),
        "matrix_row_normalized": cm_row_norm.tolist(),
        "matrix_display": cm_display.tolist(),
        "per_class": per_class,
    }
    write_json(work_dir / "confusion_matrix_monitor.json", out)
    return {
        "ok": True,
        "summary": f"CM {cm.shape[0]}x{cm.shape[1]} acc={accuracy:.1%}",
        "accuracy": accuracy,
        "n_samples": int(len(y_true)),
    }


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: ml_confusion_matrix.py <work_dir>", file=sys.stderr)
        return 2
    work_dir = Path(sys.argv[1])
    meta_path = work_dir / "meta.json"
    if not meta_path.is_file():
        print("meta.json missing", file=sys.stderr)
        return 1
    meta = load_manifest(meta_path)
    pred_m = Path(meta["pred_manifest"])
    truth_m = Path(meta["truth_manifest"])
    normalize = bool(meta.get("normalize", False))
    try:
        result = step_confusion_matrix(work_dir, pred_m, truth_m, normalize)
        write_json(work_dir / "result.json", result)
        return 0
    except Exception as exc:
        write_json(work_dir / "result.json", {"ok": False, "error": str(exc)})
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
