#pragma once

#include <JuceHeader.h>

namespace BuilderLibraryModalIcons
{
enum class Kind
{
    search,
    folderPlus,
    plus,
    panelLeft,
    closeX,
    list,
    folderInput,
    sliders,
    activity,
    waves,
    brain,
    moon
};

void draw (juce::Graphics& g, Kind kind, juce::Rectangle<float> bounds, juce::Colour colour);
} // namespace BuilderLibraryModalIcons
