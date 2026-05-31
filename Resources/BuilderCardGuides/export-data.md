# Export Data (CSV / EDF)

> Export MNE Raw, Epochs, or Evoked at the current pipeline point to disk.

## Overview

**Export Data** invokes `export_data_run.py` to write the current pipeline state (Raw, Epochs, or Evoked) to user-selected formats: **CSV**, **EDF**, **EEGLAB .set**, or **FIF**. Browse output path in inspector, then Run. **Export Monitor** summarizes file size, channels, and duration.

---

## When to use

- Sharing data with external tools
- Archiving intermediate results
- CSV for custom MATLAB/R scripts

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Any stage | Raw, Epochs, or Evoked in work_dir |
| OUT | File on disk | Exported artifact (pass-through stream) |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Format | menu | csv | csv / edf / set / fif |
| Output path | file | — | Destination file path |
| Include events | toggle | On | Export event table where applicable |

---

## Pipeline placement

Terminal or mid-pipeline tap: connect after desired processing stage.

---

## Run workflow

- Browse output path
- Choose format
- Run export_data_run.py
- Link Export Monitor VIEW IN

---

## Monitors / VIEW IN

**Export Monitor** VIEW IN ← after Run.

---

## Tips & pitfalls

- FIF preserves MNE metadata best
- CSV loses some header info
- Export after rejection for clean trials

---

## Technical reference

Script: `scripts/export_data_run.py`.

---

### BUILDER execution context for Export Data (CSV / EDF)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Sharing data with external tools; Archiving intermediate results; CSV for custom MATLAB/R scripts.

**Pipeline:** Terminal or mid-pipeline tap: connect after desired processing stage.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/export_data_run.py`.

**Monitor linkage:** **Export Monitor** VIEW IN ← after Run.

**Operator notes:** FIF preserves MNE metadata best CSV loses some header info