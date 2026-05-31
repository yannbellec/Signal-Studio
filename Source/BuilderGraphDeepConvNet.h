#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderGraphDeepConvNet
{
bool isDeepConvNetToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);

void syncNodeState (BuilderGraph::Node& node);

static constexpr int paramTemporalKernel = 0;
static constexpr int paramFirstFilters = 1;
static constexpr int paramDeepBlocks = 2;
static constexpr int paramActivation = 3;
static constexpr int paramPooling = 4;
static constexpr int paramDropout = 5;
static constexpr int lastParamIndex = paramDropout;

int temporalKernel (const BuilderGraph::Node& node);
int firstFilters (const BuilderGraph::Node& node);
int deepBlocks (const BuilderGraph::Node& node);
int activationIndex (const BuilderGraph::Node& node);
int poolingIndex (const BuilderGraph::Node& node);
float dropout (const BuilderGraph::Node& node);

void setTemporalKernel (BuilderGraph::Node& node, int v);
void setFirstFilters (BuilderGraph::Node& node, int v);
void setDeepBlocks (BuilderGraph::Node& node, int v);
void setActivationIndex (BuilderGraph::Node& node, int v);
void setPoolingIndex (BuilderGraph::Node& node, int v);
void setDropout (BuilderGraph::Node& node, float v);

juce::String activationName (int idx);
juce::String poolingName (int idx);
int numActivationChoices();
int numPoolingChoices();

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);
int paramRowCount (const BuilderGraph::Node& node);
juce::String paramLabel (int paramIndex);
bool paramIsSlider (int paramIndex);
bool paramIsDropdown (int paramIndex);

int statusBannerHeight (const BuilderGraph::Node& node);
bool hasStatusBanner (const BuilderGraph::Node& node);
juce::String statusBannerText (const BuilderGraph::Node& node);
juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node);
void setRunStatus (BuilderGraph::Node& node, const juce::String& message);
void setRunError (BuilderGraph::Node& node, const juce::String& error);
void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath);

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphDeepConvNet
