#pragma once

#include <JuceHeader.h>

/** Full ICA settings for BUILDER (same surface as NEURICA / FastIca). Stored as JSON in ToolInstance::filterType. */
struct BuilderIcaParams
{
    bool active = true;
    juce::String algorithmKey = "fastica";
    bool fasticaDeflation = false;
    bool fasticaExtendedSubgaussian = false;
    juce::String contrastFun = "logcosh";
    juce::String nonlinearity = "tanh";
    double logcoshBeta = 1.0;
    bool annealEnabled = false;
    juce::String annealSchedule = "cosine";
    juce::String batchMode = "full";
    int batchSize = 64;
    int nWorkers = 1;
    juce::String optimizer = "adam";
    double learningRate = 1.0e-3;
    bool adaptiveLr = false;
    juce::String lrSchedule = "constant";
    double momentum = 0.9;
    double adamEpsilon = 1.0e-8;
    double weightDecay = 0.0;
    bool gradientClipping = false;
    double gradientClipValue = 1.0;
    int maxIterations = 100;
    double tolerance = 1.0e-6;
    int patience = 12;
    bool nesterovMomentum = true;
    juce::String initialization = "default";
    bool randomSeedAuto = true;
    int randomSeed = 97;
    bool nRestartsAuto = true;
    int nRestarts = 5;
    bool initAmplitudeScaleAuto = true;
    double initAmplitudeScale = 1.0;
    bool stabilityPrecisionFloat32 = true;
    juce::String stabilityDevice = "cpu";
    juce::String stabilityWReg = "none";
    bool stabilityCondMonitor = false;
    double stabilityCondThreshold = 1.0e12;
    juce::String stabilityOrthogonalization = "none";
    bool stabilitySymmetricDecorrelation = false;
    juce::String stabilitySignFlip = "none";
    juce::String stabilitySort = "user";
    int rejectionStrategyIndex = 0;
    bool rejectionComponentsAuto = true;
    juce::String rejectionManualIndices;
    double rejectionSoftAlpha = 0.25;
    double rejectionBandFmin = 48.0;
    double rejectionBandFmax = 52.0;
    int rejectionRerefIndex = 0;
    int rejectionInterpIndex = 0;
    bool rejectionWaveletOn = false;
    int rejectionWaveletLevel = 3;
    bool rejectionBaselineOn = false;
    double rejectionPostHighpassHz = 0.5;
    /** 0 = export IC time courses as channels; 1 = keep EEG sensor channels after ICA fit */
    int outputMode = 0;

    static int algorithmCount();
    static juce::String algorithmKeyAt (int index);
    static int algorithmIndexForKey (const juce::String& key);
    static juce::String algorithmLabelAt (int index);

    void loadDefaultsForAlgorithm (const juce::String& key);
    juce::String toJson() const;
    static BuilderIcaParams fromJson (const juce::String& json);
    static BuilderIcaParams fromToolFilterType (const juce::String& filterTypeJson);
};
