#!/usr/bin/env python3
"""
Channel name normalization and 10-20 position lookup for all EEG loaders.

Coordinates are normalized on a top‑view head:
- x = 0 : left ear
- x = 1 : right ear
- y = 0 : nasion (front)
- y = 1 : inion (back)
"""

from __future__ import annotations

from typing import Dict, List, Tuple
import math


# Table fixe (10-20 + extensions courantes 10-10 / 10-05) — coordonnées normalisées sur tête vue du dessus
# x=0 gauche, x=1 droite, y=0 haut (nasion), y=1 bas (inion)
#
# Note: cette table est volontairement "universelle" (nom → 2D) et ne dépend pas du fichier.
EEG_10_20_POSITIONS: Dict[str, Tuple[float, float]] = {
    # --- Frontopolar / Anterior frontal ---
    "Fp1": (0.3680, 0.1237),
    "Fpz": (0.5005, 0.1001),
    "Fp2": (0.6324, 0.1238),
    "AF7": (0.2520, 0.1899),
    "AF3": (0.3478, 0.1529),
    "AFz": (0.5009, 0.1684),
    "AF4": (0.6578, 0.1565),
    "AF8": (0.7481, 0.1899),

    # --- Frontal (10-20 + extensions) ---
    "F9": (0.2068, 0.3258),
    "F7": (0.1609, 0.2950),
    "F5": (0.1868, 0.2666),
    "F3": (0.2938, 0.2820),
    "F1": (0.3992, 0.2914),
    "Fz": (0.5011, 0.2932),
    "F2": (0.6080, 0.2891),
    "F4": (0.7122, 0.2777),
    "F6": (0.8185, 0.2663),
    "F8": (0.8384, 0.2942),
    "F10": (0.7957, 0.3275),

    # --- Frontotemporal / Frontocentral ---
    "FT9": (0.1607, 0.4412),
    "FT7": (0.1096, 0.4317),
    "FC5": (0.1458, 0.4145),
    "FC3": (0.2699, 0.4131),
    "FC1": (0.3880, 0.4145),
    "FCz": (0.5012, 0.4142),
    "FC2": (0.6155, 0.4122),
    "FC4": (0.7343, 0.4108),
    "FC6": (0.8560, 0.4108),
    "FT8": (0.8895, 0.4266),
    "FT10": (0.8393, 0.4421),

    # --- Temporal / Central ---
    "T9": (0.1557, 0.5634),
    "T7": (0.1094, 0.5743),
    "C5": (0.1535, 0.5594),
    "C3": (0.2741, 0.5402),
    "C1": (0.3907, 0.5302),
    "Cz": (0.5011, 0.5261),
    "C2": (0.6150, 0.5294),
    "C4": (0.7316, 0.5376),
    "C6": (0.8505, 0.5537),
    "T8": (0.8916, 0.5691),
    "T10": (0.8436, 0.5657),

    # --- Temporoparietal / Centroparietal ---
    "TP9": (0.1818, 0.6729),
    "TP7": (0.1493, 0.6902),
    "CP5": (0.1916, 0.6803),
    "CP3": (0.2978, 0.6496),
    "CP1": (0.4011, 0.6317),
    "CPz": (0.5010, 0.6272),
    "CP2": (0.6068, 0.6310),
    "CP4": (0.7094, 0.6466),
    "CP6": (0.8144, 0.6739),
    "TP8": (0.8521, 0.6875),
    "TP10": (0.8181, 0.6736),

    # --- Parietal ---
    "P9": (0.2383, 0.7644),
    "P7": (0.2192, 0.7847),
    "P5": (0.2539, 0.7791),
    "P3": (0.3339, 0.7468),
    "P1": (0.4187, 0.7288),
    "Pz": (0.5009, 0.7224),
    "P2": (0.5893, 0.7252),
    "P4": (0.6722, 0.7430),
    "P6": (0.7486, 0.7779),
    "P8": (0.7827, 0.7828),
    "P10": (0.7624, 0.7641),

    # --- Parieto-occipital ---
    "PO9": (0.2600, 0.8900),
    "PO7": (0.2829, 0.8860),
    "PO3": (0.3793, 0.8333),
    "POz": (0.5007, 0.8183),
    "PO4": (0.6221, 0.8348),
    "PO8": (0.7195, 0.8849),
    "PO10": (0.7400, 0.8900),

    # --- Occipital / Inion-adjacent ---
    "O1": (0.3916, 0.9143),
    "Oz": (0.5004, 0.9136),
    "O2": (0.6101, 0.9139),
    "OI1": (0.4400, 0.8800),
    "OI2": (0.5600, 0.8800),
    "Iz": (0.5000, 0.9000),

    # --- References / mastoids (not EEG 10-10, but often used) ---
    "M1": (0.02, 0.52),
    "M2": (0.98, 0.52),
    "A1": (0.02, 0.52),
    "A2": (0.98, 0.52),
}


def normalize_channel_name(name: str) -> str:
    """
    Normalise les noms 10-20/10-10 :
    - supprime les séparateurs (espaces, _, -, etc.)
    - gère les variantes de casse (FP1/fp1/Fp1, FCZ/FCz, etc.)
    - mappe les anciennes nomenclatures (T3/T4/T5/T6 → T7/T8/P7/P8)
    """
    clean = "".join(c for c in str(name) if c.isalnum())
    if not clean:
        return str(name)

    u = clean.upper()

    # Ancienne nomenclature internationale (pré-10-10)
    legacy_map = {
        "T3": "T7",
        "T4": "T8",
        "T5": "P7",
        "T6": "P8",
    }
    if u in legacy_map:
        return legacy_map[u]

    # Extraire suffixe 'z' (ligne médiane)
    has_z = u.endswith("Z")
    if has_z:
        u = u[:-1]

    # Séparer préfixe lettres / suffixe chiffres
    letters = []
    digits = []
    for ch in u:
        if ch.isalpha():
            if digits:
                # nom bizarre type "F3A" → on garde tout en suffixe
                digits.append(ch)
            else:
                letters.append(ch)
        else:
            digits.append(ch)
    prefix = "".join(letters)
    suffix = "".join(digits)

    # Canonicaliser le préfixe
    if prefix == "FP":
        prefix_out = "Fp"  # convention Jasper/10-20
    elif prefix in {"AF", "FT", "FC", "CP", "PO", "TP", "OI"}:
        prefix_out = prefix  # convention 10-10 / 10-05
    elif prefix == "I":
        prefix_out = "I"
    else:
        # lettres simples: F, C, P, O, T, A, M, ...
        prefix_out = prefix[:1].upper() + prefix[1:].lower() if prefix else ""

    out = f"{prefix_out}{suffix}"
    if has_z:
        out += "z"
    return out


def resolve_channel_positions(channel_names: List[str]) -> Dict[str, Tuple[float, float]]:
    """
    Retourne {original_name → (x, y)} pour chaque canal.
    Les canaux non reconnus reçoivent une position sur un cercle extérieur.
    """
    positions: Dict[str, Tuple[float, float]] = {}
    unresolved: List[str] = []

    for name in channel_names:
        normalized = normalize_channel_name(str(name))
        if normalized in EEG_10_20_POSITIONS:
            positions[name] = EEG_10_20_POSITIONS[normalized]
        else:
            unresolved.append(name)

    # Canaux non reconnus : cercle extérieur uniformément réparti
    if unresolved:
        n = len(unresolved)
        for i, name in enumerate(unresolved):
            angle = (2.0 * math.pi * i / float(n)) - (math.pi / 2.0)
            x = 0.5 + 0.48 * math.cos(angle)
            y = 0.5 + 0.48 * math.sin(angle)
            positions[name] = (x, y)

    return positions

