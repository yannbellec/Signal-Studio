#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>

/** sklearn.svm.SVC bridge for BUILDER SVM cards (via scripts/svm_run.py). */
class BuilderSvmClassifier
{
public:
    struct Params
    {
        juce::String kernel = "linear";
        float C = 1.0f;
        juce::String featureMode = "band_power";
        juce::String labelMode = "markers";
        int nClasses = 2;
        float epochLengthSec = 1.0f;
    };

    struct RunResult
    {
        bool ok = false;
        juce::String error;
        juce::String summary;
        juce::File modelSpecPath;
        juce::File trainedModelPath;
        double trainAccuracy = -1.0;
    };

    /** Writes untrained SVC spec JSON (kernel, C) — no fit. */
    static RunResult exportUntrainedSpec (const Params& params,
                                          const juce::File& outputDir,
                                          int nodeId);

    /** Fit SVC on recording epochs (requires epoching upstream or internal epoching). */
    static RunResult train (Recording& rec,
                            const Params& params,
                            const juce::File& specPath,
                            const juce::File& outputModelPath);

    static RunResult predict (Recording& rec,
                              const Params& params,
                              const juce::File& modelPath);

    static juce::File resolveScript();
    static juce::File defaultModelDirectory();
};
