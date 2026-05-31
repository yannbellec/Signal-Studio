#!/usr/bin/env python3
"""DeepConvNet (Schirrmeister et al., 2017) for Signal Studio BUILDER.

Architecture:
  Block 0 (Temporal + Spatial): Conv2d(temporal_kernel) -> Conv2d(spatial, n_channels x 1) -> BN -> Act -> MaxPool -> Drop
  Block 1..N (Deep): Conv2d(10,1) -> BN -> Act -> MaxPool(3) -> Drop
  Classifier: Linear(flat_size, n_classes)

Filter progression: first_filters -> 2x -> 4x -> 8x ... (doubling per deep block).
"""
from __future__ import annotations

import torch
import torch.nn as nn


class DeepConvNet(nn.Module):
    def __init__(
        self,
        n_channels: int,
        n_samples: int,
        n_classes: int = 2,
        temporal_kernel: int = 10,
        first_filters: int = 25,
        n_deep_blocks: int = 3,
        activation: str = "elu",
        pooling: str = "max",
        dropout: float = 0.5,
    ):
        super().__init__()
        self.n_classes = n_classes
        act_fn = _make_activation(activation)
        pool_fn = _make_pooling(pooling)

        layers_block0: list[nn.Module] = [
            nn.Conv2d(1, first_filters, (1, temporal_kernel), bias=False),
            nn.Conv2d(first_filters, first_filters, (n_channels, 1), bias=False),
            nn.BatchNorm2d(first_filters),
            act_fn(),
            pool_fn((1, 3)),
            nn.Dropout(dropout),
        ]
        self.block0 = nn.Sequential(*layers_block0)

        deep_blocks: list[nn.Module] = []
        in_filters = first_filters
        for _ in range(n_deep_blocks):
            out_filters = in_filters * 2
            deep_blocks.append(
                nn.Sequential(
                    nn.Conv2d(in_filters, out_filters, (1, 10), bias=False),
                    nn.BatchNorm2d(out_filters),
                    act_fn(),
                    pool_fn((1, 3)),
                    nn.Dropout(dropout),
                )
            )
            in_filters = out_filters
        self.deep_blocks = nn.Sequential(*deep_blocks)

        with torch.no_grad():
            dummy = torch.zeros(1, 1, n_channels, n_samples)
            out = self._forward_features(dummy)
            self._flat_size = int(out.shape[1])

        self.classifier = nn.Linear(self._flat_size, n_classes)

    def _forward_features(self, x: torch.Tensor) -> torch.Tensor:
        x = self.block0(x)
        x = self.deep_blocks(x)
        return x.view(x.size(0), -1)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if x.dim() == 3:
            x = x.unsqueeze(1)
        x = self._forward_features(x)
        return self.classifier(x)


def _make_activation(name: str):
    key = name.lower().replace(" ", "")
    if key == "relu":
        return nn.ReLU
    if key in ("leakyrelu", "leaky"):
        return lambda: nn.LeakyReLU(0.01)
    return nn.ELU


def _make_pooling(name: str):
    key = name.lower().replace(" ", "")
    if key in ("avg", "average", "avgpool", "averagepooling"):
        return nn.AvgPool2d
    return nn.MaxPool2d


def pick_device() -> torch.device:
    if torch.cuda.is_available():
        return torch.device("cuda")
    if hasattr(torch.backends, "mps") and torch.backends.mps.is_available():
        return torch.device("mps")
    return torch.device("cpu")


def build_model(
    n_channels: int,
    n_samples: int,
    n_classes: int = 2,
    temporal_kernel: int = 10,
    first_filters: int = 25,
    n_deep_blocks: int = 3,
    activation: str = "elu",
    pooling: str = "max",
    dropout: float = 0.5,
) -> DeepConvNet:
    return DeepConvNet(
        n_channels=n_channels,
        n_samples=n_samples,
        n_classes=n_classes,
        temporal_kernel=temporal_kernel,
        first_filters=first_filters,
        n_deep_blocks=n_deep_blocks,
        activation=activation,
        pooling=pooling,
        dropout=dropout,
    )
