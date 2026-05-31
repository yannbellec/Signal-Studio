# Functional Connectivity

> mne_connectivity spectral_connectivity_epochs: PLV, wPLI, or correlation in theta/alpha/beta.

## Overview

**Functional Connectivity** estimates inter-channel coupling on epoched data using `functional_connectivity_run.py`. Metrics include **PLV**, **wPLI**, and band-pass **correlation**. Requires **Epoching** upstream. Band presets Theta/Alpha/Beta or custom fmin/fmax. Outputs matrix JSON and PNG for **Functional Connectivity Matrix** monitor.

---

## When to use

- Resting-state network analysis
- Task-related coupling changes
- Band-limited connectivity matrices

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | epochs.fif |
| OUT | Connectivity matrix | functional_connectivity_monitor.json |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Method | menu | wPLI | wPLI / PLV / correlation |
| Band | menu | alpha | theta / alpha / beta or custom |
| fmin / fmax | Hz | 8–13 | Custom band edges |

---

## Pipeline placement

**Epoching** → **Functional Connectivity** → **Functional Connectivity Matrix** monitor.

---

## Run workflow

- Epoch data (long segments help for low bands)
- Pick metric and band
- Run script
- Link FC matrix monitor VIEW IN

---

## Monitors / VIEW IN

**Functional Connectivity Matrix** VIEW IN ← after Run.

---

## Tips & pitfalls

- wPLI reduces volume conduction bias vs raw correlation
- More trials stabilize estimates
- Drop bad channels first

---

## Technical reference

Script: `scripts/functional_connectivity_run.py`. Uses mne_connectivity when available.

---

### BUILDER execution context for Functional Connectivity

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Resting-state network analysis; Task-related coupling changes; Band-limited connectivity matrices.

**Pipeline:** **Epoching** → **Functional Connectivity** → **Functional Connectivity Matrix** monitor.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/functional_connectivity_run.py`. Uses mne_connectivity when available.

**Monitor linkage:** **Functional Connectivity Matrix** VIEW IN ← after Run.

**Operator notes:** wPLI reduces volume conduction bias vs raw correlation More trials stabilize estimates