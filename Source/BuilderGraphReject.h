#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BUILDER reject pipeline: Epoching, AutoReject, MNE threshold (MNE + autoreject). */
namespace BuilderGraphReject
{
bool isEpochingToolNode (const BuilderGraph::Node& node);
bool isAutoRejectToolNode (const BuilderGraph::Node& node);
bool isMneThresholdRejectToolNode (const BuilderGraph::Node& node);
bool isRejectPipelineToolNode (const BuilderGraph::Node& node);

void syncEpochingNodeState (BuilderGraph::Node& node);
void syncAutoRejectNodeState (BuilderGraph::Node& node);
void syncMneThresholdNodeState (BuilderGraph::Node& node);

BuilderRejectRunner::ScriptKind scriptKindForNode (const BuilderGraph::Node& node);
juce::var buildParamsJson (const BuilderGraph::Node& node);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setRejectLogPath (BuilderGraph::Node& node, const juce::File& path);
void clearRejectLogPath (BuilderGraph::Node& node);
void setThresholdMonitorPath (BuilderGraph::Node& node, const juce::File& path);
void clearThresholdMonitorPath (BuilderGraph::Node& node);

// Epoching
static constexpr int epochTminParamIndex = 0;
static constexpr int epochTmaxParamIndex = 1;
static constexpr int epochBaselineToggleParamIndex = 2;
static constexpr int epochBaselineBminParamIndex = 3;
static constexpr int epochBaselineBmaxParamIndex = 4;
static constexpr int epochRejectByAnnotationParamIndex = 5;
static constexpr int epochEventRepeatedParamIndex = 6;

float epochTmin (const BuilderGraph::Node& node);
float epochTmax (const BuilderGraph::Node& node);
void stepEpochTmin (BuilderGraph::Node& node, bool next);
void stepEpochTmax (BuilderGraph::Node& node, bool next);
bool epochBaselineOn (const BuilderGraph::Node& node);
void setEpochBaselineOn (BuilderGraph::Node& node, bool on);
float epochBaselineBmin (const BuilderGraph::Node& node);
float epochBaselineBmax (const BuilderGraph::Node& node);
void stepEpochBaselineBmin (BuilderGraph::Node& node, bool next);
void stepEpochBaselineBmax (BuilderGraph::Node& node, bool next);
juce::String epochBaselineDisplay (const BuilderGraph::Node& node);
bool epochRejectByAnnotation (const BuilderGraph::Node& node);
void setEpochRejectByAnnotation (BuilderGraph::Node& node, bool on);
int epochEventRepeatedIndex (const BuilderGraph::Node& node);
juce::String epochEventRepeatedDisplay (const BuilderGraph::Node& node);
juce::String epochEventRepeatedMneValue (const BuilderGraph::Node& node);
void stepEpochEventRepeated (BuilderGraph::Node& node, bool next);
void setEpochEventRepeatedIndex (BuilderGraph::Node& node, int index);
bool epochingParamIsToggle (const BuilderGraph::Node& node, int paramIndex);
bool epochingParamIsDropdown (const BuilderGraph::Node& node, int paramIndex);

// AutoReject
static constexpr int autoRejectConsensusParamIndex = 0;
static constexpr int autoRejectInterpolateParamIndex = 1;
static constexpr int autoRejectCvParamIndex = 2;
static constexpr int autoRejectNInterpolateParamIndex = 3;
static constexpr int autoRejectModeParamIndex = 4;

float consensus (const BuilderGraph::Node& node);
bool interpolateBadChannels (const BuilderGraph::Node& node);
void setInterpolateBadChannels (BuilderGraph::Node& node, bool on);
int autoRejectCv (const BuilderGraph::Node& node);
void stepAutoRejectCv (BuilderGraph::Node& node, bool next);
int nInterpolatePresetIndex (const BuilderGraph::Node& node);
juce::String nInterpolatePresetDisplay (const BuilderGraph::Node& node);
void stepNInterpolatePreset (BuilderGraph::Node& node, bool next);
juce::Array<int> nInterpolatePresetValues (int presetIndex);
int modeIndex (const BuilderGraph::Node& node);
juce::String modeDisplay (const BuilderGraph::Node& node);
void stepConsensus (BuilderGraph::Node& node, bool next);
void stepMode (BuilderGraph::Node& node, bool next);
bool autoRejectParamIsInterpolateToggle (const BuilderGraph::Node& node, int paramIndex);
bool autoRejectParamIsDropdown (const BuilderGraph::Node& node, int paramIndex);

// MNE threshold (per MNE channel type: eeg, eog, …)
static constexpr int mnePeakEegParamIndex = 0;
static constexpr int mnePeakEogParamIndex = 1;
static constexpr int mneFlatEegParamIndex = 2;
static constexpr int mneFlatEogParamIndex = 3;
static constexpr int mneThresholdTargetParamIndex = 4;

float peakEegUv (const BuilderGraph::Node& node);
float peakEogUv (const BuilderGraph::Node& node);
float flatEegUv (const BuilderGraph::Node& node);
float flatEogUv (const BuilderGraph::Node& node);
int thresholdTargetIndex (const BuilderGraph::Node& node);
juce::String thresholdTargetDisplay (const BuilderGraph::Node& node);
void stepPeakEegUv (BuilderGraph::Node& node, bool next);
void stepPeakEogUv (BuilderGraph::Node& node, bool next);
void stepFlatEegUv (BuilderGraph::Node& node, bool next);
void stepFlatEogUv (BuilderGraph::Node& node, bool next);
void stepThresholdTarget (BuilderGraph::Node& node, bool next);
void setThresholdTargetByIndex (BuilderGraph::Node& node, int targetIndex);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);

bool autoRejectParamIsInterpolateToggle (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> rejectToggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
} // namespace BuilderGraphReject
