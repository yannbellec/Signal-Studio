# Low Pass Filter

> Low-pass temporal filter for EEG frequency band limiting.

## Overview

The **Low Pass Filter** card limits signal content below the cutoff using IIR or FIR design with optional zero-phase filtering. **Transition band (dF)** controls roll-off sharpness. IIR is faster; FIR gives linear phase. Standard ERP preprocessing uses high-pass ~0.1–1 Hz and low-pass ~30–40 Hz.

---

## When to use

- Anti-alias before downsampling
- Standard ERP band limiting
- Before ICA or spectral analysis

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
| Active | toggle | On | Enable or bypass filter |
| Cutoff (fc) | Hz | 40 | Low-pass corner (typical 30–70 Hz for ERP) |
| Order (slope) | int | 2 | Filter order / steepness |
| Architecture | menu | IIR | IIR (real-time) or FIR (linear phase) |
| Phase filter | menu | Zero-phase | Causal vs zero-phase (0ph) filtering |
| Trans. band (dF) | Hz | 6 | Transition bandwidth |

---

## Pipeline placement

High Pass early (after source), Low Pass after Notch. Typical: HP → Notch → LP.

---

## Run workflow

- Set **Cutoff (fc)** and **Order**
- Choose **Zero-phase** for offline ERP
- Preview with **PSD Monitor**

---

## Monitors / VIEW IN

**VIEW OUT** → **PSD Monitor**, **Spectrogram Monitor**.

---

## Tips & pitfalls

- Do not high-pass above 1 Hz if slow ERP components matter
- Match low-pass to analysis band
- FIR needs longer transients at epoch edges

---

## Technical reference

BuiltinId `LOW PASS`. Params align with BuilderStrings high/low pass labels.

---

### BUILDER execution context for Low Pass Filter

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Anti-alias before downsampling; Standard ERP band limiting; Before ICA or spectral analysis.

**Pipeline:** High Pass early (after source), Low Pass after Notch. Typical: HP → Notch → LP.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** BuiltinId `LOW PASS`. Params align with BuilderStrings high/low pass labels.

**Monitor linkage:** **VIEW OUT** → **PSD Monitor**, **Spectrogram Monitor**.

**Operator notes:** Do not high-pass above 1 Hz if slow ERP components matter Match low-pass to analysis band