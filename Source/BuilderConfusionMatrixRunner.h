#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderConfusionMatrixRunner
{
struct RunResult
{
    bool ok = false;
    juce::String error;
    juce::File jsonPath;
};

juce::File resolveConfusionScript();
juce::File workDirForMonitor (const juce::File& pipelineWorkDir, int nodeId);

/** Recompute CM JSON when PRED + TRUTH are linked and upstream manifests exist. */
RunResult ensureConfusionMatrixJson (const BuilderGraph& graph, BuilderGraph::Node& node,
                                     const juce::File& pipelineWorkDir);
} // namespace BuilderConfusionMatrixRunner
