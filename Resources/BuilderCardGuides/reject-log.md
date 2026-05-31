# Reject Log Matrix (AutoReject)

> autoreject reject_log grid: good / bad / interpolated per channel and epoch.

## Overview

**Reject Log** visualizes the AutoReject decision matrix after Run. Green/good, red/bad, yellow/interpolated cells following autoreject conventions. Essential QC before averaging.

---

## When to use

- After AutoReject Run
- Tuning consensus threshold
- Documenting cleaning

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | reject_log.json | From AutoReject after Run |

---

## Pipeline placement

Parallel to **AutoReject** post-Run.

---

## Run workflow

- Run AutoReject
- Connect VIEW IN to AutoReject VIEW OUT
- Read summary counts in inspector

---

## Monitors / VIEW IN

**VIEW IN** ← **AutoReject** VIEW OUT (after Run).

---

## Tips & pitfalls

- Too much red → lower consensus or fix recording
- Compare with Trial Map

---

## Technical reference

filterType `AutoRejectLogMonitor`. Requires autoreject_run.py output.

---

### Working with Reject Log Matrix (AutoReject)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **AutoReject** VIEW OUT (after Run).

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.