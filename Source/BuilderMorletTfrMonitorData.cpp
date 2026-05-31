#include "BuilderMorletTfrMonitorData.h"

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

BuilderMorletTfrMonitorData BuilderMorletTfrMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderMorletTfrMonitorData d;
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
    d.channelIndex = (int) parsed.getProperty ("channel_index", -1);
    d.sfreq = (double) parsed.getProperty ("sfreq", 250.0);
    d.fminHz = (float) (double) parsed.getProperty ("fmin_hz", 4.0);
    d.fmaxHz = (float) (double) parsed.getProperty ("fmax_hz", 40.0);
    d.nCycles = (float) (double) parsed.getProperty ("n_cycles", 7.0);
    d.nCyclesMode = parsed.getProperty ("n_cycles_mode", "fixed").toString();
    d.decim = (int) parsed.getProperty ("decim", 1);
    d.averageEpochs = (bool) parsed.getProperty ("average_epochs", true);
    d.useFft = (bool) parsed.getProperty ("use_fft", true);
    d.zeroMean = (bool) parsed.getProperty ("zero_mean", false);
    d.tminMs = (float) (double) parsed.getProperty ("tmin_ms", 0.0);
    d.tmaxMs = (float) (double) parsed.getProperty ("tmax_ms", 0.0);
    d.timesMs = parseFloatArray (parsed.getProperty ("times_ms", juce::var()));
    d.freqsHz = parseFloatArray (parsed.getProperty ("freqs_hz", juce::var()));
    d.powerDb = parseMatrix (parsed.getProperty ("power_db", juce::var()));
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);

    if (auto* names = parsed.getProperty ("ch_names", juce::var()).getArray())
    {
        d.chNames.clear();
        d.chNames.reserve (names->size());
        for (const auto& n : *names)
            d.chNames.push_back (n.toString());
    }

    return d;
}
