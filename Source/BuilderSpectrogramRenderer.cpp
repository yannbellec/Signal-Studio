#include "BuilderSpectrogramRenderer.h"
#include "Tools/SignalProcessor.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace BuilderSpectrogramRenderer
{
namespace
{
juce::Colour jetColour (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    const float r = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 3.0f));
    const float g = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 2.0f));
    const float b = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 1.0f));
    return juce::Colour::fromFloatRGBA (r, g, b, 1.0f);
}
} // namespace

bool renderErspSpectrogram (const std::vector<Recording::Channel>& channels,
                            double /*sampleRate*/,
                            const int widthPx,
                            const int heightPx,
                            juce::Image& outImage)
{
    constexpr int fftSize = 256;
    constexpr int hop = 128;
    const int nFreq = fftSize / 2;

    size_t minLen = std::numeric_limits<size_t>::max();
    int usableChannels = 0;
    for (const auto& ch : channels)
    {
        if (ch.excluded)
            continue;
        const auto& src = ! ch.samples.empty() ? ch.samples : ch.originalSamples;
        if (src.size() < (size_t) fftSize)
            continue;
        minLen = std::min (minLen, src.size());
        ++usableChannels;
    }

    if (usableChannels == 0 || minLen == std::numeric_limits<size_t>::max())
        return false;

    const int nFrames = (int) ((minLen - (size_t) fftSize) / (size_t) hop) + 1;
    if (nFrames < 2)
        return false;

    std::vector<std::vector<float>> grid ((size_t) nFrames, std::vector<float> ((size_t) nFreq, 0.0f));
    float gMin = std::numeric_limits<float>::max();
    float gMax = std::numeric_limits<float>::lowest();

    for (int fi = 0; fi < nFrames; ++fi)
    {
        const int start = fi * hop;
        std::vector<float> avgPower ((size_t) nFreq, 0.0f);
        int chUsed = 0;

        for (const auto& ch : channels)
        {
            if (ch.excluded)
                continue;
            const auto& src = ! ch.samples.empty() ? ch.samples : ch.originalSamples;
            if (src.size() < (size_t) start + (size_t) fftSize)
                continue;

            std::vector<float> window ((size_t) fftSize);
            for (int i = 0; i < fftSize; ++i)
                window[(size_t) i] = src[(size_t) (start + i)];

            const auto spec = SignalProcessor::calculateFFTComplex (window, fftSize);
            if ((int) spec.size() < nFreq)
                continue;

            for (int k = 0; k < nFreq; ++k)
            {
                const float mag2 = std::norm (spec[(size_t) k]);
                avgPower[(size_t) k] += mag2;
            }
            ++chUsed;
        }

        if (chUsed == 0)
            continue;

        for (int k = 0; k < nFreq; ++k)
        {
            const float db = 10.0f * std::log10 (avgPower[(size_t) k] / (float) chUsed + 1.0e-12f);
            grid[(size_t) fi][(size_t) k] = db;
            gMin = std::min (gMin, db);
            gMax = std::max (gMax, db);
        }
    }

    if (gMax <= gMin)
        gMax = gMin + 1.0f;

    const int imgW = juce::jmax (128, widthPx);
    const int imgH = juce::jmax (64, heightPx);
    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Image::BitmapData bmp (outImage, juce::Image::BitmapData::writeOnly);

    for (int tx = 0; tx < imgW; ++tx)
    {
        const int fi = juce::jlimit (0, nFrames - 1, tx * nFrames / imgW);
        for (int fy = 0; fy < imgH; ++fy)
        {
            const int k = juce::jlimit (0, nFreq - 1, (imgH - 1 - fy) * nFreq / imgH);
            const float t = (grid[(size_t) fi][(size_t) k] - gMin) / (gMax - gMin);
            bmp.setPixelColour (tx, fy, jetColour (t));
        }
    }

    return true;
}
} // namespace BuilderSpectrogramRenderer
