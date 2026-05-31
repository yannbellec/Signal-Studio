#include "NativeHandlerRegistry.h"
#include "BuilderPipelineProcessor.h"
#include "BuilderGraphReject.h"

namespace NativeHandlerRegistry
{
bool canHandle (const CardManifest& manifest)
{
    return manifest.isNative() && manifest.nativeHandlerId.isNotEmpty();
}

NativeProcessResult run (const BuilderGraph& graph,
                       const BuilderGraph::Node& node,
                       const CardManifest& manifest,
                       const juce::File& pipelineWorkDir)
{
    juce::ignoreUnused (graph, node, pipelineWorkDir);
    NativeProcessResult r;
    if (! canHandle (manifest))
    {
        r.error = "No native handler for " + manifest.id;
        return r;
    }
    // Native continuous filters are executed via BuilderPipelineProcessor in the signal chain.
    // CardRunner invokes this for manifest completeness; no-op success when already processed.
    r.ok = true;
    return r;
}
} // namespace NativeHandlerRegistry
