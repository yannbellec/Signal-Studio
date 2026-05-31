#!/usr/bin/env python3
"""ROC & AUC monitor JSON from y_prob (Model Predict) and y_test (sklearn)."""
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


def downsample_xy(x: np.ndarray, y: np.ndarray, max_pts: int = 200) -> tuple[np.ndarray, np.ndarray]:
    n = len(x)
    if n <= max_pts:
        return x, y
    idx = np.linspace(0, n - 1, max_pts).astype(int)
    return x[idx], y[idx]


def step_roc_auc(
    work_dir: Path,
    pred_manifest: Path,
    truth_manifest: Path,
    *,
    curve_kind: str = "roc",
    confidence_band: bool = False,
) -> dict[str, Any]:
    from sklearn.metrics import auc, roc_auc_score, roc_curve

    pred_man = load_manifest(pred_manifest)
    truth_man = load_manifest(truth_manifest)

    if not pred_man.get("y_prob") and not pred_man.get("has_proba"):
        raise ValueError(
            "PRED manifest has no y_prob. Re-run Model Predict after updating the pipeline "
            "(SVC must use probability=True; predict_proba required for ROC)."
        )

    y_prob_path = pred_man.get("y_prob")
    if not y_prob_path:
        raise ValueError("Missing y_prob path in PRED manifest.")
    proba = np.load(y_prob_path)
    if proba.ndim == 1:
        proba = proba.reshape(-1, 1)
    y_true = load_y_from_manifest(truth_man, prefer_test=True)

    if proba.shape[0] != y_true.shape[0]:
        raise ValueError(
            f"PRED has {proba.shape[0]} samples but TRUTH has {y_true.shape[0]}. "
            "Link Model Predict to PRED and Split y_test to TRUTH."
        )

    class_ids: list[int]
    if isinstance(pred_man.get("class_labels"), list) and pred_man["class_labels"]:
        class_ids = [int(c) for c in pred_man["class_labels"]]
    else:
        class_ids = sorted(set(int(x) for x in np.concatenate([y_true, proba.argmax(axis=1)])))

    if len(class_ids) < 2:
        raise ValueError("Need at least 2 classes for ROC curve.")

    if proba.shape[1] < len(class_ids):
        raise ValueError(
            f"y_prob has {proba.shape[1]} columns but {len(class_ids)} class labels were expected."
        )

    class_to_col = {int(c): i for i, c in enumerate(class_ids)}
    curves_ovr: list[dict[str, Any]] = []

    for i, cid in enumerate(class_ids):
        col = class_to_col.get(int(cid))
        if col is None or col >= proba.shape[1]:
            continue
        y_bin = (y_true == cid).astype(np.int64)
        scores = proba[:, col]
        if len(np.unique(y_bin)) < 2:
            curves_ovr.append(
                {
                    "class_id": int(cid),
                    "class_index": int(i),
                    "auc": None,
                    "auc_note": "single class present in evaluation set",
                    "curve": [],
                }
            )
            continue
        if curve_kind == "pr":
            from sklearn.metrics import precision_recall_curve, average_precision_score

            prec, rec, _ = precision_recall_curve(y_bin, scores, pos_label=1)
            try:
                auc_val = float(average_precision_score(y_bin, scores))
            except ValueError:
                auc_val = None
            rec_s, prec_s = downsample_xy(rec, prec)
            curve_pts = [{"fpr": float(r), "tpr": float(p)} for r, p in zip(rec_s.tolist(), prec_s.tolist())]
        else:
            fpr, tpr, _ = roc_curve(y_bin, scores, pos_label=1)
            try:
                auc_val = float(roc_auc_score(y_bin, scores))
            except ValueError:
                auc_val = float(auc(fpr, tpr)) if len(fpr) > 1 else None
            fpr_s, tpr_s = downsample_xy(fpr, tpr)
            curve_pts = [{"fpr": float(f), "tpr": float(t)} for f, t in zip(fpr_s.tolist(), tpr_s.tolist())]
            if confidence_band and len(fpr) > 4:
                rng = np.random.default_rng(42)
                bands_lo, bands_hi = [], []
                for _ in range(24):
                    idx = rng.choice(len(y_bin), len(y_bin), replace=True)
                    fb, tb, _ = roc_curve(y_bin[idx], scores[idx], pos_label=1)
                    if len(fb) > 1:
                        bands_lo.append(np.interp(fpr_s, fb, tb))
                        bands_hi.append(np.interp(fpr_s, fb, tb))
                if bands_lo:
                    lo = np.min(np.stack(bands_lo), axis=0)
                    hi = np.max(np.stack(bands_hi), axis=0)
                    curve_pts[0]["band_lo"] = lo.tolist()
                    curve_pts[0]["band_hi"] = hi.tolist()
        curves_ovr.append(
            {
                "class_id": int(cid),
                "class_index": int(i),
                "auc": auc_val,
                "curve": curve_pts,
            }
        )

    macro_auc_ovr: float | None = None
    weighted_auc_ovr: float | None = None
    try:
        macro_auc_ovr = float(
            roc_auc_score(y_true, proba, multi_class="ovr", average="macro", labels=class_ids)
        )
        weighted_auc_ovr = float(
            roc_auc_score(y_true, proba, multi_class="ovr", average="weighted", labels=class_ids)
        )
    except ValueError:
        pass

    primary_idx = 1 if len(curves_ovr) > 1 else 0
    primary_auc = curves_ovr[primary_idx].get("auc") if curves_ovr else macro_auc_ovr
    if primary_auc is None and macro_auc_ovr is not None:
        primary_auc = macro_auc_ovr

    chance_line = [{"fpr": 0.0, "tpr": 0.0}, {"fpr": 1.0, "tpr": 1.0}]

    out = {
        "ok": True,
        "n_eval_epochs": int(len(y_true)),
        "class_labels": class_ids,
        "curves_ovr": curves_ovr,
        "primary_curve_index": int(primary_idx),
        "macro_auc_ovr": macro_auc_ovr,
        "weighted_auc_ovr": weighted_auc_ovr,
        "display_auc": primary_auc if len(class_ids) == 2 else macro_auc_ovr,
        "chance_line": chance_line,
        "sklearn": "roc_curve + auc / roc_auc_score",
    }
    write_json(work_dir / "roc_auc_monitor.json", out)
    auc_str = f"{primary_auc:.3f}" if primary_auc is not None else "n/a"
    return {
        "ok": True,
        "summary": f"ROC AUC={auc_str} ({len(class_ids)} classes)",
        "display_auc": primary_auc,
        "n_samples": int(len(y_true)),
    }


def main() -> int:
    if len(sys.argv) < 2:
        print("Usage: ml_roc_auc.py <work_dir>", file=sys.stderr)
        return 2
    work_dir = Path(sys.argv[1])
    meta = load_manifest(work_dir / "meta.json")
    pred_m = Path(meta["pred_manifest"])
    truth_m = Path(meta["truth_manifest"])
    curve_kind = str(meta.get("curve_kind", "roc"))
    confidence_band = bool(meta.get("confidence_band", False))
    try:
        result = step_roc_auc(work_dir, pred_m, truth_m, curve_kind=curve_kind, confidence_band=confidence_band)
        write_json(work_dir / "result.json", result)
        return 0
    except Exception as exc:
        write_json(work_dir / "result.json", {"ok": False, "error": str(exc)})
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
