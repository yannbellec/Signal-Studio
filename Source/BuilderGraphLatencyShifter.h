#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** LATENCY SHIFTER card — correct event onset times (display / response delay). */
namespace BuilderGraphLatencyShifter
{
static constexpr int targetParamIndex = 0;
static constexpr int offsetParamIndex = 1;
static constexpr int visualizeParamIndex = 2;
static constexpr int statusBannerHeightPx = 20;
static constexpr int timelinePlotAreaHeightPx = 132;

int paramRowCount();
int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setLastShiftedCount (BuilderGraph::Node& node, int count);
void clearStatusBanner (BuilderGraph::Node& node);

bool visualizeOpen (const BuilderGraph::Node& node);
void setVisualizeOpen (BuilderGraph::Node& node, bool open);
void toggleVisualize (BuilderGraph::Node& node);

void setSanityBeforeMarkers (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers);
std::vector<Recording::Marker> sanityBeforeMarkers (const BuilderGraph::Node& node);

int timelinePlotAreaHeight (const BuilderGraph::Node& node);
juce::Rectangle<int> timelinePlotAreaBounds (const BuilderGraph::Node& node);

juce::String targetLabel (const BuilderGraph::Node& node);
void setTargetLabel (BuilderGraph::Node& node, const juce::String& label);
void stepTarget (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers, bool next);

float offsetMs (const BuilderGraph::Node& node);
void setOffsetMs (BuilderGraph::Node& node, float ms);
void stepOffsetMs (BuilderGraph::Node& node, bool next);

juce::String offsetDisplay (const BuilderGraph::Node& node);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                 const Recording* recording);
bool paramIsTargetDropdown (int paramIndex);
bool paramIsOffsetStepper (int paramIndex);
bool paramIsVisualizeButton (int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node,
                int paramIndex,
                bool next,
                const std::vector<Recording::Marker>& markers);
} // namespace BuilderGraphLatencyShifter
