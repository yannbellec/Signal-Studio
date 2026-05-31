#!/usr/bin/env python3
"""Riemannian Manifold Viewer — covariance heatmaps + tangent-space PCA scatter."""
from __future__ import annotations

import json
import sys
import traceback
from pathlib import Path

import numpy as np

_SCRIPT_DIR = Path(__file__).resolve().parent
if str(_SCRIPT_DIR) not in sys.path:
    sys.path.insert(0, str(_SCRIPT_DIR))

from reject_common import read_json, write_json  # noqa: E402
from signalstudio_ml_utils import register_tangent_space_transformer_pickle_aliases  # noqa: E402

register_tangent_space_transformer_pickle_aliases()


def _write_result(path: Path, payload: dict) -> None:
    path.write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")


def _load_meta(work_dir: Path) -> dict:
    return json.loads((work_dir / "meta.json").read_text(encoding="utf-8"))


def _load_X(manifest_path: Path) -> np.ndarray:
    man = read_json(manifest_path)
    if man.get("kind") in ("split", "scaled_split"):
        X = np.load(man["X_train"])
    else:
        X = np.load(man["X"])
    return np.asarray(X, dtype=np.float64)


def _tangent_features(X: np.ndarray, metric: str = "riemann") -> np.ndarray:
    from pyriemann.tangentspace import TangentSpace

    metric = metric if metric in ("riemann", "logeuclid", "kullback") else "riemann"
    if X.ndim == 3:
        return TangentSpace(metric=metric).fit_transform(X)
    parts = []
    for b in range(X.shape[1]):
        parts.append(TangentSpace(metric=metric).fit_transform(X[:, b]))
    return np.hstack(parts)


def _class_means_riemann(X: np.ndarray, y: np.ndarray, metric: str = "riemann"):
    from pyriemann.utils.mean import mean_riemann

    labels = np.unique(y)
    means = {}
    for lab in labels:
        sub = X[y == lab]
        if sub.ndim == 3 and sub.shape[0] > 0:
            means[int(lab)] = mean_riemann(sub, metric=metric)
    return means


def main() -> int:
    work_dir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(".")
    try:
        meta = _load_meta(work_dir)
        params = meta.get("params") or {}
        view_mode = int(params.get("view_mode", 0))
        show_means = bool(params.get("show_means", True))
        metric = str(params.get("metric", "riemann"))

        data_manifest = Path(meta["data_manifest"])
        X = _load_X(data_manifest)
        y = None
        if meta.get("target_manifest"):
            man_y = read_json(Path(meta["target_manifest"]))
            if man_y.get("kind") in ("split", "scaled_split"):
                y = np.load(man_y["y_train"])
            elif "y" in man_y:
                y = np.load(man_y["y"])

        class_means = {}
        model_info = {}
        if meta.get("model_manifest"):
            import joblib

            man_m = read_json(Path(meta["model_manifest"]))
            model_path = Path(man_m.get("model", ""))
            if model_path.exists():
                blob = joblib.load(model_path)
                spec = blob.get("spec", {}) if isinstance(blob, dict) else {}
                metric = spec.get("metric", metric)
                model_info = {
                    "algorithm": spec.get("algorithm", ""),
                    "metric": metric,
                    "trained": bool(man_m.get("trained", False)),
                }
                if y is not None and spec.get("algorithm") == "mdm":
                    class_means = {
                        str(k): v.tolist()
                        for k, v in _class_means_riemann(X, y, metric=metric).items()
                    }

        ch_names = [f"Ch{i+1}" for i in range(int(X.shape[-1]))]
        payload: dict = {
            "valid": True,
            "view_mode": view_mode,
            "show_means": show_means,
            "metric": metric,
            "n_trials": int(X.shape[0]),
            "n_channels": int(X.shape[-1]),
            "ch_names": ch_names,
            "model": model_info,
        }

        if view_mode == 0:
            trial_idx = int(params.get("trial_index", 0))
            band_idx = int(params.get("band_index", 0))
            trial_idx = min(max(0, trial_idx), X.shape[0] - 1)
            if X.ndim == 4:
                band_idx = min(max(0, band_idx), X.shape[1] - 1)
                mat = X[trial_idx, band_idx]
                payload["band_index"] = band_idx
            else:
                mat = X[trial_idx]
            payload["trial_index"] = trial_idx
            payload["matrix"] = mat.tolist()
            if y is not None:
                payload["trial_label"] = int(y[trial_idx])
        else:
            if y is None:
                raise ValueError("Tangent scatter requires labels (wire Split y_train or Label Extractor).")
            feats = _tangent_features(X, metric=metric)
            from sklearn.decomposition import PCA

            pca = PCA(n_components=2, random_state=42)
            pts = pca.fit_transform(feats)
            scatter = []
            for i in range(pts.shape[0]):
                scatter.append({"x": float(pts[i, 0]), "y": float(pts[i, 1]), "label": int(y[i])})
            payload["scatter"] = scatter
            payload["pca_var"] = [float(v) for v in pca.explained_variance_ratio_]
            if show_means and class_means:
                mean_pts = []
                for lab_str, cov in class_means.items():
                    cov_arr = np.asarray(cov, dtype=np.float64)
                    if cov_arr.ndim == 2:
                        mf = _tangent_features(cov_arr[np.newaxis, ...], metric=metric)[0]
                        mp = pca.transform(mf.reshape(1, -1))[0]
                        mean_pts.append({"x": float(mp[0]), "y": float(mp[1]), "label": int(lab_str)})
                payload["class_means_scatter"] = mean_pts

        out_json = work_dir / "riemann_manifold_monitor.json"
        write_json(out_json, payload)
        _write_result(
            work_dir / "result.json",
            {"ok": True, "json_path": str(out_json), "plot_png": ""},
        )
        return 0
    except Exception as e:
        _write_result(
            work_dir / "result.json",
            {"ok": False, "error": str(e), "trace": traceback.format_exc()},
        )
        return 1


if __name__ == "__main__":
    sys.exit(main())
