# Drop Channels Monitor (Summary)

> Channel list before/after drop.

## Overview

**Drop Channels Monitor** displays QC text and metrics from the **Drop Channels** MNE Run step. Connect **VIEW IN** to the matching processing card **VIEW OUT** after a successful Run.

---

## When to use

- Verify Drop Channels results
- Document pipeline provenance
- Quick sanity checks

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Summary JSON | From Drop Channels after Run |

---

## Pipeline placement

Parallel to **Drop Channels**.

---

## Run workflow

- Run **Drop Channels**
- Connect VIEW IN
- Read counts in inspector

---

## Monitors / VIEW IN

**VIEW IN** ← **Drop Channels** VIEW OUT after Run.

---

## Tips & pitfalls

- Re-Run upstream if values unexpected
- Compare with Export Monitor for file taps

---

## Technical reference

filterType `DropChannelsMonitor` pattern. QC summary monitor.

---

### Working with Drop Channels Monitor (Summary)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Drop Channels** VIEW OUT after Run.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.