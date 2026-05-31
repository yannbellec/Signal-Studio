# Surface Laplacian (CSD)

> Spherical spline current source density (Perrin CSD) for sharper spatial focus.

> [!WARNING]
> CSD requires valid 3D electrode coordinates.


## Overview

**CSD** (surface Laplacian) estimates second spatial derivative of scalp potentials using a spherical spline model (Perrin et al.). It attenuates distant sources and emphasizes local activity, improving topographic interpretation. Parameters **Lambda**, **Spline m**, and **Head R** control regularization, spline order, and head radius. Requires channel locations for meaningful results.

---

## When to use

- ERP topographies need sharper peaks
- Reducing volume conduction blur
- Before **Topo Monitor** display of evoked maps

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
| Active | toggle | On | Enable CSD transform |
| Lambda | float | 1e-5 | Regularization (smoothing) |
| Spline m | int | 4 | Spline order m |
| Head R | float | 0.09 | Head radius in meters |

---

## Pipeline placement

After **CAR** and montage assignment; before **Epoching** or viewers. Needs 3D positions.

---

## Run workflow

- Ensure montage is set on recording
- Tune **Lambda** if maps are noisy (increase) or overly smooth (decrease)
- Connect **VIEW OUT** to **Topo Monitor**

---

## Monitors / VIEW IN

**VIEW OUT** → **Topo Monitor** (primary use case per card library).

---

## Tips & pitfalls

- Without digitized positions, CSD quality degrades
- Do not mix CSD with source localization on same data without care
- Compare CAR vs CSD topographies for interpretation

---

## Technical reference

BuiltinId `CSD`, filterType `CSD`. Spherical spline per Perrin; params map to `q`, spline order, head radius in defaults.

---

### BUILDER execution context for Surface Laplacian (CSD)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** ERP topographies need sharper peaks; Reducing volume conduction blur; Before **Topo Monitor** display of evoked maps.

**Pipeline:** After **CAR** and montage assignment; before **Epoching** or viewers. Needs 3D positions.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** BuiltinId `CSD`, filterType `CSD`. Spherical spline per Perrin; params map to `q`, spline order, head radius in defaults.

**Monitor linkage:** **VIEW OUT** → **Topo Monitor** (primary use case per card library).

**Operator notes:** Without digitized positions, CSD quality degrades Do not mix CSD with source localization on same data without care