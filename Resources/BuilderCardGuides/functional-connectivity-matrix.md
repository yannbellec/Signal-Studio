# Connectivity Matrix / Chord

> N x N coupling heatmap or chord diagram from Functional Connectivity Run.

## Overview

**Functional Connectivity Matrix** displays PLV/wPLI/correlation matrices as heatmap or chord layout (green = strong coupling).

---

## When to use

- Network visualization
- Band-specific connectivity
- Group comparison figures

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | FC matrix JSON | From Functional Connectivity after Run |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Layout | menu | heatmap | heatmap or chord |
| Threshold | float | 0.2 | Hide weak edges in chord |

---

## Pipeline placement

After **Functional Connectivity**.

---

## Run workflow

- Run FC on epochs
- Connect VIEW IN
- Toggle chord for sparse networks

---

## Monitors / VIEW IN

**VIEW IN** ← **Functional Connectivity** VIEW OUT.

---

## Tips & pitfalls

- Epoching required upstream
- wPLI recommended for EEG

---

## Technical reference

filterType `FunctionalConnectivityMonitor`. Key: functional-connectivity-matrix.

---

### Working with Connectivity Matrix / Chord

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Functional Connectivity** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.