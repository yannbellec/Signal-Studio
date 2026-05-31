#pragma once

#include "BuilderGraph.h"
#include "BuilderErpRenderer.h"

/** ERP / evoked-potential monitor card (BUILDER). */
struct BuilderGraphErp
{
    static bool isErpMonitorToolNode (const BuilderGraph::Node& node);

    static constexpr int erpTPreParamIndex = 0;
    static constexpr int erpTPostParamIndex = 1;
    static constexpr int erpBaseStartParamIndex = 2;
    static constexpr int erpBaseEndParamIndex = 3;
    static constexpr int erpTagAParamIndex = 4;
    static constexpr int erpTagBParamIndex = 5;
    static constexpr int erpChannelsParamIndex = 6;
    static constexpr int erpChannelIndexParamIndex = 7;
    static constexpr int erpSmoothParamIndex = 8;
    static constexpr int erpMinTrialsParamIndex = 9;
    static constexpr int erpSemParamIndex = 10;
    static constexpr int erpNormParamIndex = 11;
    static constexpr int erpLastParamIndex = erpNormParamIndex;

    static int erpParamRowCount();
    static int erpParamsPixelHeight (const BuilderGraph::Node& node);

    static BuilderErpRenderer::RenderOptions renderOptionsForNode (const BuilderGraph::Node& node);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
    static juce::String paramLabel (int paramIndex);

    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static void syncErpMonitorNodeState (BuilderGraph::Node& node);
};
