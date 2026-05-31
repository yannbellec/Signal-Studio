#!/usr/bin/env python3
"""Vérifie que l'interpréteur Signal Studio a tous les modules requis (build / install)."""
from __future__ import annotations

import sys

REQUIRED = (
    "numpy",
    "scipy",
    "sklearn",
    "pyriemann",
    "torch",
    "h5py",
    "pandas",
    "mne",
    "pyxdf",
    "mne_icalabel",
    "autoreject",
    "mne_connectivity",
    "joblib",
    "matplotlib",
    "pywt",
    "picard",
    "numba",
    "umap",
    "specparam",
    "trimesh",
)

REQUIRED_SUBMODULES = (
    "pyriemann.tangentspace",
    "pyriemann.classification",
    "pyriemann.estimation",
    "pyriemann.utils.mean",
    "mne.decoding",
    "mne.time_frequency",
    "torch_geometric",
    "torch_geometric.nn",
)

OPTIONAL = (
    "onnxruntime",
    "xgboost",
)


def main() -> int:
    missing: list[str] = []
    for name in REQUIRED:
        try:
            __import__(name)
        except ImportError:
            missing.append(name)
    for name in REQUIRED_SUBMODULES:
        try:
            __import__(name)
        except ImportError:
            missing.append(name)
    for name in OPTIONAL:
        try:
            __import__(name)
        except ImportError:
            print(f"WARNING: optional module missing: {name}", file=sys.stderr)
    if missing:
        print("Missing required modules: " + ", ".join(missing), file=sys.stderr)
        return 1
    print("verify_signalstudio_python: OK")
    return 0


if __name__ == "__main__":
    sys.exit(main())
