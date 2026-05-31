#pragma once

#include "BuilderGraph.h"

namespace BuilderXdawnErpViewerRunner
{
bool runViewer (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderXdawnErpViewerRunner
