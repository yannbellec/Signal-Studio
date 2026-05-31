#pragma once

#include "BuilderGraph.h"

namespace BuilderGraphDataset
{
constexpr int kProcessingModeParamIndex = 0;
constexpr int kParamRowCount = 5;

enum class ProcessingMode
{
    perFile = 0,
    pooled = 1
};

bool isPooledMode (const BuilderGraph::Node& node);
ProcessingMode processingMode (const BuilderGraph::Node& node);
juce::String processingModeLabel (const BuilderGraph::Node& node);
juce::StringArray processingModeChoices();
void setProcessingMode (BuilderGraph::Node& node, ProcessingMode mode);
void stepProcessingMode (BuilderGraph::Node& node, bool next);

bool paramIsDropdown (int paramIndex);
juce::String paramLabel (int paramIndex);
std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node);

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p);
} // namespace BuilderGraphDataset
