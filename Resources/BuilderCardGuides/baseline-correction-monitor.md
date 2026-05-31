# Baseline Correction Monitor (Summary)

> ERP mean before/after baseline window.

## Overview

**Baseline Correction Monitor** displays QC text and metrics from the **Baseline Correction** MNE Run step. Connect **VIEW IN** to the matching processing card **VIEW OUT** after a successful Run.

---

## When to use

- Verify Baseline Correction results
- Document pipeline provenance
- Quick sanity checks

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Summary JSON | From Baseline Correction after Run |

---

## Pipeline placement

Parallel to **Baseline Correction**.

---

## Run workflow

- Run **Baseline Correction**
- Connect VIEW IN
- Read counts in inspector

---

## Monitors / VIEW IN

**VIEW IN** ← **Baseline Correction** VIEW OUT after Run.

---

## Tips & pitfalls

- Re-Run upstream if values unexpected
- Compare with Export Monitor for file taps

---

## Technical reference

filterType `BaselineCorrectionMonitor` pattern. QC summary monitor.

---

### Working with Baseline Correction Monitor (Summary)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Baseline Correction** VIEW OUT after Run.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.