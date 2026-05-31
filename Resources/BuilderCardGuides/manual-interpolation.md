# Manual Interpolation

> MNE interpolate_bads: spherical spline repair for user-selected bad channels.

## Overview

**Manual Interpolation** marks selected channels as bad and runs MNE spherical spline `interpolate_bads` via `manual_interpolation_run.py`. Requires 3D montage. Use after identifying bad electrodes from topo maps or reject logs. **Manual Interpolation Topo** monitor highlights repaired sites in red.

---

## When to use

- Single bad scalp electrodes
- After AutoReject identifies persistent bads
- Before averaging when rejection drops too many trials

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw or Epochs | Data with montage |
| OUT | Interpolated data | Bad channels filled |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Bad channels | multiselect | — | Channels to interpolate |
| Reset prior bads | toggle | Off | Clear existing bad list first |

---

## Pipeline placement

After QC identification; before **Epoching** or re-run **Averaging**.

---

## Run workflow

- Select bad channel names
- Run manual_interpolation_run.py
- Link Manual Interpolation Topo VIEW IN

---

## Monitors / VIEW IN

**Manual Interpolation Topo** VIEW IN ← after Run.

---

## Tips & pitfalls

- Do not interpolate too many neighbors
- Keep original raw archived
- Document interpolated channels

---

## Technical reference

Script: `scripts/manual_interpolation_run.py`. MNE interpolate_bads.

---

### BUILDER execution context for Manual Interpolation

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Single bad scalp electrodes; After AutoReject identifies persistent bads; Before averaging when rejection drops too many trials.

**Pipeline:** After QC identification; before **Epoching** or re-run **Averaging**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/manual_interpolation_run.py`. MNE interpolate_bads.

**Monitor linkage:** **Manual Interpolation Topo** VIEW IN ← after Run.

**Operator notes:** Do not interpolate too many neighbors Keep original raw archived