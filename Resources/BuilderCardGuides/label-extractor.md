# Label Extractor

> Builds binary target vector y from epoch event codes (TARGET OUT).

## Overview

**Label Extractor** reads epoch metadata and outputs **TARGET OUT**: one label per retained epoch. Parameters **Class 0** and **Class 1** define the positive/negative codes. Must align with feature cards (Bandpower / Vectorizer) so row counts match at **Train / Test Split**.

---

## When to use

- Supervised BCI / classification
- Before **Train / Test Split** TARGET IN
- Binary motor imagery or two-class paradigms

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Epochs | Same epoch bundle as feature card |
| TARGET OUT | Labels | y vector aligned with DATA rows |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Class 0 | text | 1 | First class code |
| Class 1 | text | 2 | Second class code |

---

## Pipeline placement

**Epoching** -> **Label Extractor** -> **Split** TARGET IN. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

---

## Run workflow

- Match codes to your EVENT MAPPER / markers
- Run after epoching
- Connect TARGET OUT to **Split**

---

## Monitors / VIEW IN

Verify class balance in Run log after Split.

---

## Tips & pitfalls

- Only two classes supported in default pipeline
- Epochs without class codes are dropped upstream
- Keep codes consistent across feature and label cards

---

## Technical reference

filterType `MlLabelExtractor`. Step `label_extractor` in `ml_pipeline_run.py`.

---

### BUILDER execution context for Label Extractor

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Supervised BCI / classification; Before **Train / Test Split** TARGET IN; Binary motor imagery or two-class paradigms.

**Pipeline:** **Epoching** -> **Label Extractor** -> **Split** TARGET IN. Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> **Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> **Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `MlLabelExtractor`. Step `label_extractor` in `ml_pipeline_run.py`.

**Monitor linkage:** Verify class balance in Run log after Split.

**Operator notes:** Only two classes supported in default pipeline Epochs without class codes are dropped upstream