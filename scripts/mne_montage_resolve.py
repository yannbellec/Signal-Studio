"""
Résolution de montage MNE partagée (NEURICA / ICLabel / compute_ica).

**Pipeline ICA + ICLabel (chemin principal) :** ``apply_safe_montage`` (Safe Montage) : force tous
les canaux en ``eeg``, atlas ``standard_1005``, nettoyage **virtuel** des noms pour le lookup, clés
= **noms d’origine** inchangés, inconnus → position synthétique discrète (cou) ;
``make_dig_montage`` + ``set_montage``. **Aucun** ``drop_channels`` / ``rename_channels``.

``resolve_and_apply_montage`` est un alias de ``apply_safe_montage`` (rétrocompat).

**Autres :** ``build_custom_dig_montage_positions_standard_1020`` (positions 10-20) ; utilitaires
``sanitize_channel_name``, ``position_from_builtin_montage``, etc. pour l’UI / EGI.
"""
from __future__ import annotations

import re
from typing import Any

__all__ = (
    "sanitize_channel_name",
    "clean_channel_label_for_montage",
    "position_from_builtin_montage",
    "score_builtin_montage",
    "apply_safe_montage",
    "resolve_and_apply_montage",
    "virtual_clean_name_for_standard_1020_match",
    "get_standard_1020_ch_pos",
    "build_custom_dig_montage_positions_standard_1020",
    "standard_1020_position_for_original_name",
)


def sanitize_channel_name(name: str) -> str:
    """
    Normalise un libellé clinique / bipolaire vers une clé compatible montages 10-20 (lookup MNE),
    **sans** remplacer l’affichage : les noms d’origine restent sur le Raw / JSON côté app.

    Règles (ordre) :
    1. Préfixe bandeau « EEG » + espace.
    2. Suffixes de référence : -REF, -LE, -A1, -A2.
    3. Bipolaire : s’il reste un « - », on ne garde que la portion avant le premier tiret.
    4. Espaces supprimés, sortie en majuscules.
    Puis on peut encore passer par ``clean_channel_label_for_montage`` pour d’autres bruits (ECOG, etc.).
    """
    s = str(name or "").strip()
    if not s:
        return ""

    if s.upper().startswith("EEG "):
        s = s[4:].lstrip()

    for _ in range(12):
        t = s.rstrip()
        t_u = t.upper()
        stripped = False
        for suf in ("-REF", "-LE", "-A1", "-A2"):
            ls = len(suf)
            if len(t) > ls and t_u.endswith(suf.upper()):
                s = t[:-ls].rstrip()
                stripped = True
                break
        if not stripped:
            break

    if "-" in s:
        s = s.split("-", 1)[0].strip()

    s = s.replace(" ", "")
    return s.upper()


def clean_channel_label_for_montage(raw: str) -> str:
    s = str(raw or "").strip()
    if not s:
        return ""

    tail = ("-REF", "_REF", " REF", "-LE", "-RE", "-LB", "-RB", "-M1", "-M2")
    for _ in range(16):
        t = s.rstrip()
        stripped = False
        for suf in tail:
            if len(t) > len(suf) and t.upper().endswith(suf):
                s = t[: -len(suf)].rstrip()
                stripped = True
                break
        if not stripped:
            break

    for _ in range(8):
        t = s.lstrip()
        hit = False
        for pref in ("EEG", "ECOG", "SEEG"):
            if len(t) <= len(pref):
                continue
            if t[: len(pref)].upper() != pref:
                continue
            rest = t[len(pref) :].lstrip()
            if rest.startswith("-") or rest.startswith("_"):
                rest = rest[1:].lstrip()
            s = rest
            hit = True
            break
        if not hit:
            break
    return s.strip()


def _egi_position_from_montage(
    ch_pos: dict[str, Any], ch_label: str
) -> "np.ndarray | None":
    import numpy as np

    lab = clean_channel_label_for_montage(sanitize_channel_name(ch_label))
    m = re.match(r"^E0*(\d+)$", lab, flags=re.I)
    if not m:
        return None
    idx = int(m.group(1))
    key = f"E{idx}"
    if key in ch_pos:
        return np.asarray(ch_pos[key], dtype=np.float64)
    max_e = 0
    for k in ch_pos:
        mm = re.match(r"^E(\d+)$", k, flags=re.I)
        if mm:
            max_e = max(max_e, int(mm.group(1)))
    if "Cz" in ch_pos and max_e > 0 and idx == max_e + 1:
        return np.asarray(ch_pos["Cz"], dtype=np.float64)
    return None


def position_from_builtin_montage(ch_label: str, ch_pos: dict[str, Any]) -> "np.ndarray | None":
    """Position 3D (head) pour un nom de canal, depuis le dict d’un montage MNE standard."""
    import numpy as np

    if not ch_pos:
        return None
    lab = clean_channel_label_for_montage(sanitize_channel_name(ch_label))
    if lab in ch_pos:
        return np.asarray(ch_pos[lab], dtype=np.float64)
    lab_cmp = lab.upper().replace(" ", "")
    for k, v in ch_pos.items():
        if str(k).upper().replace(" ", "") == lab_cmp:
            return np.asarray(v, dtype=np.float64)
    return _egi_position_from_montage(ch_pos, ch_label)


def score_builtin_montage(ch_names: list[str], ch_pos: dict[str, Any]) -> int:
    n = 0
    for ch in ch_names:
        if position_from_builtin_montage(ch, ch_pos) is not None:
            n += 1
    return n


def _virtual_label_standard_1005(name: str) -> str:
    """
    Nettoyage virtuel (lookup atlas uniquement) : préfixes hôpital, suffixes cliniques,
    montage bipolaire → 1ʳᵉ ancre. Ne modifie pas l’objet ``raw`` : les vrais noms restent sur ``raw``.
    """
    clean = str(name).upper().replace("EEG ", "").replace("-REF", "").replace("-LE", "")
    if "-" in clean:
        clean = clean.split("-", 1)[0]
    return clean.strip()


def apply_safe_montage(raw: Any) -> Any:
    """
    **Safe Montage** — seule source de préparation spatiale partagée par ``compute_ica`` et
    ``iclabel_run`` (noms d’origine intacts, pas de drop/rename).

    A. Forcer chaque entrée de ``raw`` en type MNE ``eeg`` (évite le rejet d’ex-misc/EOG sur le pipeline).
    B. Charger l’atlas MNE ``standard_1005``.
    C. Pour chaque **nom original** ``ch`` de ``raw.ch_names``, produire le libellé virtuel
       via :func:`_virtual_label_standard_1005` (sans renommage côté ``raw``).
    D. Chercher ce libellé dans l’atlas (insensible à la casse).
    E. Si match : attacher la position 3D MNE à la clé = **le nom original** ``ch``.
    F. Sinon : coordonnée factice discrète (cou), unique par indice, pour ICLabel / topomaps.
    G. ``make_dig_montage`` puis ``set_montage(..., on_missing="ignore")``.
    """
    import mne
    import numpy as np

    # A) Tout traiter en EEG (cohérent ICA + ICLabel, picks « eeg » fiables).
    raw.set_channel_types({ch: "eeg" for ch in raw.ch_names})

    # B) Atlas 10-05
    standard_montage = mne.channels.make_standard_montage("standard_1005")
    ch_pos = (standard_montage.get_positions() or {}).get("ch_pos")
    if not isinstance(ch_pos, dict):
        ch_pos = {}

    custom_pos: dict[str, Any] = {}
    for i, ch in enumerate(raw.ch_names):
        clean = _virtual_label_standard_1005(str(ch))
        matched_key = next(
            (k for k in ch_pos if str(k).upper() == str(clean).upper()),
            None,
        )
        if matched_key is not None:
            custom_pos[str(ch)] = np.asarray(ch_pos[matched_key], dtype=np.float64).copy()
        else:
            custom_pos[str(ch)] = np.array(
                [0.001 * float(i), -0.1, -0.1], dtype=np.float64
            )

    custom_montage = mne.channels.make_dig_montage(ch_pos=custom_pos, coord_frame="head")
    raw.set_montage(custom_montage, on_missing="ignore")
    return raw


def resolve_and_apply_montage(raw: Any) -> Any:
    """Alias historique de :func:`apply_safe_montage`."""
    return apply_safe_montage(raw)


# --- Montage personnalisé : coordonnées standard_1020 uniques, clés = noms bruts (NEURICA / mne-icalabel) ---

_STAND1020_CH_POS: dict[str, Any] | None = None


def get_standard_1020_ch_pos() -> dict[str, Any]:
    """Dictionnaire ``ch_pos`` du montage MNE ``standard_1020`` (mis en cache)."""
    import mne

    global _STAND1020_CH_POS
    if _STAND1020_CH_POS is None:
        m = mne.channels.make_standard_montage("standard_1020")
        _STAND1020_CH_POS = (m.get_positions() or {}).get("ch_pos") or {}
    return _STAND1020_CH_POS


def virtual_clean_name_for_standard_1020_match(ch_name: str) -> str:
    """
    Nettoyage *uniquement* pour le lookup dans ``standard_1020`` (même règles que la spec app :
    retirer EEG/REF/LE, bipolaire = première ancre avant ``-``).
    """
    s = str(ch_name or "").strip()
    if s.upper().startswith("EEG "):
        s = s[4:].lstrip()
    clean_name = s.replace("EEG ", "").replace("-REF", "").replace("-LE", "").upper()
    if "-" in clean_name:
        clean_name = clean_name.split("-", 1)[0]
    return clean_name.strip()


def standard_1020_position_for_original_name(ch_name: str) -> "Any | None":
    """Retourne le vecteur 3D head pour ``ch_name`` si une entrée 10-20 MNE matche, sinon None."""
    import numpy as np

    standard_pos = get_standard_1020_ch_pos()
    if not standard_pos:
        return None
    clean_name = virtual_clean_name_for_standard_1020_match(ch_name)
    if not clean_name:
        return None
    matched_key = next((k for k in standard_pos if str(k).upper() == clean_name), None)
    if not matched_key:
        return None
    return np.asarray(standard_pos[matched_key], dtype=np.float64)


def build_custom_dig_montage_positions_standard_1020(ch_names: list[str]) -> "dict[str, Any]":
    """
    Mappe chaque **nom d’origine** vers la coordonnée idéale standard_1020 (DigMontage ``ch_pos``),
    sans renommer les canaux côté Raw — uniquement ce dictionnaire alimente ``set_montage``.

    (Équivalent au pseudo-code : charger ``standard_1020``, clé d’entré = noms de fichier, valeur = pos MNE.)
    """
    custom_positions: dict[str, Any] = {}
    for ch in ch_names:
        p = standard_1020_position_for_original_name(ch)
        if p is not None:
            custom_positions[str(ch)] = p
    return custom_positions
