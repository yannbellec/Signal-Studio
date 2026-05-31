#pragma once

#include "BuilderGraph.h"

namespace BuilderSyntheticInjectorRunner
{
bool runInjector (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderSyntheticInjectorRunner
