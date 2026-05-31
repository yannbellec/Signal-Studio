#pragma once

#include "BuilderGraph.h"

namespace BuilderFilterBankExtractorRunner
{
bool runExtractor (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
}
