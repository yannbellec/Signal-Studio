#pragma once

#include "BuilderGraph.h"
#include "JuceHeader.h"

namespace BuilderViewerInspectRunner
{
juce::File resolveTopoScript();
juce::File resolvePsdScript();

juce::File workDirForMonitor (const juce::File& pipelineWorkDir, int nodeId);

/** Build meta.json text; empty if inputs invalid. */
juce::String buildMetaJson (const BuilderGraph& graph,
                            const BuilderGraph::Node& node,
                            const juce::File& workDir,
                            juce::String& errorOut);

/** True when plot.png matches current meta (no Python needed). */
bool cachedPlotIsCurrent (const BuilderGraph::Node& node,
                          const juce::File& workDir,
                          const juce::String& metaText);

bool runMonitor (const BuilderGraph& graph,
                 BuilderGraph::Node& node,
                 int recordingIndex,
                 juce::String& errorOut);
} // namespace BuilderViewerInspectRunner
