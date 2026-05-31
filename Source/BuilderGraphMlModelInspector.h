#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphMlModelInspector
{
bool isMlModelInspectorToolNode (const BuilderGraph::Node& node);
bool acceptsModelInput (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool acceptsMlGraphInput (const BuilderGraph::Node& node);
void onModelInputConnected (BuilderGraph::Node& node);
void onMlDataInputConnected (BuilderGraph::Node& node);
void onMlGraphInputConnected (BuilderGraph::Node& node);
void invalidateInspectArtifacts (BuilderGraph::Node& node);
int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> graphInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::String linkBlockedReasonGraph (const BuilderGraph& graph, int targetId, int sourceId);
bool isGnnMode (const BuilderGraph::Node& node);
bool paramIsToggle (const BuilderGraph::Node& node, int paramIndex);
juce::String linkBlockedReasonModel (const BuilderGraph& graph, int targetId, int sourceId);
juce::String linkBlockedReasonData (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
bool paramIsSlider (const BuilderGraph::Node& node, int paramIndex);
bool paramIsLinkStatus (const BuilderGraph::Node& node, int paramIndex);
bool depthSliderEnabled (const BuilderGraph::Node& node);
bool paramSliderEnabled (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
void syncMlModelInspectorNodeState (BuilderGraph::Node& node);
int plotAreaHeight();
int paramsPixelHeight (const BuilderGraph::Node& node);
int bodyPlotHeight (const BuilderGraph::Node& node);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
juce::File monitorJsonFile (const BuilderGraph::Node& node);
bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderGraphMlModelInspector
