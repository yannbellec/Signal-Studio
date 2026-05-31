#include "BuilderEpochsImageRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace BuilderEpochsImageRenderer
{
namespace
{
juce::Colour divergingRedBlue (float tNorm)
{
    tNorm = juce::jlimit (-1.0f, 1.0f, tNorm);
    if (tNorm < 0.0f)
    {
        const float u = tNorm + 1.0f;
        return juce::Colour::fromFloatRGBA (u * 0.55f + 0.45f * u, u * 0.55f + 0.45f * u, 1.0f, 1.0f);
    }
    const float u = tNorm;
    return juce::Colour::fromFloatRGBA (1.0f, (1.0f - u) * 0.55f + 0.45f * (1.0f - u), (1.0f - u) * 0.55f + 0.45f * (1.0f - u), 1.0f);
}

juce::Colour jetColour (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    const float r = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 3.0f));
    const float g = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 2.0f));
    const float b = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 1.0f));
    return juce::Colour::fromFloatRGBA (r, g, b, 1.0f);
}

bool extractEpochsFromMarkers (const std::vector<Recording::Channel>& channels,
                               double sampleRate,
                               const std::vector<Recording::Marker>& markers,
                               const RenderOptions& options,
                               std::vector<std::vector<float>>& trialsOut,
                               std::vector<float>& timeMsOut)
{
    trialsOut.clear();
    timeMsOut.clear();
    if (sampleRate <= 0.0 || channels.empty() || markers.empty())
        return false;

    int nSamples = 0;
    for (const auto& ch : channels)
    {
        if (ch.excluded)
            continue;
        const auto& src = ! ch.samples.empty() ? ch.samples : ch.originalSamples;
        nSamples = juce::jmax (nSamples, (int) src.size());
    }
    if (nSamples < 8)
        return false;

    const int preSamp = (int) std::lround ((options.tPreMs / 1000.0) * sampleRate);
    const int postSamp = (int) std::lround ((options.tPostMs / 1000.0) * sampleRate);
    const int base0 = (int) std::lround ((options.baselineStartMs / 1000.0) * sampleRate);
    const int base1 = (int) std::lround ((options.baselineEndMs / 1000.0) * sampleRate);
    const int epochLen = postSamp - preSamp + 1;
    if (epochLen < 4 || postSamp <= preSamp)
        return false;

    std::vector<int> usableCh;
    for (int c = 0; c < (int) channels.size(); ++c)
    {
        if (channels[(size_t) c].excluded)
            continue;
        const auto& src = ! channels[(size_t) c].samples.empty() ? channels[(size_t) c].samples
                                                                 : channels[(size_t) c].originalSamples;
        if ((int) src.size() >= epochLen)
            usableCh.push_back (c);
    }
    if (usableCh.empty())
        return false;

    timeMsOut.resize ((size_t) epochLen);
    for (int i = 0; i < epochLen; ++i)
        timeMsOut[(size_t) i] = options.tPreMs + (float) i * (float) (1000.0 / sampleRate);

    for (const auto& mk : markers)
    {
        const int t0 = (int) std::lround (mk.time * sampleRate);
        const int start = t0 + preSamp;
        const int end = t0 + postSamp;
        if (start < 0 || end >= nSamples)
            continue;

        std::vector<float> trial ((size_t) epochLen, 0.0f);
        int chCount = 0;

        for (int ci : usableCh)
        {
            if (! options.allChannels && ci != options.channelIndex)
                continue;

            const auto& src = ! channels[(size_t) ci].samples.empty() ? channels[(size_t) ci].samples
                                                                        : channels[(size_t) ci].originalSamples;
            if (end >= (int) src.size())
                continue;

            double baseMean = 0.0;
            if (options.applyBaseline)
            {
                const int bLo = juce::jlimit (start, end, t0 + juce::jmin (base0, base1));
                const int bHi = juce::jlimit (start, end, t0 + juce::jmax (base0, base1));
                if (bHi > bLo)
                {
                    for (int t = bLo; t <= bHi; ++t)
                        baseMean += src[(size_t) t];
                    baseMean /= (double) (bHi - bLo + 1);
                }
            }

            for (int i = 0; i < epochLen; ++i)
                trial[(size_t) i] += (float) ((double) src[(size_t) (start + i)] - baseMean);
            ++chCount;
        }

        if (chCount <= 0)
            continue;

        const float inv = 1.0f / (float) chCount;
        for (float& v : trial)
            v *= inv;
        trialsOut.push_back (std::move (trial));
    }

    return (int) trialsOut.size() >= options.minTrials;
}

void sortTrialsByPeak (std::vector<std::vector<float>>& trials, int sortMode)
{
    if (sortMode == 0 || trials.size() < 2)
        return;

    std::vector<size_t> order (trials.size());
    for (size_t i = 0; i < order.size(); ++i)
        order[i] = i;

    std::sort (order.begin(), order.end(), [&] (size_t a, size_t b) {
        float pa = 0.0f, pb = 0.0f;
        for (float v : trials[a])
            pa = juce::jmax (pa, std::abs (v));
        for (float v : trials[b])
            pb = juce::jmax (pb, std::abs (v));
        return pa > pb;
    });

    std::vector<std::vector<float>> sorted;
    sorted.reserve (trials.size());
    for (size_t idx : order)
        sorted.push_back (std::move (trials[idx]));
    trials = std::move (sorted);
}

void appendMeanRow (std::vector<std::vector<float>>& trials)
{
    if (trials.empty())
        return;
    const size_t len = trials[0].size();
    std::vector<float> mean (len, 0.0f);
    for (const auto& tr : trials)
        for (size_t i = 0; i < len && i < tr.size(); ++i)
            mean[i] += tr[i];
    const float inv = 1.0f / (float) trials.size();
    for (float& v : mean)
        v *= inv;
    trials.push_back (std::move (mean));
}
} // namespace

bool renderEpochsImage (const std::vector<Recording::Channel>& channels,
                       const double sampleRate,
                       const std::vector<Recording::Marker>& markers,
                       const RenderOptions& options,
                       const int widthPx,
                       const int heightPx,
                       juce::Image& outImage)
{
    std::vector<std::vector<float>> trials;
    std::vector<float> timeMs;
    if (! extractEpochsFromMarkers (channels, sampleRate, markers, options, trials, timeMs))
        return false;

    sortTrialsByPeak (trials, options.sortTrialsIndex);
    if (options.showMeanRow)
        appendMeanRow (trials);

    const int nTrials = (int) trials.size();
    const int nTime = (int) timeMs.size();
    if (nTrials < 1 || nTime < 2)
        return false;

    float absMax = 1.0e-12f;
    for (const auto& tr : trials)
        for (float v : tr)
            if (options.symmetricScale)
                absMax = juce::jmax (absMax, std::abs (v));

    if (! options.symmetricScale)
    {
        float gMin = std::numeric_limits<float>::max();
        float gMax = std::numeric_limits<float>::lowest();
        for (const auto& tr : trials)
            for (float v : tr)
            {
                gMin = juce::jmin (gMin, v);
                gMax = juce::jmax (gMax, v);
            }
        if (gMax <= gMin)
            gMax = gMin + 1.0f;
        absMax = juce::jmax (std::abs (gMin), std::abs (gMax));
    }

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (96, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround (40.0f * ls);
    const int marginR = (int) std::lround (10.0f * ls);
    const int marginT = (int) std::lround (12.0f * ls);
    const int marginB = (int) std::lround (22.0f * ls);
    const int plotW = imgW - marginL - marginR;
    const int plotH = imgH - marginT - marginB;

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Image::BitmapData bmp (outImage, juce::Image::BitmapData::writeOnly);

    const float tMin = timeMs.front();
    const float tMax = timeMs.back();

    for (int py = 0; py < plotH; ++py)
    {
        const int trialIdx = juce::jlimit (0, nTrials - 1, (nTrials - 1) - py * nTrials / plotH);
        const auto& row = trials[(size_t) trialIdx];

        for (int px = 0; px < plotW; ++px)
        {
            const int ti = juce::jlimit (0, nTime - 1, px * nTime / plotW);
            const float v = row[(size_t) ti];
            float norm = v / absMax;
            if (! options.symmetricScale)
                norm = (v + absMax) / (2.0f * absMax);

            juce::Colour c;
            if (options.colormapIndex == 1)
                c = jetColour ((norm + 1.0f) * 0.5f);
            else
                c = divergingRedBlue (options.symmetricScale ? norm : (norm * 2.0f - 1.0f));

            bmp.setPixelColour (marginL + px, marginT + py, c);
        }
    }

    juce::Graphics g (outImage);
    const auto plotArea = juce::Rectangle<float> ((float) marginL, (float) marginT, (float) plotW, (float) plotH);

    const float x0 = plotArea.getX() + (0.0f - tMin) / (tMax - tMin) * plotArea.getWidth();
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.drawVerticalLine ((int) std::lround (x0), plotArea.getY(), plotArea.getBottom());

    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText (juce::String ((int) std::lround (tMin)) + " ms",
                (int) plotArea.getX() - 4, (int) plotArea.getBottom() + 4, 36, 12,
                juce::Justification::centred);
    g.drawText (juce::String ((int) std::lround (tMax)) + " ms",
                (int) plotArea.getRight() - 36, (int) plotArea.getBottom() + 4, 40, 12,
                juce::Justification::centred);

    g.drawText ("Epoch",
                2, (int) plotArea.getY() + 2, marginL - 6, 10, juce::Justification::centredRight);
    g.drawText (juce::String (options.showMeanRow ? nTrials - 1 : nTrials),
                2, (int) plotArea.getBottom() - 12, marginL - 6, 10, juce::Justification::centredRight);
    g.drawText ("1", 2, (int) plotArea.getY() + (int) plotArea.getHeight() / 2 - 5, marginL - 6, 10,
                juce::Justification::centredRight);

    juce::String cap = "Epochs image";
    if (options.showMeanRow)
        cap += " (n=" + juce::String (nTrials - 1) + "+avg)";
    else
        cap += " (n=" + juce::String (nTrials) + ")";
    g.drawText (cap, (int) plotArea.getX(), 2, plotW, 10, juce::Justification::centredRight);

    return true;
}
} // namespace BuilderEpochsImageRenderer
