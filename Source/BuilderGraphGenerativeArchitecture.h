#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphGenerativeArchitecture
{
bool isGenerativeArchitectureToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedGenerator (const BuilderGraph::Node& node);
void syncGenerativeArchitectureNodeState (BuilderGraph::Node& node);

int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsCycle (int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramSliderEnabled (int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);

void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath);

juce::Point<int> generatorOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::String algorithmKeyForNode (const BuilderGraph::Node& node);
juce::String backboneKeyForNode (const BuilderGraph::Node& node);
int latentDimFromIndex (int index);
} // namespace BuilderGraphGenerativeArchitecture
