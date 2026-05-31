#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphBasicStats
{
bool isBasicStatsTtestToolNode (const BuilderGraph::Node& node);
bool isBasicStatsReportMonitorToolNode (const BuilderGraph::Node& node);

void syncBasicStatsTtestNodeState (BuilderGraph::Node& node);
void syncBasicStatsReportMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsA, int epochsB, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setBasicStatsMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath);
void clearBasicStatsMonitorPaths (BuilderGraph::Node& node);

static constexpr int bsChannelParamIndex = 0;
static constexpr int bsTminMsParamIndex = 1;
static constexpr int bsTmaxMsParamIndex = 2;
static constexpr int bsTypeParamIndex = 3;
static constexpr int bsInAParamIndex = 4;
static constexpr int bsInBParamIndex = 5;
static constexpr int bsLastParamIndex = bsInBParamIndex;

static constexpr int bsMonGaugeParamIndex = 0;
static constexpr int bsMonZoomParamIndex = 1;
static constexpr int bsMonLastParamIndex = bsMonZoomParamIndex;

juce::String& channelName (BuilderGraph::Node& node);
juce::String channelName (const BuilderGraph::Node& node);
void setChannelName (BuilderGraph::Node& node, const juce::String& name);
juce::String channelDisplay (const BuilderGraph::Node& node);

float tminMs (const BuilderGraph::Node& node);
float tmaxMs (const BuilderGraph::Node& node);
void stepTminMs (BuilderGraph::Node& node, bool next);
void stepTmaxMs (BuilderGraph::Node& node, bool next);

bool isPairedTest (const BuilderGraph::Node& node);
void stepTestType (BuilderGraph::Node& node, bool next);
juce::String testTypeLabel (const BuilderGraph::Node& node);

juce::String inputCondADisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);
juce::String inputCondBDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                const BuilderGraph* graph = nullptr);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsChannelPicker (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

bool acceptsEpochsInput (const BuilderGraph::Node& source);

int basicStatsPlotAreaHeight();
int basicStatsParamsPixelHeight (const BuilderGraph::Node& node);
int basicStatsBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphBasicStats
