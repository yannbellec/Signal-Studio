#pragma once

#include "Tools/BehavioralLinker.h"
#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

namespace BuilderBehavioralLinkerRenderer
{
void paintRulePreview (juce::Graphics& g,
                       juce::Rectangle<float> bounds,
                       const std::vector<Recording::Marker>& beforeMarkers,
                       const std::vector<Recording::Marker>& afterMarkers,
                       const BehavioralLinker::RuleConfig& config,
                       double totalDurationSec);
} // namespace BuilderBehavioralLinkerRenderer
