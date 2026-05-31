# Resampling (Downsample)

> MNE resample: change sample rate on raw EEG (default target 250 Hz).

> [!TIP]
> Apply **Low Pass** at Nyquist/2 before aggressive downsampling.


## Overview

**Resample** invokes `resample_run.py` (MNE `Raw.resample`) to reduce or change sample rate, shortening files and speeding ICA/epoching. Default target is **250 Hz**. Place early, before ICA. Optional epoch resampling if epochs exist in work_dir. Link **Resample Monitor** to **VIEW IN** after Run for before/after summary.

---

## When to use

- High sampling rate (1–2 kHz) slows ICA
- Matching sample rates before **Concatenate**
- Standardizing lab default sfreq

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG | Upstream pipeline output |
| OUT | Resampled Raw EEG | Processed stream for next card |
| VIEW OUT | Resampled Raw EEG | Preview port for viewer cards |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Target sfreq | Hz | 250 | New sample rate |
| Resample epochs | toggle | On | Also resample epochs.fif if present |

---

## Pipeline placement

Early: after **Drop Channels**, before **ICA** and **Epoching**.

---

## Run workflow

- Set target Hz (250 common)
- Run card (MNE Python)
- Link **Resample Monitor** VIEW IN to this card VIEW OUT

---

## Monitors / VIEW IN

**VIEW IN** on **Resample Monitor** ← this card after Run.

---

## Tips & pitfalls

- Low-pass before downsampling to avoid aliasing
- Keep original file archived
- Re-check event sample indices after resample

---

## Technical reference

Script: `scripts/resample_run.py`. BuiltinId `RESAMPLE`.

---

### BUILDER execution context for Resampling (Downsample)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** High sampling rate (1–2 kHz) slows ICA; Matching sample rates before **Concatenate**; Standardizing lab default sfreq.

**Pipeline:** Early: after **Drop Channels**, before **ICA** and **Epoching**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/resample_run.py`. BuiltinId `RESAMPLE`.

**Monitor linkage:** **VIEW IN** on **Resample Monitor** ← this card after Run.

**Operator notes:** Low-pass before downsampling to avoid aliasing Keep original file archived