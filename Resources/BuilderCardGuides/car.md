# Common Average Reference (CAR)

> Subtract the mean across EEG channels at each time sample (V_i = x_i - mean(x)).

> [!TIP]
> CAR is reversible in analysis order only if you keep a copy of the original reference.


## Overview

**CAR** re-references scalp EEG to the average of all included channels. It reduces shared noise and is standard before ERP, connectivity, and many spatial analyses. Processing runs in the C++ pipeline (manual execution card). Toggle **Active** to bypass. Optionally exclude marked bad channels from the mean via **Incl. excluded** and enforce a minimum channel count.

---

## When to use

- Standard ERP preprocessing
- Before CSP, connectivity, or topographic maps
- When reference mastoids/ears are unavailable or unsuitable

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
| Active | toggle | On | Enable CAR |
| Min channels | int | 1 | Minimum channels required to compute mean |
| Incl. excluded | toggle | Off | Include bad/excluded channels in average |

---

## Pipeline placement

After temporal filters (high-pass, notch), before **CSD**, **ICA**, or **Epoching**. Often: filters → **CAR** → **Epoching**.

---

## Run workflow

- Connect **IN** from upstream EEG
- Set **Min channels** (typical 8+)
- Run pipeline or execute card; CAR applies in-place on exported buffer

---

## Monitors / VIEW IN

**VIEW OUT** → **Topo Monitor** to inspect spatial distribution after re-referencing.

---

## Tips & pitfalls

- Apply CAR once; repeated CAR is usually unnecessary
- Drop EOG/ECG before CAR if they bias the mean
- CAR does not replace baseline correction on epochs

---

## Technical reference

BuiltinId `CAR`, filterType `CAR`. Implemented in BuilderGraph C++ signal path, not MNE Python.

---

### BUILDER execution context for Common Average Reference (CAR)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Standard ERP preprocessing; Before CSP, connectivity, or topographic maps; When reference mastoids/ears are unavailable or unsuitable.

**Pipeline:** After temporal filters (high-pass, notch), before **CSD**, **ICA**, or **Epoching**. Often: filters → **CAR** → **Epoching**.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** BuiltinId `CAR`, filterType `CAR`. Implemented in BuilderGraph C++ signal path, not MNE Python.

**Monitor linkage:** **VIEW OUT** → **Topo Monitor** to inspect spatial distribution after re-referencing.

**Operator notes:** Apply CAR once; repeated CAR is usually unnecessary Drop EOG/ECG before CAR if they bias the mean