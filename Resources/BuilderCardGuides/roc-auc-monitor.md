# ROC & AUC Monitor (Advanced)

Evaluate classifier robustness across decision thresholds using **class probabilities**, not hard labels alone.

## Requirement: `y_prob`

**Model Predict** must export `y_prob.npy` via `sklearn.svm.SVC.predict_proba()` (`probability=True` is already set in `ml_pipeline_run.py`). After updating, **re-Run Model Predict** so the PRED manifest includes `y_prob`.

## Inputs (magenta ports)

| Port | Connect from | Data |
|------|----------------|------|
| **PRED** | Model Predict | `y_pred` + **`y_prob`** |
| **TRUTH** | Train/Test Split port 1 | `y_test` |

## Plot

- **X** — False Positive Rate (FPR)
- **Y** — True Positive Rate (TPR)
- **Gray dashed diagonal** — random classifier (AUC = 0.50)
- **Cyan curve** — your model (OvR per class; macro AUC when 3+ classes)

## Engine

`sklearn.metrics.roc_curve` + `auc` / `roc_auc_score` via `scripts/ml_roc_auc.py`.
