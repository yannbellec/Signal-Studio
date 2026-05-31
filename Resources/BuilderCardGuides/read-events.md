# Read Events

> Load trigger/event markers from the EEG file (Run) or external marker file (Import).

> [!NOTE]
> Epoching fails without events: EEG → READ EVENTS → Epoching.


## Overview

**READ EVENTS** extracts event onsets and codes from the recording or an imported sidecar (CSV, PhysioNet `.edf.event`, etc.). On **Run**, embedded annotations/triggers are parsed into `markers.json` for downstream **Epoching**, **EVENT MAPPER**, and stem plots. For PhysioNet EEG Motor Movement (e.g. `S001R03.edf` + `S001R03.edf.event`), import the `.edf` in **EEG Source**; the companion `.edf.event` is merged automatically when it contains more events than the EDF header alone. Use **Import** on this card to load a sidecar directly (including `*.edf.event`).

---

## When to use

- Embedded triggers need parsing
- External marker file must align to EEG
- Before **Epoching** or **Events Stem Monitor**

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG | Timing reference stream |
| OUT | Raw EEG + markers | Same EEG with populated markers.json |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Source | menu | embedded | Embedded vs imported file |
| Import path | file | — | External marker file when importing |

---

## Pipeline placement

Branch from **EEG Source** early: **READ EVENTS** → **EVENT MAPPER** → **Epoching**.

---

## Run workflow

- Connect from **EEG Source**
- Click **Run** to parse embedded events, or **Import** external file
- Verify with **Events Stem Monitor** on VIEW OUT

---

## Monitors / VIEW IN

**VIEW OUT** → **Events Stem Monitor** (time vs trigger ID stem plot).

---

## Tips & pitfalls

- Check sample alignment after import
- Document trigger bit width and byte order
- Re-Run after swapping recordings

---

## Technical reference

filterType `EventRead`, builtinId `READ EVENTS`. Python loader via `events_loader.py` / `EventsImporter`.

---

### BUILDER execution context for Read Events

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Embedded triggers need parsing; External marker file must align to EEG; Before **Epoching** or **Events Stem Monitor**.

**Pipeline:** Branch from **EEG Source** early: **READ EVENTS** → **EVENT MAPPER** → **Epoching**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `EventRead`, builtinId `READ EVENTS`. Python loader via `events_loader.py` / `EventsImporter`.

**Monitor linkage:** **VIEW OUT** → **Events Stem Monitor** (time vs trigger ID stem plot).

**Operator notes:** Check sample alignment after import Document trigger bit width and byte order