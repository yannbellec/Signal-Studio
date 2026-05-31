# SVM (Support Vector Machine)

> Untrained sklearn.svm.SVC spec (Kernel, C, Gamma) on MODEL OUT.

> [!NOTE]
> Inspector loads `svm.md` - not a shared workflow document.


## Overview

The **SVM** card defines a **classifier specification** only: kernel (RBF, linear, poly), penalty **C**, and **Gamma** for RBF/poly. **MODEL OUT** (yellow) carries an untrained JSON spec consumed by **Model Fit**. It does not read epochs directly. Adjust hyperparameters here; training happens on **Model Fit** with scaled training features and labels.

---

## When to use

- Binary BCI classification with sklearn SVM
- Defining kernel and regularization before **Model Fit**
- Model Library placement of the SVM block

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| MODEL OUT | Untrained spec | JSON spec -> **Model Fit** MODEL IN |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Kernel | menu | RBF | RBF, linear, or poly |
| C | slider | 1.0 | Regularization (inverse strength) |
| Gamma | menu | scale | RBF/poly gamma: scale or auto |

---

## Pipeline placement

**SVM** (MODEL OUT) -> **Model Fit**; features via Bandpower/Split/Scaler. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Set kernel/C/gamma
- Connect MODEL OUT to **Model Fit** MODEL IN
- Run full pipeline (not this card alone)

---

## Monitors / VIEW IN

Trained model path appears on **Model Fit** after Run.

---

## Tips & pitfalls

- This guide is only for the SVM card - see other ML cards for features/split/scaler
- Poly kernel exposes gamma slider
- Legacy **SVM Train** card is separate one-step train

---

## Technical reference

filterType `SvmClassifier`. Spec export via `BuilderSvmClassifier` / `svm_run.py` when run standalone.

---

### BUILDER execution context for SVM (Support Vector Machine)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Binary BCI classification with sklearn SVM; Defining kernel and regularization before **Model Fit**; Model Library placement of the SVM block.

**Pipeline:** **SVM** (MODEL OUT) -> **Model Fit**; features via Bandpower/Split/Scaler. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `SvmClassifier`. Spec export via `BuilderSvmClassifier` / `svm_run.py` when run standalone.

**Monitor linkage:** Trained model path appears on **Model Fit** after Run.

**Operator notes:** This guide is only for the SVM card - see other ML cards for features/split/scaler Poly kernel exposes gamma slider