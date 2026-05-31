# Spectrogram Monitor

> ERSP / time-frequency map from continuous or filtered EEG VIEW OUT.

## Overview

**Spectrogram Monitor** displays time-frequency energy (ERSP-style) from the preview stream. Connect after **EEG Source** or temporal filters for continuous spectrograms. Tunable freq range in inspector.

---

## When to use

- Continuous time-frequency QC
- Visualizing filter effects
- Alpha/beta dynamics in raw data

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | TFR / spectrogram | From upstream VIEW OUT |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| fmin / fmax | Hz | 0–50 | Display band |
| Colormap | menu | viridis | Heatmap scale |

---

## Pipeline placement

Parallel to filtered EEG branch.

---

## Run workflow

- Connect VIEW IN from filter or source VIEW OUT
- Adjust freq limits
- No separate Run if preview active

---

## Monitors / VIEW IN

**VIEW IN** ← **VIEW OUT** of EEG or filter cards.

---

## Tips & pitfalls

- Differs from **Morlet TFR Monitor** which shows epoch-based Run output
- Window length affects resolution

---

## Technical reference

filterType `SpectrogramMonitor`. ERSP on preview path.

---

### Working with Spectrogram Monitor

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **VIEW OUT** of EEG or filter cards.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.