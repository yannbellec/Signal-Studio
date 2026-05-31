# Bandpower Extractor

> Welch bandpower features (delta/theta/alpha/beta/gamma) per channel - recommended SVM input.

## Overview

**Bandpower Extractor** turns epoched EEG into a compact feature matrix (DATA OUT). Each epoch becomes one row: five spectral bands per channel. This is the default feature step for motor-imagery and long epochs where raw **Epochs Vectorizer** would overfit. Set **Class 0** / **Class 1** event codes to match **Label Extractor** so only trials with binary labels are kept.

---

## When to use

- Motor imagery / BCI with long epochs
- Default features before **Train / Test Split**
- Avoiding raw high-dimensional vectors

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | From **Epoching** (epochs bundle in work_dir) |
| DATA OUT | Features | X matrix (n_epochs x n_features) for Split / Scaler |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Class 0 | text | 1 | First binary class event code |
| Class 1 | text | 2 | Second binary class event code |

---

## Pipeline placement

**Epoching** -> **Bandpower Extractor** -> **Train / Test Split** (DATA IN). Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Wire IN from **Epoching**
- Align class codes with **Label Extractor**
- Run pipeline
- Connect DATA OUT to **Split** port 0

---

## Monitors / VIEW IN

No dedicated monitor; inspect manifest JSON in work_dir after Run.

---

## Tips & pitfalls

- Prefer over **Epochs Vectorizer** for typical EEG epoch lengths
- Mismatch with labels drops epochs silently - check counts in log
- Same class codes on Bandpower and Label cards

---

## Technical reference

filterType `MlBandpowerExtractor`. Script step `bandpower_extractor` in `ml_pipeline_run.py`. Guide key: `bandpower-extractor`.

---

### BUILDER execution context for Bandpower Extractor

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Motor imagery / BCI with long epochs; Default features before **Train / Test Split**; Avoiding raw high-dimensional vectors.

**Pipeline:** **Epoching** -> **Bandpower Extractor** -> **Train / Test Split** (DATA IN). Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `MlBandpowerExtractor`. Script step `bandpower_extractor` in `ml_pipeline_run.py`. Guide key: `bandpower-extractor`.

**Monitor linkage:** No dedicated monitor; inspect manifest JSON in work_dir after Run.

**Operator notes:** Prefer over **Epochs Vectorizer** for typical EEG epoch lengths Mismatch with labels drops epochs silently - check counts in log