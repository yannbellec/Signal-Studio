#pragma once

#include "BuilderGraph.h"

namespace BuilderDomainAlignmentRunner
{
bool runMonitor (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderDomainAlignmentRunner
