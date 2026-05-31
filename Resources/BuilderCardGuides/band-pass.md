# Band Pass Filter

> Single EEG band filter with Delta/Theta/Alpha/Beta/Gamma presets and fine-tune corners.

## Overview

**Band Pass** isolates one frequency band using preset EEG bands (Delta through Gamma) or manual **Low (Hz)** / **High (Hz)** corners. Shares architecture and phase options with other temporal filters. Useful for band-limited ERP components, CSP, or oscillation-focused pipelines.

---

## When to use

- Alpha/beta band motor imagery
- Band-specific ERP or oscillation analysis
- Pre-CSP frequency limiting

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG | Upstream pipeline output |
| OUT | Raw EEG | Processed stream for next card |
| VIEW OUT | Raw EEG | Preview port for viewer cards |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| EEG band | preset | Alpha | Delta / Theta / Alpha / Beta / Gamma |
| Low (Hz) | float | 8 | Lower cutoff |
| High (Hz) | float | 13 | Upper cutoff |
| Order (slope) | int | 2 | Filter order |
| Architecture | menu | IIR | IIR or FIR |
| Phase filter | menu | Zero-phase | Causal or zero-phase |

---

## Pipeline placement

After high-pass and notch; before **CSP**, **Morlet TFR**, or connectivity band analysis.

---

## Run workflow

- Pick preset or set manual corners
- Run and verify with **PSD Monitor**
- Continue to analysis cards

---

## Monitors / VIEW IN

**VIEW OUT** → **PSD Monitor**, **Spectrogram Monitor**.

---

## Tips & pitfalls

- Preset corners are starting points; tune for your paradigm
- Wide bands reduce filter ringing
- Document band edges in publications

---

## Technical reference

BuiltinId `BAND PASS`, filterType `BandPass`. Preset index in `bandPreset` default.

---

### BUILDER execution context for Band Pass Filter

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Alpha/beta band motor imagery; Band-specific ERP or oscillation analysis; Pre-CSP frequency limiting.

**Pipeline:** After high-pass and notch; before **CSP**, **Morlet TFR**, or connectivity band analysis.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** BuiltinId `BAND PASS`, filterType `BandPass`. Preset index in `bandPreset` default.

**Monitor linkage:** **VIEW OUT** → **PSD Monitor**, **Spectrogram Monitor**.

**Operator notes:** Preset corners are starting points; tune for your paradigm Wide bands reduce filter ringing