#include "BuilderForwardModelMonitorData.h"

BuilderForwardModelMonitorData BuilderForwardModelMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderForwardModelMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.templateName = parsed.getProperty ("template", juce::String()).toString();
    d.modelType = parsed.getProperty ("model_type", juce::String()).toString();
    d.sourceSpacing = parsed.getProperty ("source_spacing", juce::String()).toString();
    d.nSources = (int) parsed.getProperty ("n_sources", 0);
    d.nChannels = (int) parsed.getProperty ("n_channels", 0);
    d.nChannelsPositioned = (int) parsed.getProperty ("n_channels_positioned", 0);
    d.nnz = (int) parsed.getProperty ("nnz", 0);
    d.precomputedSrc = (bool) parsed.getProperty ("precomputed_src", false);
    d.precomputedBem = (bool) parsed.getProperty ("precomputed_bem", false);
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);

    if (auto* arr = parsed.getProperty ("ch_positions", juce::var()).getArray())
    {
        for (const auto& item : *arr)
        {
            BuilderForwardModelChannelPos p;
            p.name = item.getProperty ("name", juce::String()).toString();
            p.xMm = (float) ((double) item.getProperty ("x_m", 0.0) * 1000.0);
            p.yMm = (float) ((double) item.getProperty ("y_m", 0.0) * 1000.0);
            p.zMm = (float) ((double) item.getProperty ("z_m", 0.0) * 1000.0);
            d.chPositions.push_back (p);
        }
    }

    return d;
}
