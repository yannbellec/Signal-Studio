#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphClusterPermutation
{
bool isClusterPermutationToolNode (const BuilderGraph::Node& node);

void syncClusterPermutationNodeState (BuilderGraph::Node& node);

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph = nullptr);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, int epochsA, int epochsB, const juce::String& extra = {});
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void clearStatusBanner (BuilderGraph::Node& node);
void setClusterPermutationMonitorPath (BuilderGraph::Node& node, const juce::File& jsonPath);
void clearClusterPermutationMonitorPaths (BuilderGraph::Node& node);

static constexpr int cpPValueParamIndex = 0;
static constexpr int cpPermutationsParamIndex = 1;
static constexpr int cpLastParamIndex = cpPermutationsParamIndex;

float pValueThreshold (const BuilderGraph::Node& node);
void stepPValue (BuilderGraph::Node& node, bool next);

int permutationCount (const BuilderGraph::Node& node);
void stepPermutations (BuilderGraph::Node& node, bool next);

juce::String inputCondADisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);
juce::String inputCondBDisplay (const BuilderGraph::Node& node, const BuilderGraph* graph);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                const BuilderGraph* graph = nullptr);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsDropdown (int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

bool acceptsEpochsInput (const BuilderGraph::Node& source);
} // namespace BuilderGraphClusterPermutation
