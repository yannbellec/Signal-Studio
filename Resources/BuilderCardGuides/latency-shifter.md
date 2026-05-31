# Latency Shifter

> Shift selected event onsets in milliseconds (display/audio latency correction).

## Overview

**LATENCY SHIFTER** adds a constant ms offset to chosen event types to compensate for stimulus delivery delay (LCD, audio buffer). A timeline preview helps verify shifted onsets relative to EEG. Critical for accurate ERP peak latency measurement.

---

## When to use

- Known stimulus delay from photodiode calibration
- Aligning triggers to perceived stimulus
- ERP peak latency studies

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Markers stream | EEG + markers |
| OUT | Shifted markers | Corrected event times |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Target events | list | all | Which codes to shift |
| Shift (ms) | float | 0 | Signed offset in milliseconds |

---

## Pipeline placement

After **EVENT MAPPER**, before **Epoching** or **Behavioral Linker**.

---

## Run workflow

- Select event types to shift
- Enter ms offset (negative = earlier)
- Run and verify stem plot

---

## Monitors / VIEW IN

**VIEW OUT** → **Events Stem Monitor**.

---

## Tips & pitfalls

- Document correction in methods section
- Do not shift response markers unless intentional
- Combine with behavioral RT only after careful validation

---

## Technical reference

filterType `LatencyShifter`, builtinId `LATENCY SHIFTER`.

---

### BUILDER execution context for Latency Shifter

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Known stimulus delay from photodiode calibration; Aligning triggers to perceived stimulus; ERP peak latency studies.

**Pipeline:** After **EVENT MAPPER**, before **Epoching** or **Behavioral Linker**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `LatencyShifter`, builtinId `LATENCY SHIFTER`.

**Monitor linkage:** **VIEW OUT** → **Events Stem Monitor**.

**Operator notes:** Document correction in methods section Do not shift response markers unless intentional