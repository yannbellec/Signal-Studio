# SVM Train

> Legacy single-card train: MODEL IN from SVM + features on IN.

## Overview

**SVM Train** fits an SVM in one step from **MODEL IN** (untrained **SVM** spec) and feature data on **IN**. Prefer the modular pipeline (**Bandpower**, **Split**, **Scaler**, **Model Fit**) for correct scaling and evaluation. This card remains for older graphs.

---

## When to use

- Legacy graphs already using SVM Train
- Quick experiments without Split/Scaler cards

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs/features | Recording or epoch features |
| MODEL IN | SVM spec | From **SVM** MODEL OUT |
| MODEL OUT | Trained | joblib + spec paths after Run |

---

## Pipeline placement

**SVM** -> **SVM Train** (monolithic). Prefer modular ML cards for new workflows.

---

## Run workflow

- Connect MODEL IN from **SVM**
- Connect IN with epochs
- Run card

---

## Monitors / VIEW IN

Status bar reports train outcome; model paths on node.

---

## Tips & pitfalls

- No train/test split in this card - risk of overfitting
- Migrate to **Model Fit** + **Predict**
- See `svm.md` for the spec-only SVM card

---

## Technical reference

filterType `SvmTrain`. Uses `BuilderSvmClassifier::train`.

---

### BUILDER execution context for SVM Train

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Legacy graphs already using SVM Train; Quick experiments without Split/Scaler cards.

**Pipeline:** **SVM** -> **SVM Train** (monolithic). Prefer modular ML cards for new workflows.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `SvmTrain`. Uses `BuilderSvmClassifier::train`.

**Monitor linkage:** Status bar reports train outcome; model paths on node.

**Operator notes:** No train/test split in this card - risk of overfitting Migrate to **Model Fit** + **Predict**

---

### BUILDER execution context for SVM Train

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Legacy graphs already using SVM Train; Quick experiments without Split/Scaler cards.

**Pipeline:** **SVM** -> **SVM Train** (monolithic). Prefer modular ML cards for new workflows.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `SvmTrain`. Uses `BuilderSvmClassifier::train`.

**Monitor linkage:** Status bar reports train outcome; model paths on node.

**Operator notes:** No train/test split in this card - risk of overfitting Migrate to **Model Fit** + **Predict**