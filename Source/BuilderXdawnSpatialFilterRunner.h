#pragma once

#include "BuilderGraph.h"

namespace BuilderXdawnSpatialFilterRunner
{
bool runSpatialFilter (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderXdawnSpatialFilterRunner
