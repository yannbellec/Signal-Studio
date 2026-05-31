#!/usr/bin/env python3
"""EEG Transformer (patch tokens + spatial self-attention) for Signal Studio BUILDER."""
from __future__ import annotations

import math

import torch
import torch.nn as nn


def _snap_embed_dim(embed_dim: int, n_heads: int) -> int:
  embed_dim = max(n_heads, int(embed_dim))
  if embed_dim % n_heads != 0:
    embed_dim = ((embed_dim + n_heads - 1) // n_heads) * n_heads
  return embed_dim


def patchify_tensor(x: torch.Tensor, patch_len: int) -> torch.Tensor:
  """(B, C, T) -> (B, C, P, patch_len) with trailing samples trimmed."""
  if x.dim() != 3:
    raise ValueError(f"patchify_tensor expects (B,C,T), got {tuple(x.shape)}")
  _, _, n_t = x.shape
  patch_len = max(1, int(patch_len))
  n_patches = n_t // patch_len
  if n_patches < 1:
    raise ValueError(f"Time length {n_t} too short for patch_len {patch_len}")
  trim = n_patches * patch_len
  x = x[..., :trim]
  b, c, _ = x.shape
  return x.reshape(b, c, n_patches, patch_len)


class EEGTransformer(nn.Module):
  """Temporal patch transformer + channel spatial attention for XAI connectivity.

  Temporal readout uses global average pooling (GAP) over patch tokens after the
  temporal encoder. A learnable CLS token (ViT/BERT-style) can be added later on
  the Architecture card if GAP underperforms on your cohort.

  Spatial XAI uses ``nn.MultiheadAttention(..., batch_first=True)`` so attention
  weights are ``(batch, num_heads, n_channels, n_channels)`` — never
  ``(seq, seq, batch)`` which would mix trials in the connectivity matrix.
  """

  def __init__(
      self,
      n_channels: int,
      n_patches: int,
      patch_len: int,
      n_classes: int = 2,
      n_heads: int = 8,
      n_layers: int = 4,
      embed_dim: int = 64,
      dropout: float = 0.25,
      mlp_expansion: int = 4,
      use_positional_encoding: bool = True,
  ):
    super().__init__()
    self.n_channels = int(n_channels)
    self.n_patches = int(n_patches)
    self.patch_len = int(patch_len)
    self.n_classes = int(n_classes)
    self.n_heads = int(n_heads)
    self.n_layers = int(n_layers)
    self.embed_dim = _snap_embed_dim(embed_dim, n_heads)
    self.use_positional_encoding = bool(use_positional_encoding)
    patch_dim = self.n_channels * self.patch_len
    mlp_expansion = max(2, int(mlp_expansion))

    self.patch_embed = nn.Sequential(
        nn.Linear(patch_dim, self.embed_dim),
        nn.LayerNorm(self.embed_dim),
    )
    self.pos_embed = nn.Parameter(torch.zeros(1, max(1, self.n_patches), self.embed_dim))

    enc_layer = nn.TransformerEncoderLayer(
        d_model=self.embed_dim,
        nhead=n_heads,
        dim_feedforward=self.embed_dim * mlp_expansion,
        dropout=dropout,
        batch_first=True,
        activation="gelu",
        norm_first=True,
    )
    self.temporal_encoder = nn.TransformerEncoder(enc_layer, num_layers=n_layers)

    ch_in = self.n_patches * self.patch_len
    self.channel_proj = nn.Sequential(
        nn.Linear(ch_in, self.embed_dim),
        nn.LayerNorm(self.embed_dim),
    )
    self.spatial_attn = nn.MultiheadAttention(
        self.embed_dim, n_heads, dropout=dropout, batch_first=True
    )
    self.spatial_norm = nn.LayerNorm(self.embed_dim)
    self.head = nn.Linear(self.embed_dim, n_classes)
    self.dropout = nn.Dropout(dropout)
    self.last_spatial_attention: torch.Tensor | None = None
    self._extract_layer = -1

  def _temporal_forward(self, tokens: torch.Tensor, extract_layer: int = -1) -> torch.Tensor:
    p = tokens.shape[1]
    h = self.patch_embed(tokens)
    if self.use_positional_encoding:
      if p <= self.pos_embed.shape[1]:
        h = h + self.pos_embed[:, :p, :]
      else:
        h = h + self.pos_embed[:, :1, :].expand(-1, p, -1)
    if extract_layer < 0:
      return self.temporal_encoder(h)
    out = h
    for i, layer in enumerate(self.temporal_encoder.layers):
      out = layer(out)
      if i == extract_layer:
        break
    return out

  def _pool_temporal(self, h: torch.Tensor) -> torch.Tensor:
    """GAP over patch dimension: (B, P, E) -> (B, E). CLS token not implemented yet."""
    return h.mean(dim=1)

  def _encode_spatial_attention(self, x: torch.Tensor, extract_layer: int = -1) -> torch.Tensor:
    b, c, p, pl = x.shape
    tokens = x.permute(0, 2, 1, 3).reshape(b, p, c * pl)
    _ = self._temporal_forward(tokens, extract_layer=extract_layer)
    flat = x.reshape(b, c, p * pl)
    ch = self.channel_proj(flat)
    ch = self.dropout(ch)
    out, attn = self.spatial_attn(ch, ch, ch, need_weights=True, average_attn_weights=False)
    self._store_spatial_attention(attn, n_channels=c)
    return self.spatial_norm(out + ch).mean(dim=1)

  def _store_spatial_attention(self, attn: torch.Tensor, n_channels: int) -> None:
    """Persist spatial weights; requires batch_first MHA (B, H, C, C)."""
    if attn.dim() == 4:
      if attn.shape[-2] != n_channels or attn.shape[-1] != n_channels:
        raise ValueError(
            f"spatial_attn weights expected (B, H, {n_channels}, {n_channels}), got {tuple(attn.shape)}"
        )
    elif attn.dim() == 3:
      if attn.shape[-2] != n_channels or attn.shape[-1] != n_channels:
        raise ValueError(
            f"spatial_attn weights expected (B, {n_channels}, {n_channels}) or "
            f"(H, {n_channels}, {n_channels}), got {tuple(attn.shape)}"
        )
    else:
      raise ValueError(f"spatial_attn weights must be 3D or 4D, got {tuple(attn.shape)}")
    self.last_spatial_attention = attn.detach()

  def forward(self, x: torch.Tensor) -> torch.Tensor:
    if x.dim() == 3:
      x = patchify_tensor(x, self.patch_len)
    if x.dim() != 4:
      raise ValueError(f"EEGTransformer expects (B,C,T) or (B,C,P,L), got {tuple(x.shape)}")
    b, c, p, pl = x.shape
    tokens = x.permute(0, 2, 1, 3).reshape(b, p, c * pl)
    h_t = self._pool_temporal(self._temporal_forward(tokens, extract_layer=self._extract_layer))
    h_s = self._encode_spatial_attention(x, extract_layer=self._extract_layer)
    fused = self.dropout(h_t + h_s)
    return self.head(fused)

  def _spatial_attention_to_matrix(self, attn: torch.Tensor, head: int) -> torch.Tensor | None:
    """Channel x channel matrix for one attention head (electrodes, not batch mixing)."""
    n = self.n_channels
    h_idx = min(max(0, int(head)), 127)
    if attn.dim() == 4:
      # batch_first=True: (batch, num_heads, n_channels, n_channels)
      h_idx = min(h_idx, attn.shape[1] - 1)
      mat = attn[:, h_idx].mean(dim=0)
    elif attn.dim() == 3:
      if attn.shape[0] <= 32 and attn.shape[1] == n and attn.shape[2] == n:
        # batch_first=False legacy: (num_heads, n_channels, n_channels)
        h_idx = min(h_idx, attn.shape[0] - 1)
        mat = attn[h_idx]
      elif attn.shape[-2] == n and attn.shape[-1] == n:
        # (batch, n_channels, n_channels) — head-averaged weights
        mat = attn.mean(dim=0)
      else:
        return None
    else:
      return None
    if mat.shape != (n, n):
      return None
    return mat

  def connectivity_matrix(
      self,
      layer: int = -1,
      head: int = 0,
      threshold: float = 0.0,
  ) -> torch.Tensor | None:
    self._extract_layer = int(layer)
    attn = self.last_spatial_attention
    if attn is None:
      return None
    mat = self._spatial_attention_to_matrix(attn, head)
    if mat is None:
      return None
    if threshold > 0:
      thr = float(threshold)
      mat = mat.clone()
      mat[mat.abs() < thr] = 0.0
    return mat


def pick_device() -> torch.device:
  if torch.cuda.is_available():
    return torch.device("cuda")
  if hasattr(torch.backends, "mps") and torch.backends.mps.is_available():
    return torch.device("mps")
  return torch.device("cpu")


def build_model(
    n_channels: int,
    n_patches: int,
    patch_len: int,
    n_classes: int = 2,
    n_heads: int = 8,
    n_layers: int = 4,
    embed_dim: int = 64,
    dropout: float = 0.25,
    mlp_expansion: int = 4,
    use_positional_encoding: bool = True,
) -> EEGTransformer:
  return EEGTransformer(
      n_channels=n_channels,
      n_patches=n_patches,
      patch_len=patch_len,
      n_classes=n_classes,
      n_heads=n_heads,
      n_layers=n_layers,
      embed_dim=embed_dim,
      dropout=dropout,
      mlp_expansion=mlp_expansion,
      use_positional_encoding=use_positional_encoding,
  )


def cosine_warmup_lr_lambda(
    warmup_epochs: int,
    max_epochs: int,
    base_lr: float,
    min_lr_ratio: float = 0.01,
):
  warmup_epochs = max(1, int(warmup_epochs))
  max_epochs = max(warmup_epochs + 1, int(max_epochs))

  def _lambda(epoch_idx: int) -> float:
    if epoch_idx < warmup_epochs:
      return (epoch_idx + 1) / float(warmup_epochs)
    progress = (epoch_idx - warmup_epochs) / float(max(1, max_epochs - warmup_epochs))
    progress = min(1.0, max(0.0, progress))
    cosine = 0.5 * (1.0 + math.cos(math.pi * progress))
    return min_lr_ratio + (1.0 - min_lr_ratio) * cosine

  return _lambda
