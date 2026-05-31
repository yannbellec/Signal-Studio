#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

namespace BuilderGraphRiemann
{
bool isRiemannClassifierToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);

void syncRiemannNodeState (BuilderGraph::Node& node);

static constexpr int riemannAlgorithmParamIndex = 0;
static constexpr int riemannMetricParamIndex = 1;
static constexpr int riemannLastParamIndex = riemannMetricParamIndex;

int algorithmIndex (const BuilderGraph::Node& node);
void stepAlgorithm (BuilderGraph::Node& node, bool next);
juce::String algorithmLabel (int index);

int metricIndex (const BuilderGraph::Node& node);
void stepMetric (BuilderGraph::Node& node, bool next);
juce::String metricLabel (int index);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsDropdown (int paramIndex);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Colour modelWireColour();
} // namespace BuilderGraphRiemann
