# Basic Stats Report (t, p, df)

> Text report with t-statistic, p-value, df, and significance gauge.

## Overview

**Basic Stats Report** renders scipy test output from **Basic Stats** Run: t, p, df, green highlight when p < 0.05.

---

## When to use

- Hypothesis test readout
- Quick ROI statistics
- Supplemental report panel

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | stats JSON | From Basic Stats after Run |

---

## Pipeline placement

After **Basic Stats** dual-input Run.

---

## Run workflow

- Run Basic Stats with IN A/B
- Connect VIEW IN
- Record channel and window in lab notebook

---

## Monitors / VIEW IN

**VIEW IN** ← **Basic Stats** VIEW OUT.

---

## Tips & pitfalls

- Single channel/window only
- Correct for multiple comparisons separately

---

## Technical reference

filterType `BasicStatsReportMonitor`.

---

### Working with Basic Stats Report (t, p, df)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** ← **Basic Stats** VIEW OUT.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.