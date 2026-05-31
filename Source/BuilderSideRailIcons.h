#pragma once

#include "BuilderSideRail.h"
#include <JuceHeader.h>

namespace BuilderSideRailIcons
{
/** Draws an icon (vector SVG or app logo) in the given bounds. */
void draw (juce::Graphics& g,
           BuilderSideRail::IconKind kind,
           juce::Rectangle<float> bounds,
           juce::Colour colour);
} // namespace BuilderSideRailIcons
