#pragma once

#include "BuilderGraph.h"
#include "Tools/BehavioralLinker.h"
#include <JuceHeader.h>
#include <utility>
#include <vector>

/** BEHAVIORAL LINKER (sequence / meta-event generator) card UI. */
namespace BuilderGraphBehavioralLinker
{
static constexpr int triggerAParamIndex = 0;
static constexpr int conditionBParamIndex = 1;
static constexpr int windowMinParamIndex = 2;
static constexpr int windowMaxParamIndex = 3;
static constexpr int outputNameParamIndex = 4;
static constexpr int placeAtParamIndex = 5;
static constexpr int notToggleParamIndex = 6;
static constexpr int bvTrimToggleParamIndex = 7;
static constexpr int previewParamIndex = 8;
static constexpr int statusBannerHeightPx = 20;
static constexpr int previewPlotAreaHeightPx = 132;

int paramRowCount();
int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setLastCreatedCount (BuilderGraph::Node& node, int count);
void clearStatusBanner (BuilderGraph::Node& node);

bool visualizeOpen (const BuilderGraph::Node& node);
void setVisualizeOpen (BuilderGraph::Node& node, bool open);
void toggleVisualize (BuilderGraph::Node& node);

void setSanityBeforeMarkers (BuilderGraph::Node& node, const std::vector<Recording::Marker>& markers);
std::vector<Recording::Marker> sanityBeforeMarkers (const BuilderGraph::Node& node);

int previewPlotAreaHeight (const BuilderGraph::Node& node);
juce::Rectangle<int> previewPlotAreaBounds (const BuilderGraph::Node& node);

BehavioralLinker::RuleConfig ruleConfig (const BuilderGraph::Node& node);
void applyRuleConfig (BuilderGraph::Node& node, const BehavioralLinker::RuleConfig& config);

juce::String& eventTriggerA (BuilderGraph::Node& node);
juce::String& eventConditionB (BuilderGraph::Node& node);
juce::String& outputEventName (BuilderGraph::Node& node);

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node,
                                                                 const Recording* recording);

bool paramIsDropdown (const BuilderGraph::Node& node, int paramIndex);
bool paramIsToggle (int paramIndex);
bool paramIsPreviewButton (int paramIndex);
bool paramIsStepper (int paramIndex);

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, int paramIndex);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node,
                int paramIndex,
                bool next,
                const std::vector<Recording::Marker>& markers);
} // namespace BuilderGraphBehavioralLinker
