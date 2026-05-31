#include "BuilderIcaParams.h"

namespace
{
const juce::StringArray kAlgoKeys {
    "fastica", "infomax", "extended-infomax", "picard", "picard-o",
    "sobi", "jade", "rica", "sica", "kica", "tica", "slowica",
    "robustica", "complex-ica", "group-ica", "vae-ica", "ivae", "flow-ica", "tcl", "amica"
};
const juce::StringArray kAlgoLabels {
    "[P] FastICA", "[P] Infomax", "[P] Ext Infomax", "[P] Picard", "[P] Picard-O",
    "[B] SOBI", "[B] JADE", "[B] RICA", "[B] SICA", "[B] kICA", "[B] TICA", "[B] SlowICA",
    "[R] RobustICA", "[R] Complex ICA", "[R] Group ICA", "[R] VAE-ICA", "[R] iVAE",
    "[R] Flow-ICA", "[R] TCL", "[R] AMICA-like"
};

bool readBool (const juce::var& v, bool fallback)
{
    if (v.isBool())
        return (bool) v;
    return fallback;
}

int readInt (const juce::var& v, int fallback)
{
    if (v.isInt() || v.isInt64() || v.isDouble())
        return (int) juce::roundToInt ((double) v);
    return fallback;
}

double readDouble (const juce::var& v, double fallback)
{
    if (v.isDouble() || v.isInt() || v.isInt64())
        return (double) v;
    return fallback;
}

juce::String readStr (const juce::var& v, const juce::String& fallback)
{
    if (v.isString())
        return v.toString();
    return fallback;
}
} // namespace

int BuilderIcaParams::algorithmCount() { return kAlgoKeys.size(); }
juce::String BuilderIcaParams::algorithmKeyAt (int index)
{
    return kAlgoKeys[juce::jlimit (0, kAlgoKeys.size() - 1, index)];
}
int BuilderIcaParams::algorithmIndexForKey (const juce::String& key)
{
    const int idx = kAlgoKeys.indexOf (key.trim().toLowerCase());
    return idx >= 0 ? idx : 0;
}
juce::String BuilderIcaParams::algorithmLabelAt (int index)
{
    return kAlgoLabels[juce::jlimit (0, kAlgoLabels.size() - 1, index)];
}

void BuilderIcaParams::loadDefaultsForAlgorithm (const juce::String& key)
{
    algorithmKey = key.trim().toLowerCase();
    fasticaDeflation = (algorithmKey == "fastica");
    fasticaExtendedSubgaussian = (algorithmKey == "fastica" || algorithmKey == "infomax"
                                  || algorithmKey == "extended-infomax" || algorithmKey == "picard"
                                  || algorithmKey == "picard-o");
}

BuilderIcaParams BuilderIcaParams::fromJson (const juce::String& json)
{
    BuilderIcaParams p;
    if (json.trim().isEmpty())
        return p;

    const juce::var parsed = juce::JSON::parse (json);
    auto* obj = parsed.getDynamicObject();
    if (obj == nullptr)
        return p;

    p.active = readBool (obj->getProperty ("active"), p.active);
    if (obj->hasProperty ("icaAlgorithmKey"))
        p.algorithmKey = readStr (obj->getProperty ("icaAlgorithmKey"), p.algorithmKey).toLowerCase();
    else if (obj->hasProperty ("algorithmKey"))
        p.algorithmKey = readStr (obj->getProperty ("algorithmKey"), p.algorithmKey).toLowerCase();

    p.fasticaDeflation = readBool (obj->getProperty ("icaFasticaDeflation"), p.fasticaDeflation);
    p.fasticaExtendedSubgaussian = readBool (obj->getProperty ("icaFasticaExtendedSubgaussian"),
                                             p.fasticaExtendedSubgaussian);
    p.contrastFun = readStr (obj->getProperty ("icaContrastFun"), p.contrastFun);
    p.nonlinearity = readStr (obj->getProperty ("icaNonlinearity"), p.nonlinearity);
    p.logcoshBeta = readDouble (obj->getProperty ("icaLogcoshBeta"), p.logcoshBeta);
    p.annealEnabled = readBool (obj->getProperty ("icaAnnealOn"), p.annealEnabled);
    p.annealSchedule = readStr (obj->getProperty ("icaAnnealSchedule"), p.annealSchedule);
    p.batchMode = readStr (obj->getProperty ("icaBatchMode"), p.batchMode);
    p.batchSize = readInt (obj->getProperty ("icaBatchSize"), p.batchSize);
    p.nWorkers = readInt (obj->getProperty ("icaNWorkers"), p.nWorkers);
    p.optimizer = readStr (obj->getProperty ("icaOptimizer"), p.optimizer);
    p.learningRate = readDouble (obj->getProperty ("icaLearningRate"), p.learningRate);
    p.adaptiveLr = readBool (obj->getProperty ("icaAdaptiveLr"), p.adaptiveLr);
    p.lrSchedule = readStr (obj->getProperty ("icaLrSchedule"), p.lrSchedule);
    p.momentum = readDouble (obj->getProperty ("icaMomentum"), p.momentum);
    p.adamEpsilon = readDouble (obj->getProperty ("icaAdamEpsilon"), p.adamEpsilon);
    p.weightDecay = readDouble (obj->getProperty ("icaWeightDecay"), p.weightDecay);
    p.gradientClipping = readBool (obj->getProperty ("icaGradientClipping"), p.gradientClipping);
    p.gradientClipValue = readDouble (obj->getProperty ("icaGradientClipValue"), p.gradientClipValue);
    p.maxIterations = readInt (obj->getProperty ("icaMaxIterations"), p.maxIterations);
    p.tolerance = readDouble (obj->getProperty ("icaTolerance"), p.tolerance);
    p.patience = readInt (obj->getProperty ("icaPatience"), p.patience);
    p.nesterovMomentum = readBool (obj->getProperty ("icaNesterovMomentum"), p.nesterovMomentum);
    p.initialization = readStr (obj->getProperty ("icaInitialization"), p.initialization);
    p.randomSeedAuto = readBool (obj->getProperty ("icaRandomSeedAuto"), p.randomSeedAuto);
    p.randomSeed = readInt (obj->getProperty ("icaRandomSeed"), p.randomSeed);
    p.nRestartsAuto = readBool (obj->getProperty ("icaNRestartsAuto"), p.nRestartsAuto);
    p.nRestarts = readInt (obj->getProperty ("icaNRestarts"), p.nRestarts);
    p.initAmplitudeScaleAuto = readBool (obj->getProperty ("icaInitAmplitudeScaleAuto"), p.initAmplitudeScaleAuto);
    p.initAmplitudeScale = readDouble (obj->getProperty ("icaInitAmplitudeScale"), p.initAmplitudeScale);
    p.stabilityPrecisionFloat32 = readBool (obj->getProperty ("icaStabilityPrecisionFloat32"),
                                            p.stabilityPrecisionFloat32);
    p.stabilityDevice = readStr (obj->getProperty ("icaStabilityDevice"), p.stabilityDevice);
    if (obj->hasProperty ("icaStabilityGpuIndex"))
    {
        const int gpu = readInt (obj->getProperty ("icaStabilityGpuIndex"), 0);
        p.stabilityDevice = gpu > 0 ? "cuda" : "cpu";
    }
    p.stabilityWReg = readStr (obj->getProperty ("icaStabilityWReg"), p.stabilityWReg);
    p.stabilityCondMonitor = readBool (obj->getProperty ("icaStabilityCondMonitor"), p.stabilityCondMonitor);
    p.stabilityCondThreshold = readDouble (obj->getProperty ("icaStabilityCondThreshold"),
                                           p.stabilityCondThreshold);
    p.stabilityOrthogonalization = readStr (obj->getProperty ("icaStabilityOrtho"), p.stabilityOrthogonalization);
    p.stabilitySymmetricDecorrelation = readBool (obj->getProperty ("icaStabilitySymmetricDecorr"),
                                                  p.stabilitySymmetricDecorrelation);
    p.stabilitySignFlip = readStr (obj->getProperty ("icaStabilitySignFlip"), p.stabilitySignFlip);
    p.stabilitySort = readStr (obj->getProperty ("icaStabilitySort"), p.stabilitySort);
    p.rejectionStrategyIndex = readInt (obj->getProperty ("icaRejectionStrategyIndex"), p.rejectionStrategyIndex);
    p.rejectionComponentsAuto = readBool (obj->getProperty ("icaRejectionComponentsAuto"), p.rejectionComponentsAuto);
    p.rejectionManualIndices = readStr (obj->getProperty ("icaRejectionManualIndices"), p.rejectionManualIndices);
    p.rejectionSoftAlpha = readDouble (obj->getProperty ("icaRejectionSoftAlpha"), p.rejectionSoftAlpha);
    p.rejectionBandFmin = readDouble (obj->getProperty ("icaRejectionBandFmin"), p.rejectionBandFmin);
    p.rejectionBandFmax = readDouble (obj->getProperty ("icaRejectionBandFmax"), p.rejectionBandFmax);
    p.rejectionRerefIndex = readInt (obj->getProperty ("icaRejectionRerefIndex"), p.rejectionRerefIndex);
    p.rejectionInterpIndex = readInt (obj->getProperty ("icaRejectionInterpIndex"), p.rejectionInterpIndex);
    p.rejectionWaveletOn = readBool (obj->getProperty ("icaRejectionWaveletOn"), p.rejectionWaveletOn);
    p.rejectionWaveletLevel = readInt (obj->getProperty ("icaRejectionWaveletLevel"), p.rejectionWaveletLevel);
    p.rejectionBaselineOn = readBool (obj->getProperty ("icaRejectionBaselineOn"), p.rejectionBaselineOn);
    p.rejectionPostHighpassHz = readDouble (obj->getProperty ("icaRejectionPostHighpassHz"), p.rejectionPostHighpassHz);
    p.outputMode = readInt (obj->getProperty ("builderOutputMode"), p.outputMode);

    return p;
}

BuilderIcaParams BuilderIcaParams::fromToolFilterType (const juce::String& filterTypeJson)
{
    return fromJson (filterTypeJson);
}

juce::String BuilderIcaParams::toJson() const
{
    auto* obj = new juce::DynamicObject();
    obj->setProperty ("active", active);
    obj->setProperty ("icaAlgorithmKey", algorithmKey);
    obj->setProperty ("icaFasticaDeflation", fasticaDeflation);
    obj->setProperty ("icaFasticaExtendedSubgaussian", fasticaExtendedSubgaussian);
    obj->setProperty ("icaContrastFun", contrastFun);
    obj->setProperty ("icaNonlinearity", nonlinearity);
    obj->setProperty ("icaLogcoshBeta", logcoshBeta);
    obj->setProperty ("icaAnnealOn", annealEnabled);
    obj->setProperty ("icaAnnealSchedule", annealSchedule);
    obj->setProperty ("icaBatchMode", batchMode);
    obj->setProperty ("icaBatchSize", batchSize);
    obj->setProperty ("icaNWorkers", nWorkers);
    obj->setProperty ("icaOptimizer", optimizer);
    obj->setProperty ("icaLearningRate", learningRate);
    obj->setProperty ("icaAdaptiveLr", adaptiveLr);
    obj->setProperty ("icaLrSchedule", lrSchedule);
    obj->setProperty ("icaMomentum", momentum);
    obj->setProperty ("icaAdamEpsilon", adamEpsilon);
    obj->setProperty ("icaWeightDecay", weightDecay);
    obj->setProperty ("icaGradientClipping", gradientClipping);
    obj->setProperty ("icaGradientClipValue", gradientClipValue);
    obj->setProperty ("icaMaxIterations", maxIterations);
    obj->setProperty ("icaTolerance", tolerance);
    obj->setProperty ("icaPatience", patience);
    obj->setProperty ("icaNesterovMomentum", nesterovMomentum);
    obj->setProperty ("icaInitialization", initialization);
    obj->setProperty ("icaRandomSeedAuto", randomSeedAuto);
    obj->setProperty ("icaRandomSeed", randomSeed);
    obj->setProperty ("icaNRestartsAuto", nRestartsAuto);
    obj->setProperty ("icaNRestarts", nRestarts);
    obj->setProperty ("icaInitAmplitudeScaleAuto", initAmplitudeScaleAuto);
    obj->setProperty ("icaInitAmplitudeScale", initAmplitudeScale);
    obj->setProperty ("icaStabilityPrecisionFloat32", stabilityPrecisionFloat32);
    obj->setProperty ("icaStabilityDevice", stabilityDevice);
    obj->setProperty ("icaStabilityWReg", stabilityWReg);
    obj->setProperty ("icaStabilityCondMonitor", stabilityCondMonitor);
    obj->setProperty ("icaStabilityCondThreshold", stabilityCondThreshold);
    obj->setProperty ("icaStabilityOrtho", stabilityOrthogonalization);
    obj->setProperty ("icaStabilitySymmetricDecorr", stabilitySymmetricDecorrelation);
    obj->setProperty ("icaStabilitySignFlip", stabilitySignFlip);
    obj->setProperty ("icaStabilitySort", stabilitySort);
    obj->setProperty ("icaRejectionStrategyIndex", rejectionStrategyIndex);
    obj->setProperty ("icaRejectionComponentsAuto", rejectionComponentsAuto);
    obj->setProperty ("icaRejectionManualIndices", rejectionManualIndices);
    obj->setProperty ("icaRejectionSoftAlpha", rejectionSoftAlpha);
    obj->setProperty ("icaRejectionBandFmin", rejectionBandFmin);
    obj->setProperty ("icaRejectionBandFmax", rejectionBandFmax);
    obj->setProperty ("icaRejectionRerefIndex", rejectionRerefIndex);
    obj->setProperty ("icaRejectionInterpIndex", rejectionInterpIndex);
    obj->setProperty ("icaRejectionWaveletOn", rejectionWaveletOn);
    obj->setProperty ("icaRejectionWaveletLevel", rejectionWaveletLevel);
    obj->setProperty ("icaRejectionBaselineOn", rejectionBaselineOn);
    obj->setProperty ("icaRejectionPostHighpassHz", rejectionPostHighpassHz);
    obj->setProperty ("builderOutputMode", outputMode);
    return juce::JSON::toString (juce::var (obj), false);
}
