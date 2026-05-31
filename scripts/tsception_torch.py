#!/usr/bin/env python3
"""TSCeption (Yi Ding et al., 2022) for Signal Studio BUILDER.

Temporal-Spatial CNN for emotion recognition from EEG:
  1. Multi-scale temporal convolutions (Inception-style parallel branches)
     capture simultaneous rhythms from Delta/Theta to Gamma.
  2. Asymmetric spatial convolutions compare left vs right hemisphere,
     exploiting frontal asymmetry for valence/arousal decoding.
  3. Global spatial convolution fuses full-cap information.
  4. Fusion + Dropout + Linear classifier.
"""
from __future__ import annotations

import torch
import torch.nn as nn
import torch.nn.functional as F


class _TemporalInceptionBlock(nn.Module):
    """Parallel temporal convolutions at multiple kernel sizes."""

    def __init__(self, in_channels: int, n_filters: int, kernel_sizes: list[int]):
        super().__init__()
        self.branches = nn.ModuleList()
        for ks in kernel_sizes:
            pad = (ks - 1) // 2
            self.branches.append(
                nn.Sequential(
                    nn.Conv2d(in_channels, n_filters, (1, ks), padding=(0, pad), bias=False),
                    nn.BatchNorm2d(n_filters),
                    nn.ELU(),
                )
            )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        outputs = [branch(x) for branch in self.branches]
        min_t = min(o.shape[-1] for o in outputs)
        outputs = [o[..., :min_t] for o in outputs]
        return torch.cat(outputs, dim=1)


class _AsymmetricSpatialBlock(nn.Module):
    """Spatial convolution comparing hemispheric electrode pairs."""

    def __init__(self, in_channels: int, n_channels: int, asym_kernels: int, global_kernels: int):
        super().__init__()
        half = max(1, n_channels // 2)
        self.asym_conv = nn.Sequential(
            nn.Conv2d(in_channels, asym_kernels, (half, 1), bias=False),
            nn.BatchNorm2d(asym_kernels),
            nn.ELU(),
        )
        self.global_conv = nn.Sequential(
            nn.Conv2d(in_channels, global_kernels, (n_channels, 1), bias=False),
            nn.BatchNorm2d(global_kernels),
            nn.ELU(),
        )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        n_ch = x.shape[2]
        half = max(1, n_ch // 2)
        left = x[:, :, :half, :]
        right = x[:, :, half:half * 2, :] if n_ch >= half * 2 else x[:, :, half:, :]

        asym_left = self.asym_conv(left)
        asym_right = self.asym_conv(right)
        asym_diff = asym_left - asym_right

        global_out = self.global_conv(x)

        asym_flat = asym_diff.view(asym_diff.size(0), -1, asym_diff.size(3))
        global_flat = global_out.view(global_out.size(0), -1, global_out.size(3))
        combined = torch.cat([asym_flat, global_flat], dim=1)
        return combined.unsqueeze(2)


class TSCeption(nn.Module):
    def __init__(
        self,
        n_channels: int,
        n_samples: int,
        n_classes: int = 2,
        temporal_kernels: list[int] | None = None,
        n_temporal_filters: int = 15,
        asym_kernels: int = 4,
        global_kernels: int = 4,
        dropout: float = 0.5,
    ):
        super().__init__()
        self.n_classes = n_classes
        if temporal_kernels is None:
            temporal_kernels = [12, 25, 50]

        n_branches = len(temporal_kernels)
        temporal_out_channels = n_temporal_filters * n_branches

        self.temporal = _TemporalInceptionBlock(1, n_temporal_filters, temporal_kernels)

        self.avg_pool = nn.AvgPool2d((1, 4))

        self.spatial = _AsymmetricSpatialBlock(temporal_out_channels, n_channels, asym_kernels, global_kernels)

        with torch.no_grad():
            dummy = torch.zeros(1, 1, n_channels, n_samples)
            t_out = self.temporal(dummy)
            t_out = self.avg_pool(t_out)
            s_out = self.spatial(t_out)
            s_out = F.avg_pool2d(s_out, (1, 4))
            self._flat_size = int(s_out.view(s_out.size(0), -1).shape[1])

        self.classifier = nn.Sequential(
            nn.Dropout(dropout),
            nn.Linear(self._flat_size, n_classes),
        )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if x.dim() == 3:
            x = x.unsqueeze(1)

        x = self.temporal(x)
        x = self.avg_pool(x)
        x = self.spatial(x)
        x = F.avg_pool2d(x, (1, 4))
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
    temporal_kernels: list[int] | None = None,
    n_temporal_filters: int = 15,
    asym_kernels: int = 4,
    global_kernels: int = 4,
    dropout: float = 0.5,
) -> TSCeption:
    return TSCeption(
        n_channels=n_channels,
        n_samples=n_samples,
        n_classes=n_classes,
        temporal_kernels=temporal_kernels,
        n_temporal_filters=n_temporal_filters,
        asym_kernels=asym_kernels,
        global_kernels=global_kernels,
        dropout=dropout,
    )
