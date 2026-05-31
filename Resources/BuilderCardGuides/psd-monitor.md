# Power Spectral Density (PSD)

> Welch PSD on continuous preview data: tune filters interactively.

## Overview

**PSD Monitor** computes/shows Welch PSD on the **VIEW OUT** preview path (continuous data), unlike **PSD Welch Monitor** which displays epoch-based Run output. Use to tune **Notch** and **Band Pass**.

---

## When to use

- Raw spectral QC
- Line noise check
- Filter verification

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Raw EEG | From VIEW OUT |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| fmax | Hz | 50 | Display limit |
| Unit | menu | dB | uV^2/Hz or dB |

---

## Pipeline placement

Parallel to preprocessing.

---

## Run workflow

- Connect VIEW IN to source or filter VIEW OUT
- Adjust band limits live

---

## Monitors / VIEW IN

**VIEW IN** ← any **VIEW OUT** on continuous branch.

---

## Tips & pitfalls

- Not a substitute for epoch Welch Run in publications
- Window length affects resolution

---

## Technical reference

filterType `PsdMonitor`. Continuous Welch on preview.

---

### Working with Power Spectral Density (PSD)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← any **VIEW OUT** on continuous branch.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.