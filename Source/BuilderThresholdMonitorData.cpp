#include "BuilderThresholdMonitorData.h"

BuilderThresholdMonitorData BuilderThresholdMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderThresholdMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto root = juce::JSON::parse (path.loadFileAsString());
    if (root.isVoid())
        return d;

    const auto modeStr = root.getProperty ("mode", "epochs").toString().toLowerCase();
    d.mode = modeStr == "raw" ? Mode::raw : Mode::epochs;
    d.sfreq = (double) root.getProperty ("sfreq", 250.0);
    d.tminSec = (float) (double) root.getProperty ("tmin", -0.2);
    d.tmaxSec = (float) (double) root.getProperty ("tmax", 0.8);

    if (auto* segs = root.getProperty ("bad_segments", {}).getArray())
    {
        for (const auto& s : *segs)
        {
            BadSegment seg;
            seg.onsetSec = (double) s.getProperty ("onset_sec", 0.0);
            seg.durationSec = (double) s.getProperty ("duration_sec", 0.0);
            seg.description = s.getProperty ("description", "BAD").toString();
            d.badSegments.push_back (seg);
        }
    }

    if (auto* dropped = root.getProperty ("dropped_epoch_indices", {}).getArray())
        for (const auto& v : *dropped)
            d.droppedEpochIndices.push_back ((int) v);

    if (auto* onsets = root.getProperty ("epoch_onsets_sec", {}).getArray())
        for (const auto& v : *onsets)
            d.epochOnsetsSec.push_back ((double) v);

    d.valid = d.mode == Mode::raw ? true : ! d.epochOnsetsSec.empty();
    if (d.mode == Mode::raw)
        d.valid = true;
    return d;
}
