# Forward Model (Head Model)

> MNE make_forward_solution: BEM or sphere head model and source space (fsaverage).

> [!WARNING]
> Missing 3D positions will fail forward computation.


## Overview

**Forward Model** builds the lead-field matrix linking cortical sources to scalp sensors using MNE `make_forward_solution`. Requires EEG with valid 3D sensor positions. Outputs `forward.fif` consumed by **Source Estimate** on **IN B**. BEM (realistic) or sphere (fast) head models; fsaverage template source space.

---

## When to use

- Source localization pipeline setup
- Before **Source Estimate (LORETA)**
- Checking montage and sensor alignment

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG | EEG with 3D positions |
| OUT | Forward operator | forward.fif + summary JSON |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Head model | menu | BEM | BEM (realistic) or Sphere (fast) |
| Source space | menu | fsaverage | Template cortical mesh |
| Conductivity | preset | standard | Three-layer BEM conductivities |

---

## Pipeline placement

Parallel branch from preprocessed EEG: **Forward Model** → feeds **Source Estimate IN B**.

---

## Run workflow

- Verify montage/coordinates
- Run ( `forward_model_run.py` )
- Link **Forward Model Monitor** VIEW IN

---

## Monitors / VIEW IN

**Forward Model Monitor** VIEW IN ← after Run.

---

## Tips & pitfalls

- Co-register cap to head if needed
- Sphere model is fast for QA only
- Forward must match same channel set as evoked

---

## Technical reference

Script: `scripts/forward_model_run.py`. Outputs forward.fif.

---

### BUILDER execution context for Forward Model (Head Model)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Source localization pipeline setup; Before **Source Estimate (LORETA)**; Checking montage and sensor alignment.

**Pipeline:** Parallel branch from preprocessed EEG: **Forward Model** → feeds **Source Estimate IN B**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/forward_model_run.py`. Outputs forward.fif.

**Monitor linkage:** **Forward Model Monitor** VIEW IN ← after Run.

**Operator notes:** Co-register cap to head if needed Sphere model is fast for QA only