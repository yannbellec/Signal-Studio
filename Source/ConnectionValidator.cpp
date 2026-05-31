#include "ConnectionValidator.h"
#include "BuilderGraph.h"
#include "BuilderGraphMl.h"

namespace ConnectionValidator
{
bool pipelineHasFrequencyFilterAfterReject (const BuilderGraph& graph, int eegNodeId)
{
    return graph.pipelineHasFrequencyFilterAfterReject (eegNodeId);
}

bool outputAllowsMultipleInLinks (const BuilderGraph& graph, int sourceNodeId)
{
    if (const auto* src = graph.findNode (sourceNodeId))
        return BuilderGraph::outputAllowsMultipleInLinks (*src);
    return false;
}

juce::String signalInputBlockedReason (const BuilderGraph& graph, int targetId, int sourceId)
{
    return graph.toolInputLinkBlockedReason (targetId, sourceId);
}

juce::String mlDataLinkBlockedReason (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort)
{
    return graph.toolMlDataLinkBlockedReason (targetId, sourceId, sourceOutPort);
}

juce::String mlTargetLinkBlockedReason (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort)
{
    return graph.toolMlTargetLinkBlockedReason (targetId, sourceId, sourceOutPort);
}

juce::String modelLinkBlockedReason (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort)
{
    juce::ignoreUnused (sourceOutPort);
    return graph.toolModelLinkBlockedReason (targetId, sourceId);
}
} // namespace ConnectionValidator
