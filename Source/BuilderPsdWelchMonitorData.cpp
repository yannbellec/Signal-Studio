#include "BuilderPsdWelchMonitorData.h"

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

BuilderPsdWelchMonitorData BuilderPsdWelchMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderPsdWelchMonitorData d;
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
    d.fminHz = (float) (double) parsed.getProperty ("fmin_hz", 0.0);
    d.fmaxHz = (float) (double) parsed.getProperty ("fmax_hz", 50.0);
    d.freqsHz = parseFloatArray (parsed.getProperty ("freqs_hz", juce::var()));
    d.powerUv2Hz = parseMatrix (parsed.getProperty ("power_uv2_hz", juce::var()));
    d.powerDb = parseMatrix (parsed.getProperty ("power_db", juce::var()));
    d.grandAvgUv2Hz = parseFloatArray (parsed.getProperty ("grand_avg_uv2_hz", juce::var()));
    d.grandAvgDb = parseFloatArray (parsed.getProperty ("grand_avg_db", juce::var()));
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);

    if (auto* names = parsed.getProperty ("ch_names", juce::var()).getArray())
    {
        d.chNames.clear();
        d.chNames.reserve (names->size());
        for (const auto& n : *names)
            d.chNames.push_back (n.toString());
    }

    if (d.chNames.empty() && ! d.powerUv2Hz.empty())
    {
        for (int i = 0; i < (int) d.powerUv2Hz.size(); ++i)
            d.chNames.push_back ("Ch" + juce::String (i + 1));
    }

    return d;
}
