# Independent Component Analysis (ICA)

> Blind source separation into independent components for artifact identification and removal.

> [!WARNING]
> ICA on rank-deficient data (too few samples) produces unstable components.


## Overview

**ICA** decomposes multichannel EEG into maximally independent components (FastICA, Infomax, Picard, and other backends via `compute_ica.py`). Use after high-pass filtering and optional **CAR**. Component rejection can integrate ICLabel and stability gates. ICA runs as a manual card; inspect components with **Trial Map** and topo tools before subtracting artifacts.

---

## When to use

- Removing eye blink, muscle, and line noise artifacts
- Preparing clean epochs for ERP or connectivity
- When simple threshold rejection is insufficient

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Filtered Raw EEG | Upstream pipeline output |
| OUT | ICA-cleaned Raw EEG | Processed stream for next card |
| VIEW OUT | ICA-cleaned Raw EEG | Preview port for viewer cards |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Active | toggle | On | Run ICA decomposition |
| Method | menu | fastica | Backend algorithm (see NEURICA Kestrel parity) |
| Components | int | auto | Number of ICs (rank-limited) |
| Reject labels | list | eye,muscle | ICLabel categories to subtract |

---

## Pipeline placement

After **Resample** (if used), **High Pass**, **Notch**, **CAR**, **Drop Channels**. Before **Epoching** for continuous ICA, or on epoched data per workflow.

---

## Run workflow

- Resample to 250 Hz or lower for speed if needed
- Run ICA card (invokes `scripts/compute_ica.py`)
- Review components; apply rejection
- Continue to **Epoching**

---

## Monitors / VIEW IN

Use **Trial Map** on **VIEW OUT**; **Topo Monitor** on component maps.

---

## Tips & pitfalls

- Do not high-pass above 1–2 Hz before ICA if preserving slow drifts matters
- More channels need more data for stable ICA
- Keep a reject log of removed IC indices

---

## Technical reference

BuiltinId `ICA`. Backend orchestrator in `scripts/ica_backends/`. Post-processing via `ica_rejection_post.py`, optional ICLabel.

---

### BUILDER execution context for Independent Component Analysis (ICA)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Removing eye blink, muscle, and line noise artifacts; Preparing clean epochs for ERP or connectivity; When simple threshold rejection is insufficient.

**Pipeline:** After **Resample** (if used), **High Pass**, **Notch**, **CAR**, **Drop Channels**. Before **Epoching** for continuous ICA, or on epoched data per workflow.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** BuiltinId `ICA`. Backend orchestrator in `scripts/ica_backends/`. Post-processing via `ica_rejection_post.py`, optional ICLabel.

**Monitor linkage:** Use **Trial Map** on **VIEW OUT**; **Topo Monitor** on component maps.

**Operator notes:** Do not high-pass above 1–2 Hz before ICA if preserving slow drifts matters More channels need more data for stable ICA