#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphDomainSplitter
{
bool isDomainSplitterToolNode (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool canEmitMlDataOut (const BuilderGraph::Node& node);
int mlDataOutPortCount (const BuilderGraph::Node& node);
juce::String mlDataOutPortLabel (int portIndex);

void syncDomainSplitterNodeState (BuilderGraph::Node& node);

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
juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, int portIndex, const Recording* recording = nullptr);

juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
} // namespace BuilderGraphDomainSplitter
