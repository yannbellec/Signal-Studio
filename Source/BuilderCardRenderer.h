#pragma once

#include "BuilderGraph.h"
#include "CardManifest.h"
#include "CardRegistry.h"
#include <vector>

/** Generic JUCE param rows from card manifest (Phase 1 UI). */
namespace BuilderCardRenderer
{
struct ParamRow
{
    juce::String label;
    juce::String value;
    juce::String widget;
    juce::String paramKey;
};

const CardManifest* manifestForNode (const BuilderGraph::Node& node);
/** Cards with a bespoke C++ param editor — skip manifest generic rows until migrated. */
bool nodeUsesLegacyParamEditor (const BuilderGraph::Node& node);
bool nodeUsesManifestParams (const BuilderGraph::Node& node);
bool nodeUsesWebViewEditor (const BuilderGraph::Node& node);
bool nodeUsesJuceGenericEditor (const BuilderGraph::Node& node);
int webViewPanelHeight (const BuilderGraph::Node& node);
std::vector<ParamRow> paramRowsForNode (const BuilderGraph::Node& node);
bool manifestParamIsToggle (const ParamRow& row);
bool manifestParamIsDropdown (const ParamRow& row);
bool manifestParamValueIsOn (const ParamRow& row);
juce::String paramDisplayValue (const BuilderGraph::Node& node, const juce::String& paramKey, const juce::var& paramDef);
void setNodeParamFromString (BuilderGraph::Node& node, const juce::String& paramKey, const juce::String& text);
juce::uint32 portColourArgb (const juce::String& portType);

int paramRowCount (const BuilderGraph::Node& node);
bool paramIsToggle (const BuilderGraph::Node& node, int paramIndex);
bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex);
bool paramIsSlider (const BuilderGraph::Node& node, int paramIndex);
juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
bool manifestDropdownChoices (const BuilderGraph::Node& node, int paramIndex,
                              juce::StringArray& choices, int& current);
void applyManifestDropdownChoice (BuilderGraph::Node& node, int paramIndex, int choiceIndex);
}
