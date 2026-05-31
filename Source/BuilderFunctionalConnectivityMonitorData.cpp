#include "BuilderFunctionalConnectivityMonitorData.h"

BuilderFunctionalConnectivityMonitorData BuilderFunctionalConnectivityMonitorData::fromJsonFile (
    const juce::File& path)
{
    BuilderFunctionalConnectivityMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.method = parsed.getProperty ("method", juce::String()).toString();
    d.methodLabel = parsed.getProperty ("method_label", juce::String()).toString();
    d.band = parsed.getProperty ("band", juce::String()).toString();
    d.fminHz = (float) (double) parsed.getProperty ("fmin_hz", 8.0);
    d.fmaxHz = (float) (double) parsed.getProperty ("fmax_hz", 12.0);
    d.nChannels = (int) parsed.getProperty ("n_channels", 0);
    d.nChannelsPlot = (int) parsed.getProperty ("n_channels_plot", 0);
    d.nEpochs = (int) parsed.getProperty ("n_epochs", 0);
    d.heatmapOk = (bool) parsed.getProperty ("heatmap_ok", false);
    d.chordOk = (bool) parsed.getProperty ("chord_ok", false);
    d.heatmapPngFileName = parsed.getProperty ("heatmap_png", juce::String()).toString();
    d.chordPngFileName = parsed.getProperty ("chord_png", juce::String()).toString();

    if (auto* names = parsed.getProperty ("ch_names", juce::var()).getArray())
        for (const auto& n : *names)
            d.chNames.push_back (n.toString());

    if (auto* rows = parsed.getProperty ("matrix", juce::var()).getArray())
    {
        for (const auto& rowVar : *rows)
        {
            std::vector<float> row;
            if (auto* cols = rowVar.getArray())
                for (const auto& c : *cols)
                    row.push_back ((float) (double) c);
            if (! row.empty())
                d.matrix.push_back (std::move (row));
        }
    }

    return d;
}
