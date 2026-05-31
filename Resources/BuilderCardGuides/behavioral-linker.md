# Behavioral Linker

> Create meta-events from temporal rules (A then B within window, or NOT for omissions).

## Overview

**BEHAVIORAL LINKER** (sequence linker) generates synthetic event codes when a pattern occurs: event A followed by B within **T_min–T_max** ms, or **NOT** rules for omitted responses. Useful for deriving correct-trial markers, error trials, or composite conditions without offline scripting.

---

## When to use

- Defining correct-trial meta-markers
- Omission/error trial tagging
- Linking stimulus and response codes

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Markers | Mapped event stream |
| OUT | Extended markers | Original plus meta-events |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Rule A | code | — | First event in sequence |
| Rule B | code | — | Second event |
| T_min (ms) | float | 0 | Minimum A→B interval |
| T_max (ms) | float | 2000 | Maximum A→B interval |
| Output code | code | meta | New marker for matches |
| NOT mode | toggle | Off | Fire when B absent in window |

---

## Pipeline placement

After **EVENT MAPPER**, before **Epoching**.

---

## Run workflow

- Configure A/B window
- Set output meta-code
- Run; inspect **Events Stem Monitor**

---

## Monitors / VIEW IN

**VIEW OUT** → **Events Stem Monitor**.

---

## Tips & pitfalls

- Window bounds affect trial counts strongly
- Preview before epoching rare meta-events
- Avoid overlapping rules without priority

---

## Technical reference

filterType `BehavioralLinker`, builtinId `BEHAVIORAL LINKER`.

---

### BUILDER execution context for Behavioral Linker

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Defining correct-trial meta-markers; Omission/error trial tagging; Linking stimulus and response codes.

**Pipeline:** After **EVENT MAPPER**, before **Epoching**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** filterType `BehavioralLinker`, builtinId `BEHAVIORAL LINKER`.

**Monitor linkage:** **VIEW OUT** → **Events Stem Monitor**.

**Operator notes:** Window bounds affect trial counts strongly Preview before epoching rare meta-events