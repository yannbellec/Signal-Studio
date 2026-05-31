#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderRocAucRunner
{
struct RunResult
{
    bool ok = false;
    juce::String error;
    juce::File jsonPath;
};

juce::File resolveRocScript();
juce::File workDirForMonitor (const juce::File& pipelineWorkDir, int nodeId);

RunResult ensureRocAucJson (const BuilderGraph& graph, BuilderGraph::Node& node,
                            const juce::File& pipelineWorkDir);
} // namespace BuilderRocAucRunner
