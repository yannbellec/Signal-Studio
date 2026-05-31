#!/usr/bin/env python3
"""Universal Evaluation Monitor — confusion matrix + metrics (SVM, Riemann, DL, sklearn)."""
from __future__ import annotations

import json
import sys
from pathlib import Path
from typing import Any

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))


def write_json(path: Path, obj: dict) -> None:
    path.write_text(json.dumps(obj, ensure_ascii=False, indent=2), encoding="utf-8")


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


def predict_from_proba(proba: np.ndarray, threshold: float) -> np.ndarray:
    if proba.ndim == 1:
        return (proba >= threshold).astype(np.int32)
    if proba.shape[1] == 1:
        return (proba[:, 0] >= threshold).astype(np.int32)
    if proba.shape[1] == 2:
        return (proba[:, 1] >= threshold).astype(np.int32)
    return proba.argmax(axis=1).astype(np.int32)


def step_evaluation(
    work_dir: Path,
    pred_manifest: Path,
    truth_manifest: Path,
    *,
    decision_threshold: float = 0.5,
    show_percent: bool = False,
) -> dict[str, Any]:
    from sklearn.metrics import (
        accuracy_score,
        cohen_kappa_score,
        confusion_matrix,
        f1_score,
        precision_recall_fscore_support,
    )

    pred_man = load_manifest(pred_manifest)
    truth_man = load_manifest(truth_manifest)

    y_true = load_y_from_manifest(truth_man, prefer_test=True)

    prob_path = pred_man.get("y_prob")
    if prob_path and Path(prob_path).exists():
        proba = np.load(prob_path)
        y_pred = predict_from_proba(proba, decision_threshold)
    else:
        y_pred = load_y_from_manifest(pred_man, prefer_test=False)

    if y_pred.shape[0] != y_true.shape[0]:
        raise ValueError(
            f"PRED has {y_pred.shape[0]} samples but TRUTH has {y_true.shape[0]}. "
            "Wire Model Predict to PRED and Split y_test to TRUTH."
        )

    class_ids = sorted(set(int(x) for x in np.concatenate([y_true, y_pred])))
    if len(class_ids) < 2:
        raise ValueError("Need at least 2 distinct class labels.")

    cm = confusion_matrix(y_true, y_pred, labels=class_ids)
    row_sums = cm.sum(axis=1, keepdims=True).astype(np.float64)
    cm_row_norm = np.divide(
        cm.astype(np.float64),
        np.maximum(row_sums, 1.0),
        where=row_sums > 0,
    )

    prec, rec, f1, _ = precision_recall_fscore_support(
        y_true, y_pred, labels=class_ids, zero_division=0
    )
    accuracy = float(accuracy_score(y_true, y_pred))
    macro_f1 = float(np.mean(f1)) if len(f1) else 0.0
    kappa = float(cohen_kappa_score(y_true, y_pred))

    per_class = []
    for i, cid in enumerate(class_ids):
        per_class.append(
            {
                "class_id": int(cid),
                "precision": float(prec[i]),
                "recall": float(rec[i]),
                "f1": float(f1[i]),
            }
        )

    return {
        "ok": True,
        "valid": True,
        "accuracy": accuracy,
        "macro_f1": macro_f1,
        "kappa": kappa,
        "decision_threshold": float(decision_threshold),
        "show_percent": bool(show_percent),
        "confusion_matrix": cm.tolist(),
        "confusion_matrix_normalized": cm_row_norm.tolist(),
        "labels": class_ids,
        "n_samples": int(len(y_true)),
        "per_class": per_class,
        "precision": {"per_class": prec.tolist(), "macro": float(np.mean(prec))},
        "recall": {"per_class": rec.tolist(), "macro": float(np.mean(rec))},
        "f1": {"per_class": f1.tolist(), "macro": macro_f1},
    }


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: ml_evaluation_monitor.py <work_dir>", file=sys.stderr)
        return 2
    work_dir = Path(sys.argv[1])
    try:
        meta = load_manifest(work_dir / "meta.json")
        result = step_evaluation(
            work_dir,
            Path(meta["pred_manifest"]),
            Path(meta["truth_manifest"]),
            decision_threshold=float(meta.get("decision_threshold", 0.5)),
            show_percent=bool(meta.get("show_percent", False)),
        )
        out_path = work_dir / "ml_evaluation_monitor.json"
        write_json(out_path, result)
        write_json(
            work_dir / "result.json",
            {
                "ok": True,
                "json_path": str(out_path),
                "accuracy": result["accuracy"],
                "kappa": result["kappa"],
            },
        )
        return 0
    except Exception as exc:
        write_json(work_dir / "result.json", {"ok": False, "error": str(exc)})
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
