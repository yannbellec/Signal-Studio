#include "Builder/BuilderIcaApply.h"
#include "Tools/FastIca.h"
#include <limits>

namespace BuilderIcaApply
{
bool applyToChannels (std::vector<Recording::Channel>& channels,
                    double sampleRate,
                    const BuilderIcaParams& params,
                    juce::String& errorMessage,
                    juce::String* optionalWarning)
{
    if (! params.active)
        return true;

    if (channels.size() < 2)
    {
        errorMessage = "ICA needs at least 2 channels";
        return false;
    }

    Recording rec;
    rec.sampleRate = sampleRate > 0.0 ? sampleRate : 250.0;
    rec.channels = channels;
  int minLen = std::numeric_limits<int>::max();
    for (const auto& ch : channels)
        if (! ch.samples.empty())
            minLen = juce::jmin (minLen, (int) ch.samples.size());
    if (minLen == std::numeric_limits<int>::max() || minLen < 16)
    {
        errorMessage = "Insufficient samples for ICA";
        return false;
    }
    rec.totalSamples = minLen;
    rec.totalDuration = rec.sampleRate > 0.0 ? (double) minLen / rec.sampleRate : 0.0;

    const bool ok = FastIca::runOnRecording (
        rec,
        errorMessage,
        optionalWarning,
        params.algorithmKey,
        params.fasticaDeflation,
        params.fasticaExtendedSubgaussian,
        params.contrastFun,
        params.nonlinearity,
        params.logcoshBeta,
        params.annealEnabled,
        params.annealSchedule,
        params.batchMode,
        params.batchSize,
        params.nWorkers,
        params.optimizer,
        params.learningRate,
        params.adaptiveLr,
        params.lrSchedule,
        params.momentum,
        params.adamEpsilon,
        params.weightDecay,
        params.gradientClipping,
        params.gradientClipValue,
        params.maxIterations,
        params.tolerance,
        params.patience,
        params.nesterovMomentum,
        params.initialization,
        params.randomSeedAuto,
        params.randomSeed,
        params.nRestartsAuto,
        params.nRestarts,
        params.initAmplitudeScaleAuto,
        params.initAmplitudeScale,
        params.stabilityPrecisionFloat32,
        params.stabilityDevice,
        params.stabilityWReg,
        params.stabilityCondMonitor,
        params.stabilityCondThreshold,
        params.stabilityOrthogonalization,
        params.stabilitySymmetricDecorrelation,
        params.stabilitySignFlip,
        params.stabilitySort,
        params.rejectionStrategyIndex,
        params.rejectionComponentsAuto,
        params.rejectionManualIndices,
        params.rejectionSoftAlpha,
        params.rejectionBandFmin,
        params.rejectionBandFmax,
        params.rejectionRerefIndex,
        params.rejectionInterpIndex,
        params.rejectionWaveletOn,
        params.rejectionWaveletLevel,
        params.rejectionBaselineOn,
        params.rejectionPostHighpassHz);

    if (! ok)
        return false;

    if (params.outputMode == 0 && rec.icaDecompositionValid && rec.icaTimeCourses.size() >= 2)
    {
        std::vector<Recording::Channel> out;
        out.reserve (rec.icaTimeCourses.size());
        for (size_t k = 0; k < rec.icaTimeCourses.size(); ++k)
        {
            Recording::Channel ch;
            ch.name = "IC " + juce::String ((int) k + 1);
            ch.samples = rec.icaTimeCourses[k];
            ch.excluded = false;
            out.push_back (std::move (ch));
        }
        channels = std::move (out);
    }
    else
        channels = std::move (rec.channels);

    return true;
}
} // namespace BuilderIcaApply
