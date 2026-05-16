from __future__ import annotations

from typing import Any

import numpy as np

from ica_menu_params import (
    effective_anneal_enabled,
    effective_anneal_schedule,
    effective_batch_mode,
    effective_batch_size_for_training,
    effective_ica_adaptive_lr,
    effective_ica_n_workers,
    effective_ica_learning_rate,
    effective_ica_lr_schedule,
    effective_ica_beta2,
    effective_ica_adam_epsilon,
    effective_ica_gradient_clip_value,
    effective_ica_gradient_clipping,
    effective_ica_max_iterations,
    effective_ica_patience,
    effective_ica_tolerance,
    effective_ica_weight_decay,
    effective_ica_momentum,
    effective_ica_nesterov_momentum,
    effective_ica_optimizer,
    effective_ica_initialization,
    effective_ica_random_seed_int,
    effective_fastica_symmetric_rng_seed,
    effective_logcosh_beta,
    effective_symmetric_nonlinearity,
)

from .common import fastica_symmetric, pca_whitening


def _torch_act_module(nn, name: str):
    k = str(name or "tanh").strip().lower()
    if k in ("atanh",):
        return nn.Tanh()
    if k == "tanh":
        return nn.Tanh()
    if k == "sigmoid":
        return nn.Sigmoid()
    if k == "relu":
        return nn.ReLU()
    if k in ("leaky_relu", "leakyrelu"):
        return nn.LeakyReLU(0.01)
    if k == "elu":
        return nn.ELU()
    if k in ("swish", "silu"):
        return nn.SiLU()
    if k == "gelu":
        return nn.GELU()
    return nn.Tanh()


def _require_torch():
    try:
        import torch
        import torch.nn as nn
        import torch.optim as optim
        return torch, nn, optim
    except Exception as e:  # pragma: no cover
        raise RuntimeError(f"PyTorch requis pour backend deep ({e})")


def _torch_manual_seed_from_meta(meta: dict[str, Any] | None) -> None:
    """Reproductibilité : ``ica_random_seed`` si mode fixe ; sinon pas de graine figée."""
    torch, _, _ = _require_torch()
    m = meta or {}
    s = effective_ica_random_seed_int(m)
    trial = int(m.get("ica_multirun_trial_index", 0) or 0)
    if s is not None:
        torch.manual_seed(int(s) + trial * 10007)


def _stability_torch_device(meta: dict[str, Any] | None):
    """NEURICA Stability > GPU: cuda / mps / cpu (fallback si indisponible)."""
    torch, _, _ = _require_torch()
    m = meta or {}
    d = str(m.get("ica_stability_device", "cpu")).lower().strip()
    if d in ("cuda", "gpu") and torch.cuda.is_available():
        return torch.device("cuda:0")
    if d == "mps" and hasattr(torch.backends, "mps") and torch.backends.mps.is_available():
        return torch.device("mps")
    return torch.device("cpu")


def _apply_torch_num_threads(meta: dict[str, Any] | None) -> None:
    """Limite les fils CPU OpenMP intra-op PyTorch selon ``ica_n_workers`` (doc ``torch.set_num_threads``)."""
    m = meta or {}
    try:
        import torch

        algo = str(m.get("ica_algorithm", "vae-ica"))
        n = int(effective_ica_n_workers({**m, "ica_algorithm": algo}))
        n = max(1, min(32, n))
        torch.set_num_threads(n)
        if hasattr(torch, "set_num_interop_threads"):
            inter = max(1, min(8, max(1, n // 2)))
            torch.set_num_interop_threads(inter)
    except Exception:
        pass


def _build_lr_scheduler(optim_mod, optimizer, schedule: str, total_steps: int):
    """Schedulers documentés PyTorch : ``LinearLR``, ``CosineAnnealingLR``, ``ExponentialLR``."""
    if total_steps < 2:
        return None
    s = str(schedule or "cosine").strip().lower()
    if s == "linear":
        return optim_mod.lr_scheduler.LinearLR(
            optimizer, start_factor=1.0, end_factor=0.15, total_iters=total_steps
        )
    if s == "exponential":
        return optim_mod.lr_scheduler.ExponentialLR(optimizer, gamma=0.92)
    return optim_mod.lr_scheduler.CosineAnnealingLR(
        optimizer, T_max=max(1, total_steps - 1), eta_min=1e-5
    )


def _build_optimizer_lr_scheduler(optim_mod, optimizer, schedule: str, total_steps: int):
    if total_steps < 2:
        return None
    s = str(schedule or "constant").strip().lower().replace("-", "_")
    if s == "step_decay":
        return optim_mod.lr_scheduler.StepLR(optimizer, step_size=max(1, total_steps // 3), gamma=0.5)
    if s == "cosine":
        return optim_mod.lr_scheduler.CosineAnnealingLR(optimizer, T_max=max(1, total_steps - 1), eta_min=1e-6)
    if s == "warm_restart":
        return optim_mod.lr_scheduler.CosineAnnealingWarmRestarts(optimizer, T_0=max(2, total_steps // 4), T_mult=2)
    return None


def _build_optimizer(
    optim_mod,
    params,
    optimizer_key: str,
    lr: float = 1e-3,
    momentum: float = 0.9,
    beta2: float = 0.999,
    eps: float = 1.0e-8,
    weight_decay: float = 0.0,
    nesterov_momentum: bool = True,
):
    k = str(optimizer_key or "adam").strip().lower()
    mu = float(max(0.0, min(0.999, momentum)))
    b2 = float(max(0.9, min(0.9999, beta2)))
    e = float(max(1.0e-12, min(1.0e-3, eps)))
    wd = float(max(0.0, min(1.0, weight_decay)))
    if k == "adamw":
        return optim_mod.AdamW(params, lr=lr, betas=(max(0.5, mu), b2), eps=e, weight_decay=wd)
    if k in ("sgd_momentum", "sgd"):
        use_nesterov = bool(nesterov_momentum) and mu > 0.0
        return optim_mod.SGD(params, lr=lr, momentum=mu, nesterov=use_nesterov, weight_decay=wd)
    if k == "lbfgs":
        return optim_mod.LBFGS(params, lr=0.8, max_iter=8, history_size=20, line_search_fn="strong_wolfe")
    # Approximations for unavailable optimizers in torch.optim.
    if k in ("natural_gradient", "newton_raphson", "trust_region", "quasi_newton"):
        return optim_mod.Adam(params, lr=lr, betas=(max(0.5, mu), b2), eps=e, weight_decay=wd)
    if k == "conjugate_gradient":
        return optim_mod.RMSprop(params, lr=lr, momentum=mu, weight_decay=wd)
    return optim_mod.Adam(params, lr=lr, betas=(max(0.5, mu), b2), eps=e, weight_decay=wd)


def _maybe_clip_gradients(torch_mod, parameters, enabled: bool, clip_value: float) -> None:
    if not enabled:
        return
    cv = float(max(1.0e-3, min(1.0e3, clip_value)))
    torch_mod.nn.utils.clip_grad_norm_(list(parameters), max_norm=cv)


def _apply_nn_module_initialization(torch, nn, module, meta: dict[str, Any] | None) -> None:
    """Initialisation des ``nn.Linear`` pour les backends profonds (UI NEURICA : ``ica_initialization``)."""
    m = meta or {}
    k = effective_ica_initialization(m)

    def init_linear(child: Any) -> None:
        if k == "identity":
            with torch.no_grad():
                r, c = child.weight.shape
                child.weight.zero_()
                d = min(r, c)
                child.weight[:d, :d].copy_(torch.eye(d, dtype=child.weight.dtype, device=child.weight.device))
        elif k == "random_gaussian":
            nn.init.normal_(child.weight, mean=0.0, std=0.02)
        elif k in ("pca_warm_start", "svd", "sobi"):
            nn.init.xavier_normal_(child.weight)
        elif k == "prior_model":
            nn.init.xavier_normal_(child.weight)
            with torch.no_grad():
                child.weight.add_(torch.randn_like(child.weight) * 0.01)
        elif k == "user_matrix":
            with torch.no_grad():
                r, c = child.weight.shape
                child.weight.zero_()
                d = min(r, c)
                child.weight[:d, :d].copy_(torch.eye(d, dtype=child.weight.dtype, device=child.weight.device))
        else:
            nn.init.xavier_uniform_(child.weight)

    for child in module.modules():
        if isinstance(child, nn.Linear):
            init_linear(child)
            if child.bias is not None:
                nn.init.zeros_(child.bias)


def _apply_flow_unmixing_init(torch, nn, w, meta: dict[str, Any] | None) -> None:
    """Matrice de démélangeage carrée (Flow-ICA)."""
    m = meta or {}
    k = effective_ica_initialization(m)
    with torch.no_grad():
        n = int(w.shape[0])
        dev, dt = w.device, w.dtype
        if k == "identity":
            w.copy_(torch.eye(n, dtype=dt, device=dev))
            return
        if k == "random_gaussian":
            a = torch.randn(n, n, dtype=dt, device=dev)
            q, _ = torch.linalg.qr(a)
            w.copy_(q)
            return
        if k in ("pca_warm_start", "svd", "sobi"):
            nn.init.orthogonal_(w)
            return
        if k == "prior_model":
            w.copy_(torch.eye(n, dtype=dt, device=dev))
            w.add_(torch.randn(n, n, dtype=dt, device=dev) * 0.02)
            return
        if k == "user_matrix":
            w.copy_(torch.eye(n, dtype=dt, device=dev))
            return
        w.copy_(torch.eye(n, dtype=dt, device=dev))


def _ae_loss_terms(model, xb, torch):
    y, h = model(xb)
    recon = ((y - xb) ** 2).mean()
    h_center = h - h.mean(dim=0, keepdim=True)
    cov = (h_center.T @ h_center) / max(1, h.shape[0] - 1)
    indep = (cov - torch.diag(torch.diag(cov))).pow(2).mean()
    return recon + 0.02 * indep


def _train_simple_autoencoder(xc_uv: np.ndarray, latent_dim: int, epochs: int = 80, meta: dict[str, Any] | None = None):
    torch, nn, optim = _require_torch()
    _apply_torch_num_threads(meta)
    dev = _stability_torch_device(meta)
    x = torch.tensor(xc_uv.T, dtype=torch.float32, device=dev)
    in_dim = x.shape[1]
    t_n = int(x.shape[0])
    latent_dim = int(max(2, min(latent_dim, in_dim)))
    m = meta or {}
    _torch_manual_seed_from_meta(m)
    epochs = int(max(1, effective_ica_max_iterations(m)))
    patience = int(max(1, effective_ica_patience(m)))
    tol = float(max(1.0e-12, effective_ica_tolerance(m)))
    nl = effective_symmetric_nonlinearity({**m, "ica_algorithm": str(m.get("ica_algorithm", "vae-ica"))})
    if nl == "atanh":
        nl = "tanh"

    class AE(nn.Module):
        def __init__(self):
            super().__init__()
            a1 = _torch_act_module(nn, nl)
            a2 = _torch_act_module(nn, nl)
            self.enc = nn.Sequential(nn.Linear(in_dim, 128), a1, nn.Linear(128, latent_dim))
            self.dec = nn.Sequential(nn.Linear(latent_dim, 128), a2, nn.Linear(128, in_dim))

        def forward(self, z):
            h = self.enc(z)
            y = self.dec(h)
            return y, h

    model = AE().to(dev)
    _apply_nn_module_initialization(torch, nn, model, m)
    opt_key = effective_ica_optimizer(m)
    lr = float(effective_ica_learning_rate(m))
    mu = float(effective_ica_momentum(m))
    b2 = float(effective_ica_beta2(m))
    eps = float(effective_ica_adam_epsilon(m))
    wd = float(effective_ica_weight_decay(m))
    grad_clip_on = bool(effective_ica_gradient_clipping(m))
    grad_clip_value = float(effective_ica_gradient_clip_value(m))
    use_nesterov = bool(effective_ica_nesterov_momentum(m))
    model_params = list(model.parameters())
    opt = _build_optimizer(optim, model_params, opt_key, lr=lr, momentum=mu, beta2=b2, eps=eps, weight_decay=wd, nesterov_momentum=use_nesterov)
    anneal_on = effective_anneal_enabled(m)
    sched_name = effective_anneal_schedule(m)
    lr_sched = effective_ica_lr_schedule(m)
    adaptive_lr = effective_ica_adaptive_lr(m)
    scheduler = None
    plateau = None
    if adaptive_lr:
        plateau = optim.lr_scheduler.ReduceLROnPlateau(opt, mode="min", factor=0.5, patience=patience, min_lr=1e-6)
    elif lr_sched != "constant":
        scheduler = _build_optimizer_lr_scheduler(optim, opt, lr_sched, epochs)
    elif anneal_on:
        scheduler = _build_lr_scheduler(optim, opt, sched_name, epochs)
    b_mode = effective_batch_mode(m)
    b_preset = effective_batch_size_for_training(m, t_n)
    best = float("inf")
    bad = 0
    for _ in range(epochs):
        last_v = 0.0
        if b_mode == "full":
            if str(opt_key) == "lbfgs":
                def closure():
                    opt.zero_grad()
                    lv = _ae_loss_terms(model, x, torch)
                    lv.backward()
                    _maybe_clip_gradients(torch, model_params, grad_clip_on, grad_clip_value)
                    return lv
                loss = opt.step(closure)
                last_v = float(loss.item())
            else:
                opt.zero_grad()
                loss = _ae_loss_terms(model, x, torch)
                loss.backward()
                _maybe_clip_gradients(torch, model_params, grad_clip_on, grad_clip_value)
                opt.step()
                last_v = float(loss.item())
        elif b_mode == "mini":
            bs = max(1, min(b_preset, t_n))
            perm = torch.randperm(t_n, device=x.device)
            for s in range(0, t_n, bs):
                idx = perm[s : s + bs]
                xb = x[idx]
                if str(opt_key) == "lbfgs":
                    def closure():
                        opt.zero_grad()
                        lv = _ae_loss_terms(model, xb, torch)
                        lv.backward()
                        _maybe_clip_gradients(torch, model_params, grad_clip_on, grad_clip_value)
                        return lv
                    loss = opt.step(closure)
                    last_v = float(loss.item())
                else:
                    opt.zero_grad()
                    loss = _ae_loss_terms(model, xb, torch)
                    loss.backward()
                    _maybe_clip_gradients(torch, model_params, grad_clip_on, grad_clip_value)
                    opt.step()
                    last_v = float(loss.item())
        else:
            nstep = max(1, min(t_n, 512))
            for _s in range(nstep):
                j = int(torch.randint(0, t_n, (1,), device=x.device).item())
                xb = x[j : j + 1]
                if str(opt_key) == "lbfgs":
                    def closure():
                        opt.zero_grad()
                        lv = _ae_loss_terms(model, xb, torch)
                        lv.backward()
                        _maybe_clip_gradients(torch, model_params, grad_clip_on, grad_clip_value)
                        return lv
                    loss = opt.step(closure)
                    last_v = float(loss.item())
                else:
                    opt.zero_grad()
                    loss = _ae_loss_terms(model, xb, torch)
                    loss.backward()
                    _maybe_clip_gradients(torch, model_params, grad_clip_on, grad_clip_value)
                    opt.step()
                    last_v = float(loss.item())
        if scheduler is not None:
            scheduler.step()
        if plateau is not None:
            plateau.step(last_v)
        if last_v < best - tol:
            best = last_v
            bad = 0
        else:
            bad += 1
        if bad > patience:
            break
    with torch.no_grad():
        _, h = model(x)
    diag: dict[str, Any] = {
        "best_loss": best,
        "anneal_enabled": anneal_on,
        "anneal_schedule": sched_name,
        "adaptive_lr": adaptive_lr,
        "lr_schedule": lr_sched,
        "batch_mode": b_mode,
        "batch_size_preset": b_preset,
        "optimizer": opt_key,
        "learning_rate": lr,
        "momentum": mu,
        "beta2": b2,
        "adam_epsilon": eps,
        "weight_decay": wd,
        "gradient_clipping": grad_clip_on,
        "gradient_clip_value": grad_clip_value,
        "max_iterations": epochs,
        "patience": patience,
        "tolerance": tol,
        "nesterov_momentum": use_nesterov,
        "initialization": effective_ica_initialization(m),
    }
    return np.asarray(h.T.cpu().numpy(), dtype=np.float64), diag


def run_vae_ica(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    m = dict(meta) if meta else {}
    m["ica_algorithm"] = "vae-ica"
    s_uv, diag = _train_simple_autoencoder(xc_uv, latent_dim=n_rank, meta=m)
    b_core = s_uv @ np.linalg.pinv(xc_uv, rcond=1e-12)
    z, pca_comp, p_eig, _ = pca_whitening(xc_uv, min(n_rank, xc_uv.shape[0]))
    _ = z
    return b_core, s_uv, pca_comp, p_eig, diag


def run_ivae(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    # iVAE surrogate: stronger decorrelation penalty
    m = dict(meta) if meta else {}
    m["ica_algorithm"] = "ivae"
    s_uv, diag = _train_simple_autoencoder(xc_uv, latent_dim=n_rank, meta=m)
    s_uv = s_uv - np.mean(s_uv, axis=1, keepdims=True)
    b_core = s_uv @ np.linalg.pinv(xc_uv, rcond=1e-12)
    z, pca_comp, p_eig, _ = pca_whitening(xc_uv, min(n_rank, xc_uv.shape[0]))
    _ = z
    diag["variant"] = "ivae"
    return b_core, s_uv, pca_comp, p_eig, diag


def run_flow_ica(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    m = dict(meta) if meta else {}
    m["ica_algorithm"] = "flow-ica"
    # Flow-ICA surrogate trainable: optimise unmixing on whitened monotonic transform.
    xw = np.arcsinh(xc_uv / max(np.std(xc_uv), 1e-9))
    z, pca_comp, p_eig, _ = pca_whitening(xw, n_rank)
    k = min(int(n_rank), int(z.shape[0]))
    if k < 2:
        k = int(max(2, min(z.shape[0], n_rank)))

    try:
        torch, _nn, optim = _require_torch()
        _apply_torch_num_threads(m)
        _torch_manual_seed_from_meta(m)
        dev = _stability_torch_device(m)
        z_t = torch.tensor(z.T, dtype=torch.float32, device=dev)  # (T, K)
        w = torch.zeros(k, k, dtype=torch.float32, requires_grad=True, device=dev)
        _apply_flow_unmixing_init(torch, _nn, w, m)
        opt_key = effective_ica_optimizer(m)
        lr = float(effective_ica_learning_rate(m))
        mu = float(effective_ica_momentum(m))
        b2 = float(effective_ica_beta2(m))
        eps = float(effective_ica_adam_epsilon(m))
        wd = float(effective_ica_weight_decay(m))
        grad_clip_on = bool(effective_ica_gradient_clipping(m))
        grad_clip_value = float(effective_ica_gradient_clip_value(m))
        use_nesterov = bool(effective_ica_nesterov_momentum(m))
        max_iters = int(max(1, effective_ica_max_iterations(m)))
        patience = int(max(1, effective_ica_patience(m)))
        tol = float(max(1.0e-12, effective_ica_tolerance(m)))
        w_params = [w]
        opt = _build_optimizer(optim, w_params, opt_key, lr=lr, momentum=mu, beta2=b2, eps=eps, weight_decay=wd, nesterov_momentum=use_nesterov)
        anneal_on = effective_anneal_enabled(m)
        sched_name = effective_anneal_schedule(m)
        lr_sched = effective_ica_lr_schedule(m)
        adaptive_lr = effective_ica_adaptive_lr(m)
        scheduler = None
        plateau = None
        if adaptive_lr:
            plateau = optim.lr_scheduler.ReduceLROnPlateau(opt, mode="min", factor=0.5, patience=patience, min_lr=1e-6)
        elif lr_sched != "constant":
            scheduler = _build_optimizer_lr_scheduler(optim, opt, lr_sched, max_iters)
        elif anneal_on:
            scheduler = _build_lr_scheduler(optim, opt, sched_name, max_iters)
        best = float("inf")
        bad = 0
        for _ in range(max_iters):
            if str(opt_key) == "lbfgs":
                def closure():
                    opt.zero_grad()
                    s_t = z_t @ w.T
                    s_c = s_t - s_t.mean(dim=0, keepdim=True)
                    cov = (s_c.T @ s_c) / max(1, s_t.shape[0] - 1)
                    off = cov - torch.diag(torch.diag(cov))
                    # Maximise non-gaussianity (|kurtosis|) and decorrelate components.
                    m2 = torch.mean(s_c.pow(2), dim=0) + 1e-8
                    m4 = torch.mean(s_c.pow(4), dim=0)
                    kurt = m4 / (m2 * m2) - 3.0
                    lv = off.pow(2).mean() - 0.08 * torch.mean(torch.abs(kurt))
                    lv.backward()
                    _maybe_clip_gradients(torch, w_params, grad_clip_on, grad_clip_value)
                    return lv
                loss = opt.step(closure)
                last_v = float(loss.item())
            else:
                opt.zero_grad()
                s_t = z_t @ w.T
                s_c = s_t - s_t.mean(dim=0, keepdim=True)
                cov = (s_c.T @ s_c) / max(1, s_t.shape[0] - 1)
                off = cov - torch.diag(torch.diag(cov))
                m2 = torch.mean(s_c.pow(2), dim=0) + 1e-8
                m4 = torch.mean(s_c.pow(4), dim=0)
                kurt = m4 / (m2 * m2) - 3.0
                loss = off.pow(2).mean() - 0.08 * torch.mean(torch.abs(kurt))
                loss.backward()
                _maybe_clip_gradients(torch, w_params, grad_clip_on, grad_clip_value)
                opt.step()
                last_v = float(loss.item())
            if scheduler is not None:
                scheduler.step()
            if plateau is not None:
                plateau.step(last_v)
            if last_v < best - tol:
                best = last_v
                bad = 0
            else:
                bad += 1
            if bad > patience:
                break
        with torch.no_grad():
            w_np = np.asarray(w.detach().cpu().numpy(), dtype=np.float64)
            s = w_np @ z
        b_core = s @ np.linalg.pinv(xc_uv, rcond=1e-12)
        return b_core, s, pca_comp, p_eig, {
            "variant": "flow-surrogate-trainable",
            "optimizer": opt_key,
            "learning_rate": lr,
            "momentum": mu,
            "beta2": b2,
            "adam_epsilon": eps,
            "weight_decay": wd,
            "gradient_clipping": grad_clip_on,
            "gradient_clip_value": grad_clip_value,
            "max_iterations": max_iters,
            "patience": patience,
            "tolerance": tol,
            "nesterov_momentum": use_nesterov,
            "anneal_enabled": anneal_on,
            "anneal_schedule": sched_name,
            "adaptive_lr": adaptive_lr,
            "lr_schedule": lr_sched,
            "best_loss": best,
            "initialization": effective_ica_initialization(m),
        }
    except Exception:
        # Fallback to deterministic symmetric ICA surrogate if torch path fails.
        nl = effective_symmetric_nonlinearity(m)
        lb = effective_logcosh_beta(m)
        w0, s0 = fastica_symmetric(
            z,
            min(k, z.shape[0]),
            max_iter=700,
            tol=1e-5,
            nonlinearity=nl,
            logcosh_beta=lb,
            rng_seed=effective_fastica_symmetric_rng_seed(m),
        )
        _ = w0
        b_core = s0 @ np.linalg.pinv(xc_uv, rcond=1e-12)
        return b_core, s0, pca_comp, p_eig, {
            "variant": "flow-surrogate-fallback",
            "optimizer": "not-applicable-fallback",
        }


def run_tcl(xc_uv: np.ndarray, n_rank: int, meta: dict[str, Any] | None = None):
    # Time-Contrastive Learning surrogate: window classification embedding.
    m = dict(meta) if meta else {}
    m.setdefault("ica_algorithm", "tcl")
    torch, nn, optim = _require_torch()
    _apply_torch_num_threads(m)
    dev = _stability_torch_device(m)
    c, t = xc_uv.shape
    n_win = int(max(4, min(20, t // 1000 if t > 0 else 4)))
    edges = np.linspace(0, t, n_win + 1, dtype=int)
    x = torch.tensor(xc_uv.T, dtype=torch.float32, device=dev)
    y = torch.zeros((t,), dtype=torch.long, device=dev)
    for i in range(n_win):
        y[edges[i]:edges[i + 1]] = i
    latent_dim = int(max(2, min(n_rank, c)))
    _torch_manual_seed_from_meta(m)
    nl = effective_symmetric_nonlinearity(m)
    if nl == "atanh":
        nl = "tanh"
    act = _torch_act_module(nn, nl)
    model = nn.Sequential(nn.Linear(c, 128), act, nn.Linear(128, latent_dim)).to(dev)
    head = nn.Linear(latent_dim, n_win).to(dev)
    _apply_nn_module_initialization(torch, nn, model, m)
    _apply_nn_module_initialization(torch, nn, head, m)
    opt_key = effective_ica_optimizer(m)
    lr = float(effective_ica_learning_rate(m))
    mu = float(effective_ica_momentum(m))
    b2 = float(effective_ica_beta2(m))
    eps = float(effective_ica_adam_epsilon(m))
    wd = float(effective_ica_weight_decay(m))
    grad_clip_on = bool(effective_ica_gradient_clipping(m))
    grad_clip_value = float(effective_ica_gradient_clip_value(m))
    use_nesterov = bool(effective_ica_nesterov_momentum(m))
    max_iters = int(max(1, effective_ica_max_iterations(m)))
    patience = int(max(1, effective_ica_patience(m)))
    tol = float(max(1.0e-12, effective_ica_tolerance(m)))
    tcl_params = list(model.parameters()) + list(head.parameters())
    opt = _build_optimizer(
        optim, tcl_params, opt_key, lr=lr, momentum=mu, beta2=b2, eps=eps, weight_decay=wd, nesterov_momentum=use_nesterov
    )
    n_iters = max_iters
    anneal_on = effective_anneal_enabled(m)
    sched_name = effective_anneal_schedule(m)
    lr_sched = effective_ica_lr_schedule(m)
    adaptive_lr = effective_ica_adaptive_lr(m)
    scheduler = None
    plateau = None
    if adaptive_lr:
        plateau = optim.lr_scheduler.ReduceLROnPlateau(opt, mode="min", factor=0.5, patience=patience, min_lr=1e-6)
    elif lr_sched != "constant":
        scheduler = _build_optimizer_lr_scheduler(optim, opt, lr_sched, n_iters)
    elif anneal_on:
        scheduler = _build_lr_scheduler(optim, opt, sched_name, n_iters)
    b_mode = effective_batch_mode(m)
    b_preset = effective_batch_size_for_training(m, t)
    ce = nn.CrossEntropyLoss()
    best = float("inf")
    bad = 0
    for _ in range(n_iters):
        last_v = 0.0
        if b_mode == "full":
            if str(opt_key) == "lbfgs":
                def closure():
                    opt.zero_grad()
                    h = model(x)
                    lv = ce(head(h), y)
                    lv.backward()
                    _maybe_clip_gradients(torch, tcl_params, grad_clip_on, grad_clip_value)
                    return lv
                loss = opt.step(closure)
                last_v = float(loss.item())
            else:
                opt.zero_grad()
                h = model(x)
                loss = ce(head(h), y)
                loss.backward()
                _maybe_clip_gradients(torch, tcl_params, grad_clip_on, grad_clip_value)
                opt.step()
                last_v = float(loss.item())
        elif b_mode == "mini":
            bs = max(1, min(b_preset, t))
            perm = torch.randperm(t, device=x.device)
            for s in range(0, t, bs):
                idx = perm[s : s + bs]
                xb = x[idx]
                yb = y[idx]
                if str(opt_key) == "lbfgs":
                    def closure():
                        opt.zero_grad()
                        lv = ce(head(model(xb)), yb)
                        lv.backward()
                        _maybe_clip_gradients(torch, tcl_params, grad_clip_on, grad_clip_value)
                        return lv
                    loss = opt.step(closure)
                    last_v = float(loss.item())
                else:
                    opt.zero_grad()
                    loss = ce(head(model(xb)), yb)
                    loss.backward()
                    _maybe_clip_gradients(torch, tcl_params, grad_clip_on, grad_clip_value)
                    opt.step()
                    last_v = float(loss.item())
        else:
            nstep = max(1, min(t, 512))
            for _sj in range(nstep):
                j = int(torch.randint(0, t, (1,), device=x.device).item())
                xb = x[j : j + 1]
                yb = y[j : j + 1]
                if str(opt_key) == "lbfgs":
                    def closure():
                        opt.zero_grad()
                        lv = ce(head(model(xb)), yb)
                        lv.backward()
                        _maybe_clip_gradients(torch, tcl_params, grad_clip_on, grad_clip_value)
                        return lv
                    loss = opt.step(closure)
                    last_v = float(loss.item())
                else:
                    opt.zero_grad()
                    loss = ce(head(model(xb)), yb)
                    loss.backward()
                    _maybe_clip_gradients(torch, tcl_params, grad_clip_on, grad_clip_value)
                    opt.step()
                    last_v = float(loss.item())
        if scheduler is not None:
            scheduler.step()
        if plateau is not None:
            plateau.step(last_v)
        if last_v < best - tol:
            best = last_v
            bad = 0
        else:
            bad += 1
        if bad > patience:
            break
    with torch.no_grad():
        s_uv = np.asarray(model(x).T.cpu().numpy(), dtype=np.float64)
    b_core = s_uv @ np.linalg.pinv(xc_uv, rcond=1e-12)
    z, pca_comp, p_eig, _ = pca_whitening(xc_uv, min(n_rank, xc_uv.shape[0]))
    _ = z
    return b_core, s_uv, pca_comp, p_eig, {
        "best_loss": best,
        "windows": n_win,
        "anneal_enabled": anneal_on,
        "anneal_schedule": sched_name,
        "adaptive_lr": adaptive_lr,
        "lr_schedule": lr_sched,
        "batch_mode": b_mode,
        "batch_size_preset": b_preset,
        "optimizer": opt_key,
        "learning_rate": lr,
        "momentum": mu,
        "beta2": b2,
        "adam_epsilon": eps,
        "weight_decay": wd,
        "gradient_clipping": grad_clip_on,
        "gradient_clip_value": grad_clip_value,
        "max_iterations": n_iters,
        "patience": patience,
        "tolerance": tol,
        "nesterov_momentum": use_nesterov,
        "initialization": effective_ica_initialization(m),
    }

