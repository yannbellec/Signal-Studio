#pragma once

#include "BuilderGraph.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>

namespace BuilderGraphSyntheticPorts
{
constexpr juce::uint32 kSyntheticWireArgb = 0xffc878ff;

juce::Colour syntheticWireColour();
int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
bool usesSyntheticStylePortLayout (const BuilderGraph::Node& node);
juce::Point<int> syntheticDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphSyntheticPorts
