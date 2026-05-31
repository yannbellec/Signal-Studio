# Cluster Permutation Stats

> MNE spatio_temporal_cluster_test: non-parametric cluster permutation (A vs B).

> [!WARNING]
> Dual-input required: connect both IN A and IN B.


## Overview

**Cluster Permutation** runs `cluster_permutation_run.py` using MNE `spatio_temporal_cluster_test` on two epoch conditions. **IN A** and **IN B** each carry epoched data from separate **Epoching** branches. Outputs significance **stat_mask** over channels x time. Link **ERP Monitor** VIEW IN to overlay significant regions (color = sig, gray = ns).

---

## When to use

- Correcting for multiple comparisons in ERP
- Condition A vs B spatiotemporal effects
- Publication-grade non-parametric inference

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN A | Epochs | Condition A (`epochs_input_0.fif`) |
| IN B | Epochs | Condition B (`epochs_input_1.fif`) |
| OUT | Stats / mask | Result JSON and monitor payloads |
| VIEW OUT | Derived view | Optional preview for ERP overlay monitors |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| p threshold | float | 0.05 | Cluster-level alpha |
| n permutations | int | 1000 | Permutation count (100–10000) |

---

## Pipeline placement

Two **Epoching** branches → **IN A** / **IN B** → **Cluster Permutation** → **ERP Monitor** overlay.

---

## Run workflow

- Epoch both conditions with aligned time axes
- Connect IN A and IN B
- Run (may take minutes)
- Link ERP Monitor VIEW IN for mask overlay

---

## Monitors / VIEW IN

**ERP Monitor** VIEW IN ← VIEW OUT after Run (significance overlay).

---

## Tips & pitfalls

- Need >=2 epochs per condition
- Align channel names across inputs
- Increase permutations for stable p-values

---

## Technical reference

Script: `scripts/cluster_permutation_run.py`. Writes cluster_permutation_monitor.json.

---

### BUILDER execution context for Cluster Permutation Stats

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Correcting for multiple comparisons in ERP; Condition A vs B spatiotemporal effects; Publication-grade non-parametric inference.

**Pipeline:** Two **Epoching** branches → **IN A** / **IN B** → **Cluster Permutation** → **ERP Monitor** overlay.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/cluster_permutation_run.py`. Writes cluster_permutation_monitor.json.

**Monitor linkage:** **ERP Monitor** VIEW IN ← VIEW OUT after Run (significance overlay).

**Operator notes:** Need >=2 epochs per condition Align channel names across inputs