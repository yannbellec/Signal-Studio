#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphForwardModel
{
bool isForwardModelToolNode (const BuilderGraph::Node& node);
bool isForwardModelSummaryMonitorToolNode (const BuilderGraph::Node& node);

void syncForwardModelNodeState (BuilderGraph::Node& node);
void syncForwardModelSummaryMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int channelsBefore, int sourcesAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setForwardModelMonitorPath (BuilderGraph::Node& node,
                                 const juce::File& jsonPath,
                                 const juce::File& summaryPngPath,
                                 const juce::File& forwardFifPath = {});
void clearForwardModelMonitorPaths (BuilderGraph::Node& node);

static constexpr int fmTemplateParamIndex = 0;
static constexpr int fmModelTypeParamIndex = 1;
static constexpr int fmSpacingParamIndex = 2;
static constexpr int fmPlotSummaryParamIndex = 3;
static constexpr int fmLastParamIndex = fmPlotSummaryParamIndex;

static constexpr int fmMonPreferPngParamIndex = 0;
static constexpr int fmMonStatsOverlayParamIndex = 1;
static constexpr int fmMonZoomParamIndex = 2;
static constexpr int fmMonLastParamIndex = fmMonZoomParamIndex;

int templateIndex (const BuilderGraph::Node& node);
void stepTemplate (BuilderGraph::Node& node, bool next);
juce::String templateLabel (int index);

int modelTypeIndex (const BuilderGraph::Node& node);
void stepModelType (BuilderGraph::Node& node, bool next);
juce::String modelTypeLabel (int index);

int sourceSpacingIndex (const BuilderGraph::Node& node);
void stepSourceSpacing (BuilderGraph::Node& node, bool next);
juce::String sourceSpacingLabel (int index);

bool plotSummary (const BuilderGraph::Node& node);
void setPlotSummary (BuilderGraph::Node& node, bool on);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int forwardModelPlotAreaHeight();
int forwardModelParamsPixelHeight (const BuilderGraph::Node& node);
int forwardModelBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphForwardModel
