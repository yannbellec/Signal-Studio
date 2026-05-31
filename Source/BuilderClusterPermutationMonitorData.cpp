#include "BuilderClusterPermutationMonitorData.h"

namespace
{
std::vector<std::vector<int>> parseMaskMatrix (const juce::var& v)
{
    std::vector<std::vector<int>> out;
    if (auto* outer = v.getArray())
    {
        out.reserve (outer->size());
        for (const auto& row : *outer)
        {
            std::vector<int> r;
            if (auto* inner = row.getArray())
            {
                r.reserve (inner->size());
                for (const auto& x : *inner)
                    r.push_back ((int) x);
            }
            out.push_back (std::move (r));
        }
    }
    return out;
}
} // namespace

BuilderClusterPermutationMonitorData BuilderClusterPermutationMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderClusterPermutationMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.waveform = BuilderAveragingMonitorData::fromJsonFile (path);
    if (! d.waveform.valid)
        d.waveform.valid = (bool) parsed.getProperty ("valid", false);

    d.statMask = parseMaskMatrix (parsed.getProperty ("stat_mask", juce::var()));
    d.pValueThreshold = (float) (double) parsed.getProperty ("p_value_threshold", 0.05);
    d.nPermutations = (int) parsed.getProperty ("n_permutations", 1000);
    d.nSignificantClusters = (int) parsed.getProperty ("n_significant_clusters", 0);
    d.maskCoverage = (float) (double) parsed.getProperty ("mask_coverage", 0.0);
    d.conditionA = parsed.getProperty ("condition_a", juce::String()).toString();
    d.conditionB = parsed.getProperty ("condition_b", juce::String()).toString();
    d.nEpochsA = (int) parsed.getProperty ("n_epochs_a", 0);
    d.nEpochsB = (int) parsed.getProperty ("n_epochs_b", 0);

    return d;
}
