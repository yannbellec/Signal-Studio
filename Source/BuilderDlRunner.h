#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <functional>

namespace BuilderDlRunner
{
struct RunResult
{
    bool ok = false;
    juce::String summary;
    juce::String error;
    juce::String warning;
    juce::String resolvedClass0;
    juce::String resolvedClass1;
    juce::String processLog;
    juce::File manifestPath;
    juce::File historyPath;
    int nSamples = -1;
    int nFeatures = -1;
};

juce::File resolveDlScript();
juce::File workDirForDlNode (const juce::File& pipelineWorkDir, int nodeId);
RunResult runDlNode (const BuilderGraph& graph,
                     BuilderGraph& graphMut,
                     const BuilderGraph::Node& node,
                     const juce::File& pipelineWorkDir,
                     const std::function<void()>& onHistoryUpdated = nullptr,
                     const std::function<bool()>& shouldStop = nullptr);

std::vector<int> orderedDlNodeIds (const BuilderGraph& graph);
juce::File manifestForNode (const BuilderGraph& graph, int nodeId);
juce::File manifestForDataPort (const BuilderGraph& graph, int nodeId, int port);
juce::File resolveModelManifestForUpstream (const BuilderGraph& graph, int sourceId, const juce::File& consumerWorkDir);

bool ensureEpochsBundlesForDlGraph (BuilderGraph& graph,
                                    const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                    juce::String& errorOut);
} // namespace BuilderDlRunner
