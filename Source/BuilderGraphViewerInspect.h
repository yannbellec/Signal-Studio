#pragma once

#include "BuilderGraph.h"

class Recording;

namespace BuilderGraphViewerInspect
{
bool isDualPortInspectMonitor (const BuilderGraph::Node& node);
bool isTopoInspectMonitor (const BuilderGraph::Node& node);
bool isPsdInspectMonitor (const BuilderGraph::Node& node);

bool acceptsModelInput (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);

bool hasModelInput (const BuilderGraph::Node& node);
bool hasDataInput (const BuilderGraph::Node& node);
bool hasExclusiveInputConflict (const BuilderGraph::Node& node);

void clearAllInspectInputs (BuilderGraph::Node& node);
void onModelInputConnected (BuilderGraph::Node& node);
void onDataInputConnected (BuilderGraph::Node& node);

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);

/** Plot area height for TOPO/PSD dual-port monitors (Python PNG, no legacy param block). */
int inspectMonitorPlotAreaHeight (const BuilderGraph::Node& node);
int inspectMonitorParamsPixelHeight (const BuilderGraph::Node& node);
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

juce::String linkBlockedReasonModel (const BuilderGraph& graph, int targetId, int sourceId);
juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);

juce::String activeInputMode (const BuilderGraph::Node& node);

/** Run Python on worker thread only (pipeline). Uses meta/plot disk cache. */
bool ensurePlotArtifacts (const BuilderGraph& graph,
                          BuilderGraph::Node& node,
                          int recordingIndex,
                          juce::String& errorOut);

/** UI thread: load cached PNG only — never spawns Python. */
bool loadCachedPlotIntoImage (const BuilderGraph::Node& node, juce::Image& outImage);

juce::File plotImageFile (const BuilderGraph::Node& node);
} // namespace BuilderGraphViewerInspect
