"""
Fonctions G et G' pour FastICA symétrique (forme ``g(wx)`` et dérivée élément par élément,
puis ``mean(..., axis=1)`` côté appelant). Référence : Hyvärinen & Oja, *ICA* ;
activations type réseau (ReLU, GELU, Swish) = heuristiques expérimentales Signal Studio.
"""
from __future__ import annotations

import numpy as np

_LEAKY = 0.01
_ELU_ALPHA = 1.0


def symmetric_nl_g(
    u: np.ndarray, name: str, *, logcosh_beta: float = 1.0
) -> tuple[np.ndarray, np.ndarray]:
    k = str(name or "tanh").strip().lower().replace(" ", "_").replace("-", "_")
    if k == "tanh":
        b = float(logcosh_beta)
        if not np.isfinite(b) or b <= 0.0:
            b = 1.0
        a = np.tanh(b * u)
        return a, b * (1.0 - a**2)
    if k == "sigmoid":
        s = 1.0 / (1.0 + np.exp(-np.clip(u, -40.0, 40.0)))
        return s, s * (1.0 - s)
    if k == "atanh":
        uc = np.clip(u, -1.0 + 1e-6, 1.0 - 1e-6)
        g = np.arctanh(uc)
        gp = 1.0 / np.maximum(1e-12, 1.0 - uc**2)
        return g, gp
    if k == "relu":
        return np.maximum(0.0, u), (u > 0.0).astype(np.float64)
    if k == "leaky_relu":
        return np.where(u > 0.0, u, _LEAKY * u), np.where(u > 0.0, 1.0, _LEAKY)
    if k == "elu":
        pos = u > 0.0
        g = np.where(pos, u, _ELU_ALPHA * (np.exp(np.minimum(u, 20.0)) - 1.0))
        gp = np.where(pos, 1.0, _ELU_ALPHA * np.exp(np.minimum(u, 20.0)))
        return g, gp
    if k == "swish":
        s = 1.0 / (1.0 + np.exp(-np.clip(u, -40.0, 40.0)))
        g = u * s
        gp = s + u * s * (1.0 - s)
        return g, gp
    if k == "gelu":
        c = np.sqrt(2.0 / np.pi)
        inner = c * (u + 0.044715 * u**3)
        t = np.tanh(inner)
        g = 0.5 * u * (1.0 + t)
        dt = (1.0 - t**2) * c * (1.0 + 3.0 * 0.044715 * u**2)
        gp = 0.5 * (1.0 + t) + 0.5 * u * dt
        return g, gp
    if k == "cube":
        return u**3, 3.0 * (u**2)
    if k == "gauss":
        e = np.exp(-0.5 * (u**2))
        return u * e, (1.0 - u**2) * e
    a = np.tanh(u)
    return a, 1.0 - a**2
