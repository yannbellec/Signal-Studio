#pragma once

#include "BuilderGraph.h"

/** Connection validation: global rules + manifest-driven rules. */
namespace ConnectionValidator
{
juce::String signalInputBlockedReason (const BuilderGraph& graph, int targetId, int sourceId);
juce::String mlDataLinkBlockedReason (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String mlTargetLinkBlockedReason (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);
juce::String modelLinkBlockedReason (const BuilderGraph& graph, int targetId, int sourceId, int sourceOutPort);

bool pipelineHasFrequencyFilterAfterReject (const BuilderGraph& graph, int eegNodeId);
bool outputAllowsMultipleInLinks (const BuilderGraph& graph, int sourceNodeId);
}
