# PSD Welch Monitor (2D)

> Line plot of Welch PSD from PSD Welch Run output.

## Overview

**PSD Welch Monitor** plots frequency vs power from `psd_welch_monitor.json` after the **PSD Welch** MNE Run. Supports dB or uV^2/Hz scaling.

---

## When to use

- Resting spectral peaks
- Alpha peak frequency QC
- Compare conditions

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Welch JSON | From PSD Welch after Run |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Scale | menu | dB | dB vs linear |
| Channel overlay | toggle | Off | Show all channels vs grand mean |

---

## Pipeline placement

After **PSD Welch**.

---

## Run workflow

- Run PSD Welch on epochs
- Connect VIEW IN
- Toggle dB for wide dynamic range

---

## Monitors / VIEW IN

**VIEW IN** ← **PSD Welch** VIEW OUT.

---

## Tips & pitfalls

- Requires epoching upstream on processing card
- Line noise dips should match notch settings

---

## Technical reference

filterType `PsdWelchMonitor`. Reads psd_welch_monitor.json.

---

### Working with PSD Welch Monitor (2D)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **PSD Welch** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.