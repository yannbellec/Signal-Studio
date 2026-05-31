# AutoReject (Smart Cleaning)

> autoreject ML: automatic epoch and channel rejection with optional interpolation.

> [!WARNING]
> Requires epochs.fif from Epoching (not raw-only).


## Overview

**AutoReject** wraps the `autoreject` Python package on MNE Epochs. Requires **Epoching** upstream (`epochs.fif`). Parameters include consensus fraction, CV folds, n_interpolate levels, and fast/Bayesian modes. Writes `epochs_clean.fif`, `reject_log.json`, and updated continuous stitch for preview. Link **Reject Log** monitor after Run.

---

## When to use

- Automated artifact cleaning before ERP
- Replacing manual peak rejection
- High trial-count studies

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | epochs.fif |
| OUT | Clean epochs + Raw | epochs_clean.fif and cleaned eeg.f32 |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Consensus | float | 0.5 | Autoreject consensus grid center |
| CV folds | int | 10 | Cross-validation folds |
| n interpolate | list | 1,4,8 | Channel interpolation counts to try |
| Interpolate | toggle | On | Allow interpolation vs pure rejection |
| Mode | menu | fast | fast or Bayesian autoreject |

---

## Pipeline placement

**Epoching** → **AutoReject** → **Averaging** / spectral cards.

---

## Run workflow

- Run Epoching first
- Tune consensus if too aggressive
- Run autoreject_run.py
- Link Reject Log VIEW IN

---

## Monitors / VIEW IN

**Reject Log** VIEW IN ← after Run (channels x epochs grid).

---

## Tips & pitfalls

- Needs pip install autoreject
- Inspect reject log before averaging
- Low trial counts → loosen consensus

---

## Technical reference

Script: `scripts/autoreject_run.py`. Requires autoreject package.

---

### BUILDER execution context for AutoReject (Smart Cleaning)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Automated artifact cleaning before ERP; Replacing manual peak rejection; High trial-count studies.

**Pipeline:** **Epoching** → **AutoReject** → **Averaging** / spectral cards.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/autoreject_run.py`. Requires autoreject package.

**Monitor linkage:** **Reject Log** VIEW IN ← after Run (channels x epochs grid).

**Operator notes:** Needs pip install autoreject Inspect reject log before averaging