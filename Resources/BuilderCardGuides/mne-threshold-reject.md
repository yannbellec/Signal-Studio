# MNE Threshold Reject

> Peak/flat threshold rejection per channel type (EEG vs EOG) via MNE drop_bad or BAD annotations.

## Overview

**MNE Threshold Reject** applies amplitude (peak) and flatness criteria separately for EEG and EOG channel types. Can drop bad epochs or annotate BAD segments on Raw. Simpler than AutoReject but requires manual threshold tuning. Use **MNE Threshold View** monitor to inspect overlays.

---

## When to use

- Quick rejection with known uV limits
- When autoreject is unavailable
- Highlighting BAD spans on continuous data

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs or Raw | Post-epoching or continuous |
| OUT | Cleaned data | Filtered epochs/raw with BAD marks |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| EEG peak (uV) | float | 150 | Max peak-to-peak EEG |
| EOG peak (uV) | float | 250 | Max EOG |
| Flat (uV) | float | 1 | Minimum peak (flat detection) |
| Mode | menu | drop | drop_bad epochs vs annotate |

---

## Pipeline placement

**Epoching** → **MNE Threshold Reject** → downstream analysis.

---

## Run workflow

- Set uV thresholds from raw QC
- Run mne_threshold_reject_run.py
- Link MNE Threshold View VIEW IN

---

## Monitors / VIEW IN

**MNE Threshold View** VIEW IN ← after Run.

---

## Tips & pitfalls

- Scale thresholds with amplifier gain
- EOG limits often higher than EEG
- Combine with AutoReject carefully (order matters)

---

## Technical reference

Script: `scripts/mne_threshold_reject_run.py`.

---

### BUILDER execution context for MNE Threshold Reject

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Quick rejection with known uV limits; When autoreject is unavailable; Highlighting BAD spans on continuous data.

**Pipeline:** **Epoching** → **MNE Threshold Reject** → downstream analysis.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/mne_threshold_reject_run.py`.

**Monitor linkage:** **MNE Threshold View** VIEW IN ← after Run.

**Operator notes:** Scale thresholds with amplifier gain EOG limits often higher than EEG