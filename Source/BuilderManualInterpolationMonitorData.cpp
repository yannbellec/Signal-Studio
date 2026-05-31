#include "BuilderManualInterpolationMonitorData.h"

namespace
{
std::vector<juce::String> parseStringArray (const juce::var& v)
{
    std::vector<juce::String> out;
    if (auto* arr = v.getArray())
        for (const auto& x : *arr)
            out.push_back (x.toString());
    return out;
}
} // namespace

BuilderManualInterpolationMonitorData BuilderManualInterpolationMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderManualInterpolationMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.nChannels = (int) parsed.getProperty ("n_channels", 0);
    d.nRepaired = (int) parsed.getProperty ("n_repaired", 0);
    d.chNames = parseStringArray (parsed.getProperty ("ch_names", juce::var()));
    d.repaired = parseStringArray (parsed.getProperty ("repaired", juce::var()));
    d.epochsUpdated = (bool) parsed.getProperty ("epochs_updated", false);
    d.nEpochs = (int) parsed.getProperty ("n_epochs", 0);
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);

    if (auto* posArr = parsed.getProperty ("ch_positions", juce::var()).getArray())
    {
        for (const auto& item : *posArr)
        {
            if (! item.isObject())
                continue;
            BuilderManualInterpolationChannelPos p;
            p.name = item.getProperty ("name", juce::String()).toString();
            p.xMm = (float) ((double) item.getProperty ("x_m", 0.0) * 1000.0);
            p.yMm = (float) ((double) item.getProperty ("y_m", 0.0) * 1000.0);
            p.zMm = (float) ((double) item.getProperty ("z_m", 0.0) * 1000.0);
            d.chPositions.push_back (std::move (p));
        }
    }

    return d;
}
