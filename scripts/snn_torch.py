#!/usr/bin/env python3
"""Spiking neural network (LIF / Izhikevich) with surrogate-gradient training for BUILDER."""
from __future__ import annotations

import math
from typing import Literal

import torch
import torch.nn as nn
import torch.nn.functional as F

Dynamics = Literal["lif", "izhikevich"]


def pick_device() -> torch.device:
    if torch.cuda.is_available():
        return torch.device("cuda")
    if hasattr(torch.backends, "mps") and torch.backends.mps.is_available():
        return torch.device("mps")
    return torch.device("cpu")


class SurrogateSpike(torch.autograd.Function):
    """Fast-sigmoid surrogate gradient (training); hard spikes at inference."""

    @staticmethod
    def forward(ctx, membrane: torch.Tensor, threshold: float = 1.0):
        ctx.save_for_backward(membrane)
        ctx.threshold = float(threshold)
        return (membrane >= threshold).to(membrane.dtype)

    @staticmethod
    def backward(ctx, grad_output: torch.Tensor):
        (membrane,) = ctx.saved_tensors
        thr = ctx.threshold
        x = membrane - thr
        grad = grad_output * (1.0 / (1.0 + (math.pi * x).pow(2)))
        return grad, None


def spike_fn(membrane: torch.Tensor, threshold: float = 1.0) -> torch.Tensor:
    if membrane.requires_grad:
        return SurrogateSpike.apply(membrane, threshold)
    return (membrane >= threshold).to(membrane.dtype)


class LIFCell(nn.Module):
    def __init__(self, beta: float, threshold: float = 1.0, soft_reset: bool = False):
        super().__init__()
        self.beta = float(beta)
        self.threshold = float(threshold)
        self.soft_reset = bool(soft_reset)

    def forward(self, input_current: torch.Tensor, state: torch.Tensor) -> tuple[torch.Tensor, torch.Tensor]:
        mem = self.beta * state + input_current
        spk = spike_fn(mem, self.threshold)
        if self.soft_reset:
            mem = mem - spk * self.threshold
        else:
            mem = mem * (1.0 - spk)
        return spk, mem


class IzhikevichCell(nn.Module):
    """Simplified Izhikevich dynamics (burst-capable regime)."""

    def __init__(self, a: float = 0.02, b: float = 0.2, c: float = -65.0, d: float = 8.0,
                 threshold: float = 30.0, soft_reset: bool = False):
        super().__init__()
        self.a, self.b, self.c, self.d = a, b, c, d
        self.threshold = threshold
        self.soft_reset = soft_reset
        self.scale = 0.05

    def forward(self, input_current: torch.Tensor, v: torch.Tensor, u: torch.Tensor):
        inp = input_current * 80.0
        v = v + self.scale * (0.04 * v * v + 5.0 * v + 140.0 - u + inp)
        u = u + self.scale * (self.a * (self.b * v - u))
        spk = spike_fn(v, self.threshold)
        if self.soft_reset:
            v = v - spk * self.threshold
        else:
            v = torch.where(spk > 0, torch.full_like(v, self.c), v)
            u = u + spk * self.d
        return spk, v, u


class EegSnn(nn.Module):
    """
    Input: spikes (batch, time, channels) or (batch, channels, time) — normalized to (B, T, C).
    """

    def __init__(
        self,
        n_channels: int,
        n_time: int,
        n_classes: int,
        n_hidden: int = 64,
        dynamics: Dynamics = "lif",
        tau_ms: float = 10.0,
        time_step_ms: float = 1.0,
        soft_reset: bool = False,
        threshold: float = 1.0,
    ):
        super().__init__()
        self.n_channels = int(n_channels)
        self.n_time = int(n_time)
        self.n_classes = int(n_classes)
        self.dynamics = str(dynamics).lower()
        beta = math.exp(-float(time_step_ms) / max(float(tau_ms), 0.1))
        self.hidden = int(n_hidden)
        self.fc_in = nn.Linear(n_channels, n_hidden, bias=False)
        if self.dynamics == "izhikevich":
            self.cell = IzhikevichCell(soft_reset=soft_reset, threshold=threshold)
            self.register_buffer("v0", torch.tensor(-65.0))
            self.register_buffer("u0", torch.tensor(-14.0))
        else:
            self.cell = LIFCell(beta=beta, threshold=threshold, soft_reset=soft_reset)
        self.fc_out = nn.Linear(n_hidden, n_classes)

    def _step_cell(self, x_t: torch.Tensor, state):
        cur = self.fc_in(x_t)
        if self.dynamics == "izhikevich":
            v, u = state
            spk, v, u = self.cell(cur, v, u)
            return spk, (v, u)
        spk, mem = self.cell(cur, state)
        return spk, mem

    def forward(self, x: torch.Tensor, return_trace: bool = False):
        if x.dim() == 4:
            x = x.squeeze(1)
        if x.shape[1] == self.n_channels and x.shape[2] != self.n_channels:
            x = x.transpose(1, 2)
        b, t_steps, _ = x.shape
        if self.dynamics == "izhikevich":
            state = (
                torch.full((b, self.hidden), float(self.v0), device=x.device, dtype=x.dtype),
                torch.full((b, self.hidden), float(self.u0), device=x.device, dtype=x.dtype),
            )
        else:
            state = torch.zeros(b, self.hidden, device=x.device, dtype=x.dtype)

        spikes_h: list[torch.Tensor] = []
        mem_h: list[torch.Tensor] = []
        out_acc = torch.zeros(b, self.n_classes, device=x.device, dtype=x.dtype)

        for ti in range(t_steps):
            spk, state = self._step_cell(x[:, ti, :], state)
            spikes_h.append(spk)
            if self.dynamics == "izhikevich":
                mem_h.append(state[0])
            else:
                mem_h.append(state)
            out_acc = out_acc + self.fc_out(spk)

        logits = out_acc / max(t_steps, 1)
        if not return_trace:
            return logits
        trace = {
            "hidden_spikes": torch.stack(spikes_h, dim=1),
            "hidden_membrane": torch.stack(mem_h, dim=1),
            "input_spikes": x,
        }
        return logits, trace


def build_snn(
    n_channels: int,
    n_time: int,
    n_classes: int,
    n_hidden: int = 64,
    dynamics: str = "lif",
    tau_ms: float = 10.0,
    time_step_ms: float = 1.0,
    soft_reset: bool = False,
    threshold: float = 1.0,
) -> EegSnn:
    return EegSnn(
        n_channels,
        n_time,
        n_classes,
        n_hidden=n_hidden,
        dynamics=dynamics,
        tau_ms=tau_ms,
        time_step_ms=time_step_ms,
        soft_reset=soft_reset,
        threshold=threshold,
    )
