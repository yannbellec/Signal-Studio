#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>
#include <vector>

/** Isolated BUILDER signal processing (does not modify HOME Recording::channels). */
namespace BuilderPipelineProcessor
{
struct Input
{
    std::vector<Recording::Channel> originalChannels;
    double sampleRate = 250.0;
    int psdReferenceChannelIndex = -1;
    std::vector<Recording::ToolInstance> tools;
    std::vector<Recording::Marker> markers;
    double totalDurationSec = 0.0;
    Recording::BandB2ThresholdMode bandB2Mode = Recording::BandB2ThresholdMode::FlagOnly;
};

struct Output
{
    std::vector<std::vector<Recording::Channel>> stages;
    std::vector<Recording::Channel> outputChannels;
    std::vector<float> fftDataDb;
    std::vector<Recording::BandB2EpochThresholdFlags> bandB2EpochFlags;
};

/** Runs the tool chain on a copy of raw channels. */
Output process (const Input& in);
} // namespace BuilderPipelineProcessor
