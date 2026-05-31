#!/usr/bin/env python3
"""EEG autoencoder backbones (CNN / LSTM / Transformer) for Signal Studio BUILDER."""
from __future__ import annotations

import math

import torch
import torch.nn as nn


LATENT_DIM_CHOICES = (2, 8, 32, 128)


def pick_device() -> torch.device:
    if torch.cuda.is_available():
        return torch.device("cuda")
    if hasattr(torch.backends, "mps") and torch.backends.mps.is_available():
        return torch.device("mps")
    return torch.device("cpu")


class _CnnEncoder(nn.Module):
    def __init__(self, n_channels: int, n_times: int, latent_dim: int, dropout: float = 0.25):
        super().__init__()
        self.net = nn.Sequential(
            nn.Conv2d(1, 16, (1, 32), padding=(0, 16), bias=False),
            nn.BatchNorm2d(16),
            nn.ELU(),
            nn.Conv2d(16, 32, (n_channels, 1), groups=16, bias=False),
            nn.BatchNorm2d(32),
            nn.ELU(),
            nn.AvgPool2d((1, 4)),
            nn.Dropout(dropout),
            nn.Conv2d(32, 32, (1, 16), padding=(0, 8), groups=32, bias=False),
            nn.Conv2d(32, 32, 1, bias=False),
            nn.BatchNorm2d(32),
            nn.ELU(),
            nn.AvgPool2d((1, 4)),
            nn.Dropout(dropout),
        )
        with torch.no_grad():
            dummy = torch.zeros(1, 1, n_channels, n_times)
            flat = self.net(dummy).view(1, -1).shape[1]
        self.to_latent = nn.Linear(flat, latent_dim)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if x.dim() == 3:
            x = x.unsqueeze(1)
        h = self.net(x).view(x.size(0), -1)
        return self.to_latent(h)


class _CnnDecoder(nn.Module):
    def __init__(self, n_channels: int, n_times: int, latent_dim: int, enc_flat: int):
        super().__init__()
        self.n_channels = n_channels
        self.n_times = n_times
        self.from_latent = nn.Linear(latent_dim, enc_flat)
        self.net = nn.Sequential(
            nn.ConvTranspose2d(32, 32, (1, 16), padding=(0, 8), groups=32, bias=False),
            nn.BatchNorm2d(32),
            nn.ELU(),
            nn.Upsample(scale_factor=(1, 4), mode="nearest"),
            nn.ConvTranspose2d(32, 16, (n_channels, 1), groups=16, bias=False),
            nn.BatchNorm2d(16),
            nn.ELU(),
            nn.Upsample(scale_factor=(1, 4), mode="nearest"),
            nn.ConvTranspose2d(16, 1, (1, 32), padding=(0, 16), bias=False),
        )

    def forward(self, z: torch.Tensor) -> torch.Tensor:
        h = self.from_latent(z).view(z.size(0), 32, 1, -1)
        out = self.net(h)
        # crop/pad to target time
        t = out.shape[-1]
        if t < self.n_times:
            out = nn.functional.pad(out, (0, self.n_times - t))
        elif t > self.n_times:
            out = out[..., : self.n_times]
        return out.squeeze(1)


class CnnAutoencoder(nn.Module):
    def __init__(self, n_channels: int, n_times: int, latent_dim: int, dropout: float = 0.25):
        super().__init__()
        self.encoder = _CnnEncoder(n_channels, n_times, latent_dim, dropout)
        with torch.no_grad():
            dummy = torch.zeros(1, n_channels, n_times)
            z = self.encoder(dummy.unsqueeze(1) if dummy.dim() == 3 else dummy)
            enc_flat = self.encoder.to_latent.in_features
        self.decoder = _CnnDecoder(n_channels, n_times, latent_dim, enc_flat)

    def forward(self, x: torch.Tensor, return_latent: bool = False):
        z = self.encoder(x)
        recon = self.decoder(z)
        if return_latent:
            return recon, z
        return recon

    def encode(self, x: torch.Tensor) -> torch.Tensor:
        return self.encoder(x)


class LstmAutoencoder(nn.Module):
    def __init__(self, n_channels: int, n_times: int, latent_dim: int, dropout: float = 0.25):
        super().__init__()
        self.n_channels = n_channels
        hidden = max(32, latent_dim * 4)
        self.encoder = nn.LSTM(n_channels, hidden, num_layers=2, batch_first=True, dropout=dropout)
        self.enc_fc = nn.Linear(hidden, latent_dim)
        self.dec_fc = nn.Linear(latent_dim, hidden)
        self.decoder = nn.LSTM(n_channels, hidden, num_layers=2, batch_first=True, dropout=dropout)
        self.out_proj = nn.Linear(hidden, n_channels)

    def forward(self, x: torch.Tensor, return_latent: bool = False):
        # x: (B, C, T) -> (B, T, C)
        xt = x.transpose(1, 2)
        _, (h, _) = self.encoder(xt)
        z = self.enc_fc(h[-1])
        h0 = self.dec_fc(z).unsqueeze(0).repeat(2, 1, 1)
        c0 = torch.zeros_like(h0)
        dec_in = xt  # teacher forcing style seed
        out, _ = self.decoder(dec_in, (h0, c0))
        recon = self.out_proj(out).transpose(1, 2)
        if return_latent:
            return recon, z
        return recon

    def encode(self, x: torch.Tensor) -> torch.Tensor:
        xt = x.transpose(1, 2)
        _, (h, _) = self.encoder(xt)
        return self.enc_fc(h[-1])


class TransformerAutoencoder(nn.Module):
    def __init__(
        self,
        n_channels: int,
        n_times: int,
        latent_dim: int,
        n_heads: int = 4,
        n_layers: int = 2,
        dropout: float = 0.25,
    ):
        super().__init__()
        self.n_channels = n_channels
        patch_len = max(8, min(32, n_times // 8))
        self.patch_len = patch_len
        self.n_patches = max(1, n_times // patch_len)
        d_model = max(32, latent_dim * 2)
        self.patch_embed = nn.Linear(n_channels * patch_len, d_model)
        enc_layer = nn.TransformerEncoderLayer(
            d_model, n_heads, dim_feedforward=d_model * 4, dropout=dropout, batch_first=True
        )
        self.encoder = nn.TransformerEncoder(enc_layer, num_layers=n_layers)
        self.to_latent = nn.Linear(d_model * self.n_patches, latent_dim)
        self.from_latent = nn.Linear(latent_dim, d_model * self.n_patches)
        dec_layer = nn.TransformerEncoderLayer(
            d_model, n_heads, dim_feedforward=d_model * 4, dropout=dropout, batch_first=True
        )
        self.decoder = nn.TransformerEncoder(dec_layer, num_layers=n_layers)
        self.out_proj = nn.Linear(d_model, n_channels * patch_len)

    def _to_patches(self, x: torch.Tensor) -> torch.Tensor:
        b, c, t = x.shape
        pl = self.patch_len
        n_p = min(self.n_patches, t // pl)
        x = x[..., : n_p * pl].reshape(b, c, n_p, pl).permute(0, 2, 1, 3).reshape(b, n_p, c * pl)
        return x

    def _from_patches(self, patches: torch.Tensor, n_times: int) -> torch.Tensor:
        b, n_p, _ = patches.shape
        pl = self.patch_len
        c = self.n_channels
        x = patches.view(b, n_p, c, pl).permute(0, 2, 1, 3).reshape(b, c, n_p * pl)
        if x.shape[-1] < n_times:
            x = nn.functional.pad(x, (0, n_times - x.shape[-1]))
        return x[..., :n_times]

    def forward(self, x: torch.Tensor, return_latent: bool = False):
        p = self._to_patches(x)
        h = self.patch_embed(p)
        h = self.encoder(h)
        flat = h.reshape(h.size(0), -1)
        z = self.to_latent(flat)
        h2 = self.from_latent(z).view(h.size(0), self.n_patches, -1)
        h2 = self.decoder(h2)
        patches = self.out_proj(h2)
        recon = self._from_patches(patches, x.shape[-1])
        if return_latent:
            return recon, z
        return recon

    def encode(self, x: torch.Tensor) -> torch.Tensor:
        p = self._to_patches(x)
        h = self.encoder(self.patch_embed(p))
        return self.to_latent(h.reshape(h.size(0), -1))


def build_autoencoder(
    n_channels: int,
    n_times: int,
    latent_dim: int,
    backbone: str = "cnn",
    dropout: float = 0.25,
) -> nn.Module:
    bb = str(backbone).strip().lower()
    if bb in ("lstm", "temporal"):
        return LstmAutoencoder(n_channels, n_times, latent_dim, dropout)
    if bb in ("transformer", "trans"):
        return TransformerAutoencoder(n_channels, n_times, latent_dim, dropout=dropout)
    return CnnAutoencoder(n_channels, n_times, latent_dim, dropout)


def add_denoising_noise(x: torch.Tensor, noise_std: float = 0.15) -> torch.Tensor:
    return x + noise_std * torch.randn_like(x)
