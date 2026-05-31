#include "BuilderSourceEstimateMonitorData.h"

BuilderSourceEstimateMonitorData BuilderSourceEstimateMonitorData::fromJsonFile (const juce::File& path)
{
    BuilderSourceEstimateMonitorData d;
    if (! path.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (path.loadFileAsString());
    if (parsed.isVoid())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
        return d;

    d.method = parsed.getProperty ("method", juce::String()).toString();
    d.snr = (float) (double) parsed.getProperty ("snr", 3.0);
    d.lambda2 = (float) (double) parsed.getProperty ("lambda2", 0.0);
    d.evokedFile = parsed.getProperty ("evoked_file", juce::String()).toString();
    d.nVertices = (int) parsed.getProperty ("n_vertices", 0);
    d.nTimes = (int) parsed.getProperty ("n_times", 0);
    d.peakAmp = (float) (double) parsed.getProperty ("peak_amp", 0.0);
    d.peakTimeS = (float) (double) parsed.getProperty ("peak_time_s", 0.0);
    d.peakTIdx = (int) parsed.getProperty ("peak_t_idx", 0);
    d.plotPngFileName = parsed.getProperty ("plot_png", juce::String()).toString();
    d.plotOk = (bool) parsed.getProperty ("plot_ok", false);

    return d;
}
