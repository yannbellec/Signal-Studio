# Averaging (Evoked ERP)

> MNE epochs.average(): grand-average ERP for one event condition.

## Overview

**Averaging** computes the evoked response by averaging trials in `epochs.fif` (or clean variant) filtered by **eventId** (e.g. `target`). Runs `averaging_run.py`, writes `evoked.fif`. Feeds **ERP Monitor**, **Averaging Joint Monitor**, and **Source Estimate IN A**.

---

## When to use

- Standard ERP waveforms
- Input to source localization
- Condition grand means

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | Clean or raw epochs bundle |
| OUT | Evoked | Grand-average ERP (evoked.fif) |
| VIEW OUT | Evoked | Preview for monitors |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Event ID | text | target | Condition label or code to average |
| Weights | float | 1 | Trial weights (uniform default) |

---

## Pipeline placement

**Epoching** → reject → **Averaging** → monitors / **Source Estimate**.

---

## Run workflow

- Select eventId matching EVENT MAPPER labels
- Run averaging_run.py
- Link Averaging Joint or ERP Monitor

---

## Monitors / VIEW IN

**Averaging Joint Monitor** VIEW IN; **ERP Monitor** for butterfly plots.

---

## Tips & pitfalls

- Ensure enough trials per condition
- Baseline-correct epochs first
- Check for outlier trials via Trial Map

---

## Technical reference

Script: `scripts/averaging_run.py`. MNE epochs.average().

---

### BUILDER execution context for Averaging (Evoked ERP)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Standard ERP waveforms; Input to source localization; Condition grand means.

**Pipeline:** **Epoching** → reject → **Averaging** → monitors / **Source Estimate**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/averaging_run.py`. MNE epochs.average().

**Monitor linkage:** **Averaging Joint Monitor** VIEW IN; **ERP Monitor** for butterfly plots.

**Operator notes:** Ensure enough trials per condition Baseline-correct epochs first