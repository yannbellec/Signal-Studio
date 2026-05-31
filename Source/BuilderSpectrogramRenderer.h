#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Time-frequency ERSP (STFT) heatmap for BUILDER spectrogram monitor cards. */
namespace BuilderSpectrogramRenderer
{
bool renderErspSpectrogram (const std::vector<Recording::Channel>& channels,
                            double sampleRate,
                            int widthPx,
                            int heightPx,
                            juce::Image& outImage);
} // namespace BuilderSpectrogramRenderer
