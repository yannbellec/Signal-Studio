#!/usr/bin/env python3
"""EEG-Conformer (Song et al., 2022) for Signal Studio BUILDER.

Hybrid CNN + Transformer architecture:
  1. Shallow CNN module: Temporal Conv -> Spatial Conv -> BatchNorm -> ELU -> AvgPool -> Dropout
     Produces local spatio-temporal feature tokens.
  2. Transformer encoder: Multi-head self-attention layers with positional encoding.
     Captures global temporal dependencies between CNN-extracted tokens.
  3. Classification head: Layer norm -> Global average pooling -> Linear.

The CNN acts as a learned tokenizer for EEG, and the Transformer reasons globally
over those tokens — best of both worlds for BCI decoding.
"""
from __future__ import annotations

import math

import torch
import torch.nn as nn


class _PatchEmbedding(nn.Module):
    """CNN-based patch embedding: temporal conv -> spatial conv -> pool -> reshape to tokens."""

    def __init__(
        self,
        n_channels: int,
        n_filters: int,
        temporal_kernel: int,
        pool_kernel: int = 75,
        pool_stride: int = 15,
        dropout: float = 0.5,
    ):
        super().__init__()
        self.net = nn.Sequential(
            nn.Conv2d(1, n_filters, (1, temporal_kernel), padding=(0, temporal_kernel // 2), bias=False),
            nn.Conv2d(n_filters, n_filters, (n_channels, 1), bias=False),
            nn.BatchNorm2d(n_filters),
            nn.ELU(),
            nn.AvgPool2d((1, pool_kernel), stride=(1, pool_stride)),
            nn.Dropout(dropout),
        )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        x = self.net(x)
        b, c, _, t = x.shape
        return x.view(b, c, t).permute(0, 2, 1)  # (B, T_tokens, embed_dim)


class _TransformerBlock(nn.Module):
    """Single transformer encoder block: LayerNorm -> MHA -> residual -> LayerNorm -> FFN -> residual."""

    def __init__(self, embed_dim: int, n_heads: int, ff_mult: int = 4, dropout: float = 0.3):
        super().__init__()
        self.norm1 = nn.LayerNorm(embed_dim)
        self.attn = nn.MultiheadAttention(embed_dim, n_heads, dropout=dropout, batch_first=True)
        self.norm2 = nn.LayerNorm(embed_dim)
        self.ffn = nn.Sequential(
            nn.Linear(embed_dim, embed_dim * ff_mult),
            nn.GELU(),
            nn.Dropout(dropout),
            nn.Linear(embed_dim * ff_mult, embed_dim),
            nn.Dropout(dropout),
        )

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        normed = self.norm1(x)
        attn_out, _ = self.attn(normed, normed, normed)
        x = x + attn_out
        x = x + self.ffn(self.norm2(x))
        return x


class _PositionalEncoding(nn.Module):
    """Learnable positional encoding for token sequences."""

    def __init__(self, max_len: int, embed_dim: int):
        super().__init__()
        self.pos_embed = nn.Parameter(torch.randn(1, max_len, embed_dim) * 0.02)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        return x + self.pos_embed[:, : x.size(1), :]


class EegConformer(nn.Module):
    def __init__(
        self,
        n_channels: int,
        n_samples: int,
        n_classes: int = 2,
        temporal_kernel: int = 25,
        n_filters: int = 40,
        embed_dim: int = 40,
        n_heads: int = 10,
        n_layers: int = 6,
        pool_kernel: int = 75,
        pool_stride: int = 15,
        dropout: float = 0.5,
    ):
        super().__init__()
        self.n_classes = n_classes

        self.patch_embed = _PatchEmbedding(n_channels, n_filters, temporal_kernel, pool_kernel, pool_stride, dropout)

        with torch.no_grad():
            dummy = torch.zeros(1, 1, n_channels, n_samples)
            tokens = self.patch_embed(dummy)
            self._n_tokens = tokens.shape[1]
            token_dim = tokens.shape[2]

        self.proj = nn.Linear(token_dim, embed_dim) if token_dim != embed_dim else nn.Identity()

        self.pos_enc = _PositionalEncoding(self._n_tokens, embed_dim)

        self.transformer = nn.Sequential(
            *[_TransformerBlock(embed_dim, n_heads, dropout=dropout) for _ in range(n_layers)]
        )

        self.norm = nn.LayerNorm(embed_dim)
        self.classifier = nn.Linear(embed_dim, n_classes)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if x.dim() == 3:
            x = x.unsqueeze(1)

        tokens = self.patch_embed(x)
        tokens = self.proj(tokens)
        tokens = self.pos_enc(tokens)
        tokens = self.transformer(tokens)
        tokens = self.norm(tokens)

        out = tokens.mean(dim=1)
        return self.classifier(out)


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
    embed_dim: int = 40,
    n_heads: int = 10,
    n_layers: int = 6,
    pool_kernel: int = 75,
    pool_stride: int = 15,
    dropout: float = 0.5,
) -> EegConformer:
    return EegConformer(
        n_channels=n_channels,
        n_samples=n_samples,
        n_classes=n_classes,
        temporal_kernel=temporal_kernel,
        n_filters=n_filters,
        embed_dim=embed_dim,
        n_heads=n_heads,
        n_layers=n_layers,
        pool_kernel=pool_kernel,
        pool_stride=pool_stride,
        dropout=dropout,
    )
