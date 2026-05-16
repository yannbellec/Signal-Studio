"""
Paramètres Kestrel alignés sur la doc publique (MNE ICA ``fit_params``, sklearn FastICA,
backends internes ``fastica_symmetric``).

Garder les matrices **contraste**, **non-linéarité**, **β (logcosh)** et **annealisation** synchrones avec
``KestrelWindow.cpp`` (``icaAlgorithmUiParamSupport``).

Sklearn expose ``alpha`` dans ``fit_params['fun_args']`` pour ``fun='logcosh'`` ; meta : ``ica_logcosh_beta``.
Annealisation : LR schedulers PyTorch (``LinearLR``, ``CosineAnnealingLR``, ``ExponentialLR``) ; meta :
``ica_anneal_enabled``, ``ica_anneal_schedule``.
Batch mode : ``full`` / ``mini`` / ``stochastic`` + ``ica_batch_size`` (préréglage pour **mini-batch**).
Parallélisation : ``ica_n_workers`` (MNE ``ICA(n_jobs=…)`` si supporté, cohortes Group ICA, fils CPU PyTorch).
"""
from __future__ import annotations

import math

ICA_NL_MENU_KEYS: tuple[str, ...] = (
    "tanh",
    "sigmoid",
    "atanh",
    "relu",
    "leaky_relu",
    "elu",
    "swish",
    "gelu",
)

ICA_CONTRAST_MENU_KEYS: tuple[str, ...] = (
    "logcosh",
    "exp",
    "cube",
    "pow3",
    "skew",
    "gauss",
    "user-defined",
)

ICA_LOGCOSH_BETA_PRESETS: tuple[float, ...] = (
    0.1,
    0.25,
    0.5,
    0.75,
    1.0,
    1.25,
    1.5,
    2.0,
)


def normalize_ica_algorithm_key(raw: str) -> str:
    return str(raw or "").strip().lower().replace("_", "-")


def normalize_nl_menu_key(raw: str) -> str:
    s = str(raw or "").strip().lower().replace(" ", "_").replace("-", "_")
    if s in ("leakyrelu",):
        return "leaky_relu"
    if s in ICA_NL_MENU_KEYS:
        return s
    return "tanh"


def nl_option_mask(algorithm_key: str) -> list[bool]:
    """
    Non-linéarités pour ``fastica_symmetric`` / PyTorch surrogate.
    MNE FastICA sklearn : menu **contraste** séparé → NL grisée (éviter conflit ``fun``).
    """
    k = normalize_ica_algorithm_key(algorithm_key)
    if k == "fastica":
        return [False] * len(ICA_NL_MENU_KEYS)
    if k in (
        "rica",
        "sica",
        "kica",
        "tica",
        "slowica",
        "robustica",
        "robust-ica",
        "complex-ica",
        "complexica",
        "cica",
        "group-ica",
        "groupica",
        "gica",
    ):
        return [True] * len(ICA_NL_MENU_KEYS)
    if k in ("vae-ica", "vaeica", "ivae", "flow-ica", "flowica", "tcl"):
        # PyTorch : pas d'``atanh`` natif simple dans ``nn`` pour ce surrogate.
        return [True, True, False, True, True, True, True, True]
    return [False] * len(ICA_NL_MENU_KEYS)


def ica_ui_supports_nl_panel(algorithm_key: str) -> bool:
    return any(nl_option_mask(algorithm_key))


def ica_ui_supports_logcosh_beta_algorithm(algorithm_key: str) -> bool:
    """Algorithmes pour lesquels l’onglet β (logcosh) est affiché (peut être grisé selon contraste / NL)."""
    k = normalize_ica_algorithm_key(algorithm_key)
    if k == "fastica":
        return True
    if k in (
        "rica",
        "sica",
        "kica",
        "tica",
        "slowica",
        "robustica",
        "robust-ica",
        "complex-ica",
        "complexica",
        "cica",
        "group-ica",
        "groupica",
        "gica",
        "flow-ica",
        "flowica",
    ):
        return True
    return False


def normalize_logcosh_beta_value(raw: object) -> float:
    """Valeur positive ; si hors grilles, alignement sur le préréglage le plus proche."""
    try:
        v = float(raw)
    except (TypeError, ValueError):
        return 1.0
    if not math.isfinite(v) or v <= 0.0:
        return 1.0
    presets = ICA_LOGCOSH_BETA_PRESETS
    best = float(presets[4])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - float(p))
        if d < best_d:
            best_d = d
            best = float(p)
    return best


def normalize_contrast_fun_key(raw: str) -> str:
    s = str(raw or "").strip().lower().replace("_", "-")
    if s == "pow-3":
        return "pow3"
    if s in ICA_CONTRAST_MENU_KEYS:
        return s
    return "logcosh"


def ica_ui_supports_deflation(key: str) -> bool:
    k = normalize_ica_algorithm_key(key)
    return k == "fastica"


def ica_ui_supports_extended_subgaussian(key: str) -> bool:
    k = normalize_ica_algorithm_key(key)
    return k in (
        "fastica",
        "infomax",
        "extended-infomax",
        "extendedinfomax",
        "picard",
        "picard-o",
        "picard-ortho",
        "picardortho",
    )


def contrast_option_mask(algorithm_key: str) -> list[bool]:
    """
    Une entrée par ``ICA_CONTRAST_MENU_KEYS`` : True si branchable pour cet algo.

    - **sklearn FastICA** (MNE ``method='fastica'``) : ``fun`` ∈
      ``logcosh``, ``exp``, ``cube`` (+ ``pow3`` → ``cube``). Pas ``skew`` /
      ``gauss`` / callable sans code utilisateur.
    - **Backends symétriques** (``fastica_symmetric`` : tanh / cube / gauss) :
      ``logcosh`` / ``exp`` → ``tanh`` (approx courante), ``cube`` / ``pow3``,
      ``gauss``. ``skew`` / ``user-defined`` : non branchés ici.
    - **Infomax / Picard / SOBI / JADE / deep / AMICA** : pas d’équivalent
      ``fun`` documenté pour ce menu → tout False.
    """
    k = normalize_ica_algorithm_key(algorithm_key)
    if k == "fastica":
        return [True, True, True, True, False, False, False]
    if k in (
        "rica",
        "sica",
        "kica",
        "tica",
        "slowica",
        "robustica",
        "robust-ica",
        "complex-ica",
        "complexica",
        "cica",
        "group-ica",
        "groupica",
        "gica",
    ):
        return [True, True, True, True, False, True, False]
    return [False] * len(ICA_CONTRAST_MENU_KEYS)


def ica_ui_supports_contrast_panel(algorithm_key: str) -> bool:
    return any(contrast_option_mask(algorithm_key))


def effective_contrast_fun_for_meta(meta: dict) -> str:
    """Clé menu normalisée ; si l’option n’est pas supportée pour l’algo, premier supporté."""
    algo = normalize_ica_algorithm_key(str(meta.get("ica_algorithm", "fastica")))
    raw = str(meta.get("ica_contrast_fun", "logcosh"))
    c = normalize_contrast_fun_key(raw)
    mask = contrast_option_mask(algo)
    keys = list(ICA_CONTRAST_MENU_KEYS)
    try:
        i = keys.index(c)
    except ValueError:
        i = 0
    if i < len(mask) and mask[i]:
        return c
    for j, ok in enumerate(mask):
        if ok:
            return keys[j]
    return "logcosh"


def sklearn_fun_for_fastica(meta: dict) -> str:
    """Valeurs ``fun`` acceptées par sklearn.decomposition.FastICA (hors callable)."""
    c = effective_contrast_fun_for_meta(meta)
    if c == "pow3":
        return "cube"
    if c in ("logcosh", "exp", "cube"):
        return c
    return "logcosh"


def symmetric_nonlinearity_from_contrast(meta: dict) -> str:
    """
    Mappe le choix menu vers ``nonlinearity`` de ``fastica_symmetric``
    (tanh | cube | gauss). ``logcosh`` / ``exp`` → ``tanh`` (approximation standard
    pour G’ non polynomiale).
    """
    c = effective_contrast_fun_for_meta(meta)
    if c in ("cube", "pow3"):
        return "cube"
    if c == "gauss":
        return "gauss"
    return "tanh"


def effective_symmetric_nonlinearity(meta: dict) -> str:
    """Menu Non-linéarité si supporté, sinon dérivé du menu Contraste (cube / gauss / tanh)."""
    algo = normalize_ica_algorithm_key(str(meta.get("ica_algorithm", "fastica")))
    raw = normalize_nl_menu_key(str(meta.get("ica_nonlinearity", "tanh")))
    mask = nl_option_mask(algo)
    keys = list(ICA_NL_MENU_KEYS)
    try:
        i = keys.index(raw)
    except ValueError:
        i = 0
    if i < len(mask) and mask[i]:
        return raw
    return symmetric_nonlinearity_from_contrast(meta)


def logcosh_beta_preset_applies_to_state(meta: dict) -> bool:
    """
    True si β modifie réellement le calcul : ``fun=logcosh`` (contraste) et, pour les backends
    symétriques hors sklearn, non-linéarité effective **tanh** (dérivée type logcosh échelle β).
    """
    if not ica_ui_supports_logcosh_beta_algorithm(str(meta.get("ica_algorithm", ""))):
        return False
    if effective_contrast_fun_for_meta(meta) != "logcosh":
        return False
    algo = normalize_ica_algorithm_key(str(meta.get("ica_algorithm", "fastica")))
    if algo == "fastica":
        return True
    return effective_symmetric_nonlinearity(meta) == "tanh"


def effective_logcosh_beta(meta: dict) -> float:
    """β utilisé par sklearn (``alpha``) ou par ``tanh(β·u)`` en FastICA symétrique ; sinon 1."""
    if not logcosh_beta_preset_applies_to_state(meta):
        return 1.0
    return normalize_logcosh_beta_value(meta.get("ica_logcosh_beta", 1.0))


ICA_ANNEAL_SCHEDULE_KEYS: tuple[str, ...] = ("linear", "cosine", "exponential")


def ica_ui_supports_anneal_panel(algorithm_key: str) -> bool:
    """Seuls les backends **deep** avec boucle Adam + PyTorch (surrogate VAE / TCL)."""
    k = normalize_ica_algorithm_key(algorithm_key)
    return k in ("vae-ica", "vaeica", "ivae", "tcl")


def normalize_anneal_schedule_key(raw: object) -> str:
    s = str(raw or "").strip().lower()
    if s in ICA_ANNEAL_SCHEDULE_KEYS:
        return s
    return "cosine"


def effective_anneal_enabled(meta: dict) -> bool:
    if not ica_ui_supports_anneal_panel(str(meta.get("ica_algorithm", ""))):
        return False
    v = meta.get("ica_anneal_enabled", False)
    if isinstance(v, str):
        return v.strip().lower() in ("1", "true", "on", "yes")
    return bool(v)


def effective_anneal_schedule(meta: dict) -> str:
    """Clé schedule pour PyTorch (ignorée si anneal désactivé)."""
    return normalize_anneal_schedule_key(meta.get("ica_anneal_schedule", "cosine"))


ICA_BATCH_MODE_KEYS: tuple[str, ...] = ("full", "mini", "stochastic")
ICA_BATCH_SIZE_PRESETS: tuple[int, ...] = (16, 32, 64, 128, 256, 512, 1024)


def ica_ui_supports_batch_panel(algorithm_key: str) -> bool:
    """Entraînement PyTorch par pas (même périmètre que l’annealisation)."""
    k = normalize_ica_algorithm_key(algorithm_key)
    return k in ("vae-ica", "vaeica", "ivae", "tcl")


def normalize_batch_mode_key(raw: object) -> str:
    s = str(raw or "").strip().lower().replace("-", "_")
    if s in ("fullbatch", "full_batch"):
        return "full"
    if s in ("minibatch", "mini_batch"):
        return "mini"
    if s == "stochastic":
        return "stochastic"
    if s in ICA_BATCH_MODE_KEYS:
        return s
    return "full"


def normalize_batch_size_preset(raw: object) -> int:
    try:
        v = int(float(raw))
    except (TypeError, ValueError):
        v = 64
    presets = ICA_BATCH_SIZE_PRESETS
    best = int(presets[2])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - int(p))
        if d < best_d:
            best_d = d
            best = int(p)
    return best


def effective_batch_mode(meta: dict) -> str:
    if not ica_ui_supports_batch_panel(str(meta.get("ica_algorithm", ""))):
        return "full"
    return normalize_batch_mode_key(meta.get("ica_batch_mode", "full"))


def effective_batch_size_for_training(meta: dict, n_time: int) -> int:
    """
    Taille effective pour **mini-batch** (bornée à ``n_time``).
    **full** et **stochastic** : valeur de préréglage ignorée côté boucle (plein tenseur / 1).
    """
    if not ica_ui_supports_batch_panel(str(meta.get("ica_algorithm", ""))):
        return max(1, int(n_time))
    return max(1, min(normalize_batch_size_preset(meta.get("ica_batch_size", 64)), int(max(1, n_time))))


ICA_N_WORKERS_PRESETS: tuple[int, ...] = (1, 2, 4, 8, 12, 16, 24, 32)
ICA_OPTIMIZER_KEYS: tuple[str, ...] = (
    "natural_gradient",
    "lbfgs",
    "sgd_momentum",
    "adam",
    "adamw",
    "conjugate_gradient",
    "newton_raphson",
    "trust_region",
    "quasi_newton",
)
ICA_LEARNING_RATE_PRESETS: tuple[float, ...] = (1.0e-5, 5.0e-5, 1.0e-4, 5.0e-4, 1.0e-3, 3.0e-3, 1.0e-2, 3.0e-2)
ICA_LR_SCHEDULE_KEYS: tuple[str, ...] = ("constant", "step_decay", "cosine", "warm_restart")
ICA_MOMENTUM_PRESETS: tuple[float, ...] = (0.90, 0.85, 0.80, 0.75, 0.70, 0.95, 0.60)
ICA_ADAM_EPSILON_PRESETS: tuple[float, ...] = (1.0e-10, 1.0e-9, 1.0e-8, 1.0e-7, 1.0e-6, 1.0e-5, 1.0e-4)
ICA_WEIGHT_DECAY_PRESETS: tuple[float, ...] = (0.0, 1.0e-6, 1.0e-5, 1.0e-4, 1.0e-3, 1.0e-2, 5.0e-2)
ICA_GRADIENT_CLIP_VALUE_PRESETS: tuple[float, ...] = (0.1, 0.5, 1.0, 2.0, 5.0, 10.0, 20.0)
ICA_MAX_ITERATIONS_PRESETS: tuple[int, ...] = (25, 50, 75, 100, 150, 200, 300)
ICA_TOLERANCE_PRESETS: tuple[float, ...] = (1.0e-8, 1.0e-7, 1.0e-6, 1.0e-5, 1.0e-4, 1.0e-3, 1.0e-2)
ICA_PATIENCE_PRESETS: tuple[int, ...] = (3, 5, 8, 12, 16, 24, 32)


def ica_ui_supports_parallel_panel(algorithm_key: str) -> bool:
    """Algorithmes pour lesquels ``ica_n_workers`` a un effet côté Python (MNE / cohortes / PyTorch)."""
    k = normalize_ica_algorithm_key(algorithm_key)
    return k in (
        "fastica",
        "infomax",
        "extended-infomax",
        "extendedinfomax",
        "picard",
        "picard-o",
        "picard-ortho",
        "picardortho",
        "group-ica",
        "groupica",
        "gica",
        "vae-ica",
        "vaeica",
        "ivae",
        "tcl",
    )


def normalize_ica_n_workers_preset(raw: object) -> int:
    try:
        v = int(float(raw))
    except (TypeError, ValueError):
        v = 1
    if v < 1:
        v = 1
    presets = ICA_N_WORKERS_PRESETS
    best = int(presets[0])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - int(p))
        if d < best_d:
            best_d = d
            best = int(p)
    return best


def effective_ica_n_workers(meta: dict) -> int:
    if not ica_ui_supports_parallel_panel(str(meta.get("ica_algorithm", ""))):
        return 1
    return normalize_ica_n_workers_preset(meta.get("ica_n_workers", 1))


def ica_ui_supports_optimizer_panel(algorithm_key: str) -> bool:
    """Panneau optimizer activé uniquement quand on a un entraînement optimiseur pilotable."""
    k = normalize_ica_algorithm_key(algorithm_key)
    return k in ("vae-ica", "vaeica", "ivae", "flow-ica", "flowica", "tcl")


def normalize_ica_optimizer_key(raw: object) -> str:
    s = str(raw or "").strip().lower().replace("-", "_").replace("+", "_")
    if s in ("naturalgradient",):
        s = "natural_gradient"
    if s in ("sgd", "sgdmomentum"):
        s = "sgd_momentum"
    if s in ("newtonraphson",):
        s = "newton_raphson"
    if s in ("trustregion",):
        s = "trust_region"
    if s in ("quasinewton",):
        s = "quasi_newton"
    if s in ICA_OPTIMIZER_KEYS:
        return s
    return "adam"


def effective_ica_optimizer(meta: dict) -> str:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return "adam"
    return normalize_ica_optimizer_key(meta.get("ica_optimizer", "adam"))


ICA_INITIALIZATION_MENU_KEYS: tuple[str, ...] = (
    "random_gaussian",
    "pca_warm_start",
    "svd",
    "sobi",
    "prior_model",
    "identity",
    "user_matrix",
)

ICA_INITIALIZATION_KEYS = frozenset(ICA_INITIALIZATION_MENU_KEYS)

_LEGACY_ICA_INIT_ALIASES: dict[str, str] = {
    "default": "identity",
    "xavier_uniform": "random_gaussian",
    "xavier_normal": "random_gaussian",
    "kaiming_uniform": "random_gaussian",
    "kaiming_normal": "random_gaussian",
    "orthogonal": "svd",
}


def normalize_ica_initialization_key(raw: object) -> str:
    s = str(raw or "").strip().lower().replace("-", "_")
    if s in ICA_INITIALIZATION_KEYS:
        return s
    if s in _LEGACY_ICA_INIT_ALIASES:
        return _LEGACY_ICA_INIT_ALIASES[s]
    return "identity"


def initialization_option_mask(algorithm_key: str) -> list[bool]:
    """
    Une entrée par ``ICA_INITIALIZATION_MENU_KEYS`` (NEURICA → Initialization).

    - **random_gaussian** / **identity** : backends itératifs (``w_init`` sklearn, PyTorch ``nn.init``).
    - **pca_warm_start** / **svd** : amorce à partir des directions PCA / valeurs singulières des données.
    - **sobi** : amorce style démixage par covariances (approximation ; pas pour pipelines SOBI/JADE fixes).
    - **prior_model** : VAE-ICA / iVAE (prior variationnel) uniquement.
    - **user_matrix** : réservé (matrice utilisateur / fichier) — désactivé tant que l’UI fichier est absente.
    """
    k = normalize_ica_algorithm_key(algorithm_key)
    z = [False] * len(ICA_INITIALIZATION_MENU_KEYS)

    fixed = k in ("sobi", "jade", "amica")
    if fixed:
        z[5] = True
        return z

    iterative_mne = k in ("fastica", "infomax", "extended-infomax", "picard", "picard-o")
    iterative_sym = k in (
        "rica",
        "sica",
        "kica",
        "tica",
        "slowica",
        "robustica",
        "robust-ica",
        "complex-ica",
        "complexica",
        "cica",
        "group-ica",
        "groupica",
        "gica",
    )
    deep = k in ("vae-ica", "vaeica", "ivae", "flow-ica", "flowica", "tcl")

    if iterative_mne or iterative_sym:
        z[0] = z[1] = z[2] = z[3] = z[5] = True
        z[4] = False
        z[6] = False
        return z
    if deep:
        z[0] = z[1] = z[2] = z[5] = True
        z[3] = False
        z[4] = k in ("vae-ica", "vaeica", "ivae")
        z[6] = False
        return z

    z[5] = True
    return z


def effective_ica_initialization(meta: dict) -> str:
    algo = str(meta.get("ica_algorithm", ""))
    req = normalize_ica_initialization_key(meta.get("ica_initialization", "identity"))
    mask = initialization_option_mask(algo)
    keys = ICA_INITIALIZATION_MENU_KEYS
    try:
        idx = keys.index(req)
    except ValueError:
        idx = -1
    if 0 <= idx < len(mask) and mask[idx]:
        return keys[idx]
    for i, ok in enumerate(mask):
        if ok:
            return keys[i]
    return "identity"


def random_seed_ui_supported(algorithm_key: str) -> bool:
    """
    Grille NEURICA « Random seed » : grisée pour pipelines déterministes / non pilotables
    (MNE **SOBI** / **JADE** / **AMICA-like** : pas d’équivalent documenté de ``random_state``).
    """
    k = normalize_ica_algorithm_key(algorithm_key)
    if k in ("sobi", "jade", "amica"):
        return False
    return True


def effective_ica_random_seed_auto(meta: dict) -> bool:
    if not random_seed_ui_supported(str(meta.get("ica_algorithm", ""))):
        return True
    v = meta.get("ica_random_seed_auto", True)
    if isinstance(v, str):
        s = v.strip().lower()
        if s in ("0", "false", "off", "no", "fixed"):
            return False
        return True
    return bool(v)


def effective_ica_random_seed_int(meta: dict) -> int | None:
    """
    ``None`` = mode **auto** (aléa non figé : ``random_state=None`` MNE, pas de ``torch.manual_seed``,
    RNG NumPy non initialisé de façon fixe).
    Sinon entier \u2265 0 pour reproductibilité.
    """
    if not random_seed_ui_supported(str(meta.get("ica_algorithm", ""))):
        return 97
    if effective_ica_random_seed_auto(meta):
        return None
    try:
        v = int(meta.get("ica_random_seed", 97))
    except (TypeError, ValueError):
        v = 97
    if v < 0:
        v = 0
    if v > 2_147_483_647:
        v = 2_147_483_647
    return v


def n_restarts_ui_supported(algorithm_key: str) -> bool:
    """
    Grille « N restarts » : multi-run **documenté** (ex. sklearn ``n_init``) ou surcharges internes
    (``fastica_symmetric``) ; mêmes exclusions que ``random_seed_ui_supported`` (SOBI/JADE/AMICA-like
    : pas d’équivalent paramétré côté UI).
    """
    return random_seed_ui_supported(algorithm_key)


def effective_ica_n_restarts_auto(meta: dict) -> bool:
    if not n_restarts_ui_supported(str(meta.get("ica_algorithm", ""))):
        return True
    v = meta.get("ica_n_restarts_auto", True)
    if isinstance(v, str):
        s = v.strip().lower()
        if s in ("0", "false", "off", "no", "fixed"):
            return False
        return True
    return bool(v)


def effective_ica_n_restarts_int(meta: dict) -> int:
    """
    Nombre d’essais indépendants (≥ 1). Mode **auto** : 1 (un seul run, équivalent défaut sklearn).
    Mode valeur fixe : entier borné (usage RAM / temps).
    """
    if not n_restarts_ui_supported(str(meta.get("ica_algorithm", ""))):
        return 1
    if effective_ica_n_restarts_auto(meta):
        return 1
    try:
        v = int(meta.get("ica_n_restarts", 5))
    except (TypeError, ValueError):
        v = 5
    if v < 1:
        v = 1
    if v > 64:
        v = 64
    return v


def effective_fastica_symmetric_rng_seed(meta: dict) -> int | None:
    """
    Graine pour ``fastica_symmetric`` : même ``effective_ica_random_seed_int`` que NEURICA,
    plus décalage par ``ica_multirun_trial_index`` pour essais multiples distincts.
    Si la graine NEURICA est **auto** (``None``), renvoie ``None`` — RNG non figée à chaque essai.
    """
    k = str(meta.get("ica_algorithm", ""))
    if not random_seed_ui_supported(k):
        base: int | None = 97
    else:
        base = effective_ica_random_seed_int(meta)
    if base is None:
        return None
    trial = int(meta.get("ica_multirun_trial_index", 0) or 0)
    return int(base) + int(trial) * 10007


def init_amplitude_scale_ui_supported(algorithm_key: str) -> bool:
    """
    Échelle d’amplitude sur les données **centrées** avant blanchiment / ICA :
    mêmes exclusions UI que la graine / N restarts (SOBI/JADE/AMICA-like).
    """
    return random_seed_ui_supported(algorithm_key)


def effective_ica_init_amplitude_scale_auto(meta: dict) -> bool:
    if not init_amplitude_scale_ui_supported(str(meta.get("ica_algorithm", ""))):
        return True
    v = meta.get("ica_init_amplitude_scale_auto", True)
    if isinstance(v, str):
        s = v.strip().lower()
        if s in ("0", "false", "off", "no", "fixed"):
            return False
        return True
    return bool(v)


def effective_ica_init_amplitude_scale_float(meta: dict) -> float:
    """
    Facteur positif sur ``xc_uv`` (µV centré) avant fit ICA. Mode **auto** : ``1.0``.
    """
    if not init_amplitude_scale_ui_supported(str(meta.get("ica_algorithm", ""))):
        return 1.0
    if effective_ica_init_amplitude_scale_auto(meta):
        return 1.0
    try:
        v = float(meta.get("ica_init_amplitude_scale", 1.0))
    except (TypeError, ValueError):
        v = 1.0
    if not math.isfinite(v):
        v = 1.0
    if v <= 0.0:
        v = 1e-12
    if v > 1e12:
        v = 1e12
    return float(v)


def normalize_ica_learning_rate(raw: object) -> float:
    try:
        v = float(raw)
    except (TypeError, ValueError):
        v = 1.0e-3
    if not math.isfinite(v) or v <= 0.0:
        v = 1.0e-3
    presets = ICA_LEARNING_RATE_PRESETS
    best = float(presets[4])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - float(p))
        if d < best_d:
            best_d = d
            best = float(p)
    return best


def effective_ica_learning_rate(meta: dict) -> float:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 1.0e-3
    return normalize_ica_learning_rate(meta.get("ica_learning_rate", 1.0e-3))


def effective_ica_adaptive_lr(meta: dict) -> bool:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return False
    v = meta.get("ica_adaptive_lr", False)
    if isinstance(v, str):
        return v.strip().lower() in ("1", "true", "on", "yes")
    return bool(v)


def normalize_ica_lr_schedule_key(raw: object) -> str:
    s = str(raw or "").strip().lower().replace("-", "_")
    if s in ("warmrestart",):
        s = "warm_restart"
    if s in ICA_LR_SCHEDULE_KEYS:
        return s
    return "constant"


def effective_ica_lr_schedule(meta: dict) -> str:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return "constant"
    return normalize_ica_lr_schedule_key(meta.get("ica_lr_schedule", "constant"))


def normalize_ica_momentum(raw: object) -> float:
    try:
        v = float(raw)
    except (TypeError, ValueError):
        v = 0.9
    if not math.isfinite(v):
        v = 0.9
    v = max(0.0, min(0.999, v))
    presets = ICA_MOMENTUM_PRESETS
    best = float(presets[4])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - float(p))
        if d < best_d:
            best_d = d
            best = float(p)
    return best


def effective_ica_momentum(meta: dict) -> float:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 0.9
    return normalize_ica_momentum(meta.get("ica_momentum", 0.9))


def effective_ica_beta2(meta: dict) -> float:
    """Derived beta2 preset paired with UI momentum/beta1 choice."""
    b1 = effective_ica_momentum(meta)
    pairs = {
        0.90: 0.999,
        0.85: 0.995,
        0.80: 0.99,
        0.75: 0.99,
        0.70: 0.98,
        0.95: 0.999,
        0.60: 0.98,
    }
    return float(pairs.get(round(float(b1), 2), 0.999))


def normalize_ica_adam_epsilon(raw: object) -> float:
    try:
        v = float(raw)
    except (TypeError, ValueError):
        v = 1.0e-8
    if not math.isfinite(v) or v <= 0.0:
        v = 1.0e-8
    presets = ICA_ADAM_EPSILON_PRESETS
    best = float(presets[2])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - float(p))
        if d < best_d:
            best_d = d
            best = float(p)
    return best


def effective_ica_adam_epsilon(meta: dict) -> float:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 1.0e-8
    return normalize_ica_adam_epsilon(meta.get("ica_adam_epsilon", 1.0e-8))


def normalize_ica_weight_decay(raw: object) -> float:
    try:
        v = float(raw)
    except (TypeError, ValueError):
        v = 0.0
    if not math.isfinite(v):
        v = 0.0
    v = max(0.0, min(1.0, v))
    presets = ICA_WEIGHT_DECAY_PRESETS
    best = float(presets[0])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - float(p))
        if d < best_d:
            best_d = d
            best = float(p)
    return best


def effective_ica_weight_decay(meta: dict) -> float:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 0.0
    return normalize_ica_weight_decay(meta.get("ica_weight_decay", 0.0))


def effective_ica_gradient_clipping(meta: dict) -> bool:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return False
    v = meta.get("ica_gradient_clipping", False)
    if isinstance(v, str):
        return v.strip().lower() in ("1", "true", "on", "yes")
    return bool(v)


def normalize_ica_gradient_clip_value(raw: object) -> float:
    try:
        v = float(raw)
    except (TypeError, ValueError):
        v = 1.0
    if not math.isfinite(v) or v <= 0.0:
        v = 1.0
    presets = ICA_GRADIENT_CLIP_VALUE_PRESETS
    best = float(presets[2])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - float(p))
        if d < best_d:
            best_d = d
            best = float(p)
    return best


def effective_ica_gradient_clip_value(meta: dict) -> float:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 1.0
    return normalize_ica_gradient_clip_value(meta.get("ica_gradient_clip_value", 1.0))


def normalize_ica_max_iterations(raw: object) -> int:
    try:
        v = int(float(raw))
    except (TypeError, ValueError):
        v = 100
    if v < 1:
        v = 100
    presets = ICA_MAX_ITERATIONS_PRESETS
    best = int(presets[3])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - int(p))
        if d < best_d:
            best_d = d
            best = int(p)
    return best


def effective_ica_max_iterations(meta: dict) -> int:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 100
    return normalize_ica_max_iterations(meta.get("ica_max_iterations", 100))


def normalize_ica_tolerance(raw: object) -> float:
    try:
        v = float(raw)
    except (TypeError, ValueError):
        v = 1.0e-6
    if not math.isfinite(v) or v <= 0.0:
        v = 1.0e-6
    presets = ICA_TOLERANCE_PRESETS
    best = float(presets[2])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - float(p))
        if d < best_d:
            best_d = d
            best = float(p)
    return best


def effective_ica_tolerance(meta: dict) -> float:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 1.0e-6
    return normalize_ica_tolerance(meta.get("ica_tolerance", 1.0e-6))


def normalize_ica_patience(raw: object) -> int:
    try:
        v = int(float(raw))
    except (TypeError, ValueError):
        v = 12
    if v < 1:
        v = 12
    presets = ICA_PATIENCE_PRESETS
    best = int(presets[3])
    best_d = abs(v - best)
    for p in presets:
        d = abs(v - int(p))
        if d < best_d:
            best_d = d
            best = int(p)
    return best


def effective_ica_patience(meta: dict) -> int:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return 12
    return normalize_ica_patience(meta.get("ica_patience", 12))


def effective_ica_nesterov_momentum(meta: dict) -> bool:
    if not ica_ui_supports_optimizer_panel(str(meta.get("ica_algorithm", ""))):
        return True
    v = meta.get("ica_nesterov_momentum", True)
    if isinstance(v, str):
        return v.strip().lower() in ("1", "true", "on", "yes")
    return bool(v)


def effective_menu_deflation(meta: dict) -> bool:
    raw = str(meta.get("ica_algorithm", "fastica"))
    k = normalize_ica_algorithm_key(raw)
    if not ica_ui_supports_deflation(k):
        return False
    return bool(meta.get("ica_fastica_deflation", False))


def effective_menu_extended_subgaussian(meta: dict) -> bool:
    raw = str(meta.get("ica_algorithm", "fastica"))
    k = normalize_ica_algorithm_key(raw)
    if not ica_ui_supports_extended_subgaussian(k):
        return False
    return bool(meta.get("ica_fastica_extended_subgaussian", False))
