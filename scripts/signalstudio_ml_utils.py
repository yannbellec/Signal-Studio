#!/usr/bin/env python3
"""Shared ML helpers for Signal Studio pipeline and inspector scripts."""
from __future__ import annotations

import sys
from typing import Any

import numpy as np


class TangentSpaceTransformer:
    """Picklable tangent-space transformer for 3D or 4D covariance tensors."""

    def __init__(self, metric: str = "riemann"):
        self.metric = metric

    def __call__(self, X: Any) -> np.ndarray:
        from pyriemann.tangentspace import TangentSpace

        X = np.asarray(X, dtype=np.float64)
        if X.ndim == 3:
            return TangentSpace(metric=self.metric).fit_transform(X)
        if X.ndim == 4:
            parts = []
            for b in range(X.shape[1]):
                parts.append(TangentSpace(metric=self.metric).fit_transform(X[:, b]))
            return np.hstack(parts)
        raise ValueError(f"Covariance tensor must be 3D or 4D, got {X.shape}")


# Backward-compatible name for pickles referencing the old private symbol.
_TangentSpaceTransformer = TangentSpaceTransformer


def register_tangent_space_transformer_pickle_aliases() -> None:
    """Register legacy pickle module paths for pre-refactor pyriemann pipelines."""
    main_mod = sys.modules.get("__main__")
    if main_mod is not None and not hasattr(main_mod, "_TangentSpaceTransformer"):
        main_mod._TangentSpaceTransformer = TangentSpaceTransformer

    ml_pipe = sys.modules.get("ml_pipeline_run")
    if ml_pipe is not None and not hasattr(ml_pipe, "_TangentSpaceTransformer"):
        ml_pipe._TangentSpaceTransformer = TangentSpaceTransformer


register_tangent_space_transformer_pickle_aliases()
