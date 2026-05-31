# Brain 3D Monitor (Source Estimate)

> 3D cortical heat map from Source Estimate STC at peak time.

## Overview

**Brain 3D Monitor** renders a 3D brain mesh with source magnitude colors from LORETA/dSPM STC files written by **Source Estimate** Run.

---

## When to use

- Source localization QA
- Peak generator visualization
- Group figure prototyping

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | STC / PNG | From Source Estimate after Run |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Time (ms) | float | peak | Which time slice |
| Colormap limits | percent | auto | Clip hot spots |

---

## Pipeline placement

After **Source Estimate** on 07_Viewers/4_Results_3D.

---

## Run workflow

- Run Source Estimate with dual inputs
- Connect VIEW IN
- Scrub time to find peak

---

## Monitors / VIEW IN

**VIEW IN** ← **Source Estimate** VIEW OUT.

---

## Tips & pitfalls

- Requires forward + evoked inputs on processing card
- fsaverage mesh is template only

---

## Technical reference

filterType `SourceEstimateBrainMonitor`. 3D renderer in BuilderSourceEstimateBrainRenderer.

---

### Working with Brain 3D Monitor (Source Estimate)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Source Estimate** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.