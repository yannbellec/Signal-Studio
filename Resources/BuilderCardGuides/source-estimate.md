# Source Estimate (LORETA)

> MNE minimum-norm inverse: sLORETA / eLORETA / dSPM on evoked ERP with forward model.

> [!NOTE]
> Requires both IN A (evoked) and IN B (forward.fif).


## Overview

**Source Estimate** applies MNE `apply_inverse` to evoked data using a forward operator. **IN A** connects **Averaging** (or **Channel Math**) evoked output; **IN B** connects **Forward Model** `forward.fif`. Methods: sLORETA, eLORETA, dSPM. Writes STC files and brain plot payload for **Brain 3D Monitor**.

---

## When to use

- Visualizing ERP generators on cortex
- Group-level source QC
- After robust ERP averaging

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN A | Evoked | Grand-average or difference ERP (`evoked.fif`) |
| IN B | Forward | forward.fif from Forward Model |
| OUT | STC | Source time courses (lh/rh .stc) |
| VIEW OUT | Brain plot | Peak slice for 3D monitor |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Method | menu | sLORETA | sLORETA / eLORETA / dSPM |
| SNR | float | 3 | Signal-to-noise ratio prior |
| Plot brain | toggle | On | Generate brain PNG for monitor |

---

## Pipeline placement

**Averaging** → IN A; **Forward Model** → IN B; then **Source Estimate** → **Brain 3D Monitor**.

---

## Run workflow

- Run Forward Model first
- Run Averaging on clean epochs
- Connect dual inputs
- Run source_estimate_loreta_run.py
- Link Brain 3D Monitor VIEW IN

---

## Monitors / VIEW IN

**Brain 3D Monitor** VIEW IN ← this card after Run.

---

## Tips & pitfalls

- Use difference waves for contrast maps
- SNR prior affects smoothness
- Not a substitute for individual MRI when available

---

## Technical reference

Script: `scripts/source_estimate_loreta_run.py`. Dual-input card.

---

### BUILDER execution context for Source Estimate (LORETA)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Visualizing ERP generators on cortex; Group-level source QC; After robust ERP averaging.

**Pipeline:** **Averaging** → IN A; **Forward Model** → IN B; then **Source Estimate** → **Brain 3D Monitor**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/source_estimate_loreta_run.py`. Dual-input card.

**Monitor linkage:** **Brain 3D Monitor** VIEW IN ← this card after Run.

**Operator notes:** Use difference waves for contrast maps SNR prior affects smoothness