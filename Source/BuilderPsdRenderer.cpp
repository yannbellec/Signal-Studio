#include "BuilderPsdRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderStrings.h"
#include "Tools/SignalProcessor.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace BuilderPsdRenderer
{
namespace
{
float windowSample (int type, int i, int n)
{
    const float x = (n > 1) ? (float) i / (float) (n - 1) : 0.0f;
    switch (type)
    {
        case 1:
            return 0.54f - 0.46f * std::cos (2.0f * juce::MathConstants<float>::pi * x);
        case 2:
            return 0.42f - 0.5f * std::cos (2.0f * juce::MathConstants<float>::pi * x)
                   + 0.08f * std::cos (4.0f * juce::MathConstants<float>::pi * x);
        default:
            return 0.5f * (1.0f - std::cos (2.0f * juce::MathConstants<float>::pi * x));
    }
}

bool computeWelchPsd (const std::vector<Recording::Channel>& channels,
                      double sampleRate,
                      const RenderOptions& options,
                      std::vector<float>& freqsOut,
                      std::vector<float>& psdLinearOut)
{
    if (sampleRate <= 0.0 || channels.empty())
        return false;

    const int nfft = juce::jlimit (128, 4096, options.fftSize);
    const int hop = juce::jmax (1, (int) std::lround ((double) nfft * (1.0 - (double) options.overlapPercent / 100.0)));
    const int nBins = nfft / 2;
    if (nBins < 2)
        return false;

    std::vector<float> window ((size_t) nfft);
    double sumW2 = 0.0;
    for (int i = 0; i < nfft; ++i)
    {
        window[(size_t) i] = windowSample (options.windowType, i, nfft);
        sumW2 += (double) window[(size_t) i] * (double) window[(size_t) i];
    }
    if (sumW2 <= 0.0)
        return false;

    const double scale = 1.0 / (sampleRate * sumW2);

    std::vector<std::vector<float>> perChannelPsd;
    perChannelPsd.reserve (channels.size());

    for (size_t ci = 0; ci < channels.size(); ++ci)
    {
        if (! options.allChannels && (int) ci != options.channelIndex)
            continue;

        const auto& ch = channels[ci];
        if (ch.excluded)
            continue;

        const auto& src = ! ch.samples.empty() ? ch.samples : ch.originalSamples;
        if (src.size() < (size_t) nfft)
            continue;

        std::vector<float> accum ((size_t) nBins, 0.0f);
        int segCount = 0;

        for (size_t start = 0; start + (size_t) nfft <= src.size(); start += (size_t) hop)
        {
            std::vector<float> seg ((size_t) nfft);
            for (int i = 0; i < nfft; ++i)
                seg[(size_t) i] = src[start + (size_t) i] * window[(size_t) i];

            const auto spec = SignalProcessor::calculateFFTComplex (seg, nfft);
            if ((int) spec.size() < nBins)
                continue;

            for (int k = 0; k < nBins; ++k)
            {
                const double p = (double) std::norm (spec[(size_t) k]) * scale;
                accum[(size_t) k] += (float) p;
            }
            ++segCount;
        }

        if (segCount <= 0)
            continue;

        for (int k = 0; k < nBins; ++k)
            accum[(size_t) k] /= (float) segCount;

        perChannelPsd.push_back (std::move (accum));
    }

    if (perChannelPsd.empty())
        return false;

    std::vector<float> merged ((size_t) nBins, 0.0f);
    if (options.aggregateMedian && perChannelPsd.size() > 1)
    {
        for (int k = 0; k < nBins; ++k)
        {
            std::vector<float> vals;
            vals.reserve (perChannelPsd.size());
            for (const auto& chPsd : perChannelPsd)
                vals.push_back (chPsd[(size_t) k]);
            std::sort (vals.begin(), vals.end());
            merged[(size_t) k] = vals[vals.size() / 2];
        }
    }
    else
    {
        for (const auto& chPsd : perChannelPsd)
            for (int k = 0; k < nBins; ++k)
                merged[(size_t) k] += chPsd[(size_t) k];
        const float inv = 1.0f / (float) perChannelPsd.size();
        for (float& v : merged)
            v *= inv;
    }

    freqsOut.resize ((size_t) nBins);
    psdLinearOut = std::move (merged);
    for (int k = 0; k < nBins; ++k)
        freqsOut[(size_t) k] = (float) ((double) k * sampleRate / (double) nfft);

    return true;
}
} // namespace

bool renderPsdPlot (const std::vector<Recording::Channel>& channels,
                    double sampleRate,
                    const RenderOptions& options,
                    const int widthPx,
                    const int heightPx,
                    juce::Image& outImage)
{
    std::vector<float> freqs, psdLinear;
    if (! computeWelchPsd (channels, sampleRate, options, freqs, psdLinear))
        return false;

    const float fMax = juce::jmax (1.0f, options.fMaxHz);
    int lastBin = 1;
    for (int k = 1; k < (int) freqs.size(); ++k)
    {
        if (freqs[(size_t) k] <= fMax)
            lastBin = k;
        else
            break;
    }
    if (lastBin < 2)
        return false;

    std::vector<float> plotY ((size_t) (lastBin + 1));
    float yMin = std::numeric_limits<float>::max();
    float yMax = std::numeric_limits<float>::lowest();

    for (int k = 0; k <= lastBin; ++k)
    {
        float y = psdLinear[(size_t) k];
        if (options.scaleDb)
            y = 10.0f * std::log10 (y + 1.0e-20f);
        plotY[(size_t) k] = y;
        yMin = std::min (yMin, y);
        yMax = std::max (yMax, y);
    }

    if (yMax <= yMin)
        yMax = yMin + 1.0f;

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (96, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround (42.0f * ls);
    const int marginR = (int) std::lround (8.0f * ls);
    const int marginT = (int) std::lround (10.0f * ls);
    const int marginB = (int) std::lround (22.0f * ls);
    const int plotW = imgW - marginL - marginR;
    const int plotH = imgH - marginT - marginB;

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1a1b20));

    const auto plotArea = juce::Rectangle<int> (marginL, marginT, plotW, plotH);

    g.setColour (juce::Colour (0xff2e3038));
    for (int gi = 0; gi <= 4; ++gi)
    {
        const int y = plotArea.getY() + plotArea.getHeight() * gi / 4;
        g.drawHorizontalLine (y, (float) plotArea.getX(), (float) plotArea.getRight());
    }
    for (int gi = 0; gi <= 4; ++gi)
    {
        const int x = plotArea.getX() + plotArea.getWidth() * gi / 4;
        g.drawVerticalLine (x, (float) plotArea.getY(), (float) plotArea.getBottom());
    }

    if (options.showLineNoiseMarkers)
    {
        g.setColour (juce::Colour (0xffff6b6b).withAlpha (0.55f));
        for (float markerHz : { 50.0f, 60.0f })
        {
            if (markerHz > fMax)
                continue;
            const float t = markerHz / fMax;
            const int x = plotArea.getX() + (int) std::lround (t * (float) plotArea.getWidth());
            g.drawVerticalLine (x, (float) plotArea.getY(), (float) plotArea.getBottom());
        }
    }

    juce::Path curve;
    for (int k = 0; k <= lastBin; ++k)
    {
        const float fx = freqs[(size_t) k] / fMax;
        const float fy = (plotY[(size_t) k] - yMin) / (yMax - yMin);
        const float x = (float) plotArea.getX() + fx * (float) plotArea.getWidth();
        const float y = (float) plotArea.getBottom() - fy * (float) plotArea.getHeight();
        if (k == 0)
            curve.startNewSubPath (x, y);
        else
            curve.lineTo (x, y);
    }

    g.setColour (juce::Colour (0xff5eb8ff));
    g.strokePath (curve, juce::PathStrokeType (1.6f * ls));

    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText ("0", plotArea.getX() - 36, plotArea.getBottom() - 6, 32, 12, juce::Justification::centredRight);
    g.drawText (juce::String ((int) std::lround (fMax)),
                plotArea.getRight() - 12, plotArea.getBottom() - 6, 28, 12, juce::Justification::centredLeft);
    g.drawText ("Hz", plotArea.getRight() - 8, plotArea.getBottom() + 6, 24, 12, juce::Justification::centred);

    const juce::String yUnit = options.scaleDb ? "dB" : BuilderStrings::psdPowerUnitLinear();
    g.drawText (yUnit, 2, plotArea.getY() - 2, marginL - 6, 12, juce::Justification::centredRight);

    return true;
}
} // namespace BuilderPsdRenderer
