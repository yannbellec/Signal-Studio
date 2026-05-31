# Concatenate Epochs

> MNE concatenate_epochs: merge epoch sets from two runs (IN A + IN B).

## Overview

**Concatenate** merges `epochs_input_0.fif` and `epochs_input_1.fif` via MNE `concatenate_epochs` into one combined Epochs object for ICA or group stats. Connect **Epoching** on each branch to **IN A** and **IN B**. Summary in **Concatenate Monitor**.

---

## When to use

- Combining sessions from same subject
- Pooling blocks before ICA
- Merging pilot + main study epochs

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN A | Epochs | First epoch file |
| IN B | Epochs | Second epoch file |
| OUT | Merged Epochs | Combined epochs.fif |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Match channels | toggle | On | Require identical channel lists |
| Sort events | toggle | On | Sort by event code after merge |

---

## Pipeline placement

Two pipelines with **Epoching** → **Concatenate** → **AutoReject** / ICA.

---

## Run workflow

- Run epoching on both branches
- Connect IN A and IN B
- Run concatenate_epochs_run.py
- Link Concatenate Monitor

---

## Monitors / VIEW IN

**Concatenate Monitor** VIEW IN ← after Run.

---

## Tips & pitfalls

- Match sfreq and epoch windows first
- Use **Resample** on both branches if rates differ
- Check event code collisions

---

## Technical reference

Script: `scripts/concatenate_epochs_run.py`.

---

### BUILDER execution context for Concatenate Epochs

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Combining sessions from same subject; Pooling blocks before ICA; Merging pilot + main study epochs.

**Pipeline:** Two pipelines with **Epoching** → **Concatenate** → **AutoReject** / ICA.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/concatenate_epochs_run.py`.

**Monitor linkage:** **Concatenate Monitor** VIEW IN ← after Run.

**Operator notes:** Match sfreq and epoch windows first Use **Resample** on both branches if rates differ