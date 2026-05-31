#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphRiemannManifold
{
bool isRiemannManifoldMonitorToolNode (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::String linkBlockedReasonModel (const BuilderGraph& graph, int targetId, int sourceId);
juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex);
bool paramIsToggle (const BuilderGraph::Node& node, int paramIndex);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
void syncRiemannManifoldNodeState (BuilderGraph::Node& node);
int plotAreaHeight();
int bodyPlotHeight (const BuilderGraph::Node& node);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
juce::File monitorJsonFile (const BuilderGraph::Node& node);
bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderGraphRiemannManifold
