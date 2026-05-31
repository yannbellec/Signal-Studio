# Notch Filter

> Attenuate power-line frequency (50 or 60 Hz) and optional harmonics.

## Overview

The **Notch** card applies a narrow band-stop at the mains frequency (default 50 Hz, set 60 Hz for US recordings) with configurable **Q** and harmonic count. Zero-phase IIR is default for offline pipelines. Place after high-pass and before low-pass or band-specific analysis.

---

## When to use

- Line noise visible in raw PSD
- Before ICA (reduces one IC capturing line noise)
- European 50 Hz vs North American 60 Hz mains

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
| Frequency | Hz | 50 | Notch center frequency |
| Order | int | 2 | Filter order |
| Q | float | 30 | Quality factor (bandwidth) |
| Harmonics | int | 1 | Number of harmonic notches |
| Filter design | menu | BUT | Butterworth etc. |
| Zero-phase | toggle | On | Forward-backward filtering |

---

## Pipeline placement

Early chain: **High Pass** → **Notch** → **Low Pass** / **Band Pass** → spatial filters.

---

## Run workflow

- Set frequency to match acquisition country
- Enable harmonics if harmonics visible in PSD
- Verify with **PSD Monitor** on VIEW OUT

---

## Monitors / VIEW IN

**VIEW OUT** → **PSD Monitor** to confirm notch dip at line frequency.

---

## Tips & pitfalls

- Prefer notch over aggressive high-pass for line noise
- Check harmonics at 100/120 Hz
- Very high Q can ring transient responses

---

## Technical reference

BuiltinId `NOTCH`, filterType `Notch`. C++ IIR path in BuilderGraph.

---

### BUILDER execution context for Notch Filter

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Line noise visible in raw PSD; Before ICA (reduces one IC capturing line noise); European 50 Hz vs North American 60 Hz mains.

**Pipeline:** Early chain: **High Pass** → **Notch** → **Low Pass** / **Band Pass** → spatial filters.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** BuiltinId `NOTCH`, filterType `Notch`. C++ IIR path in BuilderGraph.

**Monitor linkage:** **VIEW OUT** → **PSD Monitor** to confirm notch dip at line frequency.

**Operator notes:** Prefer notch over aggressive high-pass for line noise Check harmonics at 100/120 Hz