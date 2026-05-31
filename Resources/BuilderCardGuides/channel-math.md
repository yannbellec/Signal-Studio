# Channel Math (Wave Difference)

> MNE combine_evoked: weighted difference ERP (e.g. target - standard for P300/MMN).

## Overview

**Channel Math** forms contrast evoked responses using MNE `combine_evoked` with weights [1, -1] on two conditions (default **target|standard** in class tags). Runs `channel_math_run.py`. Output difference `evoked-diff.fif` for **Channel Math Joint Monitor** or **Source Estimate**.

---

## When to use

- P300, MMN, N400 difference waves
- Contrast maps for source imaging
- Publication difference topographies

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs (multi) | Epochs with both conditions or dual evoked inputs |
| OUT | Difference evoked | evoked-diff.fif |
| VIEW OUT | Difference | Preview for joint plot |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Condition A | text | target | Minuend label |
| Condition B | text | standard | Subtrahend label |
| Weights | text | 1,-1 | combine_evoked weights |

---

## Pipeline placement

**Epoching** → **Averaging** per condition OR dual epoch → **Channel Math** → joint monitor.

---

## Run workflow

- Ensure both conditions exist in epochs
- Set labels matching EVENT MAPPER
- Run channel_math_run.py
- Link Channel Math Joint Monitor

---

## Monitors / VIEW IN

**Channel Math Joint Monitor** VIEW IN ← after Run.

---

## Tips & pitfalls

- Equal trial counts not required but affects SNR
- Baseline both conditions identically
- Use for difference source estimates

---

## Technical reference

Script: `scripts/channel_math_run.py`. MNE combine_evoked.

---

### BUILDER execution context for Channel Math (Wave Difference)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** P300, MMN, N400 difference waves; Contrast maps for source imaging; Publication difference topographies.

**Pipeline:** **Epoching** → **Averaging** per condition OR dual epoch → **Channel Math** → joint monitor.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/channel_math_run.py`. MNE combine_evoked.

**Monitor linkage:** **Channel Math Joint Monitor** VIEW IN ← after Run.

**Operator notes:** Equal trial counts not required but affects SNR Baseline both conditions identically