#pragma once

#include "BuilderGraph.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>

/** Teal TARGET-domain wires (Domain Adaptation pipeline). */
namespace BuilderGraphDomainPorts
{
constexpr juce::uint32 kTargetDomainWireArgb = 0xff48d8d0;

juce::Colour targetDomainWireColour();
juce::Colour sourceDomainWireColour();

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording = nullptr);
bool usesDomainStylePortLayout (const BuilderGraph::Node& node);

juce::Point<int> domainTargetDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording = nullptr);
} // namespace BuilderGraphDomainPorts
