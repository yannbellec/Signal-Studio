# Epochs Vectorizer

> Flattens each epoch to one wide feature row (channels x time samples).

## Overview

**Epochs Vectorizer** exports each epoch as a single long vector (all channels concatenated). Use only for very short epochs or heavily downsampled data. For standard BCI pipelines prefer **Bandpower Extractor**. DATA OUT feeds **Train / Test Split** like other feature cards.

---

## When to use

- Very short epochs or low sample count
- Prototyping non-spectral features
- Not recommended for long MI epochs

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | From **Epoching** |
| DATA OUT | Features | Flattened X per epoch |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Class 0 | text | 1 | Keep epochs with this label |
| Class 1 | text | 2 | Keep epochs with this label |

---

## Pipeline placement

**Epoching** -> **Epochs Vectorizer** -> **Split**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Connect after **Epoching**
- Set class filters if used
- Run
- Wire to **Train / Test Split**

---

## Monitors / VIEW IN

Check feature dimension in pipeline log; very wide X increases overfitting risk.

---

## Tips & pitfalls

- High dimensionality vs few trials causes overfitting
- Pair with strong regularization on **SVM**
- Use Bandpower for production BCI

---

## Technical reference

filterType `MlEpochsVectorizer`. Step `epochs_vectorizer` in `ml_pipeline_run.py`.

---

### BUILDER execution context for Epochs Vectorizer

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Very short epochs or low sample count; Prototyping non-spectral features; Not recommended for long MI epochs.

**Pipeline:** **Epoching** -> **Epochs Vectorizer** -> **Split**. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `MlEpochsVectorizer`. Step `epochs_vectorizer` in `ml_pipeline_run.py`.

**Monitor linkage:** Check feature dimension in pipeline log; very wide X increases overfitting risk.

**Operator notes:** High dimensionality vs few trials causes overfitting Pair with strong regularization on **SVM**