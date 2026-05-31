#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderClassificationReportRunner
{
struct RunResult
{
    bool ok = false;
    juce::String error;
    juce::File jsonPath;
};

juce::File resolveReportScript();
juce::File workDirForMonitor (const juce::File& pipelineWorkDir, int nodeId);

RunResult ensureClassificationReportJson (const BuilderGraph& graph, BuilderGraph::Node& node,
                                          const juce::File& pipelineWorkDir);
} // namespace BuilderClassificationReportRunner
