# MNE Threshold Raw View

> Stacked continuous EEG with BAD epoch overlays from MNE Threshold Reject.

## Overview

**MNE Threshold View** reproduces MNE raw plotting with highlighted BAD segments or dropped epochs from threshold rejection. Inspect per-channel failures.

---

## When to use

- Threshold tuning
- Verifying BAD annotations
- Continuous data QC

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Raw + BAD | From MNE Threshold after Run |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Scale (uV) | float | auto | Vertical scaling |
| Channel grouping | menu | type | Group by EEG/EOG |

---

## Pipeline placement

After **MNE Threshold Reject**.

---

## Run workflow

- Run threshold card
- Connect VIEW IN
- Adjust thresholds and re-Run if needed

---

## Monitors / VIEW IN

**VIEW IN** ← **MNE Threshold Reject** VIEW OUT.

---

## Tips & pitfalls

- EOG channels often trigger first
- Zoom to single epoch events

---

## Technical reference

filterType `MneThresholdMonitor`.

---

### Working with MNE Threshold Raw View

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **MNE Threshold Reject** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.