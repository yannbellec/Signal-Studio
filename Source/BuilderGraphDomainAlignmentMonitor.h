#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphDomainAlignmentMonitor
{
bool isDomainAlignmentMonitorToolNode (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool acceptsMlDomainTargetDataInput (const BuilderGraph::Node& node);
int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> sourceDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> targetDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
int paramRowCount();
int paramsPixelHeight (const BuilderGraph::Node& node);
int plotAreaHeight();
int bodyPlotHeight (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
bool paramIsLinkStatus (const BuilderGraph::Node& node, int paramIndex);
bool paramIsCycle (int paramIndex);
bool paramIsToggle (int paramIndex);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void syncNodeState (BuilderGraph::Node& node);
juce::File monitorJsonFile (const BuilderGraph::Node& node);
bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderGraphDomainAlignmentMonitor
