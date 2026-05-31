# Trial Map (ERP Image)

> Trial-by-trial heatmap: time x trial x amplitude for ICA and rejection QC.

## Overview

**Trial Map** shows single-channel ERP images (red positive, blue negative) across trials. Ideal for spotting outlier epochs before **AutoReject** and for ICA cleaning review.

---

## When to use

- Single-channel trial QC
- Detecting drift or bursts
- ICA artifact screening

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| VIEW IN | Epochs preview | From Epoching or filtered EEG |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Channel | selector | first EEG | Plotted channel |
| Time window | ms | -200…800 | Display range |

---

## Pipeline placement

After **Epoching** or on continuous data with markers.

---

## Run workflow

- Connect VIEW IN
- Pick channel with most artifacts
- Scroll trials if supported

---

## Monitors / VIEW IN

**VIEW IN** from **Epoching** VIEW OUT or EEG with markers.

---

## Tips & pitfalls

- One bad trial appears as horizontal stripe
- Compare with Reject Log after AutoReject

---

## Technical reference

filterType `TrialMapMonitor`, builtinId `TRIAL MAP`.

---

### Working with Trial Map (ERP Image)

Viewer cards live under **07_Viewers** and are designed for inspection, not modification of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's **VIEW OUT**.

**VIEW IN** from **Epoching** VIEW OUT or EEG with markers.

If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with `result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and (3) parameters such as channel name, time window, or event filter match the upstream data.