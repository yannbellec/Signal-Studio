#!/usr/bin/env python3
"""PyTorch Geometric GNN models for Signal Studio (GCN / GAT / ChebConv)."""
from __future__ import annotations

from typing import Literal

import torch
import torch.nn as nn
import torch.nn.functional as F

try:
    from torch_geometric.data import Data
    from torch_geometric.nn import GATConv, ChebConv, GCNConv, global_add_pool, global_max_pool, global_mean_pool
    HAS_PYG = True
except ImportError:
    HAS_PYG = False
    Data = None  # type: ignore


def pick_device() -> torch.device:
    if torch.cuda.is_available():
        return torch.device("cuda")
    if hasattr(torch.backends, "mps") and torch.backends.mps.is_available():
        return torch.device("mps")
    return torch.device("cpu")


def _pool_fn(name: str):
    n = name.strip().lower()
    if n in ("add", "sum"):
        return global_add_pool
    if n == "max":
        return global_max_pool
    return global_mean_pool


class GnnClassifier(nn.Module):
    def __init__(
        self,
        in_channels: int,
        hidden_channels: int,
        n_classes: int,
        layer_type: Literal["gcn", "gat", "cheb"] = "gcn",
        n_layers: int = 3,
        pool: str = "mean",
        learnable_adjacency: bool = False,
        edge_index: torch.Tensor | None = None,
    ):
        super().__init__()
        if not HAS_PYG:
            raise RuntimeError("torch_geometric is required for GNN. pip install torch_geometric")
        self.layer_type = layer_type
        self.n_layers = max(2, int(n_layers))
        self.pool = pool
        self.learnable_adjacency = learnable_adjacency
        if learnable_adjacency and edge_index is not None:
            n = int(edge_index.max().item()) + 1
            init = torch.zeros(n, n)
            init[edge_index[0], edge_index[1]] = 1.0
            self.adj_logits = nn.Parameter(init)
        else:
            self.adj_logits = None

        layers: list[nn.Module] = []
        ch_in = in_channels
        for _ in range(self.n_layers):
            if layer_type == "gat":
                layers.append(GATConv(ch_in, hidden_channels, heads=2, concat=False, dropout=0.25))
            elif layer_type == "cheb":
                layers.append(ChebConv(ch_in, hidden_channels, K=3))
            else:
                layers.append(GCNConv(ch_in, hidden_channels))
            ch_in = hidden_channels
        self.convs = nn.ModuleList(layers)
        self.head = nn.Sequential(
            nn.Linear(hidden_channels, hidden_channels),
            nn.ReLU(),
            nn.Dropout(0.35),
            nn.Linear(hidden_channels, n_classes),
        )

    def _edge_index(self, data: "Data") -> torch.Tensor:
        if self.adj_logits is not None:
            adj = torch.sigmoid(self.adj_logits)
            adj = adj + adj.t()
            mask = adj > 0.15
            src, dst = mask.nonzero(as_tuple=True)
            return torch.stack([src, dst], dim=0)
        return data.edge_index

    def forward(self, data: "Data") -> torch.Tensor:
        x, batch = data.x, data.batch
        edge_index = self._edge_index(data)
        for conv in self.convs:
            x = conv(x, edge_index)
            x = F.relu(x)
            x = F.dropout(x, p=0.25, training=self.training)
        x = _pool_fn(self.pool)(x, batch)
        return self.head(x)


def build_model_from_spec(spec: dict, edge_index: torch.Tensor | None = None) -> GnnClassifier:
    layer_map = {"gcn": "gcn", "gat": "gat", "chebconv": "cheb", "cheb": "cheb"}
    lt = layer_map.get(str(spec.get("layer_type", "gcn")).lower(), "gcn")
    pool_map = {"mean": "mean", "add": "add", "max": "max"}
    pool = pool_map.get(str(spec.get("global_pool", "mean")).lower(), "mean")
    return GnnClassifier(
        in_channels=int(spec.get("in_channels", 1)),
        hidden_channels=int(spec.get("hidden_channels", 32)),
        n_classes=int(spec.get("n_classes", 2)),
        layer_type=lt,  # type: ignore
        n_layers=int(spec.get("hidden_layers", 3)),
        pool=pool,
        learnable_adjacency=bool(spec.get("learnable_adjacency", False)),
        edge_index=edge_index,
    )


def trial_to_data(
    x_trial: torch.Tensor,
    edge_index: torch.Tensor,
    edge_weight: torch.Tensor | None = None,
    y: int | None = None,
) -> "Data":
    """x_trial: (n_nodes, n_features) e.g. time series per electrode."""
    if not HAS_PYG:
        raise RuntimeError("torch_geometric required")
    if x_trial.dim() == 1:
        x_trial = x_trial.unsqueeze(-1)
    data = Data(x=x_trial.float(), edge_index=edge_index.long())
    if edge_weight is not None and edge_weight.numel() == edge_index.shape[1]:
        data.edge_attr = edge_weight.float().unsqueeze(-1)
    if y is not None:
        data.y = torch.tensor([int(y)], dtype=torch.long)
    return data


def batch_from_trials(
    X: "np.ndarray",
    edge_index: torch.Tensor,
    edge_weight: torch.Tensor | None,
    y: "np.ndarray | None" = None,
) -> list:
    import numpy as np

    graphs = []
    for i in range(X.shape[0]):
        xt = torch.tensor(X[i], dtype=torch.float32)
        if xt.dim() == 2 and xt.shape[0] != edge_index.max().item() + 1:
            xt = xt.T
        yi = int(y[i]) if y is not None else None
        graphs.append(trial_to_data(xt, edge_index, edge_weight, yi))
    return graphs
