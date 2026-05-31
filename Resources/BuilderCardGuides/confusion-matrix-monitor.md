# Confusion Matrix Monitor

Judge of peace for your SVM pipeline: shows **how** the model errs, not only accuracy.

## Inputs (magenta TARGET ports)

| Port | Connect from | Manifest |
|------|----------------|----------|
| **PRED** | Model Predict → PRED OUT | `y_pred.npy` |
| **TRUTH** | Train/Test Split → port 1 (`y te`) | `y_test.npy` |

Run the ML pipeline upstream first so manifests exist.

## Parameters

- **Normalize** — cells show row-wise **percentages**; off shows raw counts.
- Diagonal (correct) lights up white/neon; off-diagonal errors stay dark grey or red when large.

## Engine

`sklearn.metrics.confusion_matrix` via `scripts/ml_confusion_matrix.py`.
