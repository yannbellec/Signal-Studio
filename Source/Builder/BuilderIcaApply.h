#pragma once

#include "Builder/BuilderIcaParams.h"
#include "Tools/Recording.h"
#include <vector>

namespace BuilderIcaApply
{
/** Run ICA on pipeline channels (Python compute_ica.py via FastIca). */
bool applyToChannels (std::vector<Recording::Channel>& channels,
                    double sampleRate,
                    const BuilderIcaParams& params,
                    juce::String& errorMessage,
                    juce::String* optionalWarning = nullptr);
} // namespace BuilderIcaApply
