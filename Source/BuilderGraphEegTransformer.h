#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

namespace BuilderGraphEegTransformer
{
bool isEegTransformerToolNode (const BuilderGraph::Node& node);
bool emitsUntrainedModel (const BuilderGraph::Node& node);

void syncEegTransformerNodeState (BuilderGraph::Node& node);

static constexpr int eegTransformerHeadsParamIndex = 0;
static constexpr int eegTransformerLayersParamIndex = 1;
static constexpr int eegTransformerEmbedParamIndex = 2;
static constexpr int eegTransformerMlpParamIndex = 3;
static constexpr int eegTransformerDropoutParamIndex = 4;
static constexpr int eegTransformerLastParamIndex = eegTransformerDropoutParamIndex;

int numHeads (const BuilderGraph::Node& node);
int numLayers (const BuilderGraph::Node& node);
int embedDim (const BuilderGraph::Node& node);
int mlpExpansion (const BuilderGraph::Node& node);
float dropout (const BuilderGraph::Node& node);
void setNumHeads (BuilderGraph::Node& node, int v);
void setNumLayers (BuilderGraph::Node& node, int v);
void setEmbedDim (BuilderGraph::Node& node, int v);
void setMlpExpansion (BuilderGraph::Node& node, int v);
void setDropout (BuilderGraph::Node& node, float v);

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
void setModelSpecPath (BuilderGraph::Node& node, const juce::File& jsonPath);
void setModelExportArtifacts (BuilderGraph::Node& node, const juce::File& specPath, const juce::File& manifestPath);

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, int paramIndex);
float sliderNormalised (const BuilderGraph::Node& node, int paramIndex);
void setSliderFromNormalised (BuilderGraph::Node& node, int paramIndex, float t);
BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
void stepParam (BuilderGraph::Node& node, int paramIndex, bool next);

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphEegTransformer
