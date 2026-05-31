#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphSnnRasterMonitor
{
bool isSnnRasterMonitorToolNode (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);
bool acceptsMlSpikesInput (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

int plotAreaHeight();
int paramRowCount();
int paramsPixelHeight (const BuilderGraph::Node& node);
int bodyPlotHeight (const BuilderGraph::Node& node);
int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
bool paramIsLinkStatus (const BuilderGraph::Node& node, int paramIndex);
bool paramIsCycle (int paramIndex);
bool paramIsToggle (int paramIndex);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> spikesInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::File monitorJsonFile (const BuilderGraph::Node& node);
bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex,
                          juce::String& errorOut);
} // namespace BuilderGraphSnnRasterMonitor
