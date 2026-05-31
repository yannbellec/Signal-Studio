# Manual Interpolation Topo (Repaired)

> Mini topoplot highlighting interpolated channels in red.

## Overview

**Manual Interpolation Topo** shows scalp map with repaired electrodes highlighted after **Manual Interpolation** Run.

---

## When to use

- Confirm spline repair locations
- QC bad channel picks
- Figure supplement for methods

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Topo summary | From Manual Interpolation after Run |

---

## Pipeline placement

After **Manual Interpolation**.

---

## Run workflow

- Run interpolation
- Connect VIEW IN
- Verify red markers match intended channels

---

## Monitors / VIEW IN

**VIEW IN** ← **Manual Interpolation** VIEW OUT.

---

## Tips & pitfalls

- Requires montage
- Too many reds → reconsider dropping trials

---

## Technical reference

filterType `ManualInterpolationTopoMonitor`.

---

### Working with Manual Interpolation Topo (Repaired)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Manual Interpolation** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.