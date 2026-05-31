#pragma once

#include "BuilderGraph.h"

/** Shared PRED + TRUTH (TARGET) port layout for ML metric monitor cards. */
namespace BuilderGraphMlPredTruthMonitor
{
bool isMlPredTruthMonitorToolNode (const BuilderGraph::Node& node);

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
int mlPortBandTopY (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> predInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> truthInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::String linkBlockedReasonPred (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String linkBlockedReasonTruth (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
} // namespace BuilderGraphMlPredTruthMonitor
