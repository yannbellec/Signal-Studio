# Train / Test Split

> Random train/test partition of aligned X and y (four ML ports).

## Overview

**Train / Test Split** takes **DATA IN** (features) and **TARGET IN** (labels), verifies equal length, then emits four outputs: X_train, X_test, y_train, y_test. **Test size** sets the held-out fraction. Place **Standard Scaler** after Split so scaling fits on train only.

---

## When to use

- Supervised learning with held-out evaluation
- Before **Standard Scaler** and **Model Fit**
- Any sklearn-style ML chain in BUILDER

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| DATA IN | Features | From Bandpower / Vectorizer |
| TARGET IN | Labels | From **Label Extractor** |
| DATA OUT 0 | X_train | Training features |
| DATA OUT 1 | X_test | Test features |
| TARGET OUT 0 | y_train | Training labels |
| TARGET OUT 1 | y_test | Test labels |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Test size | float | 0.2 | Fraction of epochs for test (0.05-0.5) |

---

## Pipeline placement

Features + labels -> **Split** -> **Scaler** (train fit) -> **Model Fit** / **Predict**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Wire DATA and TARGET from aligned upstream cards
- Set test fraction
- Run
- Connect outs to Scaler and Fit

---

## Monitors / VIEW IN

Run log reports train/test counts; error if len(X) != len(y).

---

## Tips & pitfalls

- Never scale before Split (data leakage)
- Stratified split not yet exposed - balance classes in design
- Bypass duplicates Split if debugging single card

---

## Technical reference

filterType `MlTrainTestSplit`. Step `train_test_split` in `ml_pipeline_run.py`.

---

### BUILDER execution context for Train / Test Split

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Supervised learning with held-out evaluation; Before **Standard Scaler** and **Model Fit**; Any sklearn-style ML chain in BUILDER.

**Pipeline:** Features + labels -> **Split** -> **Scaler** (train fit) -> **Model Fit** / **Predict**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `MlTrainTestSplit`. Step `train_test_split` in `ml_pipeline_run.py`.

**Monitor linkage:** Run log reports train/test counts; error if len(X) != len(y).

**Operator notes:** Never scale before Split (data leakage) Stratified split not yet exposed - balance classes in design