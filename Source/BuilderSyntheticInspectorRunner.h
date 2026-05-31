#pragma once

#include "BuilderGraph.h"

namespace BuilderSyntheticInspectorRunner
{
bool runInspector (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderSyntheticInspectorRunner
