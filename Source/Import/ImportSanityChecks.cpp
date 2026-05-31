#include "ImportSanityChecks.h"
#include <cmath>

namespace ImportSanityChecks
{

juce::String validate (const Recording& rec, const juce::String& expectedUnit)
{
    if (rec.channels.empty())
        return "No channels in recording.";

    if (rec.sampleRate <= 0.0)
        return "Invalid sample rate.";

    if (rec.totalSamples <= 0)
        return "No samples in recording.";

    const int n = rec.totalSamples;
    for (size_t i = 0; i < rec.channels.size(); ++i)
    {
        if ((int) rec.channels[i].samples.size() != n)
            return "Channel " + juce::String ((int) i) + " length mismatch (expected "
                   + juce::String (n) + ", got " + juce::String ((int) rec.channels[i].samples.size()) + ").";
    }

  #if ! JUCE_DEBUG
    juce::ignoreUnused (expectedUnit);
  #endif
    const double expectedDur = (double) n / rec.sampleRate;
    if (rec.totalDuration > 0.0)
    {
        const double diff = std::abs (rec.totalDuration - expectedDur);
        if (diff > 0.05)
            return "Duration inconsistent with n_samples/sample_rate (diff="
                   + juce::String (diff, 4) + " s).";
    }

    return {};
}

} // namespace ImportSanityChecks
