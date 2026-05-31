# Topo Monitor

> Topographic scalp map viewer; connect VIEW OUT from EEG, CAR, CSD, or evoked stages.

## Overview

**Topo Monitor** renders 2D head topographies from spatial data on the preview port. Primary use after **CSD** or **CAR** per library description. Connect **VIEW IN** to upstream **VIEW OUT**.

---

## When to use

- Inspect spatial filters
- ERP scalp maps at a time slice
- QC after re-referencing

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Spatial field | From EEG/CSD/evoked VIEW OUT |

---

## Pipeline placement

Parallel to spatial processing cards.

---

## Run workflow

- Connect VIEW IN
- Scrub time if inspector provides slider
- Compare CAR vs CSD by switching upstream

---

## Monitors / VIEW IN

Connect **VIEW IN** ← **VIEW OUT** of **CSD**, **CAR**, or evoked cards.

---

## Tips & pitfalls

- Needs channel locations
- Use same montage as processing
- Empty plot → missing positions

---

## Technical reference

filterType `TopoMonitor`. Placeholder: Run to render topo.

---

### Working with Topo Monitor

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

Connect **VIEW IN** ← **VIEW OUT** of **CSD**, **CAR**, or evoked cards.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.