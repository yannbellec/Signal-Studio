# Leakage & Integrity Auditor

Place this card **after Train / Test Split** and **before Standard Scaler or Model Fit**.

## Inputs

| Port | Connect from Split |
|------|-------------------|
| TRAIN DATA (cyan) | X tr — port 0 |
| TEST DATA (cyan) | X te — port 1 |
| TARGET (magenta) | y tr — port 0 (optional if split manifest has labels) |

## Four checks

1. **Temporal** — Uses `epoch_onsets_sec` from `epochs_meta.json` and split indices. Fails if test trials overlap train time (EEG should be chronological: train on past, test on future).
2. **Scaler** — Flags test data with global mean ≈ 0 and variance ≈ 1 (sign of scaling before split).
3. **Duplicates** — Exact matches between train and test tensors.
4. **Classes** — Warns on imbalanced train or non-representative / single-class test (use stratified split).

## Parameters

- **Temporal margin** — Minimum seconds between last train trial and first test trial.
- **Strict scaler** — Tighter detection of z-scored test sets.
- **Block Model Fit** — When red, Model Fit refuses to run until the pipeline is fixed.

## Outputs

Pass-through **X tr / X te / y tr / y te** for downstream Scaler or Fit.
