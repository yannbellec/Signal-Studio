#pragma once

#include "BuilderGraph.h"

namespace BuilderDomainSplitterRunner
{
bool runSplitter (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderDomainSplitterRunner
