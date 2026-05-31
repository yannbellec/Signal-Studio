# CSP Feature Scatter

> 2D scatter of log10 CSP variance features; one point per epoch.

## Overview

**Scatter Monitor** plots CSP log-variance features for class separability after **CSP** card. One epoch = one point; colors by class.

---

## When to use

- BCI feature QC
- CSP hyperparameter tuning
- Outlier epoch detection

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | CSP features | From CSP VIEW OUT |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Components | pair | 1,2 | Which CSP dims to plot |
| Log scale | toggle | On | Log10 variance |

---

## Pipeline placement

After **CSP**.

---

## Run workflow

- Run CSP with valid class tags
- Connect VIEW IN
- Inspect class overlap

---

## Monitors / VIEW IN

**VIEW IN** ← **CSP** VIEW OUT.

---

## Tips & pitfalls

- Needs two classes in markers
- Run after band-pass for motor imagery

---

## Technical reference

filterType `ScatterMonitor`. Placeholder: Run after CSP.

---

### Working with CSP Feature Scatter

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **CSP** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.