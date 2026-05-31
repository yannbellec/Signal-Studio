#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphExportData
{
bool isExportDataToolNode (const BuilderGraph::Node& node);
bool isExportSummaryMonitorToolNode (const BuilderGraph::Node& node);

void syncExportDataNodeState (BuilderGraph::Node& node);
void syncExportSummaryMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setExportMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath);
void clearExportMonitorPaths (BuilderGraph::Node& node);

static constexpr int exFormatParamIndex = 0;
static constexpr int exPathParamIndex = 1;
static constexpr int exLastParamIndex = exPathParamIndex;

static constexpr int exMonStatsOverlayParamIndex = 0;
static constexpr int exMonZoomParamIndex = 1;
static constexpr int exMonLastParamIndex = exMonZoomParamIndex;

int formatIndex (const BuilderGraph::Node& node);
void stepFormat (BuilderGraph::Node& node, bool next);
juce::String formatLabel (int index);
juce::String formatExtension (int index);

juce::String& outputPath (BuilderGraph::Node& node);
juce::String outputPath (const BuilderGraph::Node& node);
juce::String outputPathDisplay (const BuilderGraph::Node& node);
void setOutputPath (BuilderGraph::Node& node, const juce::String& path);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
bool paramIsBrowseButton (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int exportPlotAreaHeight();
int exportParamsPixelHeight (const BuilderGraph::Node& node);
int exportBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphExportData
