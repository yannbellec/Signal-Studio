#!/usr/bin/env python3
"""Write the 7 standard workflows of the app as .sbuilder files.

They are the same graphs the app places from Workflows > All Workflows
(MainComponent.cpp: placeStandardPreprocessOnGraph, placeStandardErpOnGraph,
placeTimeFrequencyOnGraph, placeRestingStateOnGraph,
placeScatterPlotSourceWorkflowOnGraph, placeSnnSpikeRasterWorkflowOnGraph and
the FBCSP motor-imagery chain), saved in the builder-graph format so they can
be downloaded from the site and opened like any published workflow.

Each card carries only its id, its built-in id and its filter type: the app
fills every setting with the card's defaults when it loads the file, the same
way it does for the test graphs in tests/fixtures/builder.

    python tools/make_standard_workflows.py
"""
from __future__ import annotations

import json
import pathlib

OUT = pathlib.Path(__file__).resolve().parent.parent / "assets" / "workflows" / "standard"

# card id -> (title, built-in id, filter type)
CARDS = {
    "iir_filter": ("IIR Filter", "IIR FILTER", "IirFilter"),
    "car": ("CAR", "CAR", "CAR"),
    "ica": ("ICA", "ICA", "ICA"),
    "epoching": ("Epoching", "EPOCHING", "Epoching"),
    "baseline_correction": ("Baseline Correction", "BASELINE CORRECTION", "BaselineCorrection"),
    "averaging": ("Averaging", "AVERAGING", "Averaging"),
    "plot_line": ("Plot Line", "PLOT LINE", "PlotLine"),
    "morlet_tfr": ("Morlet TFR", "MORLET TFR", "MorletTfr"),
    "plot_spectrogram": ("Plot Spectrogram", "PLOT SPECTROGRAM", "PlotSpectrogram"),
    "psd_welch": ("PSD Welch", "PSD WELCH", "PsdWelch"),
    "psd_monitor": ("PSD Monitor", "PSD MONITOR", "PsdMonitor"),
    "event_mapper": ("Event Mapper", "EVENT MAPPER", "EventMapper"),
    "forward_model": ("Forward Model (Head Model)", "FORWARD MODEL", "ForwardModel"),
    "source_estimate_loreta": ("Source Estimate (LORETA)", "SOURCE ESTIMATE", "SourceEstimateLoreta"),
    "plot_scatter": ("Plot Scatter 3D", "PLOT SCATTER", "PlotScatter"),
    "epochs_tensorizer": ("Epochs Tensorizer", "EPOCHS TENSORIZER", "DlEpochsTensorizer"),
    "spike_encoder": ("Spike Encoder", "SPIKE ENCODER", "DlSpikeEncoder"),
    "plot_raster": ("Plot Raster", "PLOT RASTER", "PlotRaster"),
    "filter_bank_extractor": ("Filter Bank Extractor", "FILTER BANK EXTRACTOR", "MlFilterBankExtractor"),
    "label_extractor": ("Label Extractor", "LABEL EXTRACTOR", "MlLabelExtractor"),
    "train_test_split": ("Train / Test Split", "TRAIN TEST SPLIT", "MlTrainTestSplit"),
    "fbcsp": ("FBCSP Classifier", "FBCSP CLASSIFIER", "FbcspClassifier"),
    "model_fit": ("Model Fit", "MODEL FIT", "MlModelFit"),
    "model_predict": ("Model Predict", "MODEL PREDICT", "MlModelPredict"),
    "evaluation_monitor": ("Evaluation Monitor", "EVALUATION MONITOR", "MlEvaluationMonitor"),
    "classification_report": ("Classification Report", "CLASSIFICATION REPORT", "ClassificationReportMonitor"),
}

COL, ROW = 300, 200  # spacing on the canvas


class Graph:
    def __init__(self, name: str, description: str):
        self.name, self.description = name, description
        self.nodes = [{"id": 1, "kind": "eeg", "title": "EEG", "recordingIndex": 0,
                       "position": {"x": 80, "y": 200}}]

    def add(self, card: str, col: int, row: int = 0, **links) -> int:
        title, builtin, ftype = CARDS[card]
        nid = len(self.nodes) + 1
        node = {"id": nid, "kind": "tool", "title": title, "builtinId": builtin,
                "cardId": "signalstudio." + card,
                "toolInstance": {"filterType": ftype, "name": builtin},
                "position": {"x": 80 + COL * col, "y": 200 + ROW * row}}
        node.update(links)
        self.nodes.append(node)
        return nid

    def doc(self) -> dict:
        return {"format": "signal-studio.builder-graph", "version": 1, "name": self.name,
                "description": self.description, "recordingIndex": 0, "nodes": self.nodes}


def preprocess() -> Graph:
    g = Graph("Standard Preprocessing", "IIR filter, common average reference and ICA after the EEG file.")
    a = g.add("iir_filter", 1, inputFromNodeId=1)
    b = g.add("car", 2, inputFromNodeId=a)
    g.add("ica", 3, inputFromNodeId=b)
    return g


def erp() -> Graph:
    g = Graph("Standard ERP", "Epoching, baseline correction and averaging, with the evoked response on a line plot.")
    e = g.add("epoching", 1, inputFromNodeId=1)
    b = g.add("baseline_correction", 2, inputFromNodeId=e)
    a = g.add("averaging", 3, inputFromNodeId=b)
    g.add("plot_line", 4, viewInputFromNodeId=a)
    return g


def timefreq() -> Graph:
    g = Graph("Time-Frequency", "Morlet time-frequency power of the epochs, and their Welch power spectrum.")
    e = g.add("epoching", 1, inputFromNodeId=1)
    m = g.add("morlet_tfr", 2, inputFromNodeId=e)
    g.add("plot_spectrogram", 3, viewInputFromNodeId=m)
    p = g.add("psd_welch", 3, 1, inputFromNodeId=m)
    g.add("psd_monitor", 4, 1, viewInputFromNodeId=p)
    return g


def resting() -> Graph:
    g = Graph("Resting State", "IIR filter and common average reference, then epochs and their Welch power spectrum.")
    a = g.add("iir_filter", 1, inputFromNodeId=1)
    b = g.add("car", 2, inputFromNodeId=a)
    e = g.add("epoching", 3, inputFromNodeId=b)
    p = g.add("psd_welch", 4, inputFromNodeId=e)
    g.add("psd_monitor", 5, viewInputFromNodeId=p)
    return g


def scatter_source() -> Graph:
    g = Graph("Plot Scatter 3D (ERP Sources)",
              "Evoked response, head model and LORETA source estimate, shown as a 3D scatter of source points.")
    m = g.add("event_mapper", 1, inputFromNodeId=1)
    e = g.add("epoching", 2, inputFromNodeId=m)
    a = g.add("averaging", 3, inputFromNodeId=e)
    f = g.add("forward_model", 3, 1, inputFromNodeId=e)
    s = g.add("source_estimate_loreta", 4, inputFromNodeId=a, secondInputFromNodeId=f)
    g.add("plot_scatter", 5, viewInputFromNodeId=s)
    return g


def snn_raster() -> Graph:
    g = Graph("SNN Spike Raster (Encoding QC)",
              "Epochs turned into a tensor, encoded as spikes, and shown as a raster to check the encoding.")
    e = g.add("epoching", 1, inputFromNodeId=1)
    t = g.add("epochs_tensorizer", 2, inputFromNodeId=e)
    s = g.add("spike_encoder", 3, mlDataInputFromNodeId=t)
    g.add("plot_raster", 4, viewInputFromNodeId=s)
    return g


def motor_imagery() -> Graph:
    g = Graph("Motor Imagery (FBCSP)",
              "Filter bank common spatial patterns on motor-imagery epochs: train/test split, fit, predict and evaluate.")
    e = g.add("epoching", 1, inputFromNodeId=1)
    fb = g.add("filter_bank_extractor", 2, mlEpochingSourceNodeId=e)
    lb = g.add("label_extractor", 2, 1, mlEpochingSourceNodeId=e)
    sp = g.add("train_test_split", 3, mlDataInputFromNodeId=fb, mlTargetInputFromNodeId=lb)
    cl = g.add("fbcsp", 3, 1)
    fit = g.add("model_fit", 4, modelInputFromNodeId=cl, mlDataInputFromNodeId=sp, mlTargetInputFromNodeId=sp)
    pr = g.add("model_predict", 5, modelInputFromNodeId=fit, mlDataInputFromNodeId=sp, mlDataInputSourceOutPort=1)
    g.add("evaluation_monitor", 6, mlTargetInputFromNodeId=sp, mlTargetInputSourceOutPort=1, mlPredInputFromNodeId=pr)
    g.add("classification_report", 6, 1, mlTargetInputFromNodeId=sp, mlTargetInputSourceOutPort=1,
          mlPredInputFromNodeId=pr)
    return g


WORKFLOWS = {
    "standard-preprocessing": preprocess,
    "standard-erp": erp,
    "time-frequency": timefreq,
    "motor-imagery-fbcsp": motor_imagery,
    "resting-state": resting,
    "plot-scatter-3d-erp-sources": scatter_source,
    "snn-spike-raster": snn_raster,
}


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    for slug, make in WORKFLOWS.items():
        path = OUT / f"{slug}.sbuilder"
        path.write_text(json.dumps(make().doc(), indent=2) + "\n", encoding="utf-8")
        print("wrote", path.relative_to(OUT.parent.parent.parent))


if __name__ == "__main__":
    main()
