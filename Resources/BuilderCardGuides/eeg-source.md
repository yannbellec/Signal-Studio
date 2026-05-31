# EEG Source

> Pipeline entry point: loads the active recording into BUILDER as continuous multichannel EEG.

> [!NOTE]
> Every connected pipeline branch needs exactly one EEG Source.


## Overview

The **EEG Source** card is the root of every BUILDER graph. It binds the currently selected recording (EDF, BDF, XDF, CSV, EEGLAB, and other supported formats) and exposes continuous microvolt samples on **OUT** with channel names, sample rate, and montage metadata. Downstream cards consume this stream for filtering, events, epoching, and MNE Python analysis. The source itself has no Run button; exporting to the work directory happens when a downstream Run executes.

---

## When to use

- Starting any BUILDER pipeline
- Switching recordings in a multi-file project
- Previewing raw EEG before preprocessing

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| — | — | Root node (no inputs) |
| OUT | Raw EEG | Continuous multichannel data |
| VIEW OUT | Raw EEG | Live preview for viewer cards |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Recording | selector | active | Loaded file feeding the graph |
| Channel pick | list | all | Optional subset before processing |

---

## Pipeline placement

Far left of the graph. Typical chain: **EEG Source** → filters → **CAR**/**CSD** → **READ EVENTS** → **Epoching** → analysis.

---

## Run workflow

- Select recording in inspector
- Connect **OUT** to first processor
- Attach **VIEW OUT** to monitors for inline preview
- Run downstream cards; `eeg.f32` and `meta.json` export automatically

---

## Monitors / VIEW IN

**VIEW OUT** → **Monitor**, **Topo Monitor**, **PSD Monitor**, **Spectrogram Monitor**, **Events Stem Monitor** (after events cards).

---

## Tips & pitfalls

- Confirm sfreq and channel count before ICA or source imaging
- Add **READ EVENTS** if markers are not embedded
- Drop non-EEG sensors with **Drop Channels** before ICA

---

## Technical reference

C++ export writes `meta.json`, `eeg.f32`, optional `markers.json`. MNE scripts use `build_raw_from_workdir()` in `reject_common.py`. Guide key from `NodeKind::eeg`.

---

### BUILDER execution context for EEG Source

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Starting any BUILDER pipeline; Switching recordings in a multi-file project; Previewing raw EEG before preprocessing.

**Pipeline:** Far left of the graph. Typical chain: **EEG Source** → filters → **CAR**/**CSD** → **READ EVENTS** → **Epoching** → analysis.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** C++ export writes `meta.json`, `eeg.f32`, optional `markers.json`. MNE scripts use `build_raw_from_workdir()` in `reject_common.py`. Guide key from `NodeKind::eeg`.

**Monitor linkage:** **VIEW OUT** → **Monitor**, **Topo Monitor**, **PSD Monitor**, **Spectrogram Monitor**, **Events Stem Monitor** (after events cards).

**Operator notes:** Confirm sfreq and channel count before ICA or source imaging Add **READ EVENTS** if markers are not embedded