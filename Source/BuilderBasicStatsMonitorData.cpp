#include "BuilderBasicStatsMonitorData.h"

BuilderBasicStatsMonitorData BuilderBasicStatsMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderBasicStatsMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.channel = parsed.getProperty ("channel", juce::String()).toString();
    d.tminMs = (float) (double) parsed.getProperty ("tmin_ms", 250.0);
    d.tmaxMs = (float) (double) parsed.getProperty ("tmax_ms", 350.0);
    d.testType = parsed.getProperty ("test_type", juce::String()).toString();
    d.nEpochsA = (int) parsed.getProperty ("n_epochs_a", 0);
    d.nEpochsB = (int) parsed.getProperty ("n_epochs_b", 0);
    d.meanA = (float) (double) parsed.getProperty ("mean_a", 0.0);
    d.meanB = (float) (double) parsed.getProperty ("mean_b", 0.0);
    d.stdA = (float) (double) parsed.getProperty ("std_a", 0.0);
    d.stdB = (float) (double) parsed.getProperty ("std_b", 0.0);
    d.tStatistic = (float) (double) parsed.getProperty ("t_statistic", 0.0);
    d.pValue = (float) (double) parsed.getProperty ("p_value", 1.0);
    d.df = (float) (double) parsed.getProperty ("df", 0.0);
    d.alpha = (float) (double) parsed.getProperty ("alpha", 0.05);
    d.significant = (bool) parsed.getProperty ("significant", false);
    d.conditionA = parsed.getProperty ("condition_a", juce::String()).toString();
    d.conditionB = parsed.getProperty ("condition_b", juce::String()).toString();
    return d;
}
