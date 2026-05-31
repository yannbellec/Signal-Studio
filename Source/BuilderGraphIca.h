#pragma once

#include "Builder/BuilderIcaParams.h"
#include "BuilderGraph.h"

/** ICA tool card + JSON params (NEURICA / FastIca parity). Implemented in BuilderGraphIca.cpp. */
struct BuilderGraphIca
{
    static bool isIcaToolNode (const BuilderGraph::Node& node);

    static constexpr int icaLastParamIndex = 53;

    static BuilderIcaParams loadParams (const BuilderGraph::Node& node);
    static void saveParams (BuilderGraph::Node& node, const BuilderIcaParams& params);

    static void syncIcaNodeState (BuilderGraph::Node& node);
    static void syncAllIcaNodes (std::vector<BuilderGraph::Node>& nodes);

    static std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);

    static bool paramIsToggle (int paramIndex);
    static bool paramIsDropdown (int paramIndex);

    static BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static bool anyParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
    static juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

    static juce::String paramLabel (int paramIndex);
    static void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

    static bool dropdownChoices (const BuilderGraph::Node& node, int paramIndex,
                                 juce::StringArray& choices, int& current);
    static void applyDropdownChoice (BuilderGraph::Node& node, int paramIndex, int choiceIndex);
};
