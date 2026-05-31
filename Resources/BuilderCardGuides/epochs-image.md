# Epochs Image (Epoching)

> MNE-style epochs image: time x epoch index colormap.

## Overview

**Epochs Image** mirrors MNE `plot_epochs_image`: each row is a trial, x-axis is time, color is amplitude. Link **VIEW IN** to **Epoching** after Run or to EEG+markers preview.

---

## When to use

- Post-epoching QC
- Checking baseline alignment
- Trial count verification

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Epochs | From Epoching card |

---

## Pipeline placement

Immediately after **Epoching**.

---

## Run workflow

- Run Epoching first
- Connect VIEW IN
- Inspect pre-stimulus baseline striping

---

## Monitors / VIEW IN

**VIEW IN** ← **Epoching** VIEW OUT.

---

## Tips & pitfalls

- Vertical bands → synchronized artifacts
- Use before AutoReject to set expectations

---

## Technical reference

filterType `EpochingMonitor`, builtinId `EPOCHS IMAGE`.

---

### Working with Epochs Image (Epoching)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Epoching** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.