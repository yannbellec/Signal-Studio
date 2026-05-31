#pragma once

#include "BuilderGraph.h"
#include "Tools/Recording.h"
#include <functional>
#include <JuceHeader.h>

namespace BuilderMlRunner
{
struct RunResult
{
    bool ok = false;
    juce::String summary;
    juce::String error;
    juce::String warning;
    /** Resolved binary class labels (Label Extractor run). */
    juce::String resolvedClass0;
    juce::String resolvedClass1;
    /** Captured stdout/stderr from the Python child process. */
    juce::String processLog;
    juce::File manifestPath;
    juce::StringArray eventLabels;
    int nSamples = -1;
    int nFeatures = -1;
};

juce::File resolveMlScript();
juce::File workDirForMlNode (const juce::File& pipelineWorkDir, int nodeId);

RunResult runMlNode (const BuilderGraph& graph,
                     const BuilderGraph::Node& node,
                     const juce::File& pipelineWorkDir);

/** Topological order of ML nodes by link dependencies. */
std::vector<int> orderedMlNodeIds (const BuilderGraph& graph);

/** Same as orderedMlNodeIds but keeps nodes whose manifest.run.phase matches runPhase. */
std::vector<int> orderedMlNodeIdsForRunPhase (const BuilderGraph& graph, const juce::String& runPhase);

juce::File manifestForNode (const BuilderGraph& graph, int nodeId);

/** Run Epoching on recordings that lack epochs.fif before ML steps (single Run UX). */
bool ensureRecordingEpochsForIndices (BuilderGraph& graph,
                                      const std::vector<int>& recordingIndices,
                                      const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                      juce::String& errorOut);

bool ensureEpochsBundlesForGraph (BuilderGraph& graph,
                                  const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                  juce::String& errorOut);

bool ensureEpochsBundlesForMlGraph (BuilderGraph& graph,
                                    const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                    juce::String& errorOut);
} // namespace BuilderMlRunner
