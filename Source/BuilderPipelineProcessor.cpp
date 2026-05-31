#include "BuilderPipelineProcessor.h"
#include "Tools/SignalProcessor.h"
#include <cmath>

namespace BuilderPipelineProcessor
{
Output process (const Input& in)
{
    Output out;
    const auto& originalChannels = in.originalChannels;
    const auto& tools = in.tools;
    const double sampleRate = in.sampleRate;

    if (originalChannels.empty() || tools.empty())
        return out;

    const int numChannels = (int) originalChannels.size();
    std::vector<Recording::Channel> processedChannels = originalChannels;

    SignalProcessor::MultichannelContext mcCtx;
    mcCtx.markers = in.markers.empty() ? nullptr : &in.markers;
    mcCtx.totalDurationSec = in.totalDurationSec;

    for (int k = 0; k < (int) tools.size(); ++k)
    {
        std::vector<Recording::ToolInstance> subset (tools.begin(), tools.begin() + k + 1);
        auto stageChannels = originalChannels;
        SignalProcessor::processChannelsInPlace (stageChannels, sampleRate, subset, &mcCtx);
        out.stages.push_back (std::move (stageChannels));
    }

    processedChannels = originalChannels;
    SignalProcessor::processChannelsInPlace (processedChannels, sampleRate, tools, &mcCtx);

    std::vector<Recording::BandB2EpochThresholdFlags> bandB2Flags;
    int epochSize = 0;
    int numEpochs = 0;
    if (sampleRate > 0.0)
    {
        const float epochDurationSeconds = 5.0f;
        epochSize = (int) std::round (sampleRate * epochDurationSeconds);

        if (epochSize > 0 && ! processedChannels.empty() && ! processedChannels[0].samples.empty())
        {
            const int totalSamples = (int) processedChannels[0].samples.size();
            numEpochs = totalSamples / epochSize;

            if (numEpochs > 0)
            {
                for (int toolIdx = 0; toolIdx < (int) tools.size(); ++toolIdx)
                {
                    const auto& t = tools[(size_t) toolIdx];
                    if (! t.name.equalsIgnoreCase ("BAND B2"))
                        continue;
                    if (! (t.freqLow > 0.0f && t.freqHigh > t.freqLow))
                        continue;

                    Recording::BandB2EpochThresholdFlags flags;
                    flags.toolIndex = toolIdx;
                    flags.freqLow = t.freqLow;
                    flags.freqHigh = t.freqHigh;
                    flags.thresholdDb = t.thresholdDb;
                    flags.epochDurationSeconds = epochDurationSeconds;
                    flags.epochsAboveThreshold.assign ((size_t) numEpochs, false);

                    for (int e = 0; e < numEpochs; ++e)
                    {
                        const int startSample = e * epochSize;
                        const int endSample = startSample + epochSize;

                        float bandPowerSum = 0.0f;
                        int bandBinsTotal = 0;

                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            if (originalChannels[(size_t) ch].excluded)
                                continue;
                            const auto& samples = originalChannels[(size_t) ch].samples;
                            if (endSample > (int) samples.size())
                                break;

                            std::vector<float> windowSamples (samples.begin() + startSample, samples.begin() + endSample);
                            auto spec = SignalProcessor::calculateFFT (windowSamples, sampleRate, epochSize);
                            if (spec.empty())
                                continue;

                            const int n = (int) spec.size() * 2;
                            for (int bin = 0; bin < (int) spec.size(); ++bin)
                            {
                                const float f = (float) bin * (float) sampleRate / (float) n;
                                if (f >= flags.freqLow && f <= flags.freqHigh)
                                {
                                    bandPowerSum += spec[(size_t) bin];
                                    ++bandBinsTotal;
                                }
                            }
                        }

                        if (bandBinsTotal > 0)
                        {
                            const float avgBandPower = bandPowerSum / (float) bandBinsTotal;
                            if (avgBandPower > flags.thresholdDb)
                                flags.epochsAboveThreshold[(size_t) e] = true;
                        }
                    }

                    bandB2Flags.push_back (std::move (flags));
                }
            }

            if ((in.bandB2Mode == Recording::BandB2ThresholdMode::Reject
                 || in.bandB2Mode == Recording::BandB2ThresholdMode::Interpolate)
                && ! bandB2Flags.empty() && epochSize > 0 && numEpochs > 0)
            {
                std::vector<bool> epochAnyAbove ((size_t) numEpochs, false);
                for (const auto& f : bandB2Flags)
                    for (int e = 0; e < numEpochs; ++e)
                        if (f.epochsAboveThreshold[(size_t) e])
                            epochAnyAbove[(size_t) e] = true;

                if (in.bandB2Mode == Recording::BandB2ThresholdMode::Reject)
                {
                    std::vector<Recording::ToolInstance> toolsWithoutB2;
                    for (const auto& t : tools)
                        if (! t.name.equalsIgnoreCase ("BAND B2"))
                            toolsWithoutB2.push_back (t);
                    std::vector<Recording::Channel> processedWithoutB2 = originalChannels;
                    for (int i = 0; i < numChannels; ++i)
                        processedWithoutB2[(size_t) i].samples = SignalProcessor::processChannel (
                            originalChannels[(size_t) i].samples, sampleRate, toolsWithoutB2);

                    for (int e = 0; e < numEpochs; ++e)
                    {
                        if (! epochAnyAbove[(size_t) e])
                            continue;
                        const int start = e * epochSize;
                        const int end = start + epochSize;
                        for (int ch = 0; ch < numChannels; ++ch)
                        {
                            const auto& src = processedWithoutB2[(size_t) ch].samples;
                            auto& dst = processedChannels[(size_t) ch].samples;
                            for (int j = start; j < end && j < (int) src.size() && j < (int) dst.size(); ++j)
                                dst[(size_t) j] = src[(size_t) j];
                        }
                    }
                }
                else if (in.bandB2Mode == Recording::BandB2ThresholdMode::Interpolate)
                {
                    for (int ch = 0; ch < numChannels; ++ch)
                    {
                        auto& smp = processedChannels[(size_t) ch].samples;
                        const int totalSamples = (int) smp.size();
                        for (int e = 0; e < numEpochs; ++e)
                        {
                            if (! epochAnyAbove[(size_t) e])
                                continue;
                            const int start = e * epochSize;
                            const int end = std::min (start + epochSize, totalSamples);
                            if (start >= end)
                                continue;

                            int prevValid = -1;
                            for (int e0 = e - 1; e0 >= 0; --e0)
                                if (! epochAnyAbove[(size_t) e0])
                                {
                                    prevValid = e0;
                                    break;
                                }
                            int nextValid = -1;
                            for (int e1 = e + 1; e1 < numEpochs; ++e1)
                                if (! epochAnyAbove[(size_t) e1])
                                {
                                    nextValid = e1;
                                    break;
                                }

                            const int prevEnd = (prevValid >= 0) ? (prevValid + 1) * epochSize : start;
                            const int nextStart = (nextValid >= 0) ? nextValid * epochSize : end;
                            const int prevSampleIdx = prevEnd - 1;
                            const int nextSampleIdx = nextStart;

                            if (prevValid >= 0 && nextValid >= 0 && prevSampleIdx >= 0 && nextSampleIdx < totalSamples)
                            {
                                const float vPrev = smp[(size_t) prevSampleIdx];
                                const float vNext = smp[(size_t) nextSampleIdx];
                                for (int s = start; s < end; ++s)
                                {
                                    const float t = (end - start) > 1 ? (float) (s - start) / (float) (end - start - 1) : 0.0f;
                                    smp[(size_t) s] = (1.0f - t) * vPrev + t * vNext;
                                }
                            }
                            else if (nextValid >= 0 && nextSampleIdx < totalSamples)
                            {
                                const float v = smp[(size_t) nextSampleIdx];
                                for (int s = start; s < end; ++s)
                                    smp[(size_t) s] = v;
                            }
                            else if (prevValid >= 0 && prevSampleIdx >= 0)
                            {
                                const float v = smp[(size_t) prevSampleIdx];
                                for (int s = start; s < end; ++s)
                                    smp[(size_t) s] = v;
                            }
                        }
                    }
                }
            }
        }
    }

    const int fftSize = 4096;
    std::vector<float> avgFilteredSpectrum;
    const int refIdx = in.psdReferenceChannelIndex;
    if (refIdx >= 0 && refIdx < (int) processedChannels.size())
    {
        avgFilteredSpectrum = SignalProcessor::calculateFFT (
            processedChannels[(size_t) refIdx].samples, sampleRate, fftSize);
    }
    else
    {
        for (int i = 0; i < numChannels; ++i)
        {
            auto spec = SignalProcessor::calculateFFT (processedChannels[(size_t) i].samples, sampleRate, fftSize);
            if (i == 0)
                avgFilteredSpectrum = spec;
            else
            {
                for (size_t f = 0; f < spec.size() && f < avgFilteredSpectrum.size(); ++f)
                    avgFilteredSpectrum[f] += spec[f];
            }
        }
        if (numChannels > 1 && ! avgFilteredSpectrum.empty())
        {
            for (auto& s : avgFilteredSpectrum)
                s /= (float) numChannels;
        }
    }

    out.outputChannels = std::move (processedChannels);
    out.fftDataDb = std::move (avgFilteredSpectrum);
    out.bandB2EpochFlags = std::move (bandB2Flags);
    return out;
}
} // namespace BuilderPipelineProcessor
