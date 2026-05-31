#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderSpikeEncoderRunner
{
bool runEncoder (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderSpikeEncoderRunner
