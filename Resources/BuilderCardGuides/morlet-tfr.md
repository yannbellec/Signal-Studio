# Morlet TFR (Spectrogram)

> MNE tfr_morlet: time-frequency power heatmap on epoched data.

## Overview

**Morlet TFR** computes induced power time-frequency representations using complex Morlet wavelets (`morlet_tfr_run.py`). Requires epoched data. Typical use: alpha suppression after stimulus, beta rebound. Parameters include **fmin**, **fmax**, **n_cycles**, and condition filter. Link **Morlet TFR Monitor** for heatmap display.

---

## When to use

- Induced oscillations around events
- ERSP-style plots
- Time-varying band power

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | epochs.fif |
| OUT | TFR | Power x time x freq arrays |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| fmin / fmax | Hz | 4–40 | Frequency range |
| n_cycles | float / array | 7 | Cycles per frequency (trade time vs freq resolution) |
| Event ID | text | all | Trials to include |
| Decimate | int | 1 | Time decimation for speed |

---

## Pipeline placement

**Epoching** → **Morlet TFR** → **Morlet TFR Monitor**.

---

## Run workflow

- Epoch with adequate post-stimulus window
- Set freq range and cycles
- Run morlet_tfr_run.py
- Link monitor VIEW IN

---

## Monitors / VIEW IN

**Morlet TFR Monitor** VIEW IN ← after Run.

---

## Tips & pitfalls

- More cycles → better freq resolution, worse time resolution
- Baseline normalize TFR for induced power
- Edge effects at epoch boundaries

---

## Technical reference

Script: `scripts/morlet_tfr_run.py`. MNE tfr_morlet.

---

### BUILDER execution context for Morlet TFR (Spectrogram)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Induced oscillations around events; ERSP-style plots; Time-varying band power.

**Pipeline:** **Epoching** → **Morlet TFR** → **Morlet TFR Monitor**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/morlet_tfr_run.py`. MNE tfr_morlet.

**Monitor linkage:** **Morlet TFR Monitor** VIEW IN ← after Run.

**Operator notes:** More cycles → better freq resolution, worse time resolution Baseline normalize TFR for induced power