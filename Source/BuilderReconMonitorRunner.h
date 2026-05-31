#pragma once

#include "BuilderGraph.h"

namespace BuilderReconMonitorRunner
{
bool runMonitor (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderReconMonitorRunner
