# Epoching

> MNE Epochs from continuous EEG and markers: tmin/tmax, optional baseline at create, BAD rejection.

> [!NOTE]
> Required before AutoReject, Welch PSD, Morlet TFR, Functional Connectivity.


## Overview

**Epoching** is the gateway to trial-based analysis. Runs `epoching_run.py`, building MNE Epochs from `eeg.f32`, `markers.json`, and parameters **tmin**, **tmax**, optional baseline, **eventId** filter, and **reject_by_annotation**. Required upstream: **READ EVENTS**. Output `epochs.fif` feeds rejection, averaging, spectral, connectivity, and stats cards.

---

## When to use

- ERP, TFR, PSD, connectivity, or stats on trials
- Before **AutoReject** or **MNE Threshold Reject**
- Any MNE Epochs-based Run step

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG + markers | Continuous data with events in work_dir |
| OUT | Epochs | MNE Epochs (`epochs.fif`) for downstream analysis |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| tmin (s) | float | -0.2 | Epoch start relative to event |
| tmax (s) | float | 0.8 | Epoch end |
| At create | toggle | Off | If On: MNE baseline in `Epochs()`; if Off use **Baseline Correction** after cleaning |
| bmin / bmax | s | -0.2…0 | Baseline window (only when At create is On) |
| Event ID | text | all | Filter to one condition code/name |
| Reject BAD | toggle | On | Drop epochs overlapping BAD annotations |
| Dup events | dropdown | Drop | MNE `event_repeated`: Drop (ignore overlap), Merge (combine IDs), Error (fail on overlap) |

---

## Pipeline placement

**EEG Source** → filters → **READ EVENTS** → **Epoching** → rejection → analysis.

**Recommended after ICA / AutoReject** (baseline *after* cleaning):

**Epoching** (At create = **Off**) → **AutoReject** → **Baseline Correction** → Averaging / ERP / stats.

**Quick ERP** (baseline at epoching):

**Epoching** (At create = **On**, set bmin/bmax) → Averaging / ERP (no separate Baseline Correction needed unless re-baselining).

---

## Run workflow

- Ensure markers exist
- Set window and event filter
- Run epoching_run.py
- Inspect **Epochs Image** monitor

---

## Monitors / VIEW IN

**Epochs Image** VIEW IN; **Trial Map** for single-channel QC.

---

## Tips & pitfalls

- Include pre-stimulus baseline in tmin (e.g. tmin = -0.2 s)
- For ICA / AutoReject first: **At create = Off**, then **Baseline Correction** downstream
- Zero epochs → check event codes
- Overlapping markers at the same sample → set **Dup events** to Drop (default) or Merge; Error matches MNE default and aborts Run
- Spectral tools need epoching upstream

---

## Technical reference

Script: `scripts/epoching_run.py`. Saves epochs.fif via save_epochs_bundle().

---

### BUILDER execution context for Epoching

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** ERP, TFR, PSD, connectivity, or stats on trials; Before **AutoReject** or **MNE Threshold Reject**; Any MNE Epochs-based Run step.

**Pipeline:** **EEG Source** → filters → **READ EVENTS** → **Epoching** → rejection → analysis.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/epoching_run.py`. Saves epochs.fif via save_epochs_bundle().

**Monitor linkage:** **Epochs Image** VIEW IN; **Trial Map** for single-channel QC.

**Operator notes:** Include pre-stimulus baseline in tmin Zero epochs → check event codes