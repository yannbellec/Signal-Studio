# Averaging Joint (plot_joint)

> MNE plot_joint: butterfly ERP plus scalp topographies at peaks.

## Overview

**Averaging Joint Monitor** displays combined butterfly and topomap layout from averaged evoked data produced by the **Averaging** Run step.

---

## When to use

- Publication ERP figures
- Peak latency/topography review
- Condition grand averages

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | evoked.fif | From Averaging after Run |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Topomap times | ms | auto | Scalp map time points |
| Channel highlight | list | — | Emphasized traces |

---

## Pipeline placement

After **Averaging** Run.

---

## Run workflow

- Run Averaging
- Connect VIEW IN
- Scrub peak times

---

## Monitors / VIEW IN

**VIEW IN** ← **Averaging** VIEW OUT after Run.

---

## Tips & pitfalls

- Needs montage for topomaps
- Empty → Run Averaging first

---

## Technical reference

filterType `AveragingJointMonitor`. MNE plot_joint layout.

---

### Working with Averaging Joint (plot_joint)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Averaging** VIEW OUT after Run.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.