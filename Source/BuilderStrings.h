#pragma once

#include <JuceHeader.h>

/** English UI copy for BUILDER (ASCII only). See Source/Builder/BUILDER_UI_LOCALE.md */
namespace BuilderStrings
{
inline juce::String statusPrefix() { return "BUILDER - "; }

// High-pass card parameter labels (must match BuilderGraph param indices)
inline const char* highPassLabelFc() { return "Cutoff (fc)"; }
inline const char* highPassLabelOrder() { return "Order (slope)"; }
inline const char* highPassLabelTransitionBw() { return "Trans. band (dF)"; }
inline const char* highPassLabelArchitecture() { return "Architecture"; }
inline const char* highPassLabelPhase() { return "Phase filter"; }

// High-pass menus
inline const char* highPassArchIir() { return "IIR (real-time)"; }
inline const char* highPassArchFir() { return "FIR (linear phase)"; }
inline const char* highPassPhaseCausal() { return "Causal"; }
inline const char* highPassPhaseZero() { return "Zero-phase (0ph)"; }

// Low-pass card (same param layout as high-pass)
inline const char* lowPassLabelFc() { return "Cutoff (fc)"; }
inline const char* lowPassLabelOrder() { return "Order (slope)"; }
inline const char* lowPassLabelTransitionBw() { return "Trans. band (dF)"; }
inline const char* lowPassLabelArchitecture() { return "Architecture"; }
inline const char* lowPassLabelPhase() { return "Phase filter"; }

inline const char* lowPassArchIir() { return "IIR (real-time)"; }
inline const char* lowPassArchFir() { return "FIR (linear phase)"; }
inline const char* lowPassPhaseCausal() { return "Causal"; }
inline const char* lowPassPhaseZero() { return "Zero-phase (0ph)"; }

// Band-pass card (EEG band preset + fine-tune)
inline const char* bandPassLabelPreset() { return "EEG band"; }
inline const char* bandPassLabelLow() { return "Low (Hz)"; }
inline const char* bandPassLabelHigh() { return "High (Hz)"; }
inline const char* bandPassLabelOrder() { return "Order (slope)"; }
inline const char* bandPassLabelArchitecture() { return "Architecture"; }
inline const char* bandPassLabelPhase() { return "Phase filter"; }

inline const char* bandPassArchIir() { return "IIR (real-time)"; }
inline const char* bandPassArchFir() { return "FIR (linear phase)"; }
inline const char* bandPassPhaseCausal() { return "Causal"; }
inline const char* bandPassPhaseZero() { return "Zero-phase (0ph)"; }

// Poly band-pass (per-band toggle + Low/High + shared filter design)
inline const char* polyBandPassLabelDelta() { return "Delta"; }
inline const char* polyBandPassLabelTheta() { return "Theta"; }
inline const char* polyBandPassLabelAlpha() { return "Alpha"; }
inline const char* polyBandPassLabelBeta() { return "Beta"; }
inline const char* polyBandPassLabelGamma() { return "Gamma"; }
inline const char* polyBandPassLabelCombine() { return "Combine"; }
inline const char* polyBandPassCombineAverage() { return "Average"; }
inline const char* polyBandPassCombineSum() { return "Sum"; }
inline const char* polyBandPassLabelOrder() { return "Order (slope)"; }
inline const char* polyBandPassLabelArchitecture() { return "Architecture"; }
inline const char* polyBandPassLabelPhase() { return "Phase filter"; }

inline const char* polyBandPassArchIir() { return "IIR (real-time)"; }
inline const char* polyBandPassArchFir() { return "FIR (linear phase)"; }
inline const char* polyBandPassPhaseCausal() { return "Causal"; }
inline const char* polyBandPassPhaseZero() { return "Zero-phase (0ph)"; }

// Common Average Reference (CAR)
inline const char* carLabelActive() { return "Active"; }
inline const char* carLabelMinChannels() { return "Min channels"; }
inline const char* carLabelIncludeExcluded() { return "Incl. excluded"; }
inline const char* carOn() { return "On"; }
inline const char* carOff() { return "Off"; }

// Surface Laplacian / CSD (spherical spline)
inline const char* csdLabelActive() { return "Active"; }
inline const char* csdLabelLambda() { return "Lambda"; }
inline const char* csdLabelSplineOrder() { return "Spline m"; }
inline const char* csdLabelHeadRadius() { return "Head R"; }
inline const char* csdOn() { return "On"; }
inline const char* csdOff() { return "Off"; }

// Common Spatial Patterns (CSP)
inline const char* cspLabelActive() { return "Active"; }
inline const char* cspLabelNComponents() { return "Components"; }
inline const char* cspLabelCovariance() { return "Covariance"; }
inline const char* cspLabelShrinkage() { return "Shrinkage"; }
inline const char* cspLabelCovEst() { return "Cov epochs"; }
inline const char* cspLabelLog() { return "Log power"; }
inline const char* cspLabelNormTrace() { return "Norm trace"; }
inline const char* cspLabelEpochLen() { return "Epoch (s)"; }
inline const char* cspLabelOverlap() { return "Overlap %"; }
inline const char* cspLabelLabels() { return "Label mode"; }
inline const char* cspLabelClassTags() { return "Class tags"; }
inline const char* cspLabelCompOrder() { return "Comp. order"; }
inline const char* cspOn() { return "On"; }
inline const char* cspOff() { return "Off"; }

// Independent Component Analysis (ICA)
inline const char* icaOn() { return "On"; }
inline const char* icaOff() { return "Off"; }

// PSD monitor
inline const char* psdOn() { return "On"; }
inline const char* psdOff() { return "Off"; }
inline const char* psdPowerUnitLinear() { return "uV^2/Hz"; }
inline const char* psdMonitorPlotPlaceholder() { return "Run to render PSD"; }

// ERP / trial map plot units
inline const char* erpAmplitudeUnit() { return "uV"; }

// ERP monitor
inline const char* erpOn() { return "On"; }
inline const char* erpOff() { return "Off"; }
inline const char* erpMonitorPlotPlaceholder() { return "Run to render ERP"; }

// Trial map / ERP image
inline const char* trialMapOn() { return "On"; }
inline const char* trialMapOff() { return "Off"; }
inline const char* trialMapMonitorPlotPlaceholder() { return "Run to render trial map"; }
inline const char* epochsImageMonitorPlotPlaceholder() { return "Run to render epochs image"; }
inline const char* rejectLogMonitorPlotPlaceholder() { return "Run AutoReject, link VIEW IN"; }
inline const char* mneThresholdMonitorPlotPlaceholder() { return "Run MNE Threshold, link VIEW IN"; }
inline const char* averagingJointMonitorPlotPlaceholder() { return "Run Averaging, link VIEW IN"; }
inline const char* channelMathJointMonitorPlotPlaceholder() { return "Run Channel Math, link VIEW IN"; }
inline const char* psdWelchMonitorPlotPlaceholder() { return "Run PSD Welch, link VIEW IN"; }
inline const char* morletTfrMonitorPlotPlaceholder() { return "Run Morlet TFR, link VIEW IN"; }
inline const char* resampleMonitorPlotPlaceholder() { return "Run Resampling, link VIEW IN"; }
inline const char* dropChannelsMonitorPlotPlaceholder() { return "Run Drop Channels, link VIEW IN"; }
inline const char* baselineCorrectionMonitorPlotPlaceholder() { return "Run Baseline Correction, link VIEW IN"; }
inline const char* forwardModelMonitorPlotPlaceholder() { return "Run Forward Model, link VIEW IN"; }
inline const char* sourceEstimateBrainMonitorPlotPlaceholder() { return "Run Source Estimate, link VIEW IN"; }
inline const char* concatenateMonitorPlotPlaceholder() { return "Run Concatenate, link VIEW IN"; }
inline const char* exportMonitorPlotPlaceholder() { return "Run Export Data, link VIEW IN"; }
inline const char* manualInterpolationTopoPlotPlaceholder() { return "Run Manual Interpolation, link VIEW IN"; }
inline const char* basicStatsReportPlotPlaceholder() { return "Run Basic Stats, link VIEW IN"; }
inline const char* functionalConnectivityPlotPlaceholder() { return "Run Functional Connectivity, link VIEW IN"; }
inline const char* clusterPermutationErpPlotPlaceholder() { return "Run Cluster Permutation, link ERP VIEW IN"; }

// Viewer plot cards
inline const char* viewerPlotPlaceholder() { return "Plot area"; }
inline const char* eventsStemMonitorPlotPlaceholder() { return "Connect VIEW IN to READ EVENTS or EVENT MAPPER"; }
inline const char* topoMonitorPlotPlaceholder() { return "Run to render topo"; }
inline const char* spectrogramMonitorPlotPlaceholder() { return "Run to render ERSP"; }
inline const char* scatterOn() { return "On"; }
inline const char* scatterOff() { return "Off"; }
inline const char* scatterMonitorPlotPlaceholder() { return "Run after CSP"; }
} // namespace BuilderStrings
