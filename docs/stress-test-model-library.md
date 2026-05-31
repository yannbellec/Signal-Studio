# Stress test — Model Library Builder (automatisé)

> **Tests manuels dans l’UI Builder :** voir [`guide-stress-test-model-library-builder.md`](guide-stress-test-model-library-builder.md) — guide pas-à-pas complet pour les 23 modèles.

Automated backend stress test for all **23** Model Library entries (Builder tab).

## Quick start

```bash
# 1. Download datasets (D1 PhysioNet + D2 BCI IV 2a)
./scripts/download_stress_test_datasets.sh

# 2. Verify Python (bundled venv)
third_party/signalstudio_venv/bin/python scripts/verify_signalstudio_python.py

# 3. Run full stress suite
third_party/signalstudio_venv/bin/python scripts/stress_test_model_library.py \
  --data-root ~/SignalStudioTestData
```

Reports are written to:

- [`stress-test-model-library-results.md`](stress-test-model-library-results.md)
- [`stress-test-model-library-results.json`](stress-test-model-library-results.json)

## What is tested

| Category | Models | Backend |
|----------|--------|---------|
| ML classique | svm, riemann, fbcsp, xdawn | `ml_pipeline_run.py` |
| DL BCI | eegnet, deepconvnet, shallowconvnet, eeg_tcnet, eeg_conformer, tsception, eeg_transformer, gnn | `dl_pipeline_run.py` |
| DL spécialisé | riemann_ae, snn, domain_adapt, generative | `dl_pipeline_run.py` |
| Utilitaires | bandpower_extractor, epochs_vectorizer, label_extractor, standard_scaler, train_test_split, model_fit, model_predict | `ml_pipeline_run.py` |

Datasets:

- **D1-MI** — PhysioNet `S001R03.edf` (motor imagery, short epochs)
- **D2-MI** — BCI Competition IV 2a `A01T.gdf` (long 0–4 s MI, domain adapt)
- **D3-ERP** — synthetic P300 (xDAWN)
- **D4-REST** — synthetic resting segments (AE, generative)

## Options

```bash
# Faster smoke run (fewer DL epochs / variations)
third_party/signalstudio_venv/bin/python scripts/stress_test_model_library.py --quick
```

## Known gaps documented by the suite

- **GNN Predict**: `step_neural_net_predict` has no GNN branch; stress test validates **fit** only.
- **EEG-TCNet on D1**: short PhysioNet window collapses temporal dim; long-window test runs on D2-MI.
- **BCI event codes**: GDF annotations `769`/`770` map to MNE integer codes `7`/`8` — use `bci_class_codes` in epochs meta or auto-from-file in UI.

## Manual GUI validation

After a green backend run, spot-check in Builder:

1. EEG Source → NOTCH → HIGH PASS → CAR → READ EVENTS → Epoching
2. Model Library → place workflow → Run
3. Confirm monitors (Confusion Matrix, Training History, etc.) render

See the attached plan for per-model parameters and expected outcomes.
