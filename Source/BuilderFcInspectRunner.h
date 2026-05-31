#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderFcInspectRunner
{
juce::File resolveScript();
juce::File workDirForMonitor (const juce::File& pipelineWorkDir, int nodeId);
bool runMonitor (const BuilderGraph& graph, BuilderGraph::Node& node, int recordingIndex, juce::String& errorOut);
} // namespace BuilderFcInspectRunner
