# Figures used in the docs

Real EEG, not drawings. Made by `make_figures.py` with MNE-Python 1.12, mne-connectivity,
specparam 2.0 and scikit-learn, the same libraries the app's Python cards use.

Data: PhysioNet EEG Motor Movement/Imagery dataset (Schalk et al. 2004, Goldberger et al. 2000),
subject 1. Run 3 (real left / right fist movements, 64 channels, 160 Hz) for most figures;
runs 4, 8 and 12 (imagined fist movements) for `fig-tfr` and `fig-confusion`.

```
python make_figures.py S001R03.edf OUTDIR EEGBCI_DIR [only,these]
```

| Figure | What it shows | How it is computed |
|---|---|---|
| fig-events-epochs | events and the epochs cut around them | C3, band-pass 1-30 Hz, epochs -0.5 to 2 s |
| fig-car | 3 channels before and after common average reference | band-pass 1-40 Hz, same vertical scale, mean of 64 channels removed |
| fig-notch-lowpass | spectrum before and after a 60 Hz notch and a 30 Hz low-pass | Welch, 2 s windows, mean of 64 channels, dB re 1 µV^2/Hz |
| fig-ica | Fp1 before and after removing one ICA component | Picard ICA, 20 components, on 1-40 Hz data; removed: the component with the highest absolute correlation with Fp1 |
| fig-averaging | single epochs and their average at C4 | 15 epochs, baseline -0.5 to 0 s; band: mean +/- 1.96 standard errors |
| fig-threshold | largest peak-to-peak per epoch | max over the 64 channels of (max - min) in each epoch; threshold 500 µV for the example |
| fig-psd | mean power spectrum | Welch, 2 s windows; band: +/-1 SD over the 64 channels |
| fig-connectivity | alpha wPLI between 12 electrodes | mne-connectivity, wPLI, 8-13 Hz, 15 epochs |
| fig-specparam | spectrum split into a 1/f background and peaks | specparam, mean of O1, Oz, O2, 2-40 Hz, peak width 1-12 Hz, up to 6 peaks |
| fig-tfr | power change over time and frequency at C3, imagined right fist | Morlet, 6-35 Hz, cycles = f/2, baseline -1.0 to -0.2 s, percent change; 22 trials, no statistics |
| fig-confusion | left vs right imagined fist | CSP (4 components, log variance) + LDA, 7-30 Hz, 0.5-2.5 s, 5-fold stratified cross validation, 45 trials |

Checked with a naive reader test (a reviewer who sees only the image). Final scores: 4/5 for all
except fig-tfr (3/5: noisy with 22 trials and no statistics; its caption on the site says so).
