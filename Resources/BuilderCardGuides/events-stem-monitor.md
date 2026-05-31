# Events Stem Plot

> MNE-style stem plot: time vs trigger ID.

## Overview

**Events Stem Monitor** draws vertical stems at event onsets colored/labeled by trigger code. Connect to **READ EVENTS** or **EVENT MAPPER** VIEW OUT.

---

## When to use

- Marker alignment QC
- Verify EVENT MAPPER remaps
- Check LATENCY SHIFTER effect

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | markers | From event cards |

---

## Pipeline placement

On event branch parallel to processing.

---

## Run workflow

- Run READ EVENTS or EVENT MAPPER
- Connect VIEW IN
- Zoom to stimulus segment

---

## Monitors / VIEW IN

**VIEW IN** ← **READ EVENTS** or **EVENT MAPPER** VIEW OUT.

---

## Tips & pitfalls

- No events → run READ EVENTS first
- Import path must match EEG length

---

## Technical reference

filterType `EventsStemMonitor`.

---

### Working with Events Stem Plot

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **READ EVENTS** or **EVENT MAPPER** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.