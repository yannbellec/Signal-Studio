#pragma once

#include "BuilderGraph.h"
#include "BuilderMneThresholdMonitorRenderer.h"
#include "BuilderThresholdMonitorData.h"

/** MNE threshold raw viewer with BAD overlays + epoch/channel inspect. */
struct BuilderGraphMneThresholdMonitor
{
    static bool isMneThresholdMonitorToolNode (const BuilderGraph::Node& node);

    static constexpr int thViewParamIndex = 0;
    static constexpr int thEpochParamIndex = 1;
    static constexpr int thChannelParamIndex = 2;
    static constexpr int thLastParamIndex = thChannelParamIndex;

    static int mneThresholdMonitorPlotAreaHeight();
    static int mneThresholdMonitorParamRowCount();
    static int mneThresholdMonitorParamsPixelHeight (const BuilderGraph::Node& node);
    static int mneThresholdMonitorBodyPlotHeight (const BuilderGraph::Node& node);

    static BuilderMneThresholdMonitorRenderer::RenderOptions renderOptionsForNode (
        const BuilderGraph::Node& node,
        const BuilderGraph* graph,
        const BuilderThresholdMonitorData& data);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                          const BuilderThresholdMonitorData* data);

    static juce::String paramLabel (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next, const BuilderThresholdMonitorData* data);
    static void setInspectViewByIndex (BuilderGraph::Node& node, int viewIndex);

    static void syncMneThresholdMonitorNodeState (BuilderGraph::Node& node);
};
