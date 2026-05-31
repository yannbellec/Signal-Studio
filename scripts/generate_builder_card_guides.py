#!/usr/bin/env python3
"""Generate BUILDER card guide markdown files for Signal Studio."""
from __future__ import annotations

from pathlib import Path
from typing import Any

ROOT = Path(__file__).resolve().parents[1]
OUT_DIR = ROOT / "Resources" / "BuilderCardGuides"

EXPECTED_KEYS = [
    "eeg-source", "car", "csd", "csp", "ica", "notch", "high-pass", "low-pass", "band-pass",
    "poly-band-pass", "read-events", "event-mapper", "latency-shifter", "behavioral-linker",
    "resample", "drop-channels", "forward-model", "source-estimate", "baseline-correction",
    "cluster-permutation", "concatenate", "epoching", "auto-reject", "mne-threshold-reject",
    "averaging", "psd-welch", "morlet-tfr", "channel-math", "functional-connectivity",
    "basic-stats-ttest", "export-data", "manual-interpolation", "monitor", "topo-monitor",
    "spectrogram-monitor", "trial-map", "epochs-image", "reject-log", "mne-threshold-view",
    "averaging-joint", "psd-welch-monitor", "resample-monitor", "concatenate-monitor",
    "drop-channels-monitor", "forward-model-monitor", "brain-3d-monitor",
    "baseline-correction-monitor", "morlet-tfr-monitor", "channel-math-joint", "erp-monitor",
    "psd-monitor", "scatter-monitor", "events-stem-monitor", "manual-interpolation-topo",
    "functional-connectivity-matrix", "basic-stats-report", "export-monitor", "generic-tool",
    "svm", "svm-train", "bandpower-extractor", "epochs-vectorizer", "label-extractor",
    "standard-scaler", "train-test-split", "model-fit", "model-predict",
]


def _callout(kind: str, lines: list[str]) -> str:
    body = "\n".join(f"> {line}" for line in lines)
    return f"> [!{kind}]\n{body}\n"


def _table(headers: list[str], rows: list[list[str]]) -> str:
    lines = ["| " + " | ".join(headers) + " |", "| " + " | ".join(["---"] * len(headers)) + " |"]
    for row in rows:
        lines.append("| " + " | ".join(row) + " |")
    return "\n".join(lines)


def _bullets(items: list[str]) -> str:
    return "\n".join(f"- {x}" for x in items)


def _word_count(text: str) -> int:
    return len(text.split())


def _auto_extra(spec: dict[str, Any]) -> str:
    if spec.get("extra"):
        return spec["extra"]
    title = spec["title"]
    if spec.get("monitor"):
        return (
            f"### Working with {title}\n\n"
            "Viewer cards live under **07_Viewers** and are designed for inspection, not modification "
            "of the main processing stream. Wire **VIEW IN** from a compatible upstream **VIEW OUT**. "
            "For MNE Run cards, execute **Run** on the processing card first so monitor JSON, PNG, or "
            "evoked files exist in the work directory; then connect the monitor **VIEW IN** to that card's "
            "**VIEW OUT**.\n\n"
            f"{spec['monitors']}\n\n"
            "If the plot area shows a placeholder message, confirm (1) upstream Run succeeded with "
            "`result.json` ok=true, (2) VIEW cables are attached to VIEW ports (not IN/OUT), and "
            "(3) parameters such as channel name, time window, or event filter match the upstream data."
        )
    when = "; ".join(spec.get("when", [])[:3])
    tips = " ".join(spec.get("tips", [])[:2])
    return (
        f"### BUILDER execution context for {title}\n\n"
        "Processing cards stage data under each node's work directory: `meta.json` (sfreq, channels), "
        "`params.json` (inspector settings), and artifacts such as `epochs.fif` or monitor payloads. "
        "Press **Run** on the card (or the pipeline) to invoke the MNE Python backend listed in "
        "`BuilderRejectRunner.cpp`. Downstream cards read the latest successful outputs. Failed runs "
        "write `result.json` with `ok: false` and an error string in the BUILDER log.\n\n"
        f"**Typical use cases:** {when}.\n\n"
        f"**Pipeline:** {spec['pipeline']}\n\n"
        "**Run workflow recap:** Connect the main **IN** port from the compatible upstream stage, "
        "set parameters in the inspector, then Run. Attach **VIEW OUT** to realtime monitors when "
        "available; attach dedicated QC/result monitors to **VIEW IN** after Run completes.\n\n"
        f"**Backend:** {spec['technical']}\n\n"
        f"**Monitor linkage:** {spec['monitors']}\n\n"
        f"**Operator notes:** {tips}"
    )


def render(spec: dict[str, Any]) -> str:
    is_monitor = bool(spec.get("monitor"))
    parts = [f"# {spec['title']}", "", f"> {spec['summary']}", ""]
    for note in spec.get("notes", []):
        parts += [_callout("NOTE", [note]), ""]
    for tip in spec.get("tips_callout", []):
        parts += [_callout("TIP", [tip]), ""]
    for warn in spec.get("warnings", []):
        parts += [_callout("WARNING", [warn]), ""]
    parts += ["## Overview", "", spec["overview"], "", "---", ""]
    parts += ["## When to use", "", _bullets(spec["when"]), "", "---", ""]
    if spec.get("io"):
        parts += ["## Inputs & outputs", "", _table(["Port", "Type", "Description"], spec["io"]), "", "---", ""]
    if spec.get("params"):
        parts += ["## Parameters", "", _table(["Parameter", "Type", "Default", "Description"], spec["params"]), "", "---", ""]
    parts += ["## Pipeline placement", "", spec["pipeline"], "", "---", ""]
    parts += ["## Run workflow", "", _bullets(spec["run"]), "", "---", ""]
    parts += ["## Monitors / VIEW IN", "", spec["monitors"], "", "---", ""]
    parts += ["## Tips & pitfalls", "", _bullets(spec["tips"]), "", "---", ""]
    parts += ["## Technical reference", "", spec["technical"]]
    text = "\n".join(parts)
    lo = 250 if is_monitor else 400
    for _ in range(3):
        if _word_count(text) >= lo:
            break
        text += "\n\n---\n\n" + _auto_extra(spec)
    return text


def _spec(**kw: Any) -> dict[str, Any]:
    defaults = {
        "monitor": False, "notes": [], "tips_callout": [], "warnings": [], "extra": "",
        "io": [], "params": [],
    }
    defaults.update(kw)
    return defaults


def _std_io(in_type: str = "Raw EEG", out_type: str = "Raw EEG", view: bool = True) -> list[list[str]]:
    rows = [["IN", in_type, "Upstream pipeline output"], ["OUT", out_type, "Processed stream for next card"]]
    if view:
        rows.append(["VIEW OUT", out_type, "Preview port for viewer cards"])
    return rows


def _epoch_io(extra_in: str | None = None) -> list[list[str]]:
    rows = [["IN", "Raw EEG + markers", "Continuous data with events in work_dir"]]
    if extra_in:
        rows.append(["IN A / IN B", "Epochs", extra_in])
    rows += [["OUT", "Epochs", "MNE Epochs (`epochs.fif`) for downstream analysis"]]
    return rows


def _dual_epoch_io() -> list[list[str]]:
    return [
        ["IN A", "Epochs", "Condition A (`epochs_input_0.fif`)"],
        ["IN B", "Epochs", "Condition B (`epochs_input_1.fif`)"],
        ["OUT", "Stats / mask", "Result JSON and monitor payloads"],
        ["VIEW OUT", "Derived view", "Optional preview for ERP overlay monitors"],
    ]


def _filter_params(fc_label: str, fc_default: str, fc_desc: str) -> list[list[str]]:
    return [
        ["Active", "toggle", "On", "Enable or bypass filter"],
        [fc_label, "Hz", fc_default, fc_desc],
        ["Order (slope)", "int", "2", "Filter order / steepness"],
        ["Architecture", "menu", "IIR", "IIR (real-time) or FIR (linear phase)"],
        ["Phase filter", "menu", "Zero-phase", "Causal vs zero-phase (0ph) filtering"],
    ]


def build_cards() -> dict[str, dict[str, Any]]:
    cards: dict[str, dict[str, Any]] = {}

    cards["eeg-source"] = _spec(
        key="eeg-source", title="EEG Source",
        summary="Pipeline entry point: loads the active recording into BUILDER as continuous multichannel EEG.",
        overview=(
            "The **EEG Source** card is the root of every BUILDER graph. It binds the currently selected "
            "recording (EDF, BDF, XDF, CSV, EEGLAB, and other supported formats) and exposes continuous "
            "microvolt samples on **OUT** with channel names, sample rate, and montage metadata. Downstream "
            "cards consume this stream for filtering, events, epoching, and MNE Python analysis. The source "
            "itself has no Run button; exporting to the work directory happens when a downstream Run executes."
        ),
        when=["Starting any BUILDER pipeline", "Switching recordings in a multi-file project", "Previewing raw EEG before preprocessing"],
        io=[["—", "—", "Root node (no inputs)"], ["OUT", "Raw EEG", "Continuous multichannel data"], ["VIEW OUT", "Raw EEG", "Live preview for viewer cards"]],
        params=[["Recording", "selector", "active", "Loaded file feeding the graph"], ["Channel pick", "list", "all", "Optional subset before processing"]],
        pipeline="Far left of the graph. Typical chain: **EEG Source** → filters → **CAR**/**CSD** → **READ EVENTS** → **Epoching** → analysis.",
        run=["Select recording in inspector", "Connect **OUT** to first processor", "Attach **VIEW OUT** to monitors for inline preview", "Run downstream cards; `eeg.f32` and `meta.json` export automatically"],
        monitors="**VIEW OUT** → **Monitor**, **Topo Monitor**, **PSD Monitor**, **Spectrogram Monitor**, **Events Stem Monitor** (after events cards).",
        tips=["Confirm sfreq and channel count before ICA or source imaging", "Add **READ EVENTS** if markers are not embedded", "Drop non-EEG sensors with **Drop Channels** before ICA"],
        technical="C++ export writes `meta.json`, `eeg.f32`, optional `markers.json`. MNE scripts use `build_raw_from_workdir()` in `reject_common.py`. Guide key from `NodeKind::eeg`.",
        notes=["Every connected pipeline branch needs exactly one EEG Source."],
    )

    cards["car"] = _spec(
        key="car", title="Common Average Reference (CAR)",
        summary="Subtract the mean across EEG channels at each time sample (V_i = x_i - mean(x)).",
        overview=(
            "**CAR** re-references scalp EEG to the average of all included channels. It reduces shared "
            "noise and is standard before ERP, connectivity, and many spatial analyses. Processing runs "
            "in the C++ pipeline (manual execution card). Toggle **Active** to bypass. Optionally exclude "
            "marked bad channels from the mean via **Incl. excluded** and enforce a minimum channel count."
        ),
        when=["Standard ERP preprocessing", "Before CSP, connectivity, or topographic maps", "When reference mastoids/ears are unavailable or unsuitable"],
        io=_std_io(),
        params=[
            ["Active", "toggle", "On", "Enable CAR"],
            ["Min channels", "int", "1", "Minimum channels required to compute mean"],
            ["Incl. excluded", "toggle", "Off", "Include bad/excluded channels in average"],
        ],
        pipeline="After temporal filters (high-pass, notch), before **CSD**, **ICA**, or **Epoching**. Often: filters → **CAR** → **Epoching**.",
        run=["Connect **IN** from upstream EEG", "Set **Min channels** (typical 8+)", "Run pipeline or execute card; CAR applies in-place on exported buffer"],
        monitors="**VIEW OUT** → **Topo Monitor** to inspect spatial distribution after re-referencing.",
        tips=["Apply CAR once; repeated CAR is usually unnecessary", "Drop EOG/ECG before CAR if they bias the mean", "CAR does not replace baseline correction on epochs"],
        technical="BuiltinId `CAR`, filterType `CAR`. Implemented in BuilderGraph C++ signal path, not MNE Python.",
        tips_callout=["CAR is reversible in analysis order only if you keep a copy of the original reference."],
    )

    cards["csd"] = _spec(
        key="csd", title="Surface Laplacian (CSD)",
        summary="Spherical spline current source density (Perrin CSD) for sharper spatial focus.",
        overview=(
            "**CSD** (surface Laplacian) estimates second spatial derivative of scalp potentials using "
            "a spherical spline model (Perrin et al.). It attenuates distant sources and emphasizes local "
            "activity, improving topographic interpretation. Parameters **Lambda**, **Spline m**, and "
            "**Head R** control regularization, spline order, and head radius. Requires channel locations "
            "for meaningful results."
        ),
        when=["ERP topographies need sharper peaks", "Reducing volume conduction blur", "Before **Topo Monitor** display of evoked maps"],
        io=_std_io(),
        params=[
            ["Active", "toggle", "On", "Enable CSD transform"],
            ["Lambda", "float", "1e-5", "Regularization (smoothing)"],
            ["Spline m", "int", "4", "Spline order m"],
            ["Head R", "float", "0.09", "Head radius in meters"],
        ],
        pipeline="After **CAR** and montage assignment; before **Epoching** or viewers. Needs 3D positions.",
        run=["Ensure montage is set on recording", "Tune **Lambda** if maps are noisy (increase) or overly smooth (decrease)", "Connect **VIEW OUT** to **Topo Monitor**"],
        monitors="**VIEW OUT** → **Topo Monitor** (primary use case per card library).",
        tips=["Without digitized positions, CSD quality degrades", "Do not mix CSD with source localization on same data without care", "Compare CAR vs CSD topographies for interpretation"],
        technical="BuiltinId `CSD`, filterType `CSD`. Spherical spline per Perrin; params map to `q`, spline order, head radius in defaults.",
        warnings=["CSD requires valid 3D electrode coordinates."],
    )

    cards["csp"] = _spec(
        key="csp", title="Common Spatial Pattern (CSP)",
        summary="Two-class spatial filter maximizing variance ratio between conditions (BCI / motor imagery).",
        overview=(
            "**CSP** finds spatial filters that maximize variance for one class while minimizing it for "
            "another. It uses epoch covariance estimates (empirical, Ledoit-Wolf, or OAS shrinkage) on "
            "labeled trials. Output virtual channels feed **Scatter Monitor** for separability checks. "
            "Requires two distinct class labels in markers and epoched data or internal epoch windows."
        ),
        when=["Motor imagery BCI feature extraction", "Validating class separability before classification", "Pair with **Scatter Monitor** after Run"],
        io=[["IN", "Raw EEG + labels", "Continuous or epoched data with class markers"], ["OUT", "CSP projections", "Virtual channel time series"], ["VIEW OUT", "CSP features", "Feature space for scatter plot"]],
        params=[
            ["Active", "toggle", "On", "Enable CSP"],
            ["Components", "int", "4", "Number of CSP patterns per class"],
            ["Covariance", "menu", "empirical", "empirical / Ledoit-Wolf / OAS"],
            ["Shrinkage", "float", "0.1", "Regularization strength"],
            ["Cov epochs", "int", "auto", "Epochs used for covariance"],
            ["Epoch (s)", "float", "1.0", "Window length for covariance epochs"],
            ["Overlap %", "int", "0", "Overlap between covariance epochs"],
            ["Label mode", "menu", "tags", "How class labels are read from markers"],
            ["Class tags", "text", "1|2", "Two condition codes or names"],
            ["Log power", "toggle", "Off", "Use log variance features"],
            ["Norm trace", "toggle", "Off", "Normalize covariance trace"],
            ["Comp. order", "menu", "default", "Component ordering scheme"],
        ],
        pipeline="After band-pass (e.g. 8–30 Hz) and **READ EVENTS** / **EVENT MAPPER**. Before classifiers.",
        run=["Set **Class tags** to your two conditions", "Choose covariance estimator for small N", "Run card", "Connect **VIEW OUT** to **Scatter Monitor**"],
        monitors="**VIEW OUT** → **Scatter Monitor** (log10 variance per virtual channel, one point per epoch).",
        tips=["Needs balanced trials per class when possible", "Band-pass mu/beta before CSP for motor tasks", "Inspect scatter for outliers before training"],
        technical="BuiltinId `CSP`, filterType `CSP`. Manual C++ execution; description references NEURICA Kestrel ICA parameter parity for advanced options.",
        extra="CSP is a spatial decomposition, not a source localization method. For cortical sources use **Forward Model** + **Source Estimate**.",
    )

    cards["ica"] = _spec(
        key="ica", title="Independent Component Analysis (ICA)",
        summary="Blind source separation into independent components for artifact identification and removal.",
        overview=(
            "**ICA** decomposes multichannel EEG into maximally independent components (FastICA, Infomax, "
            "Picard, and other backends via `compute_ica.py`). Use after high-pass filtering and optional "
            "**CAR**. Component rejection can integrate ICLabel and stability gates. ICA runs as a manual "
            "card; inspect components with **Trial Map** and topo tools before subtracting artifacts."
        ),
        when=["Removing eye blink, muscle, and line noise artifacts", "Preparing clean epochs for ERP or connectivity", "When simple threshold rejection is insufficient"],
        io=_std_io("Filtered Raw EEG", "ICA-cleaned Raw EEG"),
        params=[
            ["Active", "toggle", "On", "Run ICA decomposition"],
            ["Method", "menu", "fastica", "Backend algorithm (see NEURICA Kestrel parity)"],
            ["Components", "int", "auto", "Number of ICs (rank-limited)"],
            ["Reject labels", "list", "eye,muscle", "ICLabel categories to subtract"],
        ],
        pipeline="After **Resample** (if used), **High Pass**, **Notch**, **CAR**, **Drop Channels**. Before **Epoching** for continuous ICA, or on epoched data per workflow.",
        run=["Resample to 250 Hz or lower for speed if needed", "Run ICA card (invokes `scripts/compute_ica.py`)", "Review components; apply rejection", "Continue to **Epoching**"],
        monitors="Use **Trial Map** on **VIEW OUT**; **Topo Monitor** on component maps.",
        tips=["Do not high-pass above 1–2 Hz before ICA if preserving slow drifts matters", "More channels need more data for stable ICA", "Keep a reject log of removed IC indices"],
        technical="BuiltinId `ICA`. Backend orchestrator in `scripts/ica_backends/`. Post-processing via `ica_rejection_post.py`, optional ICLabel.",
        warnings=["ICA on rank-deficient data (too few samples) produces unstable components."],
    )

    cards["notch"] = _spec(
        key="notch", title="Notch Filter",
        summary="Attenuate power-line frequency (50 or 60 Hz) and optional harmonics.",
        overview=(
            "The **Notch** card applies a narrow band-stop at the mains frequency (default 50 Hz, set 60 Hz "
            "for US recordings) with configurable **Q** and harmonic count. Zero-phase IIR is default for "
            "offline pipelines. Place after high-pass and before low-pass or band-specific analysis."
        ),
        when=["Line noise visible in raw PSD", "Before ICA (reduces one IC capturing line noise)", "European 50 Hz vs North American 60 Hz mains"],
        io=_std_io(),
        params=[
            ["Frequency", "Hz", "50", "Notch center frequency"],
            ["Order", "int", "2", "Filter order"],
            ["Q", "float", "30", "Quality factor (bandwidth)"],
            ["Harmonics", "int", "1", "Number of harmonic notches"],
            ["Filter design", "menu", "BUT", "Butterworth etc."],
            ["Zero-phase", "toggle", "On", "Forward-backward filtering"],
        ],
        pipeline="Early chain: **High Pass** → **Notch** → **Low Pass** / **Band Pass** → spatial filters.",
        run=["Set frequency to match acquisition country", "Enable harmonics if harmonics visible in PSD", "Verify with **PSD Monitor** on VIEW OUT"],
        monitors="**VIEW OUT** → **PSD Monitor** to confirm notch dip at line frequency.",
        tips=["Prefer notch over aggressive high-pass for line noise", "Check harmonics at 100/120 Hz", "Very high Q can ring transient responses"],
        technical="BuiltinId `NOTCH`, filterType `Notch`. C++ IIR path in BuilderGraph.",
    )

    for key, title, fc, fc_def, fc_desc in [
        ("high-pass", "High Pass Filter", "Cutoff (fc)", "0.5", "High-pass corner (typical 0.1–1 Hz for ERP)"),
        ("low-pass", "Low Pass Filter", "Cutoff (fc)", "40", "Low-pass corner (typical 30–70 Hz for ERP)"),
    ]:
        cards[key] = _spec(
            key=key, title=title,
            summary=f"{'High' if 'high' in key else 'Low'}-pass temporal filter for EEG frequency band limiting.",
            overview=(
                f"The **{title}** card limits signal content {'above' if 'high' in key else 'below'} the cutoff "
                f"using IIR or FIR design with optional zero-phase filtering. **Transition band (dF)** controls "
                f"roll-off sharpness. IIR is faster; FIR gives linear phase. Standard ERP preprocessing uses "
                f"high-pass ~0.1–1 Hz and low-pass ~30–40 Hz."
            ),
            when=[f"{'Remove DC drift and slow artifacts' if 'high' in key else 'Anti-alias before downsampling' if 'low' in key else ''}",
                  "Standard ERP band limiting", "Before ICA or spectral analysis"],
            io=_std_io(),
            params=_filter_params(fc, fc_def, fc_desc) + [["Trans. band (dF)", "Hz", "0.15" if "high" in key else "6", "Transition bandwidth"]],
            pipeline=f"{'High Pass early (after source), Low Pass after Notch' if True else ''}. Typical: HP → Notch → LP.",
            run=["Set **Cutoff (fc)** and **Order**", "Choose **Zero-phase** for offline ERP", "Preview with **PSD Monitor**"],
            monitors="**VIEW OUT** → **PSD Monitor**, **Spectrogram Monitor**.",
            tips=["Do not high-pass above 1 Hz if slow ERP components matter", "Match low-pass to analysis band", "FIR needs longer transients at epoch edges"],
            technical=f"BuiltinId `{'HIGH PASS' if 'high' in key else 'LOW PASS'}`. Params align with BuilderStrings high/low pass labels.",
        )

    cards["band-pass"] = _spec(
        key="band-pass", title="Band Pass Filter",
        summary="Single EEG band filter with Delta/Theta/Alpha/Beta/Gamma presets and fine-tune corners.",
        overview=(
            "**Band Pass** isolates one frequency band using preset EEG bands (Delta through Gamma) or manual "
            "**Low (Hz)** / **High (Hz)** corners. Shares architecture and phase options with other temporal "
            "filters. Useful for band-limited ERP components, CSP, or oscillation-focused pipelines."
        ),
        when=["Alpha/beta band motor imagery", "Band-specific ERP or oscillation analysis", "Pre-CSP frequency limiting"],
        io=_std_io(),
        params=[
            ["EEG band", "preset", "Alpha", "Delta / Theta / Alpha / Beta / Gamma"],
            ["Low (Hz)", "float", "8", "Lower cutoff"],
            ["High (Hz)", "float", "13", "Upper cutoff"],
            ["Order (slope)", "int", "2", "Filter order"],
            ["Architecture", "menu", "IIR", "IIR or FIR"],
            ["Phase filter", "menu", "Zero-phase", "Causal or zero-phase"],
        ],
        pipeline="After high-pass and notch; before **CSP**, **Morlet TFR**, or connectivity band analysis.",
        run=["Pick preset or set manual corners", "Run and verify with **PSD Monitor**", "Continue to analysis cards"],
        monitors="**VIEW OUT** → **PSD Monitor**, **Spectrogram Monitor**.",
        tips=["Preset corners are starting points; tune for your paradigm", "Wide bands reduce filter ringing", "Document band edges in publications"],
        technical="BuiltinId `BAND PASS`, filterType `BandPass`. Preset index in `bandPreset` default.",
    )

    cards["poly-band-pass"] = _spec(
        key="poly-band-pass", title="Poly Band Pass",
        summary="Extract multiple EEG bands in parallel with shared filter design; combine by average or sum.",
        overview=(
            "**Poly Band Pass** toggles Delta, Theta, Alpha, Beta, and Gamma bands independently, each with "
            "fixed canonical ranges. **Combine** mode averages or sums selected bands into one output stream. "
            "Shared **Order**, **Architecture**, and **Phase** apply to all bands. Ideal for multi-band "
            "feature pipelines without duplicating filter cards."
        ),
        when=["Multi-band power features", "Comparing several oscillation bands in one branch", "BCI pipelines needing theta+alpha+beta"],
        io=_std_io("Raw EEG", "Multi-band or combined EEG"),
        params=[
            ["Delta", "toggle", "Off", "0.5–4 Hz"],
            ["Theta", "toggle", "Off", "4–8 Hz"],
            ["Alpha", "toggle", "On", "8–13 Hz"],
            ["Beta", "toggle", "On", "13–30 Hz"],
            ["Gamma", "toggle", "Off", "30–100 Hz"],
            ["Combine", "menu", "Average", "Average or Sum selected bands"],
            ["Order (slope)", "int", "2", "Shared filter order"],
            ["Architecture", "menu", "IIR", "Shared design"],
            ["Phase filter", "menu", "Zero-phase", "Shared phase mode"],
        ],
        pipeline="After broad preprocessing; before feature extraction or **CSP** on specific bands.",
        run=["Enable desired bands", "Choose **Combine** mode", "Inspect each band via **PSD Monitor** if split routing available"],
        monitors="**VIEW OUT** → **PSD Monitor** (verify band peaks).",
        tips=["Summing bands increases amplitude scale", "Disable unused bands for cleaner output", "Ranges are fixed; use **Band Pass** for custom single band"],
        technical="filterType `PolyBandPass`, default `polyBandFreqCsv` holds band edges.",
    )

    # --- Events & data ---
    cards["read-events"] = _spec(
        key="read-events", title="Read Events",
        summary="Load trigger/event markers from the EEG file (Run) or external marker file (Import).",
        overview=(
            "**READ EVENTS** extracts event onsets and codes from the recording or an imported sidecar "
            "(CSV, etc.). On **Run**, embedded annotations/triggers are parsed into `markers.json` for "
            "downstream **Epoching**, **EVENT MAPPER**, and stem plots. Use **Import** for external marker "
            "files when triggers are not in the primary EEG container."
        ),
        when=["Embedded triggers need parsing", "External marker file must align to EEG", "Before **Epoching** or **Events Stem Monitor**"],
        io=[["IN", "Raw EEG", "Timing reference stream"], ["OUT", "Raw EEG + markers", "Same EEG with populated markers.json"]],
        params=[["Source", "menu", "embedded", "Embedded vs imported file"], ["Import path", "file", "—", "External marker file when importing"]],
        pipeline="Branch from **EEG Source** early: **READ EVENTS** → **EVENT MAPPER** → **Epoching**.",
        run=["Connect from **EEG Source**", "Click **Run** to parse embedded events, or **Import** external file", "Verify with **Events Stem Monitor** on VIEW OUT"],
        monitors="**VIEW OUT** → **Events Stem Monitor** (time vs trigger ID stem plot).",
        tips=["Check sample alignment after import", "Document trigger bit width and byte order", "Re-Run after swapping recordings"],
        technical="filterType `EventRead`, builtinId `READ EVENTS`. Python loader via `events_loader.py` / `EventsImporter`.",
        notes=["Epoching fails without events: EEG → READ EVENTS → Epoching."],
    )

    cards["event-mapper"] = _spec(
        key="event-mapper", title="Event Mapper",
        summary="Remap, merge, or filter trigger codes into semantic condition labels.",
        overview=(
            "**EVENT MAPPER** edits the marker table on Run: map raw hardware codes to condition names, "
            "merge duplicates, and drop unmapped events. Essential when acquisition codes do not match "
            "analysis labels (e.g. map `101,102` → `target`). Output feeds **Epoching**, **Behavioral Linker**, "
            "and condition-specific stats cards."
        ),
        when=["Hardware codes differ from analysis labels", "Merging stimulus sub-codes", "Dropping practice or sync triggers"],
        io=[["IN", "Raw EEG + markers", "Upstream with markers.json"], ["OUT", "Relabeled markers", "Updated markers for epoching"]],
        params=[["Mapping table", "table", "—", "Source code → label rows"], ["Drop unmapped", "toggle", "Off", "Remove events without mapping"]],
        pipeline="After **READ EVENTS**, before **Latency Shifter**, **Behavioral Linker**, or **Epoching**.",
        run=["Open mapping table in inspector", "Define source → target labels", "Run card", "Confirm with **Events Stem Monitor**"],
        monitors="**VIEW OUT** → **Events Stem Monitor**.",
        tips=["Keep a CSV backup of mapping rules", "Merged codes affect **Averaging** eventId filter", "Run mapper after every READ EVENTS refresh"],
        technical="filterType `EventMapper`, builtinId `EVENT MAPPER`.",
    )

    cards["latency-shifter"] = _spec(
        key="latency-shifter", title="Latency Shifter",
        summary="Shift selected event onsets in milliseconds (display/audio latency correction).",
        overview=(
            "**LATENCY SHIFTER** adds a constant ms offset to chosen event types to compensate for "
            "stimulus delivery delay (LCD, audio buffer). A timeline preview helps verify shifted "
            "onsets relative to EEG. Critical for accurate ERP peak latency measurement."
        ),
        when=["Known stimulus delay from photodiode calibration", "Aligning triggers to perceived stimulus", "ERP peak latency studies"],
        io=[["IN", "Markers stream", "EEG + markers"], ["OUT", "Shifted markers", "Corrected event times"]],
        params=[["Target events", "list", "all", "Which codes to shift"], ["Shift (ms)", "float", "0", "Signed offset in milliseconds"]],
        pipeline="After **EVENT MAPPER**, before **Epoching** or **Behavioral Linker**.",
        run=["Select event types to shift", "Enter ms offset (negative = earlier)", "Run and verify stem plot"],
        monitors="**VIEW OUT** → **Events Stem Monitor**.",
        tips=["Document correction in methods section", "Do not shift response markers unless intentional", "Combine with behavioral RT only after careful validation"],
        technical="filterType `LatencyShifter`, builtinId `LATENCY SHIFTER`.",
    )

    cards["behavioral-linker"] = _spec(
        key="behavioral-linker", title="Behavioral Linker",
        summary="Create meta-events from temporal rules (A then B within window, or NOT for omissions).",
        overview=(
            "**BEHAVIORAL LINKER** (sequence linker) generates synthetic event codes when a pattern occurs: "
            "event A followed by B within **T_min–T_max** ms, or **NOT** rules for omitted responses. "
            "Useful for deriving correct-trial markers, error trials, or composite conditions without "
            "offline scripting."
        ),
        when=["Defining correct-trial meta-markers", "Omission/error trial tagging", "Linking stimulus and response codes"],
        io=[["IN", "Markers", "Mapped event stream"], ["OUT", "Extended markers", "Original plus meta-events"]],
        params=[
            ["Rule A", "code", "—", "First event in sequence"],
            ["Rule B", "code", "—", "Second event"],
            ["T_min (ms)", "float", "0", "Minimum A→B interval"],
            ["T_max (ms)", "float", "2000", "Maximum A→B interval"],
            ["Output code", "code", "meta", "New marker for matches"],
            ["NOT mode", "toggle", "Off", "Fire when B absent in window"],
        ],
        pipeline="After **EVENT MAPPER**, before **Epoching**.",
        run=["Configure A/B window", "Set output meta-code", "Run; inspect **Events Stem Monitor**"],
        monitors="**VIEW OUT** → **Events Stem Monitor**.",
        tips=["Window bounds affect trial counts strongly", "Preview before epoching rare meta-events", "Avoid overlapping rules without priority"],
        technical="filterType `BehavioralLinker`, builtinId `BEHAVIORAL LINKER`.",
    )

    cards["resample"] = _spec(
        key="resample", title="Resampling (Downsample)",
        summary="MNE resample: change sample rate on raw EEG (default target 250 Hz).",
        overview=(
            "**Resample** invokes `resample_run.py` (MNE `Raw.resample`) to reduce or change sample rate, "
            "shortening files and speeding ICA/epoching. Default target is **250 Hz**. Place early, before "
            "ICA. Optional epoch resampling if epochs exist in work_dir. Link **Resample Monitor** to **VIEW IN** "
            "after Run for before/after summary."
        ),
        when=["High sampling rate (1–2 kHz) slows ICA", "Matching sample rates before **Concatenate**", "Standardizing lab default sfreq"],
        io=_std_io("Raw EEG", "Resampled Raw EEG"),
        params=[["Target sfreq", "Hz", "250", "New sample rate"], ["Resample epochs", "toggle", "On", "Also resample epochs.fif if present"]],
        pipeline="Early: after **Drop Channels**, before **ICA** and **Epoching**.",
        run=["Set target Hz (250 common)", "Run card (MNE Python)", "Link **Resample Monitor** VIEW IN to this card VIEW OUT"],
        monitors="**VIEW IN** on **Resample Monitor** ← this card after Run.",
        tips=["Low-pass before downsampling to avoid aliasing", "Keep original file archived", "Re-check event sample indices after resample"],
        technical="Script: `scripts/resample_run.py`. BuiltinId `RESAMPLE`.",
        tips_callout=["Apply **Low Pass** at Nyquist/2 before aggressive downsampling."],
    )

    cards["drop-channels"] = _spec(
        key="drop-channels", title="Drop Channels",
        summary="Permanently remove non-EEG sensors (ECG, EMG, EOG, status) via MNE drop_channels.",
        overview=(
            "**Drop Channels** runs `drop_channels_run.py` to remove selected channels from Raw (and "
            "optional Epochs) using MNE `drop_channels`. Multi-select non-EEG auxiliaries before ICA and "
            "source analysis. Outputs updated channel list in work_dir. QC via **Drop Channels Monitor**."
        ),
        when=["Removing ECG/EMG/status channels", "Before ICA rank estimation", "Before **Forward Model** with clean EEG montage"],
        io=_std_io("Raw EEG", "Reduced-channel Raw EEG"),
        params=[["Channels", "multiselect", "—", "Names to drop"], ["Drop from epochs", "toggle", "On", "Apply to epochs.fif if loaded"]],
        pipeline="After **EEG Source**, before **ICA**, **Forward Model**, **Epoching**.",
        run=["Select aux channels in inspector", "Run MNE script", "Connect **Drop Channels Monitor** VIEW IN"],
        monitors="**Drop Channels Monitor** VIEW IN ← this card after Run.",
        tips=["Do not drop EEG channels unless bad", "Status/trigger channels often safe to drop post-event-read", "Update montage if using custom caps"],
        technical="Script: `scripts/drop_channels_run.py`. filterType `DropChannels`.",
    )

    cards["forward-model"] = _spec(
        key="forward-model", title="Forward Model (Head Model)",
        summary="MNE make_forward_solution: BEM or sphere head model and source space (fsaverage).",
        overview=(
            "**Forward Model** builds the lead-field matrix linking cortical sources to scalp sensors using "
            "MNE `make_forward_solution`. Requires EEG with valid 3D sensor positions. Outputs `forward.fif` "
            "consumed by **Source Estimate** on **IN B**. BEM (realistic) or sphere (fast) head models; "
            "fsaverage template source space."
        ),
        when=["Source localization pipeline setup", "Before **Source Estimate (LORETA)**", "Checking montage and sensor alignment"],
        io=[["IN", "Raw EEG", "EEG with 3D positions"], ["OUT", "Forward operator", "forward.fif + summary JSON"]],
        params=[
            ["Head model", "menu", "BEM", "BEM (realistic) or Sphere (fast)"],
            ["Source space", "menu", "fsaverage", "Template cortical mesh"],
            ["Conductivity", "preset", "standard", "Three-layer BEM conductivities"],
        ],
        pipeline="Parallel branch from preprocessed EEG: **Forward Model** → feeds **Source Estimate IN B**.",
        run=["Verify montage/coordinates", "Run ( `forward_model_run.py` )", "Link **Forward Model Monitor** VIEW IN"],
        monitors="**Forward Model Monitor** VIEW IN ← after Run.",
        tips=["Co-register cap to head if needed", "Sphere model is fast for QA only", "Forward must match same channel set as evoked"],
        technical="Script: `scripts/forward_model_run.py`. Outputs forward.fif.",
        warnings=["Missing 3D positions will fail forward computation."],
    )

    cards["source-estimate"] = _spec(
        key="source-estimate", title="Source Estimate (LORETA)",
        summary="MNE minimum-norm inverse: sLORETA / eLORETA / dSPM on evoked ERP with forward model.",
        overview=(
            "**Source Estimate** applies MNE `apply_inverse` to evoked data using a forward operator. "
            "**IN A** connects **Averaging** (or **Channel Math**) evoked output; **IN B** connects "
            "**Forward Model** `forward.fif`. Methods: sLORETA, eLORETA, dSPM. Writes STC files and "
            "brain plot payload for **Brain 3D Monitor**."
        ),
        when=["Visualizing ERP generators on cortex", "Group-level source QC", "After robust ERP averaging"],
        io=[
            ["IN A", "Evoked", "Grand-average or difference ERP (`evoked.fif`)"],
            ["IN B", "Forward", "forward.fif from Forward Model"],
            ["OUT", "STC", "Source time courses (lh/rh .stc)"],
            ["VIEW OUT", "Brain plot", "Peak slice for 3D monitor"],
        ],
        params=[
            ["Method", "menu", "sLORETA", "sLORETA / eLORETA / dSPM"],
            ["SNR", "float", "3", "Signal-to-noise ratio prior"],
            ["Plot brain", "toggle", "On", "Generate brain PNG for monitor"],
        ],
        pipeline="**Averaging** → IN A; **Forward Model** → IN B; then **Source Estimate** → **Brain 3D Monitor**.",
        run=["Run Forward Model first", "Run Averaging on clean epochs", "Connect dual inputs", "Run source_estimate_loreta_run.py", "Link Brain 3D Monitor VIEW IN"],
        monitors="**Brain 3D Monitor** VIEW IN ← this card after Run.",
        tips=["Use difference waves for contrast maps", "SNR prior affects smoothness", "Not a substitute for individual MRI when available"],
        technical="Script: `scripts/source_estimate_loreta_run.py`. Dual-input card.",
        notes=["Requires both IN A (evoked) and IN B (forward.fif)."],
    )

    cards["baseline-correction"] = _spec(
        key="baseline-correction", title="Baseline Correction",
        summary="MNE Epochs.apply_baseline: subtract pre-stimulus mean in a time window.",
        overview=(
            "**Baseline Correction** runs `baseline_correction_run.py` to apply MNE baseline correction on "
            "existing epochs (subtract mean in **T_min…T_max**, e.g. -0.2 to 0 s). Ensures ERPs are referenced "
            "to pre-stimulus activity. Place after **Epoching** if baseline was not applied at epoch creation."
        ),
        when=["Epoching ran without baseline", "Re-baseline after rejection", "Matching baseline window across subjects"],
        io=[["IN", "Epochs", "epochs.fif from Epoching"], ["OUT", "Baseline-corrected Epochs", "Updated epochs bundle"]],
        params=[["T_min (s)", "float", "-0.2", "Baseline window start"], ["T_max (s)", "float", "0", "Baseline window end (exclusive of stimulus)"]],
        pipeline="After **Epoching** / **AutoReject**; before **Averaging** or stats.",
        run=["Set baseline window", "Run MNE script", "Link **Baseline Correction Monitor** VIEW IN"],
        monitors="**Baseline Correction Monitor** VIEW IN ← after Run.",
        tips=["Window must lie inside epoch limits", "Do not include post-stimulus activity in baseline", "Document window in ERP methods"],
        technical="Script: `scripts/baseline_correction_run.py`. MNE `Epochs.apply_baseline`.",
    )

    cards["cluster-permutation"] = _spec(
        key="cluster-permutation", title="Cluster Permutation Stats",
        summary="MNE spatio_temporal_cluster_test: non-parametric cluster permutation (A vs B).",
        overview=(
            "**Cluster Permutation** runs `cluster_permutation_run.py` using MNE `spatio_temporal_cluster_test` "
            "on two epoch conditions. **IN A** and **IN B** each carry epoched data from separate **Epoching** "
            "branches. Outputs significance **stat_mask** over channels x time. Link **ERP Monitor** VIEW IN "
            "to overlay significant regions (color = sig, gray = ns)."
        ),
        when=["Correcting for multiple comparisons in ERP", "Condition A vs B spatiotemporal effects", "Publication-grade non-parametric inference"],
        io=_dual_epoch_io(),
        params=[
            ["p threshold", "float", "0.05", "Cluster-level alpha"],
            ["n permutations", "int", "1000", "Permutation count (100–10000)"],
        ],
        pipeline="Two **Epoching** branches → **IN A** / **IN B** → **Cluster Permutation** → **ERP Monitor** overlay.",
        run=["Epoch both conditions with aligned time axes", "Connect IN A and IN B", "Run (may take minutes)", "Link ERP Monitor VIEW IN for mask overlay"],
        monitors="**ERP Monitor** VIEW IN ← VIEW OUT after Run (significance overlay).",
        tips=["Need >=2 epochs per condition", "Align channel names across inputs", "Increase permutations for stable p-values"],
        technical="Script: `scripts/cluster_permutation_run.py`. Writes cluster_permutation_monitor.json.",
        warnings=["Dual-input required: connect both IN A and IN B."],
    )

    cards["concatenate"] = _spec(
        key="concatenate", title="Concatenate Epochs",
        summary="MNE concatenate_epochs: merge epoch sets from two runs (IN A + IN B).",
        overview=(
            "**Concatenate** merges `epochs_input_0.fif` and `epochs_input_1.fif` via MNE "
            "`concatenate_epochs` into one combined Epochs object for ICA or group stats. Connect **Epoching** "
            "on each branch to **IN A** and **IN B**. Summary in **Concatenate Monitor**."
        ),
        when=["Combining sessions from same subject", "Pooling blocks before ICA", "Merging pilot + main study epochs"],
        io=[
            ["IN A", "Epochs", "First epoch file"],
            ["IN B", "Epochs", "Second epoch file"],
            ["OUT", "Merged Epochs", "Combined epochs.fif"],
        ],
        params=[["Match channels", "toggle", "On", "Require identical channel lists"], ["Sort events", "toggle", "On", "Sort by event code after merge"]],
        pipeline="Two pipelines with **Epoching** → **Concatenate** → **AutoReject** / ICA.",
        run=["Run epoching on both branches", "Connect IN A and IN B", "Run concatenate_epochs_run.py", "Link Concatenate Monitor"],
        monitors="**Concatenate Monitor** VIEW IN ← after Run.",
        tips=["Match sfreq and epoch windows first", "Use **Resample** on both branches if rates differ", "Check event code collisions"],
        technical="Script: `scripts/concatenate_epochs_run.py`.",
    )

    cards["epoching"] = _spec(
        key="epoching", title="Epoching",
        summary="MNE Epochs from continuous EEG and markers: tmin/tmax, baseline, BAD rejection.",
        overview=(
            "**Epoching** is the gateway to trial-based analysis. Runs `epoching_run.py`, building MNE Epochs "
            "from `eeg.f32`, `markers.json`, and parameters **tmin**, **tmax**, optional baseline, "
            "**eventId** filter, and **reject_by_annotation**. Required upstream: **READ EVENTS**. Output "
            "`epochs.fif` feeds rejection, averaging, spectral, connectivity, and stats cards."
        ),
        when=["ERP, TFR, PSD, connectivity, or stats on trials", "Before **AutoReject** or **MNE Threshold Reject**", "Any MNE Epochs-based Run step"],
        io=_epoch_io(),
        params=[
            ["tmin (s)", "float", "-0.2", "Epoch start relative to event"],
            ["tmax (s)", "float", "0.8", "Epoch end"],
            ["Baseline correct", "toggle", "On", "Apply baseline at epoch creation"],
            ["Baseline window", "s", "-0.2…0", "Baseline interval"],
            ["Event ID", "text", "all", "Filter to one condition code/name"],
            ["Reject BAD", "toggle", "On", "Drop epochs overlapping BAD annotations"],
        ],
        pipeline="**EEG Source** → filters → **READ EVENTS** → **Epoching** → rejection → analysis.",
        run=["Ensure markers exist", "Set window and event filter", "Run epoching_run.py", "Inspect **Epochs Image** monitor"],
        monitors="**Epochs Image** VIEW IN; **Trial Map** for single-channel QC.",
        tips=["Include pre-stimulus baseline in tmin", "Zero epochs → check event codes", "Spectral tools need epoching upstream"],
        technical="Script: `scripts/epoching_run.py`. Saves epochs.fif via save_epochs_bundle().",
        notes=["Required before AutoReject, Welch PSD, Morlet TFR, Functional Connectivity."],
    )

    cards["auto-reject"] = _spec(
        key="auto-reject", title="AutoReject (Smart Cleaning)",
        summary="autoreject ML: automatic epoch and channel rejection with optional interpolation.",
        overview=(
            "**AutoReject** wraps the `autoreject` Python package on MNE Epochs. Requires **Epoching** "
            "upstream (`epochs.fif`). Parameters include consensus fraction, CV folds, n_interpolate "
            "levels, and fast/Bayesian modes. Writes `epochs_clean.fif`, `reject_log.json`, and updated "
            "continuous stitch for preview. Link **Reject Log** monitor after Run."
        ),
        when=["Automated artifact cleaning before ERP", "Replacing manual peak rejection", "High trial-count studies"],
        io=[["IN", "Epochs", "epochs.fif"], ["OUT", "Clean epochs + Raw", "epochs_clean.fif and cleaned eeg.f32"]],
        params=[
            ["Consensus", "float", "0.5", "Autoreject consensus grid center"],
            ["CV folds", "int", "10", "Cross-validation folds"],
            ["n interpolate", "list", "1,4,8", "Channel interpolation counts to try"],
            ["Interpolate", "toggle", "On", "Allow interpolation vs pure rejection"],
            ["Mode", "menu", "fast", "fast or Bayesian autoreject"],
        ],
        pipeline="**Epoching** → **AutoReject** → **Averaging** / spectral cards.",
        run=["Run Epoching first", "Tune consensus if too aggressive", "Run autoreject_run.py", "Link Reject Log VIEW IN"],
        monitors="**Reject Log** VIEW IN ← after Run (channels x epochs grid).",
        tips=["Needs pip install autoreject", "Inspect reject log before averaging", "Low trial counts → loosen consensus"],
        technical="Script: `scripts/autoreject_run.py`. Requires autoreject package.",
        warnings=["Requires epochs.fif from Epoching (not raw-only)."],
    )

    cards["mne-threshold-reject"] = _spec(
        key="mne-threshold-reject", title="MNE Threshold Reject",
        summary="Peak/flat threshold rejection per channel type (EEG vs EOG) via MNE drop_bad or BAD annotations.",
        overview=(
            "**MNE Threshold Reject** applies amplitude (peak) and flatness criteria separately for EEG and "
            "EOG channel types. Can drop bad epochs or annotate BAD segments on Raw. Simpler than AutoReject "
            "but requires manual threshold tuning. Use **MNE Threshold View** monitor to inspect overlays."
        ),
        when=["Quick rejection with known uV limits", "When autoreject is unavailable", "Highlighting BAD spans on continuous data"],
        io=[["IN", "Epochs or Raw", "Post-epoching or continuous"], ["OUT", "Cleaned data", "Filtered epochs/raw with BAD marks"]],
        params=[
            ["EEG peak (uV)", "float", "150", "Max peak-to-peak EEG"],
            ["EOG peak (uV)", "float", "250", "Max EOG"],
            ["Flat (uV)", "float", "1", "Minimum peak (flat detection)"],
            ["Mode", "menu", "drop", "drop_bad epochs vs annotate"],
        ],
        pipeline="**Epoching** → **MNE Threshold Reject** → downstream analysis.",
        run=["Set uV thresholds from raw QC", "Run mne_threshold_reject_run.py", "Link MNE Threshold View VIEW IN"],
        monitors="**MNE Threshold View** VIEW IN ← after Run.",
        tips=["Scale thresholds with amplifier gain", "EOG limits often higher than EEG", "Combine with AutoReject carefully (order matters)"],
        technical="Script: `scripts/mne_threshold_reject_run.py`.",
    )

    cards["averaging"] = _spec(
        key="averaging", title="Averaging (Evoked ERP)",
        summary="MNE epochs.average(): grand-average ERP for one event condition.",
        overview=(
            "**Averaging** computes the evoked response by averaging trials in `epochs.fif` (or clean variant) "
            "filtered by **eventId** (e.g. `target`). Runs `averaging_run.py`, writes `evoked.fif`. Feeds "
            "**ERP Monitor**, **Averaging Joint Monitor**, and **Source Estimate IN A**."
        ),
        when=["Standard ERP waveforms", "Input to source localization", "Condition grand means"],
        io=[["IN", "Epochs", "Clean or raw epochs bundle"], ["OUT", "Evoked", "Grand-average ERP (evoked.fif)"], ["VIEW OUT", "Evoked", "Preview for monitors"]],
        params=[["Event ID", "text", "target", "Condition label or code to average"], ["Weights", "float", "1", "Trial weights (uniform default)"]],
        pipeline="**Epoching** → reject → **Averaging** → monitors / **Source Estimate**.",
        run=["Select eventId matching EVENT MAPPER labels", "Run averaging_run.py", "Link Averaging Joint or ERP Monitor"],
        monitors="**Averaging Joint Monitor** VIEW IN; **ERP Monitor** for butterfly plots.",
        tips=["Ensure enough trials per condition", "Baseline-correct epochs first", "Check for outlier trials via Trial Map"],
        technical="Script: `scripts/averaging_run.py`. MNE epochs.average().",
    )

    cards["psd-welch"] = _spec(
        key="psd-welch", title="PSD Welch (Resting / Sleep)",
        summary="MNE epochs.compute_psd(method='welch'): power spectral density across trials.",
        overview=(
            "**PSD Welch** estimates frequency-domain power using Welch's method on epoched data via "
            "`psd_welch_run.py`. Requires **Epoching** upstream. Parameters **fmin**, **fmax**, **n_fft**, "
            "optional **eventId** subset, and dB scaling. Ideal for resting-state or sleep band power. Link "
            "**PSD Welch Monitor** after Run."
        ),
        when=["Resting-state band power", "Sleep staging spectra", "Global frequency profile after cleaning"],
        io=[["IN", "Epochs", "epochs.fif or epochs_clean.fif"], ["OUT", "PSD arrays", "psd_welch_monitor.json"]],
        params=[
            ["fmin / fmax", "Hz", "0–50", "Frequency range"],
            ["n_fft", "int", "auto", "FFT length"],
            ["n_overlap", "int", "auto", "Segment overlap"],
            ["Event ID", "text", "all", "Condition subset"],
            ["Scale dB", "toggle", "On", "Plot in dB vs linear uV^2/Hz"],
        ],
        pipeline="**Epoching** → reject (optional) → **PSD Welch** → **PSD Welch Monitor**.",
        run=["Epoch continuous data first", "Set band limits", "Run psd_welch_run.py", "Link PSD Welch Monitor VIEW IN"],
        monitors="**PSD Welch Monitor** VIEW IN ← after Run.",
        tips=["Long epochs improve low-frequency resolution", "Notch line noise before Welch for cleaner plots", "Compare conditions with separate runs or eventId"],
        technical="Script: `scripts/psd_welch_run.py`. MNE compute_psd(method='welch').",
        notes=["Requires Epoching upstream unlike raw **PSD Monitor**."],
    )

    cards["morlet-tfr"] = _spec(
        key="morlet-tfr", title="Morlet TFR (Spectrogram)",
        summary="MNE tfr_morlet: time-frequency power heatmap on epoched data.",
        overview=(
            "**Morlet TFR** computes induced power time-frequency representations using complex Morlet "
            "wavelets (`morlet_tfr_run.py`). Requires epoched data. Typical use: alpha suppression after "
            "stimulus, beta rebound. Parameters include **fmin**, **fmax**, **n_cycles**, and condition filter. "
            "Link **Morlet TFR Monitor** for heatmap display."
        ),
        when=["Induced oscillations around events", "ERSP-style plots", "Time-varying band power"],
        io=[["IN", "Epochs", "epochs.fif"], ["OUT", "TFR", "Power x time x freq arrays"]],
        params=[
            ["fmin / fmax", "Hz", "4–40", "Frequency range"],
            ["n_cycles", "float / array", "7", "Cycles per frequency (trade time vs freq resolution)"],
            ["Event ID", "text", "all", "Trials to include"],
            ["Decimate", "int", "1", "Time decimation for speed"],
        ],
        pipeline="**Epoching** → **Morlet TFR** → **Morlet TFR Monitor**.",
        run=["Epoch with adequate post-stimulus window", "Set freq range and cycles", "Run morlet_tfr_run.py", "Link monitor VIEW IN"],
        monitors="**Morlet TFR Monitor** VIEW IN ← after Run.",
        tips=["More cycles → better freq resolution, worse time resolution", "Baseline normalize TFR for induced power", "Edge effects at epoch boundaries"],
        technical="Script: `scripts/morlet_tfr_run.py`. MNE tfr_morlet.",
    )

    cards["channel-math"] = _spec(
        key="channel-math", title="Channel Math (Wave Difference)",
        summary="MNE combine_evoked: weighted difference ERP (e.g. target - standard for P300/MMN).",
        overview=(
            "**Channel Math** forms contrast evoked responses using MNE `combine_evoked` with weights "
            "[1, -1] on two conditions (default **target|standard** in class tags). Runs `channel_math_run.py`. "
            "Output difference `evoked-diff.fif` for **Channel Math Joint Monitor** or **Source Estimate**."
        ),
        when=["P300, MMN, N400 difference waves", "Contrast maps for source imaging", "Publication difference topographies"],
        io=[
            ["IN", "Epochs (multi)", "Epochs with both conditions or dual evoked inputs"],
            ["OUT", "Difference evoked", "evoked-diff.fif"],
            ["VIEW OUT", "Difference", "Preview for joint plot"],
        ],
        params=[
            ["Condition A", "text", "target", "Minuend label"],
            ["Condition B", "text", "standard", "Subtrahend label"],
            ["Weights", "text", "1,-1", "combine_evoked weights"],
        ],
        pipeline="**Epoching** → **Averaging** per condition OR dual epoch → **Channel Math** → joint monitor.",
        run=["Ensure both conditions exist in epochs", "Set labels matching EVENT MAPPER", "Run channel_math_run.py", "Link Channel Math Joint Monitor"],
        monitors="**Channel Math Joint Monitor** VIEW IN ← after Run.",
        tips=["Equal trial counts not required but affects SNR", "Baseline both conditions identically", "Use for difference source estimates"],
        technical="Script: `scripts/channel_math_run.py`. MNE combine_evoked.",
    )

    cards["functional-connectivity"] = _spec(
        key="functional-connectivity", title="Functional Connectivity",
        summary="mne_connectivity spectral_connectivity_epochs: PLV, wPLI, or correlation in theta/alpha/beta.",
        overview=(
            "**Functional Connectivity** estimates inter-channel coupling on epoched data using "
            "`functional_connectivity_run.py`. Metrics include **PLV**, **wPLI**, and band-pass **correlation**. "
            "Requires **Epoching** upstream. Band presets Theta/Alpha/Beta or custom fmin/fmax. Outputs matrix "
            "JSON and PNG for **Functional Connectivity Matrix** monitor."
        ),
        when=["Resting-state network analysis", "Task-related coupling changes", "Band-limited connectivity matrices"],
        io=[["IN", "Epochs", "epochs.fif"], ["OUT", "Connectivity matrix", "functional_connectivity_monitor.json"]],
        params=[
            ["Method", "menu", "wPLI", "wPLI / PLV / correlation"],
            ["Band", "menu", "alpha", "theta / alpha / beta or custom"],
            ["fmin / fmax", "Hz", "8–13", "Custom band edges"],
        ],
        pipeline="**Epoching** → **Functional Connectivity** → **Functional Connectivity Matrix** monitor.",
        run=["Epoch data (long segments help for low bands)", "Pick metric and band", "Run script", "Link FC matrix monitor VIEW IN"],
        monitors="**Functional Connectivity Matrix** VIEW IN ← after Run.",
        tips=["wPLI reduces volume conduction bias vs raw correlation", "More trials stabilize estimates", "Drop bad channels first"],
        technical="Script: `scripts/functional_connectivity_run.py`. Uses mne_connectivity when available.",
    )

    cards["basic-stats-ttest"] = _spec(
        key="basic-stats-ttest", title="Basic Stats (T-Test / ANOVA)",
        summary="scipy ttest_ind / ttest_rel on trial mean amplitude in a channel and time window.",
        overview=(
            "**Basic Stats** runs `basic_stats_ttest_run.py`, extracting mean amplitude per trial in a "
            "specified **channel** and **time window (ms)**, then applying independent or paired t-tests "
            "between **IN A** and **IN B** epoch conditions. Outputs report JSON for **Basic Stats Report** monitor."
        ),
        when=["Simple condition comparisons on ROI amplitude", "Paired pre/post designs", "Hypothesis testing on single channel/window"],
        io=_dual_epoch_io(),
        params=[
            ["Channel", "text", "Cz", "Scalp channel name"],
            ["T_start (ms)", "float", "200", "Window start"],
            ["T_end (ms)", "float", "400", "Window end"],
            ["Test", "menu", "ind", "Independent vs paired t-test"],
        ],
        pipeline="Two **Epoching** branches → **IN A/B** → **Basic Stats** → report monitor.",
        run=["Connect both epoch inputs", "Set channel and ms window around component", "Run script", "Link Basic Stats Report VIEW IN"],
        monitors="**Basic Stats Report** VIEW IN ← after Run (t, p, df gauge).",
        tips=["Window should capture peak of interest", "Multiple comparisons need correction elsewhere", "Check normality for small N"],
        technical="Script: `scripts/basic_stats_ttest_run.py`. scipy.stats t-tests.",
    )

    cards["export-data"] = _spec(
        key="export-data", title="Export Data (CSV / EDF)",
        summary="Export MNE Raw, Epochs, or Evoked at the current pipeline point to disk.",
        overview=(
            "**Export Data** invokes `export_data_run.py` to write the current pipeline state (Raw, Epochs, "
            "or Evoked) to user-selected formats: **CSV**, **EDF**, **EEGLAB .set**, or **FIF**. Browse output "
            "path in inspector, then Run. **Export Monitor** summarizes file size, channels, and duration."
        ),
        when=["Sharing data with external tools", "Archiving intermediate results", "CSV for custom MATLAB/R scripts"],
        io=[["IN", "Any stage", "Raw, Epochs, or Evoked in work_dir"], ["OUT", "File on disk", "Exported artifact (pass-through stream)"]],
        params=[
            ["Format", "menu", "csv", "csv / edf / set / fif"],
            ["Output path", "file", "—", "Destination file path"],
            ["Include events", "toggle", "On", "Export event table where applicable"],
        ],
        pipeline="Terminal or mid-pipeline tap: connect after desired processing stage.",
        run=["Browse output path", "Choose format", "Run export_data_run.py", "Link Export Monitor VIEW IN"],
        monitors="**Export Monitor** VIEW IN ← after Run.",
        tips=["FIF preserves MNE metadata best", "CSV loses some header info", "Export after rejection for clean trials"],
        technical="Script: `scripts/export_data_run.py`.",
    )

    cards["manual-interpolation"] = _spec(
        key="manual-interpolation", title="Manual Interpolation",
        summary="MNE interpolate_bads: spherical spline repair for user-selected bad channels.",
        overview=(
            "**Manual Interpolation** marks selected channels as bad and runs MNE spherical spline "
            "`interpolate_bads` via `manual_interpolation_run.py`. Requires 3D montage. Use after identifying "
            "bad electrodes from topo maps or reject logs. **Manual Interpolation Topo** monitor highlights "
            "repaired sites in red."
        ),
        when=["Single bad scalp electrodes", "After AutoReject identifies persistent bads", "Before averaging when rejection drops too many trials"],
        io=[["IN", "Raw or Epochs", "Data with montage"], ["OUT", "Interpolated data", "Bad channels filled"]],
        params=[["Bad channels", "multiselect", "—", "Channels to interpolate"], ["Reset prior bads", "toggle", "Off", "Clear existing bad list first"]],
        pipeline="After QC identification; before **Epoching** or re-run **Averaging**.",
        run=["Select bad channel names", "Run manual_interpolation_run.py", "Link Manual Interpolation Topo VIEW IN"],
        monitors="**Manual Interpolation Topo** VIEW IN ← after Run.",
        tips=["Do not interpolate too many neighbors", "Keep original raw archived", "Document interpolated channels"],
        technical="Script: `scripts/manual_interpolation_run.py`. MNE interpolate_bads.",
    )

    # --- Monitors (shorter) ---
    def _mon(key: str, title: str, summary: str, overview: str, when: list[str], io: list[list[str]],
             params: list[list[str]], pipeline: str, run: list[str], link: str, tips: list[str], tech: str, **kw):
        cards[key] = _spec(
            key=key, title=title, summary=summary, overview=overview, when=when, io=io, params=params,
            pipeline=pipeline, run=run, monitors=link, tips=tips, technical=tech, monitor=True, **kw,
        )

    _mon(
        "monitor", "Monitor",
        "Generic viewport for library charts attached to VIEW OUT.",
        "The **Monitor** card is a general-purpose viewer slot in **07_Viewers/1_Realtime_&_Raw**. Connect "
        "**VIEW IN** from any upstream **VIEW OUT** to display the compatible chart exported by that processing "
        "stage. It does not run MNE Python itself; it renders payloads already prepared in the pipeline preview path.",
        ["Flexible chart display", "Debugging VIEW OUT wiring", "Placeholder while building graphs"],
        [["VIEW IN", "Preview", "From upstream VIEW OUT"], ["—", "—", "Display only"]],
        [["Zoom", "toggle", "On", "Enable pan/zoom if supported"]],
        "Any branch; parallel to processing chain via VIEW ports.",
        ["Connect VIEW IN to upstream VIEW OUT", "Select monitor subtype if inspector offers chart mode", "No Run required for live preview paths"],
        "N/A — this card consumes **VIEW IN** only.",
        ["Match monitor type to data (PSD vs raw trace)", "If blank, confirm upstream card executed or preview is active"],
        "filterType `Monitor`, builtinId `MONITOR`. Generic viewer host.",
    )

    _mon(
        "topo-monitor", "Topo Monitor",
        "Topographic scalp map viewer; connect VIEW OUT from EEG, CAR, CSD, or evoked stages.",
        "**Topo Monitor** renders 2D head topographies from spatial data on the preview port. Primary use after "
        "**CSD** or **CAR** per library description. Connect **VIEW IN** to upstream **VIEW OUT**.",
        ["Inspect spatial filters", "ERP scalp maps at a time slice", "QC after re-referencing"],
        [["VIEW IN", "Spatial field", "From EEG/CSD/evoked VIEW OUT"]], [],
        "Parallel to spatial processing cards.",
        ["Connect VIEW IN", "Scrub time if inspector provides slider", "Compare CAR vs CSD by switching upstream"],
        "Connect **VIEW IN** ← **VIEW OUT** of **CSD**, **CAR**, or evoked cards.",
        ["Needs channel locations", "Use same montage as processing", "Empty plot → missing positions"],
        "filterType `TopoMonitor`. Placeholder: Run to render topo.",
    )

    _mon(
        "spectrogram-monitor", "Spectrogram Monitor",
        "ERSP / time-frequency map from continuous or filtered EEG VIEW OUT.",
        "**Spectrogram Monitor** displays time-frequency energy (ERSP-style) from the preview stream. Connect "
        "after **EEG Source** or temporal filters for continuous spectrograms. Tunable freq range in inspector.",
        ["Continuous time-frequency QC", "Visualizing filter effects", "Alpha/beta dynamics in raw data"],
        [["VIEW IN", "TFR / spectrogram", "From upstream VIEW OUT"]],
        [["fmin / fmax", "Hz", "0–50", "Display band"], ["Colormap", "menu", "viridis", "Heatmap scale"]],
        "Parallel to filtered EEG branch.",
        ["Connect VIEW IN from filter or source VIEW OUT", "Adjust freq limits", "No separate Run if preview active"],
        "**VIEW IN** ← **VIEW OUT** of EEG or filter cards.",
        ["Differs from **Morlet TFR Monitor** which shows epoch-based Run output", "Window length affects resolution"],
        "filterType `SpectrogramMonitor`. ERSP on preview path.",
    )

    _mon(
        "trial-map", "Trial Map (ERP Image)",
        "Trial-by-trial heatmap: time x trial x amplitude for ICA and rejection QC.",
        "**Trial Map** shows single-channel ERP images (red positive, blue negative) across trials. Ideal for "
        "spotting outlier epochs before **AutoReject** and for ICA cleaning review.",
        ["Single-channel trial QC", "Detecting drift or bursts", "ICA artifact screening"],
        [["VIEW IN", "Epochs preview", "From Epoching or filtered EEG"]],
        [["Channel", "selector", "first EEG", "Plotted channel"], ["Time window", "ms", "-200…800", "Display range"]],
        "After **Epoching** or on continuous data with markers.",
        ["Connect VIEW IN", "Pick channel with most artifacts", "Scroll trials if supported"],
        "**VIEW IN** from **Epoching** VIEW OUT or EEG with markers.",
        ["One bad trial appears as horizontal stripe", "Compare with Reject Log after AutoReject"],
        "filterType `TrialMapMonitor`, builtinId `TRIAL MAP`.",
    )

    _mon(
        "epochs-image", "Epochs Image (Epoching)",
        "MNE-style epochs image: time x epoch index colormap.",
        "**Epochs Image** mirrors MNE `plot_epochs_image`: each row is a trial, x-axis is time, color is amplitude. "
        "Link **VIEW IN** to **Epoching** after Run or to EEG+markers preview.",
        ["Post-epoching QC", "Checking baseline alignment", "Trial count verification"],
        [["VIEW IN", "Epochs", "From Epoching card"]], [],
        "Immediately after **Epoching**.",
        ["Run Epoching first", "Connect VIEW IN", "Inspect pre-stimulus baseline striping"],
        "**VIEW IN** ← **Epoching** VIEW OUT.",
        ["Vertical bands → synchronized artifacts", "Use before AutoReject to set expectations"],
        "filterType `EpochingMonitor`, builtinId `EPOCHS IMAGE`.",
    )

    _mon(
        "reject-log", "Reject Log Matrix (AutoReject)",
        "autoreject reject_log grid: good / bad / interpolated per channel and epoch.",
        "**Reject Log** visualizes the AutoReject decision matrix after Run. Green/good, red/bad, yellow/"
        "interpolated cells following autoreject conventions. Essential QC before averaging.",
        ["After AutoReject Run", "Tuning consensus threshold", "Documenting cleaning"],
        [["VIEW IN", "reject_log.json", "From AutoReject after Run"]], [],
        "Parallel to **AutoReject** post-Run.",
        ["Run AutoReject", "Connect VIEW IN to AutoReject VIEW OUT", "Read summary counts in inspector"],
        "**VIEW IN** ← **AutoReject** VIEW OUT (after Run).",
        ["Too much red → lower consensus or fix recording", "Compare with Trial Map"],
        "filterType `AutoRejectLogMonitor`. Requires autoreject_run.py output.",
    )

    _mon(
        "mne-threshold-view", "MNE Threshold Raw View",
        "Stacked continuous EEG with BAD epoch overlays from MNE Threshold Reject.",
        "**MNE Threshold View** reproduces MNE raw plotting with highlighted BAD segments or dropped epochs "
        "from threshold rejection. Inspect per-channel failures.",
        ["Threshold tuning", "Verifying BAD annotations", "Continuous data QC"],
        [["VIEW IN", "Raw + BAD", "From MNE Threshold after Run"]],
        [["Scale (uV)", "float", "auto", "Vertical scaling"], ["Channel grouping", "menu", "type", "Group by EEG/EOG"]],
        "After **MNE Threshold Reject**.",
        ["Run threshold card", "Connect VIEW IN", "Adjust thresholds and re-Run if needed"],
        "**VIEW IN** ← **MNE Threshold Reject** VIEW OUT.",
        ["EOG channels often trigger first", "Zoom to single epoch events"],
        "filterType `MneThresholdMonitor`.",
    )

    _mon(
        "averaging-joint", "Averaging Joint (plot_joint)",
        "MNE plot_joint: butterfly ERP plus scalp topographies at peaks.",
        "**Averaging Joint Monitor** displays combined butterfly and topomap layout from averaged evoked data "
        "produced by the **Averaging** Run step.",
        ["Publication ERP figures", "Peak latency/topography review", "Condition grand averages"],
        [["VIEW IN", "evoked.fif", "From Averaging after Run"]],
        [["Topomap times", "ms", "auto", "Scalp map time points"], ["Channel highlight", "list", "—", "Emphasized traces"]],
        "After **Averaging** Run.",
        ["Run Averaging", "Connect VIEW IN", "Scrub peak times"],
        "**VIEW IN** ← **Averaging** VIEW OUT after Run.",
        ["Needs montage for topomaps", "Empty → Run Averaging first"],
        "filterType `AveragingJointMonitor`. MNE plot_joint layout.",
    )

    _mon(
        "psd-welch-monitor", "PSD Welch Monitor (2D)",
        "Line plot of Welch PSD from PSD Welch Run output.",
        "**PSD Welch Monitor** plots frequency vs power from `psd_welch_monitor.json` after the **PSD Welch** "
        "MNE Run. Supports dB or uV^2/Hz scaling.",
        ["Resting spectral peaks", "Alpha peak frequency QC", "Compare conditions"],
        [["VIEW IN", "Welch JSON", "From PSD Welch after Run"]],
        [["Scale", "menu", "dB", "dB vs linear"], ["Channel overlay", "toggle", "Off", "Show all channels vs grand mean"]],
        "After **PSD Welch**.",
        ["Run PSD Welch on epochs", "Connect VIEW IN", "Toggle dB for wide dynamic range"],
        "**VIEW IN** ← **PSD Welch** VIEW OUT.",
        ["Requires epoching upstream on processing card", "Line noise dips should match notch settings"],
        "filterType `PsdWelchMonitor`. Reads psd_welch_monitor.json.",
    )

    for mk, mt, ms, src in [
        ("resample-monitor", "Resample Monitor (Summary)", "Before/after sample rate and duration.", "Resampling"),
        ("concatenate-monitor", "Concatenate Monitor (Summary)", "Per-input and merged epoch counts.", "Concatenate"),
        ("drop-channels-monitor", "Drop Channels Monitor (Summary)", "Channel list before/after drop.", "Drop Channels"),
        ("forward-model-monitor", "Forward Model Monitor (Summary)", "Forward operator and sensor layout summary.", "Forward Model"),
        ("baseline-correction-monitor", "Baseline Correction Monitor (Summary)", "ERP mean before/after baseline window.", "Baseline Correction"),
        ("export-monitor", "Export Monitor (Summary)", "Exported file format, size, duration summary.", "Export Data"),
    ]:
        _mon(
            mk, mt, ms,
            f"**{mt.split('(')[0].strip()}** displays QC text and metrics from the **{src}** MNE Run step. "
            f"Connect **VIEW IN** to the matching processing card **VIEW OUT** after a successful Run.",
            [f"Verify {src} results", "Document pipeline provenance", "Quick sanity checks"],
            [["VIEW IN", "Summary JSON", f"From {src} after Run"]], [],
            f"Parallel to **{src}**.",
            [f"Run **{src}**", "Connect VIEW IN", "Read counts in inspector"],
            f"**VIEW IN** ← **{src}** VIEW OUT after Run.",
            ["Re-Run upstream if values unexpected", "Compare with Export Monitor for file taps"],
            f"filterType `{src.replace(' ', '')}Monitor` pattern. QC summary monitor.",
        )

    _mon(
        "brain-3d-monitor", "Brain 3D Monitor (Source Estimate)",
        "3D cortical heat map from Source Estimate STC at peak time.",
        "**Brain 3D Monitor** renders a 3D brain mesh with source magnitude colors from LORETA/dSPM STC files "
        "written by **Source Estimate** Run.",
        ["Source localization QA", "Peak generator visualization", "Group figure prototyping"],
        [["VIEW IN", "STC / PNG", "From Source Estimate after Run"]],
        [["Time (ms)", "float", "peak", "Which time slice"], ["Colormap limits", "percent", "auto", "Clip hot spots"]],
        "After **Source Estimate** on 07_Viewers/4_Results_3D.",
        ["Run Source Estimate with dual inputs", "Connect VIEW IN", "Scrub time to find peak"],
        "**VIEW IN** ← **Source Estimate** VIEW OUT.",
        ["Requires forward + evoked inputs on processing card", "fsaverage mesh is template only"],
        "filterType `SourceEstimateBrainMonitor`. 3D renderer in BuilderSourceEstimateBrainRenderer.",
    )

    _mon(
        "morlet-tfr-monitor", "Morlet TFR Monitor (Heatmap)",
        "Time x frequency power heatmap from Morlet TFR Run.",
        "**Morlet TFR Monitor** shows induced power from `morlet_tfr_run.py` output as a 2D heatmap (time s "
        "x freq Hz).",
        ["Alpha suppression", "Beta rebound visualization", "Time-frequency ERP effects"],
        [["VIEW IN", "TFR JSON", "From Morlet TFR after Run"]],
        [["Baseline mode", "menu", "logratio", "Display normalization"], ["fmax display", "Hz", "40", "Colorbar limit"]],
        "After **Morlet TFR**.",
        ["Run on epoched data", "Connect VIEW IN", "Adjust colormap scaling"],
        "**VIEW IN** ← **Morlet TFR** VIEW OUT.",
        ["Epoch window must cover effect", "Differs from continuous Spectrogram Monitor"],
        "filterType `MorletTfrMonitor`.",
    )

    _mon(
        "channel-math-joint", "Channel Math Joint (plot_joint)",
        "plot_joint layout for target-standard difference wave.",
        "**Channel Math Joint Monitor** shows butterfly + topomaps for difference evoked from **Channel Math** Run.",
        ["P300/MMN figures", "Difference wave topography", "Contrast visualization"],
        [["VIEW IN", "evoked-diff", "From Channel Math after Run"]], [],
        "After **Channel Math**.",
        ["Run Channel Math", "Connect VIEW IN", "Compare peak topographies"],
        "**VIEW IN** ← **Channel Math** VIEW OUT.",
        ["Both conditions must exist in epoch inputs", "Match baseline across conditions"],
        "filterType `ChannelMathJointMonitor`.",
    )

    _mon(
        "erp-monitor", "Evoked Potentials (ERP)",
        "Butterfly ERP plot with baseline, SEM, and optional dual conditions.",
        "**ERP Monitor** plots grand-average waveforms (-200 to +800 ms typical) with optional SEM shading and "
        "dual condition overlays. Can display cluster permutation significance mask when linked after "
        "**Cluster Permutation** Run.",
        ["Standard ERP review", "Cluster mask overlay", "Multi-condition comparison"],
        [["VIEW IN", "Evoked / mask", "From Averaging or Cluster Permutation"]],
        [["Time range", "ms", "-200…800", "Plot window"], ["Show SEM", "toggle", "On", "Standard error shading"]],
        "After **Averaging** or **Cluster Permutation**.",
        ["Run upstream processing", "Connect VIEW IN", "For stats overlay link after Cluster Permutation Run"],
        "**VIEW IN** ← **Averaging** or **Cluster Permutation** VIEW OUT.",
        ["Significant points colored when mask linked", "Check baseline period"],
        "filterType `ErpMonitor`. Supports cluster_permutation_monitor overlay.",
        tips_callout=["Link after Cluster Permutation Run to color significant time-channel points."],
    )

    _mon(
        "psd-monitor", "Power Spectral Density (PSD)",
        "Welch PSD on continuous preview data: tune filters interactively.",
        "**PSD Monitor** computes/shows Welch PSD on the **VIEW OUT** preview path (continuous data), unlike "
        "**PSD Welch Monitor** which displays epoch-based Run output. Use to tune **Notch** and **Band Pass**.",
        ["Raw spectral QC", "Line noise check", "Filter verification"],
        [["VIEW IN", "Raw EEG", "From VIEW OUT"]],
        [["fmax", "Hz", "50", "Display limit"], ["Unit", "menu", "dB", "uV^2/Hz or dB"]],
        "Parallel to preprocessing.",
        ["Connect VIEW IN to source or filter VIEW OUT", "Adjust band limits live"],
        "**VIEW IN** ← any **VIEW OUT** on continuous branch.",
        ["Not a substitute for epoch Welch Run in publications", "Window length affects resolution"],
        "filterType `PsdMonitor`. Continuous Welch on preview.",
    )

    _mon(
        "scatter-monitor", "CSP Feature Scatter",
        "2D scatter of log10 CSP variance features; one point per epoch.",
        "**Scatter Monitor** plots CSP log-variance features for class separability after **CSP** card. "
        "One epoch = one point; colors by class.",
        ["BCI feature QC", "CSP hyperparameter tuning", "Outlier epoch detection"],
        [["VIEW IN", "CSP features", "From CSP VIEW OUT"]],
        [["Components", "pair", "1,2", "Which CSP dims to plot"], ["Log scale", "toggle", "On", "Log10 variance"]],
        "After **CSP**.",
        ["Run CSP with valid class tags", "Connect VIEW IN", "Inspect class overlap"],
        "**VIEW IN** ← **CSP** VIEW OUT.",
        ["Needs two classes in markers", "Run after band-pass for motor imagery"],
        "filterType `ScatterMonitor`. Placeholder: Run after CSP.",
    )

    _mon(
        "events-stem-monitor", "Events Stem Plot",
        "MNE-style stem plot: time vs trigger ID.",
        "**Events Stem Monitor** draws vertical stems at event onsets colored/labeled by trigger code. Connect "
        "to **READ EVENTS** or **EVENT MAPPER** VIEW OUT.",
        ["Marker alignment QC", "Verify EVENT MAPPER remaps", "Check LATENCY SHIFTER effect"],
        [["VIEW IN", "markers", "From event cards"]], [],
        "On event branch parallel to processing.",
        ["Run READ EVENTS or EVENT MAPPER", "Connect VIEW IN", "Zoom to stimulus segment"],
        "**VIEW IN** ← **READ EVENTS** or **EVENT MAPPER** VIEW OUT.",
        ["No events → run READ EVENTS first", "Import path must match EEG length"],
        "filterType `EventsStemMonitor`.",
    )

    _mon(
        "manual-interpolation-topo", "Manual Interpolation Topo (Repaired)",
        "Mini topoplot highlighting interpolated channels in red.",
        "**Manual Interpolation Topo** shows scalp map with repaired electrodes highlighted after "
        "**Manual Interpolation** Run.",
        ["Confirm spline repair locations", "QC bad channel picks", "Figure supplement for methods"],
        [["VIEW IN", "Topo summary", "From Manual Interpolation after Run"]], [],
        "After **Manual Interpolation**.",
        ["Run interpolation", "Connect VIEW IN", "Verify red markers match intended channels"],
        "**VIEW IN** ← **Manual Interpolation** VIEW OUT.",
        ["Requires montage", "Too many reds → reconsider dropping trials"],
        "filterType `ManualInterpolationTopoMonitor`.",
    )

    _mon(
        "functional-connectivity-matrix", "Connectivity Matrix / Chord",
        "N x N coupling heatmap or chord diagram from Functional Connectivity Run.",
        "**Functional Connectivity Matrix** displays PLV/wPLI/correlation matrices as heatmap or chord layout "
        "(green = strong coupling).",
        ["Network visualization", "Band-specific connectivity", "Group comparison figures"],
        [["VIEW IN", "FC matrix JSON", "From Functional Connectivity after Run"]],
        [["Layout", "menu", "heatmap", "heatmap or chord"], ["Threshold", "float", "0.2", "Hide weak edges in chord"]],
        "After **Functional Connectivity**.",
        ["Run FC on epochs", "Connect VIEW IN", "Toggle chord for sparse networks"],
        "**VIEW IN** ← **Functional Connectivity** VIEW OUT.",
        ["Epoching required upstream", "wPLI recommended for EEG"],
        "filterType `FunctionalConnectivityMonitor`. Key: functional-connectivity-matrix.",
    )

    _mon(
        "basic-stats-report", "Basic Stats Report (t, p, df)",
        "Text report with t-statistic, p-value, df, and significance gauge.",
        "**Basic Stats Report** renders scipy test output from **Basic Stats** Run: t, p, df, green highlight "
        "when p < 0.05.",
        ["Hypothesis test readout", "Quick ROI statistics", "Supplemental report panel"],
        [["VIEW IN", "stats JSON", "From Basic Stats after Run"]], [],
        "After **Basic Stats** dual-input Run.",
        ["Run Basic Stats with IN A/B", "Connect VIEW IN", "Record channel and window in lab notebook"],
        "**VIEW IN** ← **Basic Stats** VIEW OUT.",
        ["Single channel/window only", "Correct for multiple comparisons separately"],
        "filterType `BasicStatsReportMonitor`.",
    )

    _ml_ref = (
        "Typical BCI graph: **Epoching** -> **Bandpower Extractor** + **Label Extractor** -> "
        "**Train / Test Split** -> **Standard Scaler** -> **Model Fit** (MODEL from **SVM**) -> "
        "**Model Predict**. One **Run** executes epoching then `ml_pipeline_run.py` in order."
    )

    cards["bandpower-extractor"] = _spec(
        key="bandpower-extractor", title="Bandpower Extractor",
        summary="Welch bandpower features (delta/theta/alpha/beta/gamma) per channel - recommended SVM input.",
        overview=(
            "**Bandpower Extractor** turns epoched EEG into a compact feature matrix (DATA OUT). Each epoch "
            "becomes one row: five spectral bands per channel. This is the default feature step for motor-imagery "
            "and long epochs where raw **Epochs Vectorizer** would overfit. Set **Class 0** / **Class 1** event codes "
            "to match **Label Extractor** so only trials with binary labels are kept."
        ),
        when=["Motor imagery / BCI with long epochs", "Default features before **Train / Test Split**", "Avoiding raw high-dimensional vectors"],
        io=[
            ["IN", "Epochs", "From **Epoching** (epochs bundle in work_dir)"],
            ["DATA OUT", "Features", "X matrix (n_epochs x n_features) for Split / Scaler"],
        ],
        params=[
            ["Class 0", "text", "1", "First binary class event code"],
            ["Class 1", "text", "2", "Second binary class event code"],
        ],
        pipeline="**Epoching** -> **Bandpower Extractor** -> **Train / Test Split** (DATA IN). " + _ml_ref,
        run=["Wire IN from **Epoching**", "Align class codes with **Label Extractor**", "Run pipeline", "Connect DATA OUT to **Split** port 0"],
        monitors="No dedicated monitor; inspect manifest JSON in work_dir after Run.",
        tips=["Prefer over **Epochs Vectorizer** for typical EEG epoch lengths", "Mismatch with labels drops epochs silently - check counts in log", "Same class codes on Bandpower and Label cards"],
        technical="filterType `MlBandpowerExtractor`. Script step `bandpower_extractor` in `ml_pipeline_run.py`. Guide key: `bandpower-extractor`.",
    )

    cards["epochs-vectorizer"] = _spec(
        key="epochs-vectorizer", title="Epochs Vectorizer",
        summary="Flattens each epoch to one wide feature row (channels x time samples).",
        overview=(
            "**Epochs Vectorizer** exports each epoch as a single long vector (all channels concatenated). "
            "Use only for very short epochs or heavily downsampled data. For standard BCI pipelines prefer "
            "**Bandpower Extractor**. DATA OUT feeds **Train / Test Split** like other feature cards."
        ),
        when=["Very short epochs or low sample count", "Prototyping non-spectral features", "Not recommended for long MI epochs"],
        io=[
            ["IN", "Epochs", "From **Epoching**"],
            ["DATA OUT", "Features", "Flattened X per epoch"],
        ],
        params=[["Class 0", "text", "1", "Keep epochs with this label"], ["Class 1", "text", "2", "Keep epochs with this label"]],
        pipeline="**Epoching** -> **Epochs Vectorizer** -> **Split**. " + _ml_ref,
        run=["Connect after **Epoching**", "Set class filters if used", "Run", "Wire to **Train / Test Split**"],
        monitors="Check feature dimension in pipeline log; very wide X increases overfitting risk.",
        tips=["High dimensionality vs few trials causes overfitting", "Pair with strong regularization on **SVM**", "Use Bandpower for production BCI"],
        technical="filterType `MlEpochsVectorizer`. Step `epochs_vectorizer` in `ml_pipeline_run.py`.",
    )

    cards["label-extractor"] = _spec(
        key="label-extractor", title="Label Extractor",
        summary="Builds binary target vector y from epoch event codes (TARGET OUT).",
        overview=(
            "**Label Extractor** reads epoch metadata and outputs **TARGET OUT**: one label per retained epoch. "
            "Parameters **Class 0** and **Class 1** define the positive/negative codes. Must align with feature "
            "cards (Bandpower / Vectorizer) so row counts match at **Train / Test Split**."
        ),
        when=["Supervised BCI / classification", "Before **Train / Test Split** TARGET IN", "Binary motor imagery or two-class paradigms"],
        io=[
            ["IN", "Epochs", "Same epoch bundle as feature card"],
            ["TARGET OUT", "Labels", "y vector aligned with DATA rows"],
        ],
        params=[
            ["Class 0", "text", "1", "First class code"],
            ["Class 1", "text", "2", "Second class code"],
        ],
        pipeline="**Epoching** -> **Label Extractor** -> **Split** TARGET IN. " + _ml_ref,
        run=["Match codes to your EVENT MAPPER / markers", "Run after epoching", "Connect TARGET OUT to **Split**"],
        monitors="Verify class balance in Run log after Split.",
        tips=["Only two classes supported in default pipeline", "Epochs without class codes are dropped upstream", "Keep codes consistent across feature and label cards"],
        technical="filterType `MlLabelExtractor`. Step `label_extractor` in `ml_pipeline_run.py`.",
    )

    cards["train-test-split"] = _spec(
        key="train-test-split", title="Train / Test Split",
        summary="Random train/test partition of aligned X and y (four ML ports).",
        overview=(
            "**Train / Test Split** takes **DATA IN** (features) and **TARGET IN** (labels), verifies equal "
            "length, then emits four outputs: X_train, X_test, y_train, y_test. **Test size** sets the held-out "
            "fraction. Place **Standard Scaler** after Split so scaling fits on train only."
        ),
        when=["Supervised learning with held-out evaluation", "Before **Standard Scaler** and **Model Fit**", "Any sklearn-style ML chain in BUILDER"],
        io=[
            ["DATA IN", "Features", "From Bandpower / Vectorizer"],
            ["TARGET IN", "Labels", "From **Label Extractor**"],
            ["DATA OUT 0", "X_train", "Training features"],
            ["DATA OUT 1", "X_test", "Test features"],
            ["TARGET OUT 0", "y_train", "Training labels"],
            ["TARGET OUT 1", "y_test", "Test labels"],
        ],
        params=[["Test size", "float", "0.2", "Fraction of epochs for test (0.05-0.5)"]],
        pipeline="Features + labels -> **Split** -> **Scaler** (train fit) -> **Model Fit** / **Predict**. " + _ml_ref,
        run=["Wire DATA and TARGET from aligned upstream cards", "Set test fraction", "Run", "Connect outs to Scaler and Fit"],
        monitors="Run log reports train/test counts; error if len(X) != len(y).",
        tips=["Never scale before Split (data leakage)", "Stratified split not yet exposed - balance classes in design", "Bypass duplicates Split if debugging single card"],
        technical="filterType `MlTrainTestSplit`. Step `train_test_split` in `ml_pipeline_run.py`.",
    )

    cards["standard-scaler"] = _spec(
        key="standard-scaler", title="Standard Scaler",
        summary="Z-score features: fit on X_train, transform X_train and X_test (no leakage).",
        overview=(
            "**Standard Scaler** normalizes features using train-set mean and variance, then applies the same "
            "transform to test data. Wire **DATA IN** from **Split** port 0 (X_train) and route scaled train/test "
            "to **Model Fit** and **Model Predict**. Upstream must be **Split**; fitting on full data before split "
            "is blocked to prevent leakage."
        ),
        when=["After **Train / Test Split**", "Before **Model Fit** and **Model Predict**", "SVM with RBF or linear kernels on heterogeneous feature scales"],
        io=[
            ["DATA IN", "Features", "From Split X_train (pipeline applies test transform internally)"],
            ["DATA OUT 0", "X_train scaled", "To **Model Fit**"],
            ["DATA OUT 1", "X_test scaled", "To **Model Predict**"],
        ],
        params=[],
        pipeline="**Split** -> **Scaler** -> **Model Fit** / **Predict**. " + _ml_ref,
        run=["Place immediately after **Split**", "Run pipeline", "Connect scaled outs to Fit and Predict"],
        monitors="Manifest `scaled_split` in work_dir after successful Run.",
        tips=["Do not connect Scaler before Split", "Constant features may produce NaN - check bandpower output", "One Scaler per feature branch"],
        technical="filterType `MlStandardScaler`. Step `standard_scaler` in `ml_pipeline_run.py` (fit train, transform test).",
    )

    cards["svm"] = _spec(
        key="svm", title="SVM (Support Vector Machine)",
        summary="Untrained sklearn.svm.SVC spec (Kernel, C, Gamma) on MODEL OUT.",
        overview=(
            "The **SVM** card defines a **classifier specification** only: kernel (RBF, linear, poly), penalty **C**, "
            "and **Gamma** for RBF/poly. **MODEL OUT** (yellow) carries an untrained JSON spec consumed by "
            "**Model Fit**. It does not read epochs directly. Adjust hyperparameters here; training happens on "
            "**Model Fit** with scaled training features and labels."
        ),
        when=["Binary BCI classification with sklearn SVM", "Defining kernel and regularization before **Model Fit**", "Model Library placement of the SVM block"],
        io=[
            ["MODEL OUT", "Untrained spec", "JSON spec -> **Model Fit** MODEL IN"],
        ],
        params=[
            ["Kernel", "menu", "RBF", "RBF, linear, or poly"],
            ["C", "slider", "1.0", "Regularization (inverse strength)"],
            ["Gamma", "menu", "scale", "RBF/poly gamma: scale or auto"],
        ],
        pipeline="**SVM** (MODEL OUT) -> **Model Fit**; features via Bandpower/Split/Scaler. " + _ml_ref,
        run=["Set kernel/C/gamma", "Connect MODEL OUT to **Model Fit** MODEL IN", "Run full pipeline (not this card alone)"],
        monitors="Trained model path appears on **Model Fit** after Run.",
        tips=["This guide is only for the SVM card - see other ML cards for features/split/scaler", "Poly kernel exposes gamma slider", "Legacy **SVM Train** card is separate one-step train"],
        technical="filterType `SvmClassifier`. Spec export via `BuilderSvmClassifier` / `svm_run.py` when run standalone.",
        notes=["Inspector loads `svm.md` - not a shared workflow document."],
    )

    cards["svm-train"] = _spec(
        key="svm-train", title="SVM Train",
        summary="Legacy single-card train: MODEL IN from SVM + features on IN.",
        overview=(
            "**SVM Train** fits an SVM in one step from **MODEL IN** (untrained **SVM** spec) and feature data on "
            "**IN**. Prefer the modular pipeline (**Bandpower**, **Split**, **Scaler**, **Model Fit**) for correct "
            "scaling and evaluation. This card remains for older graphs."
        ),
        when=["Legacy graphs already using SVM Train", "Quick experiments without Split/Scaler cards"],
        io=[
            ["IN", "Epochs/features", "Recording or epoch features"],
            ["MODEL IN", "SVM spec", "From **SVM** MODEL OUT"],
            ["MODEL OUT", "Trained", "joblib + spec paths after Run"],
        ],
        params=[],
        pipeline="**SVM** -> **SVM Train** (monolithic). Prefer modular ML cards for new workflows.",
        run=["Connect MODEL IN from **SVM**", "Connect IN with epochs", "Run card"],
        monitors="Status bar reports train outcome; model paths on node.",
        tips=["No train/test split in this card - risk of overfitting", "Migrate to **Model Fit** + **Predict**", "See `svm.md` for the spec-only SVM card"],
        technical="filterType `SvmTrain`. Uses `BuilderSvmClassifier::train`.",
    )

    cards["model-fit"] = _spec(
        key="model-fit", title="Model Fit",
        summary="Fits MODEL on X_train + y_train; outputs trained MODEL OUT.",
        overview=(
            "**Model Fit** trains the classifier from **MODEL IN** (untrained **SVM** spec) using scaled "
            "**DATA IN** (X_train) and **TARGET IN** (y_train). After Run, **MODEL OUT** holds the trained "
            "artifact for **Model Predict** or downstream inference."
        ),
        when=["Training after **Split** and **Standard Scaler**", "Consuming **SVM** MODEL OUT", "Final step before predict"],
        io=[
            ["MODEL IN", "Spec", "From **SVM** (untrained)"],
            ["DATA IN", "X_train", "Scaled train features from **Scaler**"],
            ["TARGET IN", "y_train", "From **Split** TARGET OUT 0"],
            ["MODEL OUT", "Trained", "Fitted model for **Model Predict**"],
        ],
        params=[],
        pipeline="**Scaler** + **Split** labels + **SVM** -> **Model Fit**. " + _ml_ref,
        run=["Wire all three inputs", "Run pipeline", "Confirm trained flag on MODEL OUT"],
        monitors="Check accuracy hints in BUILDER log if enabled.",
        tips=["MODEL IN must be SVM spec card", "DATA/TARGET must be train split only", "Run Predict on test features separately"],
        technical="filterType `MlModelFit`. Step `model_fit` in `ml_pipeline_run.py`.",
    )

    cards["model-predict"] = _spec(
        key="model-predict", title="Model Predict",
        summary="Applies trained MODEL to X_test; outputs predicted labels on TARGET OUT.",
        overview=(
            "**Model Predict** runs inference with **MODEL IN** (trained model from **Model Fit**) on "
            "**DATA IN** (X_test from **Scaler** port 1). **TARGET OUT** carries predicted class labels for "
            "the held-out test epochs. Compare with **Split** y_test offline for accuracy."
        ),
        when=["Held-out evaluation after **Model Fit**", "Generating test predictions in BUILDER", "Closing the ML pipeline"],
        io=[
            ["MODEL IN", "Trained", "From **Model Fit** MODEL OUT"],
            ["DATA IN", "X_test", "Scaled test features"],
            ["TARGET OUT", "Predictions", "Predicted labels"],
        ],
        params=[],
        pipeline="**Model Fit** -> **Model Predict** (test branch from **Scaler**). " + _ml_ref,
        run=["Connect trained MODEL and X_test", "Run", "Export or compare predictions vs y_test"],
        monitors="No standard viewer; use exported JSON in work_dir.",
        tips=["Use test split only on DATA IN", "Train and predict in same Run for consistency", "Bypass to debug upstream scaler"],
        technical="filterType `MlModelPredict`. Step `model_predict` in `ml_pipeline_run.py`.",
    )

    cards["generic-tool"] = _spec(
        key="generic-tool", title="Generic BUILDER Tool",
        summary="Fallback guide when no card-specific markdown exists in Resources/BuilderCardGuides.",
        overview=(
            "Signal Studio loads per-card guides from `Resources/BuilderCardGuides/<key>.md` where `<key>` is "
            "derived from the sbuilder filename, `builtinId`, or `filterType`. When no specific file exists, "
            "the inspector falls back to this **generic-tool** guide. Custom `.sbuilder` tools from the library "
            "follow the same port conventions: **IN** / **OUT** for processing, **VIEW IN** / **VIEW OUT** for monitors."
        ),
        when=["Custom or newly added library tools", "Missing guide key after rename", "Third-party sbuilder cards"],
        io=[
            ["IN", "varies", "Upstream pipeline data"],
            ["OUT", "varies", "Processed output"],
            ["VIEW OUT / VIEW IN", "preview", "Optional visualization ports"],
        ],
        params=[["Tool parameters", "varies", "from sbuilder defaults", "See card inspector and JSON defaults"]],
        pipeline="Follow category folder hints in the Cards panel (01_Data through 07_Viewers).",
        run=[
            "Read description in sbuilder JSON ui.description",
            "Wire IN from compatible upstream card",
            "Run if execution uses MNE Python (reject runner scripts)",
            "Link matching monitor VIEW IN after Run when available",
        ],
        monitors="Check 07_Viewers category for monitors matching your tool name. Connect VIEW IN ← VIEW OUT.",
        tips=[
            "Rename sbuilder file to kebab-case to match guide key slug",
            "See BuilderCardGuide.cpp for key resolution order",
            "Add a dedicated <key>.md to override this fallback",
        ],
        technical="Key resolution: eeg-source; ML/SVM cards use dedicated keys (svm, bandpower-extractor, etc.); "
        "else sbuilder filename; else slugify(builtinId); else filterType map. See BuilderCardGuide.cpp.",
        monitor=True,
        notes=["Add a specific guide file to replace this fallback for your tool."],
    )

    missing = [k for k in EXPECTED_KEYS if k not in cards]
    if missing:
        raise RuntimeError(f"Missing card definitions: {missing}")
    return cards


def main() -> None:
    cards = build_cards()
    OUT_DIR.mkdir(parents=True, exist_ok=True)
    count = 0
    for key in EXPECTED_KEYS:
        spec = cards[key]
        (OUT_DIR / f"{key}.md").write_text(render(spec), encoding="utf-8")
        count += 1
    print(count)


if __name__ == "__main__":
    main()
