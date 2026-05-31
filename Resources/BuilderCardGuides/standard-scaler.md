# Standard Scaler

> Z-score features: fit on X_train, transform X_train and X_test (no leakage).

## Overview

**Standard Scaler** normalizes features using train-set mean and variance, then applies the same transform to test data. Wire **DATA IN** from **Split** port 0 (X_train) and route scaled train/test to **Model Fit** and **Model Predict**. Upstream must be **Split**; fitting on full data before split is blocked to prevent leakage.

---

## When to use

- After **Train / Test Split**
- Before **Model Fit** and **Model Predict**
- SVM with RBF or linear kernels on heterogeneous feature scales

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| DATA IN | Features | From Split X_train (pipeline applies test transform internally) |
| DATA OUT 0 | X_train scaled | To **Model Fit** |
| DATA OUT 1 | X_test scaled | To **Model Predict** |

---

## Pipeline placement

**Split** -> **Scaler** -> **Model Fit** / **Predict**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Place immediately after **Split**
- Run pipeline
- Connect scaled outs to Fit and Predict

---

## Monitors / VIEW IN

Manifest `scaled_split` in work_dir after successful Run.

---

## Tips & pitfalls

- Do not connect Scaler before Split
- Constant features may produce NaN - check bandpower output
- One Scaler per feature branch

---

## Technical reference

filterType `MlStandardScaler`. Step `standard_scaler` in `ml_pipeline_run.py` (fit train, transform test).

---

### BUILDER execution context for Standard Scaler

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** After **Train / Test Split**; Before **Model Fit** and **Model Predict**; SVM with RBF or linear kernels on heterogeneous feature scales.

**Pipeline:** **Split** -> **Scaler** -> **Model Fit** / **Predict**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `MlStandardScaler`. Step `standard_scaler` in `ml_pipeline_run.py` (fit train, transform test).

**Monitor linkage:** Manifest `scaled_split` in work_dir after successful Run.

**Operator notes:** Do not connect Scaler before Split Constant features may produce NaN - check bandpower output