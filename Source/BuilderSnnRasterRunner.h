#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderSnnRasterRunner
{
bool runMonitor (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderSnnRasterRunner
