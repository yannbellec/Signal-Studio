#pragma once

#include "BuilderGraph.h"

namespace BuilderFbcspSelectionRunner
{
bool runViewer (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
}
