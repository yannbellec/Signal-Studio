#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BUILDER PSD Welch: MNE epochs.compute_psd(method='welch'). */
namespace BuilderGraphPsdWelch
{
bool isPsdWelchToolNode (const BuilderGraph::Node& node);
bool isPsdWelchPlotMonitorToolNode (const BuilderGraph::Node& node);

void syncPsdWelchNodeState (BuilderGraph::Node& node);
void syncPsdWelchPlotMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setPsdWelchMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& plotPngPath);
void clearPsdWelchMonitorPaths (BuilderGraph::Node& node);

static constexpr int pwEventParamIndex = 0;
static constexpr int pwFminParamIndex = 1;
static constexpr int pwFmaxParamIndex = 2;
static constexpr int pwNfftParamIndex = 3;
static constexpr int pwOverlapParamIndex = 4;
static constexpr int pwMinEpochsParamIndex = 5;
static constexpr int pwCleanEpochsParamIndex = 6;
static constexpr int pwPlot2dParamIndex = 7;
static constexpr int pwLastParamIndex = pwPlot2dParamIndex;

static constexpr int pwMonScaleParamIndex = 0;
static constexpr int pwMonChannelsParamIndex = 1;
static constexpr int pwMonChannelIndexParamIndex = 2;
static constexpr int pwMonFmaxParamIndex = 3;
static constexpr int pwMonZoomParamIndex = 4;
static constexpr int pwMonMarkersParamIndex = 5;
static constexpr int pwMonLastParamIndex = pwMonMarkersParamIndex;

juce::String eventTag (const BuilderGraph::Node& node);
void stepEventTag (BuilderGraph::Node& node, bool next);
float fminHz (const BuilderGraph::Node& node);
void stepFminHz (BuilderGraph::Node& node, bool next);
float fmaxHz (const BuilderGraph::Node& node);
void stepFmaxHz (BuilderGraph::Node& node, bool next);
int nFft (const BuilderGraph::Node& node);
void stepNFft (BuilderGraph::Node& node, bool next);
int overlapPercent (const BuilderGraph::Node& node);
void stepOverlapPercent (BuilderGraph::Node& node, bool next);
int minEpochs (const BuilderGraph::Node& node);
void stepMinEpochs (BuilderGraph::Node& node, bool next);
bool useCleanedEpochs (const BuilderGraph::Node& node);
void setUseCleanedEpochs (BuilderGraph::Node& node, bool on);
bool plot2d (const BuilderGraph::Node& node);
void setPlot2d (BuilderGraph::Node& node, bool on);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int psdWelchPlotAreaHeight();
int psdWelchParamsPixelHeight (const BuilderGraph::Node& node);
int psdWelchBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphPsdWelch
