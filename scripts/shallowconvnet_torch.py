#!/usr/bin/env python3
"""ShallowConvNet / ShallowFBCSPNet (Schirrmeister et al., 2017) for Signal Studio BUILDER.

Architecture mimics FBCSP mathematically:
  1. Temporal Conv (large kernel) -> Spatial Conv (n_channels x 1) -> BatchNorm
  2. Square activation: x^2
  3. Average Pooling (large window, stride)
  4. Log activation: log(x + eps)
  5. Dropout -> Linear classifier

The sequence y = log(mean(x^2)) is the exact log-variance (bandpower) computed by FBCSP.
"""
from __future__ import annotations

import torch
import torch.nn as nn


class _SquareLayer(nn.Module):
    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return x * x


class _LogLayer(nn.Module):
    def __init__(self, eps: float = 1e-7):
        super().__init__()
        self.eps = eps

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return torch.log(x + self.eps)


class ShallowConvNet(nn.Module):
    def __init__(
        self,
        n_channels: int,
        n_samples: int,
        n_classes: int = 2,
        temporal_kernel: int = 25,
        n_filters: int = 40,
        pool_window: int = 75,
        pool_stride: int = 15,
        dropout: float = 0.5,
    ):
        super().__init__()
        self.n_classes = n_classes

        self.features = nn.Sequential(
            nn.Conv2d(1, n_filters, (1, temporal_kernel), bias=False),
            nn.Conv2d(n_filters, n_filters, (n_channels, 1), bias=False),
            nn.BatchNorm2d(n_filters),
            _SquareLayer(),
            nn.AvgPool2d((1, pool_window), stride=(1, pool_stride)),
            _LogLayer(),
            nn.Dropout(dropout),
        )

        with torch.no_grad():
            dummy = torch.zeros(1, 1, n_channels, n_samples)
            out = self.features(dummy)
            self._flat_size = int(out.view(out.size(0), -1).shape[1])

        self.classifier = nn.Linear(self._flat_size, n_classes)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if x.dim() == 3:
            x = x.unsqueeze(1)
        x = self.features(x)
        x = x.view(x.size(0), -1)
        return self.classifier(x)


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
    temporal_kernel: int = 25,
    n_filters: int = 40,
    pool_window: int = 75,
    pool_stride: int = 15,
    dropout: float = 0.5,
) -> ShallowConvNet:
    return ShallowConvNet(
        n_channels=n_channels,
        n_samples=n_samples,
        n_classes=n_classes,
        temporal_kernel=temporal_kernel,
        n_filters=n_filters,
        pool_window=pool_window,
        pool_stride=pool_stride,
        dropout=dropout,
    )
