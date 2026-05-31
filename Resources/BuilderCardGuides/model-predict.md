# Model Predict

> Applies trained MODEL to X_test; outputs predicted labels on TARGET OUT.

## Overview

**Model Predict** runs inference with **MODEL IN** (trained model from **Model Fit**) on **DATA IN** (X_test from **Scaler** port 1). **TARGET OUT** carries predicted class labels for the held-out test epochs. Compare with **Split** y_test offline for accuracy.

---

## When to use

- Held-out evaluation after **Model Fit**
- Generating test predictions in BUILDER
- Closing the ML pipeline

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| MODEL IN | Trained | From **Model Fit** MODEL OUT |
| DATA IN | X_test | Scaled test features |
| TARGET OUT | Predictions | Predicted labels |

---

## Pipeline placement

**Model Fit** -> **Model Predict** (test branch from **Scaler**). Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Connect trained MODEL and X_test
- Run
- Export or compare predictions vs y_test

---

## Monitors / VIEW IN

No standard viewer; use exported JSON in work_dir.

---

## Tips & pitfalls

- Use test split only on DATA IN
- Train and predict in same Run for consistency
- Bypass to debug upstream scaler

---

## Technical reference

filterType `MlModelPredict`. Step `model_predict` in `ml_pipeline_run.py`.

---

### BUILDER execution context for Model Predict

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Held-out evaluation after **Model Fit**; Generating test predictions in BUILDER; Closing the ML pipeline.

**Pipeline:** **Model Fit** -> **Model Predict** (test branch from **Scaler**). Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `MlModelPredict`. Step `model_predict` in `ml_pipeline_run.py`.

**Monitor linkage:** No standard viewer; use exported JSON in work_dir.

**Operator notes:** Use test split only on DATA IN Train and predict in same Run for consistency