#pragma once

#include "BuilderGraph.h"
#include "BuilderScatterRenderer.h"
#include "Tools/CspEngine.h"

/** CSP feature-space scatter monitor (BUILDER). */
struct BuilderGraphScatter
{
    static bool isScatterMonitorToolNode (const BuilderGraph::Node& node);

    static constexpr int scAxisXParamIndex = 0;
    static constexpr int scAxisYParamIndex = 1;
    static constexpr int scFeatureParamIndex = 2;
    static constexpr int scEllipsesParamIndex = 3;
    static constexpr int scAutoAxesParamIndex = 4;
    static constexpr int scTagAParamIndex = 5;
    static constexpr int scTagBParamIndex = 6;
    static constexpr int scLastParamIndex = scTagBParamIndex;

    static int scatterParamRowCount();
    static int scatterParamsPixelHeight (const BuilderGraph::Node& node);

    static int countUsableChannels (const std::vector<Recording::Channel>& channels);
    static void applyAutoAxesFromChannels (BuilderGraph::Node& node,
                                           const std::vector<Recording::Channel>& channels);

    static CspEngine::Params cspParamsForMonitor (const BuilderGraph::Node& scatterNode,
                                                  const BuilderGraph& graph,
                                                  const std::vector<int>& toolChainFromEeg);

    static BuilderScatterRenderer::RenderOptions buildRenderOptions (
        const BuilderGraph::Node& scatterNode,
        const std::vector<Recording::Channel>& channels,
        const CspEngine::Params& cspParams);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (
        const BuilderGraph::Node& node,
        const std::vector<Recording::Channel>& channels);

    static juce::String paramLabel (int paramIndex);

    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node,
                          int paramIndex,
                          bool next,
                          const std::vector<Recording::Channel>& channels);

    static void syncScatterMonitorNodeState (BuilderGraph::Node& node);
};
