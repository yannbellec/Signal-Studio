#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphFunctionalConnectivity
{
bool isFunctionalConnectivityToolNode (const BuilderGraph::Node& node);
bool isFunctionalConnectivityMatrixMonitorToolNode (const BuilderGraph::Node& node);

void syncFunctionalConnectivityNodeState (BuilderGraph::Node& node);
void syncFunctionalConnectivityMatrixMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setFunctionalConnectivityMonitorPath (BuilderGraph::Node& node,
                                           const juce::File& jsonPath,
                                           const juce::File& heatmapPng,
                                           const juce::File& chordPng);
void clearFunctionalConnectivityMonitorPaths (BuilderGraph::Node& node);

static constexpr int fcMetricParamIndex = 0;
static constexpr int fcBandParamIndex = 1;
static constexpr int fcPlotHeatmapParamIndex = 2;
static constexpr int fcPlotChordParamIndex = 3;
static constexpr int fcLastParamIndex = fcPlotChordParamIndex;

static constexpr int fcMonLayerParamIndex = 0;
static constexpr int fcMonHeadParamIndex = 1;
static constexpr int fcMonThresholdParamIndex = 2;
static constexpr int fcMonViewParamIndex = 3;
static constexpr int fcMonColormapParamIndex = 4;
static constexpr int fcMonZoomParamIndex = 5;
static constexpr int fcMonLastParamIndex = fcMonZoomParamIndex;

bool fcMatrixMonitorUsesModelInput (const BuilderGraph::Node& node);
int fcMatrixMonitorParamRowCount (const BuilderGraph::Node& node);

int metricIndex (const BuilderGraph::Node& node);
void stepMetric (BuilderGraph::Node& node, bool next);
juce::String metricLabel (const BuilderGraph::Node& node);

int bandIndex (const BuilderGraph::Node& node);
void stepBand (BuilderGraph::Node& node, bool next);
juce::String bandLabel (const BuilderGraph::Node& node);
float bandFminHz (const BuilderGraph::Node& node);
float bandFmaxHz (const BuilderGraph::Node& node);

bool plotHeatmap (const BuilderGraph::Node& node);
void setPlotHeatmap (BuilderGraph::Node& node, bool on);
bool plotChord (const BuilderGraph::Node& node);
void setPlotChord (BuilderGraph::Node& node, bool on);

int monitorViewMode (const BuilderGraph::Node& node);
void stepMonitorViewMode (BuilderGraph::Node& node, bool next);
juce::String monitorViewLabel (const BuilderGraph::Node& node);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsSlider (int paramIndex);
float thresholdSliderNormalised (const BuilderGraph::Node& node);
void setThresholdFromSlider (BuilderGraph::Node& node, float t);
bool paramIsDropdown (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int functionalConnectivityPlotAreaHeight();
int functionalConnectivityParamsPixelHeight (const BuilderGraph::Node& node);
int functionalConnectivityBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphFunctionalConnectivity
