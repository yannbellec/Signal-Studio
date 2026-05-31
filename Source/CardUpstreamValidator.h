#pragma once

#include "BuilderGraph.h"
#include "CardManifest.h"

/** Manifest-driven upstream connection + runtime param checks before card Python runs. */
namespace CardUpstreamValidator
{
/** Empty string = OK. */
juce::String validateBeforeRun (const BuilderGraph& graph,
                                const BuilderGraph::Node& node,
                                const CardManifest& manifest,
                                const juce::File& workDir,
                                const juce::var& mergedParams);
} // namespace CardUpstreamValidator
