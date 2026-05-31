#pragma once

#include "BuilderGraph.h"

struct BuilderGraphRocAucMonitor
{
    static constexpr int rocPredLinkParamIndex = 0;
    static constexpr int rocTruthLinkParamIndex = 1;
    static constexpr int rocCurveKindParamIndex = 2;
    static constexpr int rocConfidenceParamIndex = 3;
    static constexpr int rocLastParamIndex = rocConfidenceParamIndex;

    static bool isRocAucMonitorToolNode (const BuilderGraph::Node& node);
    static bool isProbabilityMonitorToolNode (const BuilderGraph::Node& node);

    static int paramRowCount();
    static int paramsPixelHeight (const BuilderGraph::Node& node);
    static int bodyPlotHeight (const BuilderGraph::Node& node);
    static int plotAreaHeight();

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);
    static bool paramIsLinkStatus (int paramIndex);
    static bool paramIsToggle (int paramIndex);
    static bool paramIsCycle (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
    static void syncRocAucMonitorNodeState (BuilderGraph::Node& node);

    struct RenderOptions
    {
        int curveKind = 0;
        bool confidenceBand = false;
    };
    static RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);
};
