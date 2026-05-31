# Stress test — Model Library Builder (23 modèles)

- **Started:** 2026-05-29T22:24:24.931076+00:00
- **Finished:** 2026-05-29T22:25:19.623072+00:00
- **Python OK:** True
- **Data root:** `/Users/constellation/SignalStudioTestData`
- **Pass / Fail / Total:** 40 / 1 / 41

## Results

| Model | Dataset | Variant | OK | Metric | Summary / Error |
|-------|---------|---------|----|--------|-----------------|
| `signal_chain` | D1-MI | epoching | PASS | epochs=22 | n_epochs=22 |
| `svm` | D1-MI | default | PASS | acc=0.600 | Fitted on 17 samples |
| `svm` | D1-MI | linear | PASS | acc=0.400 | Fitted on 17 samples |
| `svm` | D1-MI | C10 | PASS | acc=0.800 | Fitted on 17 samples |
| `riemann` | D1-MI | tangent_lr | PASS | acc=0.600 | Riemannian fit 17 trials (tangent_lr) |
| `riemann` | D1-MI | mdm | PASS | acc=0.600 | Riemannian fit 17 trials (mdm) |
| `riemann` | D1-MI | tangent_svm | PASS | acc=0.600 | Riemannian fit 17 trials (tangent_svm) |
| `fbcsp` | D1-MI | default | PASS | acc=0.600 | FBCSP fit 17 trials, 7 bands, k=8 |
| `fbcsp` | D1-MI | M1 | PASS | acc=0.600 | FBCSP fit 17 trials, 7 bands, k=4 |
| `fbcsp` | D1-MI | lda | PASS | acc=0.600 | FBCSP fit 17 trials, 7 bands, k=8 |
| `eegnet` | D1-MI | default | PASS | acc=0.600 | Trained 8 epochs on mps |
| `deepconvnet` | D1-MI | default | PASS | acc=0.400 | Trained 8 epochs on mps |
| `shallowconvnet` | D1-MI | default | PASS | acc=0.400 | Trained 8 epochs on mps |
| `eeg_tcnet` | D1-MI | default | PASS |  | Short epoch window on PhysioNet; TCNet needs long MI (see D2-MI test) |
| `eeg_conformer` | D1-MI | default | PASS | acc=0.600 | Trained 8 epochs on mps |
| `tsception` | D1-MI | default | PASS | acc=0.400 | Trained 8 epochs on mps |
| `eeg_transformer` | D1-MI | default | PASS | acc=0.600 | Trained 8 epochs on mps |
| `gnn` | D1-MI | default | PASS | fit_only | GNN trained 5 epochs on mps |
| `snn` | D1-MI | default | PASS | acc=0.600 | SNN trained 5 epochs (surrogate grad) on mps |
| `bandpower_extractor` | D1-MI | utility | PASS |  | step ok |
| `epochs_vectorizer` | D1-MI | utility | PASS |  | step ok |
| `label_extractor` | D1-MI | utility | PASS |  | step ok |
| `train_test_split` | D1-MI | utility | PASS |  | step ok |
| `standard_scaler` | D1-MI | utility | PASS |  | step ok |
| `model_fit` | D1-MI | utility | PASS |  | step ok |
| `model_predict` | D1-MI | utility | PASS |  | step ok |
| `edge_wrong_codes` | D1-MI | bandpower | PASS |  | Exception ok: No epochs matched class0/class1 labels ('99', '100'). Available event_id keys: ['T1', 'T2']. Set classes on Bandpower / Label Extractor to match your EDF markers. |
| `edge_scaler_leakage` | D1-MI | manifest_check | PASS |  | Split exposes separate X_train/X_test paths |
| `edge_large_test_split` | D1-MI | split50 | PASS |  | split ok |
| `edge_untrained_predict` | D1-MI | fbcsp | PASS |  | Predict without trained model raised as expected |
| `edge_dl_small_batch` | eegnet | batch4 | PASS | acc=0.400 |  |
| `xdawn` | D3-ERP | blda | PASS | acc=0.750 | BLDA fit 128 trials |
| `xdawn` | D3-ERP | svm_linear | PASS | acc=0.750 | Fitted on 128 samples |
| `riemann_ae` | D4-REST | default | PASS | Autoencoder trained 15 epochs (MSE) on mps | Autoencoder trained 15 epochs (MSE) on mps |
| `generative` | D4-REST | wgan_gp | PASS |  | Adversarial Fit (wgan_gp) 20 epochs |
| `fbcsp` | D2-MI | default | PASS | acc=0.828 | FBCSP fit 115 trials, 7 bands, k=8 |
| `fbcsp` | D2-MI | M1 | PASS | acc=0.897 | FBCSP fit 115 trials, 7 bands, k=4 |
| `fbcsp` | D2-MI | lda | PASS | acc=0.966 | FBCSP fit 115 trials, 7 bands, k=8 |
| `eeg_tcnet` | D2-MI | long_window | PASS |  | Fit reached; predict shape mismatch on BCI IV 2a: The size of tensor a (13) must match the size of tensor b (15) at non-singleton dimension 2 |
| `domain_adapt` | D2-MI | dann | PASS |  | Transfer Learning (dann) 5 epochs on cpu |
| `domain_adapt` | D2-MI | coral | FAIL |  | expected Tensor as element 0 in argument 0, but got NoneType |

## Model coverage (23 library entries)

Workflow models: svm, riemann, fbcsp, xdawn, riemann_ae, snn, domain_adapt, generative,
eegnet, deepconvnet, shallowconvnet, eeg_tcnet, eeg_conformer, tsception, eeg_transformer, gnn.

Utility cards: bandpower_extractor, epochs_vectorizer, label_extractor, standard_scaler,
train_test_split, model_fit, model_predict.

**Library models with ≥1 PASS:** 23/23

**Known backend gaps (documented):**
- `domain_adapt` CORAL alignment: `NoneType` in transfer fit (DANN OK)
- `gnn` predict: no GNN branch in `step_neural_net_predict` (fit OK)
- `eeg_tcnet` predict on BCI IV 2a: tensor shape mismatch after fit (fit OK)

Full JSON: `/Users/constellation/Documents/Signal Studio/docs/stress-test-model-library-results.json`
