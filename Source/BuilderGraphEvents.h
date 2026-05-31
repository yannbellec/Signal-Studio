#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** READ EVENTS card: external marker import UI and params. */
namespace BuilderGraphEvents
{
static constexpr int eventsSourceParamIndex = 0;
static constexpr int eventsFileParamIndex = 1;
static constexpr int eventsImportParamIndex = 2;
static constexpr int importStatusBannerHeightPx = 20;

int paramRowCount();
int importStatusBannerHeight (const BuilderGraph::Node& node);
bool hasImportConfirmation (const BuilderGraph::Node& node);
juce::String importConfirmationText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setImportSuccess (BuilderGraph::Node& node, int markerCount);
void clearImportConfirmation (BuilderGraph::Node& node);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                 const Recording* recording);

bool paramIsImportButton (int paramIndex);
juce::Rectangle<int> importButtonBounds (const BuilderGraph::Node& node);

juce::String& externalMarkerPath (BuilderGraph::Node& node);
juce::String externalMarkerPath (const BuilderGraph::Node& node);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
} // namespace BuilderGraphEvents
