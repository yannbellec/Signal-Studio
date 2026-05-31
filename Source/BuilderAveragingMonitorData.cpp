#include "BuilderAveragingMonitorData.h"

namespace
{
std::vector<float> parseFloatArray (const juce::var& v)
{
    std::vector<float> out;
    if (auto* arr = v.getArray())
    {
        out.reserve (arr->size());
        for (const auto& x : *arr)
            out.push_back ((float) (double) x);
    }
    return out;
}

std::vector<std::vector<float>> parseMatrix (const juce::var& v)
{
    std::vector<std::vector<float>> out;
    if (auto* outer = v.getArray())
    {
        out.reserve (outer->size());
        for (const auto& row : *outer)
            out.push_back (parseFloatArray (row));
    }
    return out;
}
} // namespace

BuilderAveragingMonitorData BuilderAveragingMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderAveragingMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.condition = parsed.getProperty ("condition", juce::String()).toString();
    d.nEpochs = (int) parsed.getProperty ("n_epochs", 0);
    d.nEpochsTotal = (int) parsed.getProperty ("n_epochs_total", 0);
    d.sfreq = (double) parsed.getProperty ("sfreq", 250.0);
    d.tminSec = (float) (double) parsed.getProperty ("tmin_sec", -0.2);
    d.tmaxSec = (float) (double) parsed.getProperty ("tmax_sec", 0.8);
    d.timesMs = parseFloatArray (parsed.getProperty ("times_ms", juce::var()));
    d.dataUv = parseMatrix (parsed.getProperty ("data_uv", juce::var()));
    d.semUv = parseMatrix (parsed.getProperty ("sem_uv", juce::var()));
    d.peakTimesMs = parseFloatArray (parsed.getProperty ("peak_times_ms", juce::var()));
    d.jointImageFileName = parsed.getProperty ("joint_image", juce::String()).toString();
    d.plotJointRequested = (bool) parsed.getProperty ("plot_joint_requested", true);
    d.plotJointOk = (bool) parsed.getProperty ("plot_joint_ok", false);

    if (auto* names = parsed.getProperty ("ch_names", juce::var()).getArray())
    {
        d.chNames.clear();
        d.chNames.reserve (names->size());
        for (const auto& n : *names)
            d.chNames.push_back (n.toString());
    }

    if (d.chNames.empty() && ! d.dataUv.empty())
    {
        for (int i = 0; i < (int) d.dataUv.size(); ++i)
            d.chNames.push_back ("Ch" + juce::String (i + 1));
    }

    return d;
}
