#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphXdawnSpatialFilter
{
bool isXdawnSpatialFilterToolNode (const BuilderGraph::Node& node);
bool acceptsMlDataInput (const BuilderGraph::Node& node);
bool acceptsMlTargetInput (const BuilderGraph::Node& node);
bool acceptsEpochsInput (const BuilderGraph::Node& node);
bool canEmitMlDataOut (const BuilderGraph::Node& node);
bool canEmitModelOut (const BuilderGraph::Node& node);
void syncNodeState (BuilderGraph::Node& node);

int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsCycle (int paramIndex);
bool paramSliderEnabled (int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);

void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void setModelManifestPath (BuilderGraph::Node& node, const juce::File& path);
juce::File modelManifestFile (const BuilderGraph::Node& node);

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> targetInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphXdawnSpatialFilter
