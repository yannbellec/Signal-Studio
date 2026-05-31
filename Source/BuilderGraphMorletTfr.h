#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BUILDER Morlet wavelet TFR (MNE tfr_morlet). */
namespace BuilderGraphMorletTfr
{
bool isMorletTfrToolNode (const BuilderGraph::Node& node);
bool isMorletTfrHeatmapMonitorToolNode (const BuilderGraph::Node& node);

void syncMorletTfrNodeState (BuilderGraph::Node& node);
void syncMorletTfrHeatmapMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setMorletTfrMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& heatmapPngPath);
void clearMorletTfrMonitorPaths (BuilderGraph::Node& node);

static constexpr int mtEventParamIndex = 0;
static constexpr int mtFminParamIndex = 1;
static constexpr int mtFmaxParamIndex = 2;
static constexpr int mtNFreqsParamIndex = 3;
static constexpr int mtNCyclesParamIndex = 4;
static constexpr int mtCyclesModeParamIndex = 5;
static constexpr int mtDecimParamIndex = 6;
static constexpr int mtMinEpochsParamIndex = 7;
static constexpr int mtCleanEpochsParamIndex = 8;
static constexpr int mtAvgEpochsParamIndex = 9;
static constexpr int mtUseFftParamIndex = 10;
static constexpr int mtZeroMeanParamIndex = 11;
static constexpr int mtPlotHeatmapParamIndex = 12;
static constexpr int mtLastParamIndex = mtPlotHeatmapParamIndex;

static constexpr int mtMonColormapParamIndex = 0;
static constexpr int mtMonTimeZeroParamIndex = 1;
static constexpr int mtMonZoomParamIndex = 2;
static constexpr int mtMonLastParamIndex = mtMonZoomParamIndex;

juce::String eventTag (const BuilderGraph::Node& node);
void stepEventTag (BuilderGraph::Node& node, bool next);
float fminHz (const BuilderGraph::Node& node);
void stepFminHz (BuilderGraph::Node& node, bool next);
float fmaxHz (const BuilderGraph::Node& node);
void stepFmaxHz (BuilderGraph::Node& node, bool next);
int nFreqs (const BuilderGraph::Node& node);
void stepNFreqs (BuilderGraph::Node& node, bool next);
float nCycles (const BuilderGraph::Node& node);
void stepNCycles (BuilderGraph::Node& node, bool next);
int nCyclesMode (const BuilderGraph::Node& node);
void stepNCyclesMode (BuilderGraph::Node& node, bool next);
int decim (const BuilderGraph::Node& node);
void stepDecim (BuilderGraph::Node& node, bool next);
int minEpochs (const BuilderGraph::Node& node);
void stepMinEpochs (BuilderGraph::Node& node, bool next);
bool useCleanedEpochs (const BuilderGraph::Node& node);
void setUseCleanedEpochs (BuilderGraph::Node& node, bool on);
bool averageEpochs (const BuilderGraph::Node& node);
void setAverageEpochs (BuilderGraph::Node& node, bool on);
bool useFft (const BuilderGraph::Node& node);
void setUseFft (BuilderGraph::Node& node, bool on);
bool zeroMean (const BuilderGraph::Node& node);
void setZeroMean (BuilderGraph::Node& node, bool on);
bool plotHeatmap (const BuilderGraph::Node& node);
void setPlotHeatmap (BuilderGraph::Node& node, bool on);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int morletTfrPlotAreaHeight();
int morletTfrParamsPixelHeight (const BuilderGraph::Node& node);
int morletTfrBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphMorletTfr
