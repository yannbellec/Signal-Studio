#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

/** Resolves and loads BUILDER card guide markdown (Resources/BuilderCardGuides/*.md). */
namespace BuilderCardGuide
{
juce::String guideKeyForNode (const BuilderGraph::Node& node);
juce::String loadGuideMarkdown (const BuilderGraph::Node& node);
juce::File guidesRootDirectory();
} // namespace BuilderCardGuide
