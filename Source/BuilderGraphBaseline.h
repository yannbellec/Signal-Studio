#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphBaseline
{
bool isBaselineCorrectionToolNode (const BuilderGraph::Node& node);
bool isBaselineCorrectionSummaryMonitorToolNode (const BuilderGraph::Node& node);

void syncBaselineCorrectionNodeState (BuilderGraph::Node& node);
void syncBaselineCorrectionSummaryMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setBaselineCorrectionMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& summaryPngPath);
void clearBaselineCorrectionMonitorPaths (BuilderGraph::Node& node);

static constexpr int blTminParamIndex = 0;
static constexpr int blTmaxParamIndex = 1;
static constexpr int blPreviewChParamIndex = 2;
static constexpr int blUseCleanedParamIndex = 3;
static constexpr int blPlotSummaryParamIndex = 4;
static constexpr int blLastParamIndex = blPlotSummaryParamIndex;

static constexpr int blMonPreferPngParamIndex = 0;
static constexpr int blMonStatsOverlayParamIndex = 1;
static constexpr int blMonZoomParamIndex = 2;
static constexpr int blMonLastParamIndex = blMonZoomParamIndex;

float baselineBmin (const BuilderGraph::Node& node);
float baselineBmax (const BuilderGraph::Node& node);
void stepBaselineBmin (BuilderGraph::Node& node, bool next, float epochTmin, float epochTmax);
void stepBaselineBmax (BuilderGraph::Node& node, bool next, float epochTmin, float epochTmax);

int previewChannelIndex (const BuilderGraph::Node& node);
void stepPreviewChannel (BuilderGraph::Node& node, bool next, int maxChannels);

bool useCleanedEpochs (const BuilderGraph::Node& node);
void setUseCleanedEpochs (BuilderGraph::Node& node, bool on);
bool plotSummary (const BuilderGraph::Node& node);
void setPlotSummary (BuilderGraph::Node& node, bool on);

void resolveEpochSpan (const BuilderGraph::Node& node, const BuilderGraph* graph, float& outTmin, float& outTmax);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next, const BuilderGraph* graph = nullptr);

int baselineCorrectionPlotAreaHeight();
int baselineCorrectionParamsPixelHeight (const BuilderGraph::Node& node);
int baselineCorrectionBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphBaseline
