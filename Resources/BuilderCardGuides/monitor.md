# Monitor

> Generic viewport for library charts attached to VIEW OUT.

## Overview

The **Monitor** card is a general-purpose viewer slot in **07_Viewers/1_Realtime_&_Raw**. Connect **VIEW IN** from any upstream **VIEW OUT** to display the compatible chart exported by that processing stage. It does not run MNE Python itself; it renders payloads already prepared in the pipeline preview path.

---

## When to use

- Flexible chart display
- Debugging VIEW OUT wiring
- Placeholder while building graphs

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Preview | From upstream VIEW OUT |
| — | — | Display only |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Zoom | toggle | On | Enable pan/zoom if supported |

---

## Pipeline placement

Any branch; parallel to processing chain via VIEW ports.

---

## Run workflow

- Connect VIEW IN to upstream VIEW OUT
- Select monitor subtype if inspector offers chart mode
- No Run required for live preview paths

---

## Monitors / VIEW IN

N/A — this card consumes **VIEW IN** only.

---

## Tips & pitfalls

- Match monitor type to data (PSD vs raw trace)
- If blank, confirm upstream card executed or preview is active

---

## Technical reference

filterType `Monitor`, builtinId `MONITOR`. Generic viewer host.

---

### Working with Monitor

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

N/A — this card consumes **VIEW IN** only.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.