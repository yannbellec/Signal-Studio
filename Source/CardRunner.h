#pragma once

#include "BuilderGraph.h"
#include "CardManifest.h"
#include "CardRegistry.h"

struct CardRunResult
{
    bool ok = false;
    juce::String error;
    juce::String summary;
    juce::String processLog;
    juce::File manifestPath;
};

/** Unified card execution (card_io.json v1 + legacy adapters). */
namespace CardRunner
{
CardRunResult runNode (const BuilderGraph& graph,
                       const BuilderGraph::Node& node,
                       const juce::File& pipelineWorkDir,
                       const juce::String& workSubdirPrefix = "ml_node_");

/** Reject chain: writes card_io.json into shared pipeline work dir (no subdir, no wipe). */
CardRunResult runRejectNode (const BuilderGraph& graph,
                             const BuilderGraph::Node& node,
                             const juce::File& pipelineWorkDir,
                             const juce::var& paramsJson);

juce::var buildParamsForNode (const BuilderGraph& graph, const BuilderGraph::Node& node);
void writeCardIoJson (const BuilderGraph& graph,
                      const BuilderGraph::Node& node,
                      const juce::File& workDir,
                      const juce::File& pipelineWorkDir,
                      const CardManifest& manifest,
                      const juce::var& params);
/** Legacy reject path without graph node (dataset pool merge, etc.). */
void writeCardIoForLegacyReject (const juce::File& workDir,
                                 const juce::String& cardId,
                                 const juce::var& params,
                                 const juce::String& legacyScript,
                                 int nodeId = -1);
/** Deprecated v0 shim — derived from card_io params; do not use as primary writer. */
void writeDeprecatedParamsShim (const juce::File& workDir, const juce::var& params);
}
