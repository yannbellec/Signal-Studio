# Drop Channels

> Permanently remove non-EEG sensors (ECG, EMG, EOG, status) via MNE drop_channels.

## Overview

**Drop Channels** runs `drop_channels_run.py` to remove selected channels from Raw (and optional Epochs) using MNE `drop_channels`. Multi-select non-EEG auxiliaries before ICA and source analysis. Outputs updated channel list in work_dir. QC via **Drop Channels Monitor**.

---

## When to use

- Removing ECG/EMG/status channels
- Before ICA rank estimation
- Before **Forward Model** with clean EEG montage

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG | Upstream pipeline output |
| OUT | Reduced-channel Raw EEG | Processed stream for next card |
| VIEW OUT | Reduced-channel Raw EEG | Preview port for viewer cards |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Channels | multiselect | — | Names to drop |
| Drop from epochs | toggle | On | Apply to epochs.fif if loaded |

---

## Pipeline placement

After **EEG Source**, before **ICA**, **Forward Model**, **Epoching**.

---

## Run workflow

- Select aux channels in inspector
- Run MNE script
- Connect **Drop Channels Monitor** VIEW IN

---

## Monitors / VIEW IN

**Drop Channels Monitor** VIEW IN ← this card after Run.

---

## Tips & pitfalls

- Do not drop EEG channels unless bad
- Status/trigger channels often safe to drop post-event-read
- Update montage if using custom caps

---

## Technical reference

Script: `scripts/drop_channels_run.py`. filterType `DropChannels`.

---

### BUILDER execution context for Drop Channels

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Removing ECG/EMG/status channels; Before ICA rank estimation; Before **Forward Model** with clean EEG montage.

**Pipeline:** After **EEG Source**, before **ICA**, **Forward Model**, **Epoching**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/drop_channels_run.py`. filterType `DropChannels`.

**Monitor linkage:** **Drop Channels Monitor** VIEW IN ← this card after Run.

**Operator notes:** Do not drop EEG channels unless bad Status/trigger channels often safe to drop post-event-read