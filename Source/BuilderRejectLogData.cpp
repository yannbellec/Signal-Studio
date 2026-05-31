#include "BuilderRejectLogData.h"

namespace
{
int labelValueFromVar (const juce::var& v)
{
    if (v.isBool())
        return v ? 1 : 0;
    return juce::jlimit (0, 2, (int) v);
}

void readStringArray (const juce::var& arr, juce::StringArray& out)
{
    out.clear();
    if (auto* a = arr.getArray())
        for (const auto& item : *a)
            out.add (item.toString());
}
} // namespace

BuilderRejectLogData BuilderRejectLogData::fromVar (const juce::var& root)
{
    BuilderRejectLogData d;
    if (root.isVoid())
        return d;

    if (! (bool) root.getProperty ("has_log", true))
        return d;

    readStringArray (root.getProperty ("ch_names", {}), d.chNames);

    if (auto* badArr = root.getProperty ("bad_epochs", {}).getArray())
        for (const auto& v : *badArr)
            d.badEpochs.push_back ((int) v);

    if (auto* labArr = root.getProperty ("labels", {}).getArray())
    {
        if (labArr->isEmpty())
            return d;

        const bool nested = labArr->getFirst().isArray();
        if (nested)
        {
            d.nEpochs = (int) labArr->size();
            d.nChannels = labArr->getFirst().isVoid() ? 0 : (int) labArr->getFirst().getArray()->size();
            d.labels.resize ((size_t) d.nEpochs * (size_t) d.nChannels);
            for (int ep = 0; ep < d.nEpochs; ++ep)
            {
                if (auto* row = (*labArr)[ep].getArray())
                {
                    d.nChannels = juce::jmax (d.nChannels, (int) row->size());
                    for (int ch = 0; ch < (int) row->size() && ch < d.nChannels; ++ch)
                        d.labels[(size_t) ep * (size_t) d.nChannels + (size_t) ch]
                            = labelValueFromVar ((*row)[ch]);
                }
            }
        }
        else
        {
            d.nEpochs = (int) root.getProperty ("n_epochs", 0);
            d.nChannels = (int) root.getProperty ("n_channels", 0);
            if (d.nEpochs <= 0 || d.nChannels <= 0)
            {
                const int flat = (int) labArr->size();
                if (d.nChannels > 0 && flat > 0)
                    d.nEpochs = flat / d.nChannels;
                else if (d.nEpochs > 0 && flat > 0)
                    d.nChannels = flat / d.nEpochs;
            }
            if (d.nEpochs > 0 && d.nChannels > 0)
            {
                d.labels.resize ((size_t) d.nEpochs * (size_t) d.nChannels);
                for (int i = 0; i < (int) labArr->size() && i < (int) d.labels.size(); ++i)
                    d.labels[(size_t) i] = labelValueFromVar ((*labArr)[i]);
            }
        }
    }

    if (d.nEpochs > 0 && d.nChannels > 0 && (int) d.labels.size() >= d.nEpochs * d.nChannels)
        d.valid = true;

    return d;
}

BuilderRejectLogData BuilderRejectLogData::fromJsonFile (const juce::File& path)
{
    if (! path.existsAsFile())
        return {};
    return fromVar (juce::JSON::parse (path.loadFileAsString()));
}
