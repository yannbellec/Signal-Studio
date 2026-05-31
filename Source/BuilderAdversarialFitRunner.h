#pragma once

#include "BuilderGraph.h"

namespace BuilderAdversarialFitRunner
{
bool runFit (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
}
