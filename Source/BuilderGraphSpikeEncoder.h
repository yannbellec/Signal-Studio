#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphSpikeEncoder
{
bool isSpikeEncoderToolNode (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool canEmitMlSpikesOut (const BuilderGraph::Node& node);

void syncSpikeEncoderNodeState (BuilderGraph::Node& node);

int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsCycle (int paramIndex);
bool paramSliderEnabled (int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> spikesOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::String encodingKeyForNode (const BuilderGraph::Node& node);
float timeStepMsFromIndex (int index);

juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
} // namespace BuilderGraphSpikeEncoder
