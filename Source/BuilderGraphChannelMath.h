#pragma once

#include "BuilderGraph.h"
#include "BuilderRejectRunner.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BUILDER Channel Math: MNE combine_evoked(target, standard, weights=[1,-1]). */
namespace BuilderGraphChannelMath
{
bool isChannelMathToolNode (const BuilderGraph::Node& node);
bool isChannelMathJointMonitorToolNode (const BuilderGraph::Node& node);

void syncChannelMathNodeState (BuilderGraph::Node& node);
void syncChannelMathJointMonitorNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsBefore, int epochsAfter, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setChannelMathMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath, const juce::File& jointPngPath);
void clearChannelMathMonitorPaths (BuilderGraph::Node& node);

static constexpr int cmTargetParamIndex = 0;
static constexpr int cmStandardParamIndex = 1;
static constexpr int cmMinTrialsParamIndex = 2;
static constexpr int cmCleanEpochsParamIndex = 3;
static constexpr int cmPlotJointParamIndex = 4;
static constexpr int cmLastParamIndex = cmPlotJointParamIndex;

static constexpr int cmMonZoomParamIndex = 0;
static constexpr int cmMonButterflyParamIndex = 1;
static constexpr int cmMonLastParamIndex = cmMonButterflyParamIndex;

void readEventTags (const BuilderGraph::Node& node, juce::String& target, juce::String& standard);
void writeEventTags (BuilderGraph::Node& node, const juce::String& target, const juce::String& standard);
void stepEventTarget (BuilderGraph::Node& node, bool next);
void stepEventStandard (BuilderGraph::Node& node, bool next);
int minTrials (const BuilderGraph::Node& node);
void stepMinTrials (BuilderGraph::Node& node, bool next);
bool useCleanedEpochs (const BuilderGraph::Node& node);
void setUseCleanedEpochs (BuilderGraph::Node& node, bool on);
bool plotJoint (const BuilderGraph::Node& node);
void setPlotJoint (BuilderGraph::Node& node, bool on);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

int channelMathPlotAreaHeight();
int channelMathParamsPixelHeight (const BuilderGraph::Node& node);
int channelMathBodyPlotHeight (const BuilderGraph::Node& node);
} // namespace BuilderGraphChannelMath
