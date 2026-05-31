# Morlet TFR Monitor (Heatmap)

> Time x frequency power heatmap from Morlet TFR Run.

## Overview

**Morlet TFR Monitor** shows induced power from `morlet_tfr_run.py` output as a 2D heatmap (time s x freq Hz).

---

## When to use

- Alpha suppression
- Beta rebound visualization
- Time-frequency ERP effects

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | TFR JSON | From Morlet TFR after Run |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Baseline mode | menu | logratio | Display normalization |
| fmax display | Hz | 40 | Colorbar limit |

---

## Pipeline placement

After **Morlet TFR**.

---

## Run workflow

- Run on epoched data
- Connect VIEW IN
- Adjust colormap scaling

---

## Monitors / VIEW IN

**VIEW IN** ← **Morlet TFR** VIEW OUT.

---

## Tips & pitfalls

- Epoch window must cover effect
- Differs from continuous Spectrogram Monitor

---

## Technical reference

filterType `MorletTfrMonitor`.

---

### Working with Morlet TFR Monitor (Heatmap)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Morlet TFR** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.