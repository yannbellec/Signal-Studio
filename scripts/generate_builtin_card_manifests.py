#!/usr/bin/env python3
"""Generate Resources/cards/*/card.json for all built-in BUILDER cards."""
from __future__ import annotations

import json
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
OUT = REPO / "Resources" / "cards"


def _ports(
    *,
    signal_in: bool = False,
    signal_out: bool = True,
    epochs_implicit: bool = False,
    data_in: bool = False,
    data_out: bool = False,
    data_out_labels: list[str] | None = None,
    test_data_in: bool = False,
    target_in: bool = False,
    target_out: bool = False,
    model_in: bool = False,
    model_out: bool = False,
    view_in: bool = False,
    pred_in: bool = False,
    hist_in: bool = False,
    graph_in: bool = False,
    graph_out: bool = False,
    spikes_in: bool = False,
    domain_target_data_in: bool = False,
    synthetic_data_in: bool = False,
) -> dict:
    p: dict = {}
    if signal_in:
        p["signal_in"] = True
    if signal_out:
        p["signal_out"] = True
    if epochs_implicit:
        p["epochs_implicit"] = True
    if data_in:
        p["data_in"] = True
    if data_out:
        p["data_out"] = {"enabled": True, "labels": data_out_labels or ["DATA"]}
    if test_data_in:
        p["test_data_in"] = True
    if target_in:
        p["target_in"] = True
    if target_out:
        p["target_out"] = True
    if model_in:
        p["model_in"] = True
    if model_out:
        p["model_out"] = True
    if view_in:
        p["view_in"] = True
    if pred_in:
        p["pred_in"] = True
    if hist_in:
        p["hist_in"] = True
    if graph_in:
        p["graph_in"] = True
    if graph_out:
        p["graph_out"] = True
    if spikes_in:
        p["spikes_in"] = True
    if domain_target_data_in:
        p["domain_target_data_in"] = True
    if synthetic_data_in:
        p["synthetic_data_in"] = True
    return p


def card(
    card_id: str,
    display_name: str,
    category: str,
    *,
    kind: str = "python",
    entry: str = "run.py",
    native_handler: str = "",
    phase: str = "reject_chain",
    topological: bool = False,
    requires_epochs: bool = False,
    filter_type: str = "",
    builtin_id: str = "",
    legacy_step: str = "",
    legacy_script: str = "",
    ports: dict | None = None,
    params: list | None = None,
    artifacts: list | None = None,
    ui: dict | None = None,
) -> dict:
    execution: dict = {"kind": kind, "timeout_sec": 600}
    if kind == "python" or kind == "monitor":
        execution["entry"] = entry
    if kind == "native_cpp" and native_handler:
        execution["native_handler_id"] = native_handler
    manifest: dict = {
        "schema_version": 1,
        "id": card_id,
        "display_name": display_name,
        "version": "1.0.0",
        "category": category,
        "execution": execution,
        "run": {
            "phase": phase,
            "topological": topological,
            "requires_epochs_bundle": requires_epochs,
        },
        "ports": ports or {},
        "params": params or [],
        "ui": ui
        or {
            "kind": "juce_generic",
            "bridge_version": 1,
            "params_binding": "by_key",
        },
        "license": {
            "required": False,
            "product_id": "",
        },
        "author": {
            "name": "Signal Studio",
            "contact": "",
            "url": "",
        },
        "marketplace": {
            "listing_id": "",
            "url": "",
            "tier": "builtin",
        },
    }
    legacy: dict = {}
    if filter_type:
        legacy["filter_type"] = filter_type
    if builtin_id:
        legacy["builtin_id"] = builtin_id
    if legacy_step:
        legacy["step"] = legacy_step
    if legacy_script:
        legacy["script"] = legacy_script
    if legacy:
        manifest["legacy"] = legacy
    if artifacts:
        manifest["artifacts"] = {"emits": artifacts}
    return manifest


# ── Catalog ──────────────────────────────────────────────────────────────────

CATALOG: list[dict] = []

def add(c: dict) -> None:
    CATALOG.append(c)


# Native continuous filters
for ft, name, handler in [
    ("Notch", "Notch", "notch"),
    ("HighPass", "High Pass", "high_pass"),
    ("LowPass", "Low Pass", "low_pass"),
    ("BandPass", "Band Pass", "band_pass"),
    ("PolyBandPass", "Poly Band Pass", "poly_band_pass"),
    ("CAR", "CAR", "car"),
    ("CSD", "CSD", "csd"),
    ("CSP", "CSP", "csp"),
]:
    add(card(
        f"signalstudio.{handler}",
        name,
        "preprocessing.spatial" if handler in ("car", "csd", "csp") else "preprocessing.temporal",
        kind="native_cpp",
        native_handler=handler,
        phase="signal_pre_reject",
        filter_type=ft,
        ports=_ports(signal_in=True, signal_out=True),
    ))

# Events (native)
for ft, cid, name in [
    ("EventRead", "event_read", "Read Events"),
    ("EventMapper", "event_mapper", "Event Mapper"),
    ("LatencyShifter", "latency_shifter", "Latency Shifter"),
    ("BehavioralLinker", "behavioral_linker", "Behavioral Linker"),
]:
    add(card(
        f"signalstudio.{cid}",
        name,
        "data_events",
        kind="native_cpp",
        native_handler=cid,
        phase="events",
        filter_type=ft,
        ports=_ports(signal_in=True, signal_out=True),
    ))

# Core reject
add(card("signalstudio.epoching", "Epoching", "epoching_reject", phase="reject_chain",
         requires_epochs=False, filter_type="Epoching", legacy_script="epoching_run.py",
         ports=_ports(signal_in=True, signal_out=True), artifacts=[{"kind": "epochs_bundle"}]))
add(card("signalstudio.autoreject", "AutoReject", "epoching_reject", phase="reject_chain",
         requires_epochs=True, filter_type="AutoReject", legacy_script="autoreject_run.py",
         ports=_ports(signal_in=True, signal_out=True)))
add(card("signalstudio.mne_threshold", "MNE Threshold", "epoching_reject", phase="reject_chain",
         filter_type="MneThreshold", legacy_script="mne_threshold_reject_run.py",
         ports=_ports(signal_in=True, signal_out=True)))

# Post-epoch reject scripts
POST_EPOCH = [
    ("Averaging", "averaging", "averaging_run.py"),
    ("ChannelMath", "channel_math", "channel_math_run.py"),
    ("PsdWelch", "psd_welch", "psd_welch_run.py"),
    ("MorletTfr", "morlet_tfr", "morlet_tfr_run.py"),
    ("FunctionalConnectivity", "functional_connectivity", "functional_connectivity_run.py"),
    ("Resample", "resample", "resample_run.py"),
    ("DropChannels", "drop_channels", "drop_channels_run.py"),
    ("BaselineCorrection", "baseline_correction", "baseline_correction_run.py"),
    ("ConcatenateEpochs", "concatenate_epochs", "concatenate_epochs_run.py"),
    ("ForwardModel", "forward_model", "forward_model_run.py"),
    ("SourceEstimateLoreta", "source_estimate_loreta", "source_estimate_loreta_run.py"),
    ("ClusterPermutation", "cluster_permutation", "cluster_permutation_run.py"),
    ("ExportData", "export_data", "export_data_run.py"),
    ("ManualInterpolation", "manual_interpolation", "manual_interpolation_run.py"),
    ("BasicStatsTtest", "basic_stats_ttest", "basic_stats_ttest_run.py"),
]
for ft, slug, script in POST_EPOCH:
    add(card(
        f"signalstudio.{slug}",
        ft.replace("Ttest", " t-test").replace("Epochs", " Epochs"),
        "analysis",
        phase="reject_chain",
        requires_epochs=True,
        filter_type=ft,
        legacy_script=script,
        ports=_ports(signal_in=True, signal_out=True),
    ))

# ML pipeline
add(card("signalstudio.label_extractor", "Label Extractor", "machine_learning",
         phase="ml_pipeline", topological=True, requires_epochs=True,
         filter_type="MlLabelExtractor", legacy_step="label_extractor",
         ports=_ports(epochs_implicit=True, target_out=True),
         params=[
             {"key": "classes", "label": "Classes", "widget": "text_list", "default": ["1", "2"]},
             {"key": "cutoff_mode", "label": "Cutoff", "widget": "enum",
              "options": ["Drop other", "Map to 0", "Map to 1"], "default": "Drop other"},
             {"key": "auto_classes_from_file", "label": "Auto from file", "widget": "bool", "default": False},
         ],
         artifacts=[{"kind": "target_vector", "port": "target_out"}]))

add(card("signalstudio.epochs_vectorizer", "Epochs Vectorizer", "machine_learning",
         phase="ml_pipeline", topological=True, requires_epochs=True,
         filter_type="MlEpochsVectorizer", legacy_step="epochs_vectorizer",
         ports=_ports(epochs_implicit=True, data_out=True),
         artifacts=[{"kind": "data_matrix", "port": "data_out"}]))

add(card("signalstudio.bandpower_extractor", "Bandpower Extractor", "machine_learning",
         phase="ml_pipeline", topological=True, requires_epochs=True,
         filter_type="MlBandpowerExtractor", legacy_step="bandpower_extractor",
         ports=_ports(epochs_implicit=True, data_out=True),
         artifacts=[{"kind": "data_matrix", "port": "data_out"}]))

add(card("signalstudio.covariance_estimator", "Covariance Estimator", "machine_learning",
         phase="ml_pipeline", topological=True, requires_epochs=True,
         filter_type="MlCovarianceEstimator", legacy_step="covariance_estimator",
         ports=_ports(epochs_implicit=True, data_out=True),
         params=[
             {"key": "estimator", "label": "Estimator", "widget": "enum",
              "options": ["scm", "ledoit-wolf", "oas", "mcd"], "default": "ledoit-wolf"},
             {"key": "filter_bank", "label": "Filter Bank", "widget": "bool", "default": False},
         ],
         artifacts=[{"kind": "covariance_stack", "port": "data_out"}]))

add(card("signalstudio.train_test_split", "Train / Test Split", "machine_learning",
         phase="ml_pipeline", topological=True,
         filter_type="MlTrainTestSplit", legacy_step="train_test_split",
         ports=_ports(data_in=True, target_in=True, data_out=True, data_out_labels=["X tr", "X te"],
                      target_out=True),
         params=[
             {"key": "test_size", "label": "Test size", "widget": "float", "default": 0.2, "min": 0.05, "max": 0.5},
             {"key": "shuffle", "label": "Shuffle", "widget": "bool", "default": True},
         ],
         artifacts=[{"kind": "split", "port": "data_out"}]))

add(card("signalstudio.standard_scaler", "Standard Scaler", "machine_learning",
         phase="ml_pipeline", topological=True,
         filter_type="MlStandardScaler", legacy_step="standard_scaler",
         ports=_ports(data_in=True, data_out=True),
         artifacts=[{"kind": "scaled_split", "port": "data_out"}]))

add(card("signalstudio.model_fit", "Model Fit", "machine_learning",
         phase="ml_pipeline", topological=True,
         filter_type="MlModelFit", legacy_step="model_fit",
         ports=_ports(data_in=True, target_in=True, model_in=True, model_out=True),
         artifacts=[{"kind": "model", "port": "model_out"}]))

add(card("signalstudio.model_predict", "Model Predict", "machine_learning",
         phase="ml_pipeline", topological=True,
         filter_type="MlModelPredict", legacy_step="model_predict",
         ports=_ports(data_in=True, model_in=True, target_out=True),
         artifacts=[{"kind": "target_vector", "port": "target_out"}]))

add(card("signalstudio.leakage_auditor", "Leakage Auditor", "machine_learning",
         phase="ml_pipeline", topological=True,
         filter_type="MlLeakageAuditor", legacy_step="leakage_auditor",
         ports=_ports(data_in=True, test_data_in=True, target_in=True,
                      data_out=True, data_out_labels=["X tr", "X te", "y tr", "y te"])))

add(card("signalstudio.filter_bank_extractor", "Filter Bank Extractor", "machine_learning",
         phase="model_spec_filter_bank", filter_type="MlFilterBankExtractor", legacy_step="filter_bank_extractor",
         ports=_ports(epochs_implicit=True, data_out=True)))

# Model specs (Option B — one manifest phase per console section)
for ft, slug, script, phase in [
    ("SvmClassifier", "svm", "svm_run.py", "model_spec_svm"),
    ("RiemannClassifier", "riemann", "riemann_run.py", "model_spec_riemann"),
    ("FbcspClassifier", "fbcsp", "fbcsp_run.py", "model_spec_fbcsp"),
    ("XdawnClassifier", "xdawn_classifier", "xdawn_run.py", "model_spec_xdawn_classifier"),
]:
    add(card(f"signalstudio.{slug}", slug.upper().replace("_", " "), "machine_learning.spec",
             phase=phase, filter_type=ft, legacy_script=script,
             ports=_ports(model_out=True)))

add(card("signalstudio.xdawn_spatial_filter", "xDAWN Spatial Filter", "machine_learning",
         phase="model_spec_xdawn_spatial", filter_type="XdawnSpatialFilter", legacy_step="xdawn_spatial_filter",
         ports=_ports(epochs_implicit=True, target_in=True, data_out=True)))

# ML pipeline pre-blocks (console sections before DL architecture headers)
add(card("signalstudio.domain_splitter", "Domain Splitter", "deep_learning",
         phase="ml_pipeline_pre_domain_splitter", topological=True,
         filter_type="DlDomainSplitter", legacy_step="domain_splitter",
         ports=_ports(data_in=True, data_out=True, data_out_labels=["SOURCE", "TARGET"],
                      domain_target_data_in=True)))

add(card("signalstudio.adversarial_fit", "Adversarial Fit", "deep_learning",
         phase="ml_pipeline_pre_adversarial", topological=True,
         filter_type="DlAdversarialFit", legacy_step="adversarial_fit",
         ports=_ports(data_in=True, target_in=True, model_in=True)))

add(card("signalstudio.synthetic_injector", "Synthetic Data Injector", "deep_learning",
         phase="ml_pipeline_pre_synthetic_injector", topological=True,
         filter_type="DlSyntheticInjector", legacy_step="synthetic_injector",
         ports=_ports(data_in=True, data_out=True, synthetic_data_in=True)))

add(card("signalstudio.spike_encoder", "Spike Encoder", "deep_learning",
         phase="dl_architecture_spike_encoder", topological=True,
         filter_type="DlSpikeEncoder", legacy_step="spike_encoder",
         ports=_ports(data_in=True, data_out=True, spikes_in=True)))

# DL
add(card("signalstudio.epochs_tensorizer", "Epochs Tensorizer", "deep_learning",
         phase="dl_tensorizer", topological=True, requires_epochs=True,
         filter_type="DlEpochsTensorizer", legacy_step="epochs_tensorizer",
         ports=_ports(epochs_implicit=True, data_out=True),
         artifacts=[{"kind": "tensor3d", "port": "data_out"}]))

# DL architectures (Option B — phase matches console section)
DL_ARCH = [
    ("transfer_learning", "Transfer Learning", "ml_pipeline_pre_transfer_learning", "DlTransferLearningArchitecture"),
    ("generative", "Generative", "ml_pipeline_pre_generative", "DlGenerativeArchitecture"),
    ("autoencoder", "Autoencoder", "dl_architecture_autoencoder", "DlAutoencoderArchitecture"),
    ("snn", "SNN", "dl_architecture_snn_block", "DlSnnArchitecture"),
    ("eegnet", "EEGNet", "dl_architecture_snn_block", "DlEegnetArchitecture"),
    ("deepconvnet", "DeepConvNet", "dl_architecture_deepconvnet", "DlDeepconvnetArchitecture"),
    ("shallowconvnet", "ShallowConvNet", "dl_architecture_shallowconvnet", "DlShallowconvnetArchitecture"),
    ("eeg_tcnet", "EEG-TCNet", "dl_architecture_eeg_tcnet", "DlEegTcnetArchitecture"),
    ("eeg_conformer", "EEG-Conformer", "dl_architecture_eeg_conformer", "DlEegConformerArchitecture"),
    ("tsception", "TSCeption", "dl_architecture_tsception_gnn", "DlTsceptionArchitecture"),
    ("gnn", "GNN", "dl_architecture_tsception_gnn", "DlGnnArchitecture"),
    ("eeg_transformer", "EEG-Transformer", "dl_architecture_eeg_transformer", "DlEegTransformerArchitecture"),
]
for slug, name, phase, ft in DL_ARCH:
    add(card(f"signalstudio.{slug}_architecture", f"{name} Architecture", "deep_learning",
             phase=phase, filter_type=ft, legacy_step=f"{slug}_build_spec",
             ports=_ports(model_out=True)))

add(card("signalstudio.neural_net_fit", "Neural Net Fit", "deep_learning",
         phase="dl_fit", topological=True, filter_type="DlNeuralNetFit", legacy_step="neural_net_fit",
         ports=_ports(data_in=True, target_in=True, model_in=True, model_out=True, hist_in=True)))
add(card("signalstudio.neural_net_predict", "Neural Net Predict", "deep_learning",
         phase="dl_fit", topological=True, filter_type="DlNeuralNetPredict", legacy_step="neural_net_predict",
         ports=_ports(data_in=True, model_in=True, target_out=True, spikes_in=True)))

# Monitors (Option B — phase matches console section)
MONITORS = [
    ("TopoMonitor", "topo_monitor", "topo_monitor_run.py", "monitor_topo_psd"),
    ("PsdMonitor", "psd_monitor", "psd_monitor_run.py", "monitor_topo_psd"),
    ("ConfusionMatrixMonitor", "confusion_matrix", "ml_confusion_matrix.py", "monitor_pre_topo"),
    ("ClassificationReportMonitor", "classification_report", "ml_classification_report.py", "monitor_pre_topo"),
    ("RocAucMonitor", "roc_auc", "ml_roc_auc.py", "monitor_pre_topo"),
    ("MlModelInspector", "model_inspector", "ml_model_inspector_run.py", "monitor_xdawn_erp_tail"),
    ("GnnBrainMonitor", "gnn_brain", "gnn_brain_monitor_run.py", "monitor_xdawn_erp_tail"),
    ("MlTrainingHistoryMonitor", "training_history", "ml_training_history_run.py", "monitor_pre_topo"),
    ("MlEvaluationMonitor", "evaluation_monitor", "ml_evaluation_run.py", "monitor_pre_topo"),
    ("FunctionalConnectivityMonitor", "fc_matrix", "fc_matrix_monitor_run.py", "monitor_fc"),
    ("RiemannManifoldMonitor", "riemann_manifold", "riemann_manifold_run.py", "monitor_riemann_manifold"),
    ("FbcspSelectionViewer", "fbcsp_selection", "fbcsp_selection_run.py", "monitor_fbcsp_selection"),
    ("XdawnErpViewer", "xdawn_erp", "xdawn_erp_viewer_run.py", "monitor_xdawn_erp_tail"),
    ("GraphStructureViewer", "graph_structure", "graph_structure_viewer_run.py", "monitor_xdawn_erp_tail"),
    ("SignalReconstructionMonitor", "recon_monitor", "recon_monitor_run.py", "monitor_xdawn_erp_tail"),
    ("LatentSpaceExplorer", "latent_explorer", "latent_explorer_run.py", "monitor_xdawn_erp_tail"),
    ("DlDomainAlignmentMonitor", "domain_alignment", "domain_alignment_run.py", "monitor_xdawn_erp_tail"),
    ("DlSyntheticEegInspector", "synthetic_inspector", "synthetic_inspector_run.py", "monitor_xdawn_erp_tail"),
    ("SnnRasterMonitor", "snn_raster", "snn_raster_run.py", "monitor_xdawn_erp_tail"),
]
for ft, slug, script, phase in MONITORS:
    add(card(f"signalstudio.{slug}", ft.replace("Monitor", " Monitor"), "monitors",
             kind="monitor", phase=phase, filter_type=ft, legacy_script=script,
             ports=_ports(view_in=True, pred_in=("confusion" in slug or "roc" in slug))))

# ICA
add(card("signalstudio.ica", "ICA", "preprocessing.artifacts", kind="native_cpp",
         native_handler="ica", phase="signal_pre_reject", filter_type="ICA",
         ports=_ports(signal_in=True, signal_out=True)))


def write_card(manifest: dict) -> None:
    card_id = manifest["id"]
    folder = OUT / card_id.replace(".", "/")
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / "card.json"
    path.write_text(json.dumps(manifest, indent=2, ensure_ascii=False) + "\n", encoding="utf-8")


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    run_template = (OUT / "signalstudio" / "label_extractor" / "run.py")
    for m in CATALOG:
        write_card(m)
        folder = OUT / m["id"].replace(".", "/")
        kind = m.get("execution", {}).get("kind", "python")
        if kind in ("python", "monitor") and run_template.exists():
            dest = folder / "run.py"
            if not dest.exists():
                dest.write_text(run_template.read_text(encoding="utf-8"), encoding="utf-8")
    index = {"schema_version": 1, "cards": [m["id"] for m in CATALOG]}
    (OUT / "index.json").write_text(json.dumps(index, indent=2) + "\n", encoding="utf-8")
    print(f"Wrote {len(CATALOG)} card manifests to {OUT}")


if __name__ == "__main__":
    main()
