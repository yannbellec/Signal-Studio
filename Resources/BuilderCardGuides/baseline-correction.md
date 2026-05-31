# Baseline Correction

> MNE Epochs.apply_baseline: subtract pre-stimulus mean in a time window.

## Overview

**Baseline Correction** runs `baseline_correction_run.py` and calls MNE `Epochs.apply_baseline()` on an existing `epochs.fif` (subtract mean in **T_min…T_max**, e.g. -0.2 to 0 s). Use when **Epoching** was run with **At create = Off**, or after **AutoReject** / ICA so baseline is applied only on cleaned trials. Toggle **cleaned epochs** to read `epochs_clean.fif` when AutoReject ran upstream.

---

## When to use

- **Epoching** with **At create = Off**, then cleaning (AutoReject, ICA pipeline)
- Re-baseline after rejection (`cleaned epochs` = On)
- Matching baseline window across subjects
- Avoid double baseline: do not enable **At create** on Epoching *and* run this card unless intentional

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | epochs.fif from Epoching |
| OUT | Baseline-corrected Epochs | Updated epochs bundle |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| T_min (s) | float | -0.2 | Baseline window start |
| T_max (s) | float | 0 | Baseline window end (exclusive of stimulus) |
| cleaned epochs | toggle | On | Read `epochs_clean.fif` after AutoReject when available |
| summary plot | toggle | On | Before/after preview PNG |

---

## Pipeline placement

After **Epoching** / **AutoReject**; before **Averaging** or stats.

---

## Run workflow

- Set baseline window
- Run MNE script
- Link **Baseline Correction Monitor** VIEW IN

---

## Monitors / VIEW IN

**Baseline Correction Monitor** VIEW IN ← after Run.

---

## Tips & pitfalls

- Window must lie inside epoch limits
- Do not include post-stimulus activity in baseline
- Document window in ERP methods

---

## Technical reference

Script: `scripts/baseline_correction_run.py`. MNE `Epochs.apply_baseline`.

---

### BUILDER execution context for Baseline Correction

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Epoching ran without baseline; Re-baseline after rejection; Matching baseline window across subjects.

**Pipeline:** After **Epoching** / **AutoReject**; before **Averaging** or stats.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/baseline_correction_run.py`. MNE `Epochs.apply_baseline`.

**Monitor linkage:** **Baseline Correction Monitor** VIEW IN ← after Run.

**Operator notes:** Window must lie inside epoch limits Do not include post-stimulus activity in baseline