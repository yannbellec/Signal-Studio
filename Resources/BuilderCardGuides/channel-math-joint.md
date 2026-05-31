# Channel Math Joint (plot_joint)

> plot_joint layout for target-standard difference wave.

## Overview

**Channel Math Joint Monitor** shows butterfly + topomaps for difference evoked from **Channel Math** Run.

---

## When to use

- P300/MMN figures
- Difference wave topography
- Contrast visualization

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | evoked-diff | From Channel Math after Run |

---

## Pipeline placement

After **Channel Math**.

---

## Run workflow

- Run Channel Math
- Connect VIEW IN
- Compare peak topographies

---

## Monitors / VIEW IN

**VIEW IN** ← **Channel Math** VIEW OUT.

---

## Tips & pitfalls

- Both conditions must exist in epoch inputs
- Match baseline across conditions

---

## Technical reference

filterType `ChannelMathJointMonitor`.

---

### Working with Channel Math Joint (plot_joint)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Channel Math** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.