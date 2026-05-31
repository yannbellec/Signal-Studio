#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphGraphStructureViewer
{
bool isGraphStructureViewerToolNode (const BuilderGraph::Node& node);
bool acceptsMlGraphInput (const BuilderGraph::Node& node);
int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> graphInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);

int paramRowCount (const BuilderGraph::Node& node);
int plotAreaHeight();
int paramsPixelHeight (const BuilderGraph::Node& node);
int bodyPlotHeight (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsCycle (int paramIndex);
bool paramIsSlider (int paramIndex);
bool paramIsToggle (int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

void syncNodeState (BuilderGraph::Node& node);
juce::String linkBlockedReasonGraph (const BuilderGraph& graph, int targetId, int sourceId);
juce::File monitorJsonFile (const BuilderGraph::Node& node);
bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderGraphGraphStructureViewer
