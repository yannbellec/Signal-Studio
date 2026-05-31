#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphSourceEstimate
{
bool isSourceEstimateToolNode (const BuilderGraph::Node& node);
bool isSourceEstimateBrainMonitorToolNode (const BuilderGraph::Node& node);

void syncSourceEstimateNodeState (BuilderGraph::Node& node);
void syncSourceEstimateBrainMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int channelsBefore, int verticesAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setSourceEstimateMonitorPath (BuilderGraph::Node& node,
                                   const juce::File& jsonPath,
                                   const juce::File& brainPngPath,
                                   const juce::File& stcLhPath = {});
void clearSourceEstimateMonitorPaths (BuilderGraph::Node& node);

static constexpr int seMethodParamIndex = 0;
static constexpr int seSnrParamIndex = 1;
static constexpr int sePlotBrainParamIndex = 2;
static constexpr int seLastParamIndex = sePlotBrainParamIndex;

static constexpr int seMonPreferPngParamIndex = 0;
static constexpr int seMonStatsOverlayParamIndex = 1;
static constexpr int seMonZoomParamIndex = 2;
static constexpr int seMonLastParamIndex = seMonZoomParamIndex;

int methodIndex (const BuilderGraph::Node& node);
void stepMethod (BuilderGraph::Node& node, bool next);
juce::String methodLabel (int index);

float snrValue (const BuilderGraph::Node& node);
void stepSnr (BuilderGraph::Node& node, bool next);

bool plotBrain (const BuilderGraph::Node& node);
void setPlotBrain (BuilderGraph::Node& node, bool on);

juce::String inputEvokedDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);
juce::String inputForwardDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                const BuilderGraph* graph = nullptr);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int sourceEstimatePlotAreaHeight();
int sourceEstimateParamsPixelHeight (const BuilderGraph::Node& node);
int sourceEstimateBodyPlotHeight (const BuilderGraph::Node& node);

bool acceptsEvokedInput (const BuilderGraph::Node& source);
bool acceptsForwardInput (const BuilderGraph::Node& source);
} // namespace BuilderGraphSourceEstimate
