#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphManualInterpolation
{
bool isManualInterpolationToolNode (const BuilderGraph::Node& node);
bool isManualInterpolationTopoMonitorToolNode (const BuilderGraph::Node& node);

void syncManualInterpolationNodeState (BuilderGraph::Node& node);
void syncManualInterpolationTopoMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int channelsBefore, int channelsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setManualInterpolationMonitorPath (BuilderGraph::Node& node,
                                        const juce::File& jsonPath,
                                        const juce::File& topoPngPath);
void clearManualInterpolationMonitorPaths (BuilderGraph::Node& node);

static constexpr int miBadChannelsParamIndex = 0;
static constexpr int miInterpolateEpochsParamIndex = 1;
static constexpr int miIgnoreMissingParamIndex = 2;
static constexpr int miPlotTopoParamIndex = 3;
static constexpr int miLastParamIndex = miPlotTopoParamIndex;

static constexpr int miMonPreferPngParamIndex = 0;
static constexpr int miMonStatsOverlayParamIndex = 1;
static constexpr int miMonZoomParamIndex = 2;
static constexpr int miMonLastParamIndex = miMonZoomParamIndex;

juce::String badChannelsCsv (const BuilderGraph::Node& node);
void setBadChannelsCsv (BuilderGraph::Node& node, const juce::String& csv);
std::vector<juce::String> badChannelList (const BuilderGraph::Node& node);
bool isBadChannel (const BuilderGraph::Node& node, const juce::String& name);
void toggleBadChannel (BuilderGraph::Node& node, const juce::String& name);

bool interpolateEpochs (const BuilderGraph::Node& node);
void setInterpolateEpochs (BuilderGraph::Node& node, bool on);
bool ignoreMissing (const BuilderGraph::Node& node);
void setIgnoreMissing (BuilderGraph::Node& node, bool on);
bool plotTopo (const BuilderGraph::Node& node);
void setPlotTopo (BuilderGraph::Node& node, bool on);

juce::String badChannelsDisplaySummary (const BuilderGraph::Node& node);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsChannelPicker (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int manualInterpolationPlotAreaHeight();
int manualInterpolationParamsPixelHeight (const BuilderGraph::Node& node);
int manualInterpolationBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphManualInterpolation
