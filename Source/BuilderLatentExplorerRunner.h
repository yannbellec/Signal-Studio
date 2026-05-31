#pragma once

#include "BuilderGraph.h"

namespace BuilderLatentExplorerRunner
{
bool runMonitor (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderLatentExplorerRunner
