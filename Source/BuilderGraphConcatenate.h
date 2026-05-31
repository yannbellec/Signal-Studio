#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BUILDER MNE concatenate_epochs (merge runs / blocks). Dual IN: A + B. */
namespace BuilderGraphConcatenate
{
bool isConcatenateEpochsToolNode (const BuilderGraph::Node& node);
bool isConcatenateSummaryMonitorToolNode (const BuilderGraph::Node& node);

void syncConcatenateNodeState (BuilderGraph::Node& node);
void syncConcatenateSummaryMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setConcatenateMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& summaryPngPath);
void clearConcatenateMonitorPaths (BuilderGraph::Node& node);

static constexpr int catAddKeysParamIndex = 0;
static constexpr int catCopyAnnotParamIndex = 1;
static constexpr int catRequireMatchParamIndex = 2;
static constexpr int catPlotSummaryParamIndex = 3;
static constexpr int catLastParamIndex = catPlotSummaryParamIndex;

static constexpr int catMonPreferPngParamIndex = 0;
static constexpr int catMonStatsOverlayParamIndex = 1;
static constexpr int catMonZoomParamIndex = 2;
static constexpr int catMonLastParamIndex = catMonZoomParamIndex;

bool addKeys (const BuilderGraph::Node& node);
void setAddKeys (BuilderGraph::Node& node, bool on);
int copyAnnotationsIndex (const BuilderGraph::Node& node);
void stepCopyAnnotations (BuilderGraph::Node& node, bool next);
juce::String copyAnnotationsLabel (int index);
bool requireSameChannels (const BuilderGraph::Node& node);
void setRequireSameChannels (BuilderGraph::Node& node, bool on);
bool plotSummary (const BuilderGraph::Node& node);
void setPlotSummary (BuilderGraph::Node& node, bool on);

juce::String inputADisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);
juce::String inputBDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int concatenatePlotAreaHeight();
int concatenateParamsPixelHeight (const BuilderGraph::Node& node);
int concatenateBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphConcatenate
