# Evoked Potentials (ERP)

> Butterfly ERP plot with baseline, SEM, and optional dual conditions.

> [!TIP]
> Link after Cluster Permutation Run to color significant time-channel points.


## Overview

**ERP Monitor** plots grand-average waveforms (-200 to +800 ms typical) with optional SEM shading and dual condition overlays. Can display cluster permutation significance mask when linked after **Cluster Permutation** Run.

---

## When to use

- Standard ERP review
- Cluster mask overlay
- Multi-condition comparison

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Evoked / mask | From Averaging or Cluster Permutation |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Time range | ms | -200…800 | Plot window |
| Show SEM | toggle | On | Standard error shading |

---

## Pipeline placement

After **Averaging** or **Cluster Permutation**.

---

## Run workflow

- Run upstream processing
- Connect VIEW IN
- For stats overlay link after Cluster Permutation Run

---

## Monitors / VIEW IN

**VIEW IN** ← **Averaging** or **Cluster Permutation** VIEW OUT.

---

## Tips & pitfalls

- Significant points colored when mask linked
- Check baseline period

---

## Technical reference

filterType `ErpMonitor`. Supports cluster_permutation_monitor overlay.

---

### Working with Evoked Potentials (ERP)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Averaging** or **Cluster Permutation** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.