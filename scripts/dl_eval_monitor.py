#!/usr/bin/env python3
"""DL Evaluation Monitor: confusion matrix, accuracy, ROC from y_pred vs y_test."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))
        pred_path = Path(meta["y_pred"])
        truth_path = Path(meta["y_true"])
        y_true = np.load(truth_path).astype(np.int32).ravel()
        threshold = float(meta.get("decision_threshold", 0.5))

        prob_path = meta.get("y_prob")
        if prob_path and Path(prob_path).exists():
            proba = np.load(prob_path)
            if proba.ndim == 2 and proba.shape[1] >= 2:
                scores = proba[:, 1] if proba.shape[1] == 2 else proba.max(axis=1)
                y_pred = (scores >= threshold).astype(np.int32)
            else:
                y_pred = np.load(pred_path).astype(np.int32).ravel()
        else:
            y_pred = np.load(pred_path).astype(np.int32).ravel()

        if y_pred.shape != y_true.shape:
            raise ValueError(f"Shape mismatch pred {y_pred.shape} vs truth {y_true.shape}")

        from sklearn.metrics import (
            accuracy_score,
            auc,
            confusion_matrix,
            precision_recall_fscore_support,
            roc_curve,
        )

        acc = float(accuracy_score(y_true, y_pred))
        cm = confusion_matrix(y_true, y_pred, labels=sorted(np.unique(np.concatenate([y_true, y_pred]))))
        labels = [int(x) for x in sorted(np.unique(np.concatenate([y_true, y_pred])))]

        prec, rec, f1, _ = precision_recall_fscore_support(
            y_true, y_pred, average=None, zero_division=0, labels=labels
        )
        macro_p, macro_r, macro_f1, _ = precision_recall_fscore_support(
            y_true, y_pred, average="macro", zero_division=0
        )

        out = {
            "accuracy": acc,
            "confusion_matrix": cm.tolist(),
            "labels": labels,
            "n_samples": int(len(y_true)),
            "decision_threshold": threshold,
            "precision": {"per_class": prec.tolist(), "macro": float(macro_p)},
            "recall": {"per_class": rec.tolist(), "macro": float(macro_r)},
            "f1": {"per_class": f1.tolist(), "macro": float(macro_f1)},
        }

        if prob_path and Path(prob_path).exists():
            proba = np.load(prob_path)
            if proba.ndim == 2 and proba.shape[1] >= 2:
                scores = proba[:, 1] if proba.shape[1] == 2 else proba.max(axis=1)
                fpr, tpr, _ = roc_curve(y_true, scores)
                out["roc"] = {
                    "fpr": fpr.tolist(),
                    "tpr": tpr.tolist(),
                    "auc": float(auc(fpr, tpr)),
                }

        out_path = work_dir / "dl_eval_monitor.json"
        out_path.write_text(json.dumps(out, ensure_ascii=False, indent=2), encoding="utf-8")
        _write_result(work_dir / "result.json", {"ok": True, "json_path": str(out_path), "accuracy": acc})
        return 0
    except Exception as e:
        _write_result(work_dir / "result.json", {"ok": False, "error": str(e), "trace": traceback.format_exc()})
        return 1


if __name__ == "__main__":
    sys.exit(main())
