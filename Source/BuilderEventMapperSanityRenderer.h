#pragma once

#include "Tools/EventMapper.h"
#include <JuceHeader.h>

/** Before/after bar histogram for EVENT MAPPER sanity check (embedded card plot). */
namespace BuilderEventMapperSanityRenderer
{
void paintSanityChart (juce::Graphics& g,
                       juce::Rectangle<float> bounds,
                       const std::vector<EventMapper::LabelCount>& before,
                       const std::vector<EventMapper::LabelCount>& after);

juce::Image renderSanityChart (const std::vector<EventMapper::LabelCount>& before,
                                const std::vector<EventMapper::LabelCount>& after,
                                int widthPx,
                                int heightPx);
} // namespace BuilderEventMapperSanityRenderer
