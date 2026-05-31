#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphXdawnClassifier
{
bool isXdawnClassifierToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);
void syncNodeState (BuilderGraph::Node& node);

int paramRowCount (const BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsCycle (int paramIndex);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath);
juce::String classifierKeyForNode (const BuilderGraph::Node& node);
juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphXdawnClassifier
