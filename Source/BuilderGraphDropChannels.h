#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphDropChannels
{
bool isDropChannelsToolNode (const BuilderGraph::Node& node);
bool isDropChannelsSummaryMonitorToolNode (const BuilderGraph::Node& node);

void syncDropChannelsNodeState (BuilderGraph::Node& node);
void syncDropChannelsSummaryMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int channelsBefore, int channelsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setDropChannelsMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& summaryPngPath);
void clearDropChannelsMonitorPaths (BuilderGraph::Node& node);

static constexpr int dcChannelsParamIndex = 0;
static constexpr int dcDropEpochsParamIndex = 1;
static constexpr int dcIgnoreMissingParamIndex = 2;
static constexpr int dcMinKeepParamIndex = 3;
static constexpr int dcPresetParamIndex = 4;
static constexpr int dcPlotSummaryParamIndex = 5;
static constexpr int dcLastParamIndex = dcPlotSummaryParamIndex;

static constexpr int dcMonPreferPngParamIndex = 0;
static constexpr int dcMonStatsOverlayParamIndex = 1;
static constexpr int dcMonZoomParamIndex = 2;
static constexpr int dcMonLastParamIndex = dcMonZoomParamIndex;

juce::String channelDropCsv (const BuilderGraph::Node& node);
void setChannelDropCsv (BuilderGraph::Node& node, const juce::String& csv);
std::vector<juce::String> droppedChannelList (const BuilderGraph::Node& node);
bool isChannelDropped (const BuilderGraph::Node& node, const juce::String& name);
void toggleDroppedChannel (BuilderGraph::Node& node, const juce::String& name);
void applyPreset (BuilderGraph::Node& node, int presetIndex, const std::vector<juce::String>& availableNames);

bool dropEpochs (const BuilderGraph::Node& node);
void setDropEpochs (BuilderGraph::Node& node, bool on);
bool ignoreMissing (const BuilderGraph::Node& node);
void setIgnoreMissing (BuilderGraph::Node& node, bool on);
int minKeep (const BuilderGraph::Node& node);
void stepMinKeep (BuilderGraph::Node& node, bool next);
int presetIndex (const BuilderGraph::Node& node);
void stepPreset (BuilderGraph::Node& node, bool next);
bool plotSummary (const BuilderGraph::Node& node);
void setPlotSummary (BuilderGraph::Node& node, bool on);

juce::String channelsDisplaySummary (const BuilderGraph::Node& node);
juce::String presetLabel (int index);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
bool paramIsChannelPicker (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int dropChannelsPlotAreaHeight();
int dropChannelsParamsPixelHeight (const BuilderGraph::Node& node);
int dropChannelsBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphDropChannels
