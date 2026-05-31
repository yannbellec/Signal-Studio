#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BUILDER Averaging (MNE epochs.average / evoked ERP). */
namespace BuilderGraphAveraging
{
bool isAveragingToolNode (const BuilderGraph::Node& node);
bool isAveragingJointMonitorToolNode (const BuilderGraph::Node& node);
bool isAveragingPipelineToolNode (const BuilderGraph::Node& node);

void syncAveragingNodeState (BuilderGraph::Node& node);
void syncAveragingJointMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setAveragingMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& jointPngPath);
void clearAveragingMonitorPaths (BuilderGraph::Node& node);

static constexpr int avgEventParamIndex = 0;
static constexpr int avgMinTrialsParamIndex = 1;
static constexpr int avgCleanEpochsParamIndex = 2;
static constexpr int avgPlotJointParamIndex = 3;
static constexpr int avgLastParamIndex = avgPlotJointParamIndex;

static constexpr int avgMonZoomParamIndex = 0;
static constexpr int avgMonShowSemParamIndex = 1;
static constexpr int avgMonLastParamIndex = avgMonShowSemParamIndex;

juce::String eventTag (const BuilderGraph::Node& node);
void stepEventTag (BuilderGraph::Node& node, bool next);
int minTrials (const BuilderGraph::Node& node);
void stepMinTrials (BuilderGraph::Node& node, bool next);
bool useCleanedEpochs (const BuilderGraph::Node& node);
void setUseCleanedEpochs (BuilderGraph::Node& node, bool on);
bool plotJoint (const BuilderGraph::Node& node);
void setPlotJoint (BuilderGraph::Node& node, bool on);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int averagingPlotAreaHeight();
int averagingParamsPixelHeight (const BuilderGraph::Node& node);
int averagingBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphAveraging
