#include "BuilderBaselineMonitorData.h"

namespace
{
std::vector<float> parseFloatArray (const juce::var& v)
{
    std::vector<float> out;
    if (auto* arr = v.getArray())
        for (const auto& x : *arr)
            out.push_back ((float) (double) x);
    return out;
}
} // namespace

BuilderBaselineMonitorData BuilderBaselineMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderBaselineMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.baselineBmin = (float) (double) parsed.getProperty ("baseline_bmin", -0.2);
    d.baselineBmax = (float) (double) parsed.getProperty ("baseline_bmax", 0.0);
    d.epochTmin = (float) (double) parsed.getProperty ("epoch_tmin", -0.2);
    d.epochTmax = (float) (double) parsed.getProperty ("epoch_tmax", 0.8);
    d.nEpochs = (int) parsed.getProperty ("n_epochs", 0);
    d.previewChName = parsed.getProperty ("preview_ch_name", juce::String()).toString();
    d.offsetBeforeUv = (float) (double) parsed.getProperty ("offset_before_uv", 0.0);
    d.offsetAfterUv = (float) (double) parsed.getProperty ("offset_after_uv", 0.0);
    d.timesSec = parseFloatArray (parsed.getProperty ("times_sec", juce::var()));
    d.meanBeforeUv = parseFloatArray (parsed.getProperty ("mean_before_uv", juce::var()));
    d.meanAfterUv = parseFloatArray (parsed.getProperty ("mean_after_uv", juce::var()));
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);
    return d;
}
