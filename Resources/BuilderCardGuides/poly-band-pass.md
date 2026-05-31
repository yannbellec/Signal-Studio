# Poly Band Pass

> Extract multiple EEG bands in parallel with shared filter design; combine by average or sum.

## Overview

**Poly Band Pass** toggles Delta, Theta, Alpha, Beta, and Gamma bands independently, each with fixed canonical ranges. **Combine** mode averages or sums selected bands into one output stream. Shared **Order**, **Architecture**, and **Phase** apply to all bands. Ideal for multi-band feature pipelines without duplicating filter cards.

---

## When to use

- Multi-band power features
- Comparing several oscillation bands in one branch
- BCI pipelines needing theta+alpha+beta

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG | Upstream pipeline output |
| OUT | Multi-band or combined EEG | Processed stream for next card |
| VIEW OUT | Multi-band or combined EEG | Preview port for viewer cards |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Delta | toggle | Off | 0.5–4 Hz |
| Theta | toggle | Off | 4–8 Hz |
| Alpha | toggle | On | 8–13 Hz |
| Beta | toggle | On | 13–30 Hz |
| Gamma | toggle | Off | 30–100 Hz |
| Combine | menu | Average | Average or Sum selected bands |
| Order (slope) | int | 2 | Shared filter order |
| Architecture | menu | IIR | Shared design |
| Phase filter | menu | Zero-phase | Shared phase mode |

---

## Pipeline placement

After broad preprocessing; before feature extraction or **CSP** on specific bands.

---

## Run workflow

- Enable desired bands
- Choose **Combine** mode
- Inspect each band via **PSD Monitor** if split routing available

---

## Monitors / VIEW IN

**VIEW OUT** → **PSD Monitor** (verify band peaks).

---

## Tips & pitfalls

- Summing bands increases amplitude scale
- Disable unused bands for cleaner output
- Ranges are fixed; use **Band Pass** for custom single band

---

## Technical reference

filterType `PolyBandPass`, default `polyBandFreqCsv` holds band edges.

---

### BUILDER execution context for Poly Band Pass

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Multi-band power features; Comparing several oscillation bands in one branch; BCI pipelines needing theta+alpha+beta.

**Pipeline:** After broad preprocessing; before feature extraction or **CSP** on specific bands.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `PolyBandPass`, default `polyBandFreqCsv` holds band edges.

**Monitor linkage:** **VIEW OUT** → **PSD Monitor** (verify band peaks).

**Operator notes:** Summing bands increases amplitude scale Disable unused bands for cleaner output