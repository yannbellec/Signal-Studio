# Common Spatial Pattern (CSP)

> Two-class spatial filter maximizing variance ratio between conditions (BCI / motor imagery).

## Overview

**CSP** finds spatial filters that maximize variance for one class while minimizing it for another. It uses epoch covariance estimates (empirical, Ledoit-Wolf, or OAS shrinkage) on labeled trials. Output virtual channels feed **Scatter Monitor** for separability checks. Requires two distinct class labels in markers and epoched data or internal epoch windows.

---

## When to use

- Motor imagery BCI feature extraction
- Validating class separability before classification
- Pair with **Scatter Monitor** after Run

---

## Inputs & outputs

| Port | Type | Description |
| --- | --- | --- |
| IN | Raw EEG + labels | Continuous or epoched data with class markers |
| OUT | CSP projections | Virtual channel time series |
| VIEW OUT | CSP features | Feature space for scatter plot |

---

## Parameters

| Parameter | Type | Default | Description |
| --- | --- | --- | --- |
| Active | toggle | On | Enable CSP |
| Components | int | 4 | Number of CSP patterns per class |
| Covariance | menu | empirical | empirical / Ledoit-Wolf / OAS |
| Shrinkage | float | 0.1 | Regularization strength |
| Cov epochs | int | auto | Epochs used for covariance |
| Epoch (s) | float | 1.0 | Window length for covariance epochs |
| Overlap % | int | 0 | Overlap between covariance epochs |
| Label mode | menu | tags | How class labels are read from markers |
| Class tags | text | 1|2 | Two condition codes or names |
| Log power | toggle | Off | Use log variance features |
| Norm trace | toggle | Off | Normalize covariance trace |
| Comp. order | menu | default | Component ordering scheme |

---

## Pipeline placement

After band-pass (e.g. 8–30 Hz) and **READ EVENTS** / **EVENT MAPPER**. Before classifiers.

---

## Run workflow

- Set **Class tags** to your two conditions
- Choose covariance estimator for small N
- Run card
- Connect **VIEW OUT** to **Scatter Monitor**

---

## Monitors / VIEW IN

**VIEW OUT** → **Scatter Monitor** (log10 variance per virtual channel, one point per epoch).

---

## Tips & pitfalls

- Needs balanced trials per class when possible
- Band-pass mu/beta before CSP for motor tasks
- Inspect scatter for outliers before training

---

## Technical reference

BuiltinId `CSP`, filterType `CSP`. Manual C++ execution; description references NEURICA Kestrel ICA parameter parity for advanced options.