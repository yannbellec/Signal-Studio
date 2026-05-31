#!/usr/bin/env python3
"""Compact EEGNet (Lawhern et al., 2018) for Signal Studio BUILDER."""
from __future__ import annotations

import torch
import torch.nn as nn


class EEGNet(nn.Module):
  def __init__(
      self,
      n_channels: int,
      n_samples: int,
      n_classes: int = 2,
      F1: int = 8,
      D: int = 2,
      dropout: float = 0.5,
  ):
    super().__init__()
    F2 = F1 * D
    self.n_classes = n_classes

    self.block1 = nn.Sequential(
        nn.Conv2d(1, F1, (1, 64), padding=(0, 32), bias=False),
        nn.BatchNorm2d(F1),
    )
    self.block2 = nn.Sequential(
        nn.Conv2d(F1, F2, (n_channels, 1), groups=F1, bias=False),
        nn.BatchNorm2d(F2),
        nn.ELU(),
        nn.AvgPool2d((1, 4)),
        nn.Dropout(dropout),
    )
    self.block3 = nn.Sequential(
        nn.Conv2d(F2, F2, (1, 16), padding=(0, 8), groups=F2, bias=False),
        nn.Conv2d(F2, F2, 1, bias=False),
        nn.BatchNorm2d(F2),
        nn.ELU(),
        nn.AvgPool2d((1, 8)),
        nn.Dropout(dropout),
    )
    with torch.no_grad():
      dummy = torch.zeros(1, 1, n_channels, n_samples)
      out = self._forward_features(dummy)
      self._flat_size = int(out.shape[1])

    self.classifier = nn.Linear(self._flat_size, n_classes)

  def _forward_features(self, x: torch.Tensor) -> torch.Tensor:
    x = self.block1(x)
    x = self.block2(x)
    x = self.block3(x)
    return x.view(x.size(0), -1)

  def forward(self, x: torch.Tensor) -> torch.Tensor:
    # x: (batch, channels, time)
    if x.dim() == 3:
      x = x.unsqueeze(1)
    x = self._forward_features(x)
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
    F1: int = 8,
    D: int = 2,
    dropout: float = 0.5,
) -> EEGNet:
  return EEGNet(
      n_channels=n_channels,
      n_samples=n_samples,
      n_classes=n_classes,
      F1=F1,
      D=D,
      dropout=dropout,
  )
