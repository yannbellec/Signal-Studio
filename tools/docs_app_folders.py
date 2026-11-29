"""The folders of the Cards panel, exactly as the app shows them, and which card sits where.

Folder names come from the app's card library (BuilderToolLibrary.cpp, the folders under
%APPDATA%/Signal Studio/BuilderTools, and "library.folder" / "category" in each card.json).
The app removes the number in front ("02_") and shows spaces instead of underscores.
"""
import docs_app_cards
from docs_app_cards import CARDS

# id, title in the panel, parent folder (or ""), one line in plain words, step of the run
FOLDERS = [
    ("events", "Data & Events", "", "Read the markers in your recording, rename them, move them in time, join runs.", "events"),
    ("temporal", "Temporal Filters", "Preprocessing", "Filters that work along time: remove slow drift, fast noise, the power line hum. Also cut the recording.", "native"),
    ("spatial", "Spatial Filters", "Preprocessing", "Work across electrodes: the reference, bipolar pairs, the Laplacian, removing or repairing channels.", "native"),
    ("artifacts", "Artifacts", "Preprocessing", "Clean blinks, muscle and bursts of noise from the continuous signal. Also change the sample rate.", "mixed"),
    ("epoching", "Epoching & Rejection", "", "Cut the recording into epochs, set the baseline, and drop the bad ones.", "python"),
    ("erp", "Time Domain (ERP)", "Analysis Features", "Average epochs into ERPs and measure them.", "python"),
    ("freq", "Frequency Domain", "Analysis Features", "Spectra, band power, the 1/f background, time-frequency maps, and group results.", "python"),
    ("source", "Spatial & Source", "Analysis Features", "Head model and source estimate: guess where in the brain a signal comes from.", "python"),
    ("connectivity", "Connectivity", "Analysis Features", "How much two electrodes move together.", "python"),
    ("stats", "Statistics", "", "Compare two conditions.", "python"),
    ("export", "Export", "", "Save the data at any point of the pipeline.", "python"),
    ("ml", "Machine Learning", "", "Teach a model to tell conditions apart, and read its results.", "ml"),
    ("viewers", "Viewers", "", "Cards that only show things: head maps, spectra, curves, images. They never change the data.", "monitor"),
    ("dl", "Deep Learning", "", "Build a neural network from layer cards and train it.", "ml"),
    ("ai", "AI Assistants", "", "Cards that open a chat with an AI that can use the app for you.", "assistant"),
    ("composite", "Composite", "", "A group of cards packed into one card. It lives in the Composites panel.", "native"),
]

WHERE = {
    "events": "event_read event_mapper latency_shifter concatenate_epochs",
    "temporal": "high_pass low_pass band_pass notch crop detrend erplab_filter",
    "spatial": "car reref bipolar csd drop_channels manual_interpolation channel_operations",
    "artifacts": "ica ica_from_file asr prep wavelet_threshold resample",
    "epoching": "epoching fixed_length_epochs baseline_correction mne_threshold autoreject faster erplab_artifact_detection",
    "erp": "averaging erp_measure",
    "freq": "psd_welch psd_multitaper band_power specparam morlet_tfr cohort_collector",
    "source": "forward_model source_estimate_loreta",
    "connectivity": "functional_connectivity",
    "stats": "basic_stats_ttest cluster_permutation",
    "export": "export_data",
    "ml": ("label_extractor feature_extractor covariance_estimator train_test_split standard_scaler svm riemann "
           "fbcsp filter_bank_extractor xdawn_spatial_filter xdawn_classifier model_fit model_predict "
           "classification_report confusion_matrix evaluation_monitor model_inspector riemann_manifold xdawn_erp fbcsp_selection"),
    "viewers": "topo_monitor psd_monitor plot_line plot_heatmap plot_spectrogram",
    "dl": ("epochs_tensorizer dl_layer_temporal_conv dl_layer_spatial_conv dl_layer_separable_conv dl_layer_batch_norm "
           "dl_layer_activation dl_layer_pooling dl_layer_dropout dl_layer_classifier neural_net_fit neural_net_predict"),
    "ai": "ai_claude ai_chatgpt ai_gemini ai_ollama",
    "composite": "composite",
}

FOLDER_OF = {}
for fid, ids in WHERE.items():
    for i in ids.split():
        FOLDER_OF["signalstudio." + i] = fid

missing = [c["id"] for c in CARDS if c["id"] not in FOLDER_OF]
assert not missing, missing
for c in CARDS:
    c["family"] = FOLDER_OF[c["id"]]

# Same shape as docs_app_cards.FAMILIES: (id, title, line, kind). The title shows the parent.
FAMILIES = [(f, (p + " / " + t) if p else t, d, k) for f, t, p, d, k in FOLDERS]

# Every module that imported docs_app_cards.FAMILIES sees the app folders from now on.
docs_app_cards.FAMILIES[:] = FAMILIES
