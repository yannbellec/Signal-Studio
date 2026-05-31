# Model Fit

> Fits MODEL on X_train + y_train; outputs trained MODEL OUT.

## Overview

**Model Fit** trains the classifier from **MODEL IN** (untrained **SVM** spec) using scaled **DATA IN** (X_train) and **TARGET IN** (y_train). After Run, **MODEL OUT** holds the trained artifact for **Model Predict** or downstream inference.

---

## When to use

- Training after **Split** and **Standard Scaler**
- Consuming **SVM** MODEL OUT
- Final step before predict

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| MODEL IN | Spec | From **SVM** (untrained) |
| DATA IN | X_train | Scaled train features from **Scaler** |
| TARGET IN | y_train | From **Split** TARGET OUT 0 |
| MODEL OUT | Trained | Fitted model for **Model Predict** |

---

## Pipeline placement

**Scaler** + **Split** labels + **SVM** -> **Model Fit**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Wire all three inputs
- Run pipeline
- Confirm trained flag on MODEL OUT

---

## Monitors / VIEW IN

Check accuracy hints in BUILDER log if enabled.

---

## Tips & pitfalls

- MODEL IN must be SVM spec card
- DATA/TARGET must be train split only
- Run Predict on test features separately

---

## Technical reference

filterType `MlModelFit`. Step `model_fit` in `ml_pipeline_run.py`.

---

### BUILDER execution context for Model Fit

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Training after **Split** and **Standard Scaler**; Consuming **SVM** MODEL OUT; Final step before predict.

**Pipeline:** **Scaler** + **Split** labels + **SVM** -> **Model Fit**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `MlModelFit`. Step `model_fit` in `ml_pipeline_run.py`.

**Monitor linkage:** Check accuracy hints in BUILDER log if enabled.

**Operator notes:** MODEL IN must be SVM spec card DATA/TARGET must be train split only