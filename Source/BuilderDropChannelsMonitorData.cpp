#include "BuilderDropChannelsMonitorData.h"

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

BuilderDropChannelsMonitorData BuilderDropChannelsMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderDropChannelsMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.nChannelsBefore = (int) parsed.getProperty ("n_channels_before", 0);
    d.nChannelsAfter = (int) parsed.getProperty ("n_channels_after", 0);
    d.chNamesBefore = parseStringArray (parsed.getProperty ("ch_names_before", juce::var()));
    d.chNamesAfter = parseStringArray (parsed.getProperty ("ch_names_after", juce::var()));
    d.dropped = parseStringArray (parsed.getProperty ("dropped", juce::var()));
    d.epochsDropped = (bool) parsed.getProperty ("epochs_dropped", false);
    d.nEpochs = (int) parsed.getProperty ("n_epochs", 0);
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);
    return d;
}
