# Basic Stats (T-Test / ANOVA)

> scipy ttest_ind / ttest_rel on trial mean amplitude in a channel and time window.

## Overview

**Basic Stats** runs `basic_stats_ttest_run.py`, extracting mean amplitude per trial in a specified **channel** and **time window (ms)**, then applying independent or paired t-tests between **IN A** and **IN B** epoch conditions. Outputs report JSON for **Basic Stats Report** monitor.

---

## When to use

- Simple condition comparisons on ROI amplitude
- Paired pre/post designs
- Hypothesis testing on single channel/window

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN A | Epochs | Condition A (`epochs_input_0.fif`) |
| IN B | Epochs | Condition B (`epochs_input_1.fif`) |
| OUT | Stats / mask | Result JSON and monitor payloads |
| VIEW OUT | Derived view | Optional preview for ERP overlay monitors |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Channel | text | Cz | Scalp channel name |
| T_start (ms) | float | 200 | Window start |
| T_end (ms) | float | 400 | Window end |
| Test | menu | ind | Independent vs paired t-test |

---

## Pipeline placement

Two **Epoching** branches → **IN A/B** → **Basic Stats** → report monitor.

---

## Run workflow

- Connect both epoch inputs
- Set channel and ms window around component
- Run script
- Link Basic Stats Report VIEW IN

---

## Monitors / VIEW IN

**Basic Stats Report** VIEW IN ← after Run (t, p, df gauge).

---

## Tips & pitfalls

- Window should capture peak of interest
- Multiple comparisons need correction elsewhere
- Check normality for small N

---

## Technical reference

Script: `scripts/basic_stats_ttest_run.py`. scipy.stats t-tests.

---

### BUILDER execution context for Basic Stats (T-Test / ANOVA)

Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), `params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in `BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs write `result.json` with `ok: false` and an error string in the BUILDER log.

**Typical use cases:** Simple condition comparisons on ROI amplitude; Paired pre/post designs; Hypothesis testing on single channel/window.

**Pipeline:** Two **Epoching** branches → **IN A/B** → **Basic Stats** → report monitor.

**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.

**Backend:** Script: `scripts/basic_stats_ttest_run.py`. scipy.stats t-tests.

**Monitor linkage:** **Basic Stats Report** VIEW IN ← after Run (t, p, df gauge).

**Operator notes:** Window should capture peak of interest Multiple comparisons need correction elsewhere