# Dataset Source

> Batch pipeline entry: runs the connected workflow on every EEG file in a virtual FILES folder.

## Overview

**Dataset** replaces a single **EEG Source** when you want to process a whole folder (e.g. `D1-MI/`, `D2-MI/`) in one Run. On **Run**, Signal Studio expands the dataset into one pipeline job per file for the **signal chain**, then runs ML/DL according to **Processing Mode**.

Place a Dataset card by:

- Dragging a **folder row** from the Builder **Files** panel onto the canvas, or
- Dragging a **folder** from the OS onto the Builder canvas (imports + creates the card).

---

## Ports

| Port | Type | Description |
| --- | --- | --- |
| OUT | Signal (green) | Same as EEG Source — feeds NOTCH, READ EVENTS, Epoching, etc. |

---

## Parameters

| Parameter | Description |
| --- | --- |
| **Processing Mode** | **Per file (Independent)** — ML/DL runs once per file (classic BCI, SVM, FBCSP). **Pooled (Merged Dataset)** — epochs from all files are concatenated, then ML/DL runs **once** on the merged set (Deep Learning, domain adaptation, generative models). |
| folder | Virtual folder name from FILES sidebar |
| files | Number of EEG recordings in the folder tree |
| batch | Last batch summary |
| last_run | OK / fail counts from the last Run |

---

## Run behavior

1. Refreshes the file list from the linked folder (includes subfolders).
2. For each file: exports raw EEG to `rec_{N}/`, runs the signal chain (filter, epoch, reject, …).
3. **Per file mode:** ML/DL runs once per file using that file's work dir.
4. **Pooled mode:** harmonizes channels (intersection), sample rates (resample to lowest sfreq), and epoch length (crop to shortest), then merges all `epochs.fif` with **`subject_id`** per trial.
5. Runs ML/DL once on merged data (pooled) or per file (independent).
6. Updates the card with batch statistics.

Each recording keeps its own `builderResultsByRec_[N]` for the signal chain. Pooled ML artifacts live under `dataset_pool_{id}/`.

---

## When to use

| Mode | Best for |
| --- | --- |
| **Per file** | SVM, Riemann, FBCSP, xDAWN — patient-specific BCI; stress-testing a workflow file-by-file |
| **Pooled** | EEGNet, DeepConvNet, Transformers, GNN, domain adaptation, autoencoders, generative models — needs many trials across subjects |

Use a single **EEG Source** for interactive work on one file.

---

## Tips

- Import the folder first in **Files** (drag folder onto the panel) so paths and sidecars (`.edf.event`) are preserved.
- Connect the same downstream chain you would use for one EEG file.
- **Pooled** harmonizes files automatically before merge:
  - **Channels:** intersection of channel names (order from first file); extra channels are dropped per file. Empty intersection → clear error (no silent crash).
  - **Sample rate:** resample all files to the **lowest** sfreq among the dataset (MNE anti-aliasing). Mismatch without resample would crash — this is handled by default.
  - **Epoch length:** if trial lengths differ, crops to the shortest common length.
  - Put a **Resample** card upstream if you want a fixed target rate (e.g. 250 Hz) before pooling.
- **Domain adaptation:** use **Pooled** so Domain Splitter receives real `subject_id` per trial. Set **Target subject** on Domain Splitter to the held-out patient index (0 = first file in folder order).
- **Large datasets (RAM):** pooled merge uses **streaming** automatically when the merged set would exceed ~4 GB RAM budget. Data is written to `pool_epochs_data.f32` (memmap) instead of a monolithic in-memory `epochs.fif`. Only one file is loaded at a time during merge. Downstream DL tensorizer copies to `X.npy` in small chunks. For very large single files, use **Per file** mode or reduce recordings.
- Monitors show data for the active / primary recording; inspect pooled ML results via console and `dataset_pool_{id}/`.
