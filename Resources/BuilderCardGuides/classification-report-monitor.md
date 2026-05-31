# Classification Report (Metrics)

Copy-paste metrics for papers: no charts, only large typographic numbers from `sklearn.metrics.classification_report`.

## Inputs (magenta ports)

| Port | Connect from | Manifest |
|------|----------------|----------|
| **PRED** | Model Predict → PRED OUT | `y_pred` |
| **TRUTH** | Train/Test Split → port 1 (`y te`) | `y_test` |

Run the ML pipeline upstream first so manifests exist.

## Display

- **Accuracy** — global correct rate (%).
- **F1-Score (macro)** — balanced summary when classes are imbalanced.
- **Per class** — Precision, Recall, F1, support (`n=`).
- Footer — full sklearn text report (optional scroll in plot).

## Engine

`scripts/ml_classification_report.py` → `classification_report_monitor.json`.
