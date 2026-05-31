#pragma once

#include <JuceHeader.h>
#include <vector>

/** MNE threshold monitor artifacts (BAD segments or dropped epochs). */
struct BuilderThresholdMonitorData
{
    enum class Mode { raw, epochs };

    bool valid = false;
    Mode mode = Mode::epochs;
    double sfreq = 250.0;
    float tminSec = -0.2f;
    float tmaxSec = 0.8f;

    struct BadSegment
    {
        double onsetSec = 0.0;
        double durationSec = 0.0;
        juce::String description;
    };

    std::vector<BadSegment> badSegments;
    std::vector<int> droppedEpochIndices;
    std::vector<double> epochOnsetsSec;

    static BuilderThresholdMonitorData fromJsonFile (const juce::File& path);
};
