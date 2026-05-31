#pragma once

#include "BuilderGraph.h"

struct BuilderGraphClassificationReportMonitor
{
    static constexpr int crLastParamIndex = -1;

    static bool isClassificationReportMonitorToolNode (const BuilderGraph::Node& node);

    static int paramRowCount();
    static int paramsPixelHeight (const BuilderGraph::Node& node);
    static int bodyPlotHeight (const BuilderGraph::Node& node);
    static int plotAreaHeight();

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsLinkStatus (int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void syncClassificationReportMonitorNodeState (BuilderGraph::Node& node);
};
