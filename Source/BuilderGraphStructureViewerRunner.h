#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphStructureViewerRunner
{
juce::File resolveScript();
bool runMonitor (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderGraphStructureViewerRunner
