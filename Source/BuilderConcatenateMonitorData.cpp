#include "BuilderConcatenateMonitorData.h"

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

std::vector<int> parseIntArray (const juce::var& v)
{
    std::vector<int> out;
    if (auto* arr = v.getArray())
        for (const auto& x : *arr)
            out.push_back ((int) x);
    return out;
}
} // namespace

BuilderConcatenateMonitorData BuilderConcatenateMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderConcatenateMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.nEpochsBefore = (int) parsed.getProperty ("n_epochs_before", 0);
    d.nEpochsAfter = (int) parsed.getProperty ("n_epochs_after", 0);
    d.nInputs = (int) parsed.getProperty ("n_inputs", 0);
    d.inputLabels = parseStringArray (parsed.getProperty ("input_labels", juce::var()));
    d.nEpochsPerInput = parseIntArray (parsed.getProperty ("n_epochs_per_input", juce::var()));
    d.addKeys = (bool) parsed.getProperty ("add_keys", true);
    d.copyAnnotations = parsed.getProperty ("copy_annotations", "drop").toString();
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);
    return d;
}
