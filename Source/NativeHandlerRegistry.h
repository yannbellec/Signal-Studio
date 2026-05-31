#pragma once

#include "BuilderGraph.h"
#include "CardManifest.h"

struct NativeProcessResult
{
    bool ok = false;
    juce::String error;
};

/** Built-in native_cpp card handlers (continuous filters, events). */
namespace NativeHandlerRegistry
{
bool canHandle (const CardManifest& manifest);
NativeProcessResult run (const BuilderGraph& graph,
                         const BuilderGraph::Node& node,
                         const CardManifest& manifest,
                         const juce::File& pipelineWorkDir);
}
