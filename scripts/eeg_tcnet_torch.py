#!/usr/bin/env python3
"""EEG-TCNet (Ingolfsson et al., 2020) for Signal Studio BUILDER.

Hybrid architecture:
  1. EEGNet-inspired spatial block (temporal conv -> depthwise spatial conv -> BN -> ELU -> AvgPool)
  2. Temporal Convolutional Network (TCN) with dilated (optionally causal) residual blocks
  3. Global average pooling -> Linear classifier

Key innovation: dilated convolutions grow the receptive field exponentially
without increasing parameters — ideal for long EEG windows.
"""
from __future__ import annotations

import torch
import torch.nn as nn
import torch.nn.functional as F


class _CausalPad(nn.Module):
    """Left-only zero-padding for causal (no look-ahead) convolutions."""

    def __init__(self, pad_size: int):
        super().__init__()
        self.pad_size = pad_size

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return F.pad(x, (self.pad_size, 0))


class _TCNBlock(nn.Module):
    """Single TCN residual block with two dilated conv layers."""

    def __init__(
        self,
        in_channels: int,
        out_channels: int,
        kernel_size: int,
        dilation: int,
        causal: bool,
        dropout: float,
    ):
        super().__init__()
        padding = (kernel_size - 1) * dilation

        layers: list[nn.Module] = []
        if causal:
            layers.append(_CausalPad(padding))
            layers.append(nn.Conv1d(in_channels, out_channels, kernel_size, dilation=dilation))
        else:
            layers.append(nn.Conv1d(in_channels, out_channels, kernel_size, padding=padding // 2, dilation=dilation))

        layers += [nn.BatchNorm1d(out_channels), nn.ELU(), nn.Dropout(dropout)]

        if causal:
            layers.append(_CausalPad(padding))
            layers.append(nn.Conv1d(out_channels, out_channels, kernel_size, dilation=dilation))
        else:
            layers.append(nn.Conv1d(out_channels, out_channels, kernel_size, padding=padding // 2, dilation=dilation))

        layers += [nn.BatchNorm1d(out_channels), nn.ELU(), nn.Dropout(dropout)]

        self.net = nn.Sequential(*layers)
        self.residual = nn.Conv1d(in_channels, out_channels, 1) if in_channels != out_channels else nn.Identity()

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        out = self.net(x)
        if out.shape[-1] != x.shape[-1]:
            out = out[..., : x.shape[-1]]
        return F.elu(out + self.residual(x))


class EegTcNet(nn.Module):
    def __init__(
        self,
        n_channels: int,
        n_samples: int,
        n_classes: int = 2,
        f1: int = 8,
        d: int = 2,
        tcn_kernel: int = 4,
        n_tcn_blocks: int = 2,
        dilation_mult: int = 2,
        causal: bool = True,
        dropout: float = 0.3,
    ):
        super().__init__()
        self.n_classes = n_classes
        f2 = f1 * d

        self.spatial_block = nn.Sequential(
            nn.Conv2d(1, f1, (1, 64), padding=(0, 32), bias=False),
            nn.BatchNorm2d(f1),
            nn.Conv2d(f1, f2, (n_channels, 1), groups=f1, bias=False),
            nn.BatchNorm2d(f2),
            nn.ELU(),
            nn.AvgPool2d((1, 8)),
            nn.Dropout(dropout),
        )

        self.separable_block = nn.Sequential(
            nn.Conv2d(f2, f2, (1, 16), padding=(0, 8), groups=f2, bias=False),
            nn.Conv2d(f2, f2, 1, bias=False),
            nn.BatchNorm2d(f2),
            nn.ELU(),
            nn.AvgPool2d((1, 8)),
            nn.Dropout(dropout),
        )

        with torch.no_grad():
            dummy = torch.zeros(1, 1, n_channels, n_samples)
            sp_out = self.spatial_block(dummy)
            sp_out = self.separable_block(sp_out)
            tcn_in_channels = sp_out.shape[1]
            tcn_time_len = sp_out.shape[3]

        tcn_layers: list[nn.Module] = []
        in_ch = tcn_in_channels
        for i in range(n_tcn_blocks):
            dil = dilation_mult ** i
            tcn_layers.append(
                _TCNBlock(in_ch, f2, tcn_kernel, dil, causal, dropout)
            )
            in_ch = f2
        self.tcn = nn.Sequential(*tcn_layers)

        with torch.no_grad():
            dummy_tcn = torch.zeros(1, tcn_in_channels, tcn_time_len)
            tcn_out = self.tcn(dummy_tcn)
            self._tcn_out_channels = tcn_out.shape[1]

        self.classifier = nn.Linear(self._tcn_out_channels, n_classes)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if x.dim() == 3:
            x = x.unsqueeze(1)

        x = self.spatial_block(x)
        x = self.separable_block(x)
        b, c, _, t = x.shape
        x = x.view(b, c, t)

        x = self.tcn(x)

        x = x.mean(dim=-1)
        return self.classifier(x)

    def receptive_field(self, n_tcn_blocks: int = -1, tcn_kernel: int = -1, dilation_mult: int = -1) -> int:
        """Compute the theoretical receptive field in time samples (post spatial block)."""
        if n_tcn_blocks < 0:
            n_tcn_blocks = len(self.tcn)
        if tcn_kernel < 0:
            for m in self.tcn.modules():
                if isinstance(m, nn.Conv1d) and m.kernel_size[0] > 1:
                    tcn_kernel = m.kernel_size[0]
                    break
            else:
                tcn_kernel = 4
        if dilation_mult < 0:
            dilation_mult = 2
        rf = 1
        for i in range(n_tcn_blocks):
            dil = dilation_mult ** i
            rf += 2 * (tcn_kernel - 1) * dil
        return rf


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
    f1: int = 8,
    d: int = 2,
    tcn_kernel: int = 4,
    n_tcn_blocks: int = 2,
    dilation_mult: int = 2,
    causal: bool = True,
    dropout: float = 0.3,
) -> EegTcNet:
    return EegTcNet(
        n_channels=n_channels,
        n_samples=n_samples,
        n_classes=n_classes,
        f1=f1,
        d=d,
        tcn_kernel=tcn_kernel,
        n_tcn_blocks=n_tcn_blocks,
        dilation_mult=dilation_mult,
        causal=causal,
        dropout=dropout,
    )
