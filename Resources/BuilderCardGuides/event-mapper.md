# Event Mapper

> Remap, merge, or filter trigger codes into semantic condition labels.

## Overview

**EVENT MAPPER** edits the marker table on Run: map raw hardware codes to condition names, merge duplicates, and drop unmapped events. Essential when acquisition codes do not match analysis labels (e.g. map `101,102` → `target`). Output feeds **Epoching**, **Behavioral Linker**, and condition-specific stats cards.

---

## When to use

- Hardware codes differ from analysis labels
- Merging stimulus sub-codes
- Dropping practice or sync triggers

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG + markers | Upstream with markers.json |
| OUT | Relabeled markers | Updated markers for epoching |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Mapping table | table | — | Source code → label rows |
| Drop unmapped | toggle | Off | Remove events without mapping |

---

## Pipeline placement

After **READ EVENTS**, before **Latency Shifter**, **Behavioral Linker**, or **Epoching**.

---

## Run workflow

- Open mapping table in inspector
- Define source → target labels
- Run card
- Confirm with **Events Stem Monitor**

---

## Monitors / VIEW IN

**VIEW OUT** → **Events Stem Monitor**.

---

## Tips & pitfalls

- Keep a CSV backup of mapping rules
- Merged codes affect **Averaging** eventId filter
- Run mapper after every READ EVENTS refresh

---

## Technical reference

filterType `EventMapper`, builtinId `EVENT MAPPER`.

---

### BUILDER execution context for Event Mapper

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Hardware codes differ from analysis labels; Merging stimulus sub-codes; Dropping practice or sync triggers.

**Pipeline:** After **READ EVENTS**, before **Latency Shifter**, **Behavioral Linker**, or **Epoching**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `EventMapper`, builtinId `EVENT MAPPER`.

**Monitor linkage:** **VIEW OUT** → **Events Stem Monitor**.

**Operator notes:** Keep a CSV backup of mapping rules Merged codes affect **Averaging** eventId filter