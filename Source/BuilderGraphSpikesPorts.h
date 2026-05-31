#pragma once

#include "BuilderGraph.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>

/** Green SPIKES wires — binary spike trains (SNN neuromorphic pipeline). */
namespace BuilderGraphSpikesPorts
{
constexpr juce::uint32 kSpikesWireArgb = 0xff50ff90;

juce::Colour spikesWireColour();

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
bool usesSpikesStylePortLayout (const BuilderGraph::Node& node);

juce::Point<int> spikesOutPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
juce::Point<int> spikesInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphSpikesPorts
