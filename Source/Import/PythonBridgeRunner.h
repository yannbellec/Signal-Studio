#pragma once

#include <JuceHeader.h>
#include <functional>

namespace PythonBridgeRunner
{
struct RunResult
{
    bool ok = false;
    juce::String errorCode;
    juce::String errorMessage;
    juce::File hdf5Path;
    int nChannels = 0;
    int nSamples = 0;
    double sampleRate = 0.0;
};

/** Resolve bundled universal_eeg_loader.py (env, bundle Resources, project scripts/). */
juce::File resolveUniversalLoaderScript();

/**
 * Runs universal_eeg_loader.py synchronously on a worker thread context.
 * onProgress may be called from the worker thread.
 */
RunResult runConversion (const juce::File& sourceFile,
                         const juce::File& optionalOutputH5,
                         int fdtNbchan,
                         double fdtSrate,
                         std::function<void (float percent, const juce::String& stage)> onProgress);
} // namespace PythonBridgeRunner
