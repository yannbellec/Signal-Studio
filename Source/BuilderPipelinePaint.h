#pragma once

#include "BuilderGraph.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <functional>

namespace BuilderPipelinePaint
{
struct Context
{
    const BuilderGraph& graph;
    Recording* primaryRecording = nullptr;
    const std::vector<std::vector<Recording::Channel>>* pipelineStages = nullptr;
    std::function<const Recording* (const BuilderGraph::Node&)> resolveRecording;
    int draggedNodeId = -1;
    int pendingLinkOutputNodeId = -1;
    int pendingViewOutNodeId = -1;
    int pendingModelOutNodeId = -1;
    int pendingMlDataOutNodeId = -1;
    int pendingMlDataOutPort = 0;
    int pendingMlTargetOutNodeId = -1;
    int pendingMlTargetOutPort = 0;
    int pendingMlGraphOutNodeId = -1;
    int pendingMlHistoryOutNodeId = -1;
    int pendingMlSpikesOutNodeId = -1;
    int selectedNodeId = -1;
    float viewZoom = 1.0f;
    /** Draw monitor plot into card bounds (vector or raster). Returns true if drawn. */
    std::function<bool (juce::Graphics&, const BuilderGraph::Node&, juce::Rectangle<float>)> paintMonitorPlot;
};

void paintPipeline (juce::Graphics& g, const Context& ctx, juce::Rectangle<int> bounds);
} // namespace BuilderPipelinePaint
