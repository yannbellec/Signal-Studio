#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** EVENT MAPPER card — semantic relabel / merge of trigger codes. */
namespace BuilderGraphEventMapper
{
static constexpr int unmappedActionParamIndex = 0;
static constexpr int rulesSummaryParamIndex = 1;
static constexpr int editMappingParamIndex = 2;
static constexpr int visualizeParamIndex = 3;
static constexpr int statusBannerHeightPx = 20;
static constexpr int sanityPlotAreaHeightPx = 132;

int paramRowCount();
int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setLastMappedCount (BuilderGraph::Node& node, int count);
void clearStatusBanner (BuilderGraph::Node& node);

bool visualizeOpen (const BuilderGraph::Node& node);
void setVisualizeOpen (BuilderGraph::Node& node, bool open);
void toggleVisualize (BuilderGraph::Node& node);

void setSanityBeforeMarkers (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers);
std::vector<Recording::Marker> sanityBeforeMarkers (const BuilderGraph::Node& node);

int sanityPlotAreaHeight (const BuilderGraph::Node& node);
juce::Rectangle<int> sanityPlotAreaBounds (const BuilderGraph::Node& node);

bool keepUnmappedMarkers (const BuilderGraph::Node& node);
void setKeepUnmappedMarkers (BuilderGraph::Node& node, bool keep);
void stepUnmappedAction (BuilderGraph::Node& node);

bool brainVisionTrim (const BuilderGraph::Node& node);
void setBrainVisionTrim (BuilderGraph::Node& node, bool enabled);

juce::String& rulesJson (BuilderGraph::Node& node);
juce::String rulesJson (const BuilderGraph::Node& node);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
bool paramIsEditButton (int paramIndex);
bool paramIsVisualizeButton (int paramIndex);
bool paramIsUnmappedToggle (int paramIndex);
juce::Rectangle<int> editButtonBounds (const BuilderGraph::Node& node);
juce::Rectangle<int> visualizeButtonBounds (const BuilderGraph::Node& node);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
} // namespace BuilderGraphEventMapper
