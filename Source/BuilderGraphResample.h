#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BUILDER MNE resample (Raw / Epochs). */
namespace BuilderGraphResample
{
bool isResampleToolNode (const BuilderGraph::Node& node);
bool isResampleSummaryMonitorToolNode (const BuilderGraph::Node& node);

void syncResampleNodeState (BuilderGraph::Node& node);
void syncResampleSummaryMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int samplesBefore, int samplesAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setResampleMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& summaryPngPath);
void clearResampleMonitorPaths (BuilderGraph::Node& node);

static constexpr int rsTargetSfParamIndex = 0;
static constexpr int rsInputModeParamIndex = 1;
static constexpr int rsResampleEpochsParamIndex = 2;
static constexpr int rsNpadParamIndex = 3;
static constexpr int rsSkipNearParamIndex = 4;
static constexpr int rsPlotSummaryParamIndex = 5;
static constexpr int rsLastParamIndex = rsPlotSummaryParamIndex;

static constexpr int rsMonPreferPngParamIndex = 0;
static constexpr int rsMonStatsOverlayParamIndex = 1;
static constexpr int rsMonZoomParamIndex = 2;
static constexpr int rsMonLastParamIndex = rsMonZoomParamIndex;

float targetSfHz (const BuilderGraph::Node& node);
void stepTargetSfHz (BuilderGraph::Node& node, bool next);
int inputMode (const BuilderGraph::Node& node);
void stepInputMode (BuilderGraph::Node& node, bool next);
bool resampleEpochs (const BuilderGraph::Node& node);
void setResampleEpochs (BuilderGraph::Node& node, bool on);
int npadMode (const BuilderGraph::Node& node);
void stepNpadMode (BuilderGraph::Node& node, bool next);
bool skipIfNear (const BuilderGraph::Node& node);
void setSkipIfNear (BuilderGraph::Node& node, bool on);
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

int resamplePlotAreaHeight();
int resampleParamsPixelHeight (const BuilderGraph::Node& node);
int resampleBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphResample
