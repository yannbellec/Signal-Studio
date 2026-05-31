#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphFcInspect
{
bool isDualPortFcMatrixMonitor (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool hasModelInput (const BuilderGraph::Node& node);
bool hasDataInput (const BuilderGraph::Node& node);
bool hasExclusiveInputConflict (const BuilderGraph::Node& node);

void onModelInputConnected (BuilderGraph::Node& node);
void onDataInputConnected (BuilderGraph::Node& node);

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::String linkBlockedReasonModel (const BuilderGraph& graph, int targetId, int sourceId);
juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String activeInputMode (const BuilderGraph::Node& node);

juce::File plotImageFile (const BuilderGraph::Node& node);
juce::File monitorJsonFile (const BuilderGraph::Node& node);

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
bool loadCachedPlotIntoImage (const BuilderGraph::Node& node, juce::Image& outImage);
} // namespace BuilderGraphFcInspect
