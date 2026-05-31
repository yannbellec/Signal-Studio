# PSD Welch (Resting / Sleep)

> MNE epochs.compute_psd(method='welch'): power spectral density across trials.

> [!NOTE]
> Requires Epoching upstream unlike raw **PSD Monitor**.


## Overview

**PSD Welch** estimates frequency-domain power using Welch's method on epoched data via `psd_welch_run.py`. Requires **Epoching** upstream. Parameters **fmin**, **fmax**, **n_fft**, optional **eventId** subset, and dB scaling. Ideal for resting-state or sleep band power. Link **PSD Welch Monitor** after Run.

---

## When to use

- Resting-state band power
- Sleep staging spectra
- Global frequency profile after cleaning

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | epochs.fif or epochs_clean.fif |
| OUT | PSD arrays | psd_welch_monitor.json |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| fmin / fmax | Hz | 0–50 | Frequency range |
| n_fft | int | auto | FFT length |
| n_overlap | int | auto | Segment overlap |
| Event ID | text | all | Condition subset |
| Scale dB | toggle | On | Plot in dB vs linear uV^2/Hz |

---

## Pipeline placement

**Epoching** → reject (optional) → **PSD Welch** → **PSD Welch Monitor**.

---

## Run workflow

- Epoch continuous data first
- Set band limits
- Run psd_welch_run.py
- Link PSD Welch Monitor VIEW IN

---

## Monitors / VIEW IN

**PSD Welch Monitor** VIEW IN ← after Run.

---

## Tips & pitfalls

- Long epochs improve low-frequency resolution
- Notch line noise before Welch for cleaner plots
- Compare conditions with separate runs or eventId

---

## Technical reference

Script: `scripts/psd_welch_run.py`. MNE compute_psd(method='welch').

---

### BUILDER execution context for PSD Welch (Resting / Sleep)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Resting-state band power; Sleep staging spectra; Global frequency profile after cleaning.

**Pipeline:** **Epoching** → reject (optional) → **PSD Welch** → **PSD Welch Monitor**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/psd_welch_run.py`. MNE compute_psd(method='welch').

**Monitor linkage:** **PSD Welch Monitor** VIEW IN ← after Run.

**Operator notes:** Long epochs improve low-frequency resolution Notch line noise before Welch for cleaner plots