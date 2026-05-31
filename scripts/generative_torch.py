#!/usr/bin/env python3
"""EEG generative models (WGAN-GP / DDPM) for Signal Studio BUILDER."""
from __future__ import annotations

import math
from typing import Literal

import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

Algorithm = Literal["wgan_gp", "diffusion"]
Backbone = Literal["cnn", "lstm"]

LATENT_DIMS = (16, 64, 128)


def pick_device() -> torch.device:
    if torch.cuda.is_available():
        return torch.device("cuda")
    if hasattr(torch.backends, "mps") and torch.backends.mps.is_available():
        return torch.device("mps")
    return torch.device("cpu")


def latent_dim_from_index(index: int) -> int:
    return LATENT_DIMS[int(np.clip(index, 0, len(LATENT_DIMS) - 1))]


class GeneratorCnn1d(nn.Module):
    """Noise (+ optional class embedding) -> EEG trial (n_ch, n_t)."""

    def __init__(
        self,
        n_channels: int,
        n_times: int,
        latent_dim: int,
        n_classes: int = 2,
        conditioning: bool = False,
    ):
        super().__init__()
        self.n_channels = n_channels
        self.n_times = n_times
        self.conditioning = conditioning
        cond_dim = n_classes if conditioning else 0
        in_dim = latent_dim + cond_dim
        self.fc = nn.Sequential(
            nn.Linear(in_dim, 256),
            nn.LeakyReLU(0.2),
            nn.Linear(256, 512),
            nn.LeakyReLU(0.2),
            nn.Linear(512, n_channels * (n_times // 4 + 1)),
        )
        self.refine = nn.Sequential(
            nn.Conv1d(n_channels, n_channels, 9, padding=4, groups=n_channels),
            nn.ELU(),
            nn.Conv1d(n_channels, n_channels, 9, padding=4),
        )

    def forward(self, z: torch.Tensor, y: torch.Tensor | None = None) -> torch.Tensor:
        if self.conditioning and y is not None:
            y_oh = F.one_hot(y.long().clamp(0), num_classes=max(2, int(y.max().item()) + 1)).float()
            if y_oh.size(1) < 2:
                y_oh = F.one_hot(y.long().clamp(0, 1), num_classes=2).float()
            z = torch.cat([z, y_oh], dim=1)
        h = self.fc(z).view(z.size(0), self.n_channels, -1)
        h = self.refine(h)
        if h.size(-1) < self.n_times:
            h = F.interpolate(h, size=self.n_times, mode="linear", align_corners=False)
        elif h.size(-1) > self.n_times:
            h = h[..., : self.n_times]
        return h


class GeneratorLstm(nn.Module):
    def __init__(
        self,
        n_channels: int,
        n_times: int,
        latent_dim: int,
        n_classes: int = 2,
        conditioning: bool = False,
    ):
        super().__init__()
        self.n_channels = n_channels
        self.n_times = n_times
        self.conditioning = conditioning
        cond_dim = n_classes if conditioning else 0
        self.in_proj = nn.Linear(latent_dim + cond_dim, 128)
        self.lstm = nn.LSTM(128, 64, num_layers=2, batch_first=True)
        self.out_proj = nn.Linear(64, n_channels)

    def forward(self, z: torch.Tensor, y: torch.Tensor | None = None) -> torch.Tensor:
        if self.conditioning and y is not None:
            y_oh = F.one_hot(y.long().clamp(0, 1), num_classes=2).float()
            z = torch.cat([z, y_oh], dim=1)
        h0 = self.in_proj(z).unsqueeze(1).repeat(1, self.n_times, 1)
        out, _ = self.lstm(h0)
        return self.out_proj(out).transpose(1, 2)


class DiscriminatorCnn1d(nn.Module):
    """WGAN-GP critic — scalar score per trial."""

    def __init__(self, n_channels: int, n_times: int):
        super().__init__()
        self.net = nn.Sequential(
            nn.Conv1d(n_channels, 32, 9, stride=2, padding=4),
            nn.LeakyReLU(0.2),
            nn.Conv1d(32, 64, 9, stride=2, padding=4),
            nn.LeakyReLU(0.2),
            nn.Conv1d(64, 128, 9, stride=2, padding=4),
            nn.LeakyReLU(0.2),
            nn.AdaptiveAvgPool1d(4),
        )
        with torch.no_grad():
            flat = self.net(torch.zeros(1, n_channels, n_times)).view(1, -1).shape[1]
        self.head = nn.Linear(flat, 1)

    def forward(self, x: torch.Tensor) -> torch.Tensor:
        if x.dim() == 4:
            x = x.squeeze(1)
        return self.head(self.net(x).view(x.size(0), -1))


class DiffusionDenoiser(nn.Module):
    """Lightweight 1D U-Net style denoiser for DDPM."""

    def __init__(self, n_channels: int, n_times: int, time_dim: int = 64):
        super().__init__()
        self.time_mlp = nn.Sequential(
            nn.Linear(time_dim, time_dim),
            nn.SiLU(),
            nn.Linear(time_dim, time_dim),
        )
        self.in_conv = nn.Conv1d(n_channels, 32, 3, padding=1)
        self.mid = nn.Sequential(
            nn.Conv1d(32, 64, 3, padding=1),
            nn.SiLU(),
            nn.Conv1d(64, 32, 3, padding=1),
        )
        self.out_conv = nn.Conv1d(32, n_channels, 3, padding=1)
        self.time_dim = time_dim

    def _time_embed(self, t: torch.Tensor) -> torch.Tensor:
        half = self.time_dim // 2
        freqs = torch.exp(
            -math.log(10000) * torch.arange(half, device=t.device, dtype=torch.float32) / half
        )
        args = t.float().unsqueeze(1) * freqs.unsqueeze(0)
        emb = torch.cat([torch.sin(args), torch.cos(args)], dim=1)
        if emb.size(1) < self.time_dim:
            emb = F.pad(emb, (0, self.time_dim - emb.size(1)))
        return self.time_mlp(emb)

    def forward(self, x: torch.Tensor, t: torch.Tensor) -> torch.Tensor:
        if x.dim() == 4:
            x = x.squeeze(1)
        te = self._time_embed(t).unsqueeze(-1)
        h = self.in_conv(x) + te[:, :32]
        h = self.mid(h)
        return self.out_conv(h)


class EegDiffusionModel(nn.Module):
    def __init__(self, n_channels: int, n_times: int, n_steps: int = 50):
        super().__init__()
        self.n_steps = n_steps
        self.denoiser = DiffusionDenoiser(n_channels, n_times)
        betas = torch.linspace(1e-4, 0.02, n_steps)
        self.register_buffer("betas", betas)
        self.register_buffer("alphas", 1.0 - betas)
        self.register_buffer("alpha_bar", torch.cumprod(self.alphas, dim=0))

    def sample_timesteps(self, batch: int, device: torch.device) -> torch.Tensor:
        return torch.randint(0, self.n_steps, (batch,), device=device)

    def forward(self, x0: torch.Tensor, y: torch.Tensor | None = None) -> torch.Tensor:
        del y
        b = x0.size(0)
        t = self.sample_timesteps(b, x0.device)
        noise = torch.randn_like(x0)
        ab = self.alpha_bar[t].view(-1, 1, 1)
        xt = torch.sqrt(ab) * x0 + torch.sqrt(1.0 - ab) * noise
        pred = self.denoiser(xt, t)
        return F.mse_loss(pred, noise)

    @torch.no_grad()
    def generate(self, n_samples: int, n_channels: int, n_times: int, device: torch.device) -> torch.Tensor:
        x = torch.randn(n_samples, n_channels, n_times, device=device)
        for i in reversed(range(self.n_steps)):
            t = torch.full((n_samples,), i, device=device, dtype=torch.long)
            pred = self.denoiser(x, t)
            beta = self.betas[i]
            alpha = self.alphas[i]
            ab = self.alpha_bar[i]
            if i > 0:
                z = torch.randn_like(x)
            else:
                z = torch.zeros_like(x)
            x = (1.0 / torch.sqrt(alpha)) * (x - (beta / torch.sqrt(1.0 - ab)) * pred) + torch.sqrt(beta) * z
        return x


def build_generator(spec: dict) -> nn.Module:
    n_ch = int(spec["n_channels"])
    n_t = int(spec["n_times"])
    z_dim = int(spec.get("latent_dim", 64))
    n_classes = int(spec.get("n_classes", 2))
    cond = bool(spec.get("conditioning", False))
    backbone = str(spec.get("backbone", "cnn")).lower()
    if backbone == "lstm":
        return GeneratorLstm(n_ch, n_t, z_dim, n_classes, cond)
    return GeneratorCnn1d(n_ch, n_t, z_dim, n_classes, cond)


def build_discriminator(spec: dict) -> nn.Module:
    return DiscriminatorCnn1d(int(spec["n_channels"]), int(spec["n_times"]))


def build_generative_models(spec: dict) -> tuple[nn.Module, nn.Module | None]:
    algo = str(spec.get("algorithm", "wgan_gp")).lower()
    if algo == "diffusion":
        dm = EegDiffusionModel(int(spec["n_channels"]), int(spec["n_times"]))
        return dm, None
    gen = build_generator(spec)
    disc = build_discriminator(spec)
    return gen, disc


def gradient_penalty(disc: nn.Module, real: torch.Tensor, fake: torch.Tensor, device: torch.device) -> torch.Tensor:
    b = real.size(0)
    eps = torch.rand(b, 1, 1, device=device)
    interp = eps * real + (1.0 - eps) * fake
    interp.requires_grad_(True)
    scores = disc(interp)
    grads = torch.autograd.grad(
        outputs=scores,
        inputs=interp,
        grad_outputs=torch.ones_like(scores),
        create_graph=True,
        retain_graph=True,
        only_inputs=True,
    )[0]
    grads = grads.view(b, -1)
    return ((grads.norm(2, dim=1) - 1.0) ** 2).mean()


def sample_generator(
    gen: nn.Module,
    n_samples: int,
    spec: dict,
    device: torch.device,
    labels: np.ndarray | None = None,
) -> np.ndarray:
    gen.eval()
    z_dim = int(spec.get("latent_dim", 64))
    z = torch.randn(n_samples, z_dim, device=device)
    y = None
    if labels is not None and bool(spec.get("conditioning", False)):
        y = torch.tensor(labels[:n_samples], dtype=torch.long, device=device)
    with torch.no_grad():
        if isinstance(gen, EegDiffusionModel):
            out = gen.generate(n_samples, int(spec["n_channels"]), int(spec["n_times"]), device)
        else:
            out = gen(z, y)
    return out.cpu().numpy().astype(np.float32)
