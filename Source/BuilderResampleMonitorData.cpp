#include "BuilderResampleMonitorData.h"

BuilderResampleMonitorData BuilderResampleMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderResampleMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.skipped = (bool) parsed.getProperty ("skipped", false);
    d.skipReason = parsed.getProperty ("skip_reason", juce::String()).toString();
    d.sfreqBefore = (float) (double) parsed.getProperty ("sfreq_before", 0.0);
    d.sfreqAfter = (float) (double) parsed.getProperty ("sfreq_after", 0.0);
    d.nSamplesBefore = (int) parsed.getProperty ("n_samples_before", 0);
    d.nSamplesAfter = (int) parsed.getProperty ("n_samples_after", 0);
    d.durationSecBefore = (float) (double) parsed.getProperty ("duration_sec_before", 0.0);
    d.durationSecAfter = (float) (double) parsed.getProperty ("duration_sec_after", 0.0);
    d.rawResampled = (bool) parsed.getProperty ("raw_resampled", false);
    d.epochsResampled = (bool) parsed.getProperty ("epochs_resampled", false);
    d.nEpochs = (int) parsed.getProperty ("n_epochs", 0);
    d.reductionFactor = (float) (double) parsed.getProperty ("reduction_factor", 1.0);
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);
    return d;
}
