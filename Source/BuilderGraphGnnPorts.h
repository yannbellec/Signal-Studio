#pragma once

#include "BuilderGraph.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>

/** Orange GRAPH wires — geometric adjacency between EEG electrodes. */
namespace BuilderGraphGnnPorts
{
constexpr juce::uint32 kGraphWireArgb = 0xffe88840;

juce::Colour graphWireColour();

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
bool usesGnnStylePortLayout (const BuilderGraph::Node& node);

juce::Point<int> graphOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> graphInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphGnnPorts
