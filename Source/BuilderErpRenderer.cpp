#include "BuilderErpRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderStrings.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace BuilderErpRenderer
{
namespace
{
bool markerMatchesTag (const juce::String& markerText, const juce::String& tag)
{
    if (tag.isEmpty())
        return true;
    const auto m = markerText.trim().toLowerCase();
    const auto t = tag.trim().toLowerCase();
    return m == t || m.contains (t);
}

struct ErpCurve
{
    std::vector<float> timeMs;
    std::vector<float> mean;
    std::vector<float> sem;
    int nTrials = 0;
};

void smoothMovingAverage (std::vector<float>& y, int halfWin)
{
    if (halfWin <= 0 || y.size() < 3)
        return;

    const auto src = y;
    for (size_t i = 0; i < y.size(); ++i)
    {
        const int i0 = (int) juce::jmax ((size_t) 0, i - (size_t) halfWin);
        const int i1 = (int) juce::jmin (src.size() - 1, i + (size_t) halfWin);
        double sum = 0.0;
        int n = 0;
        for (int j = i0; j <= i1; ++j)
        {
            sum += src[(size_t) j];
            ++n;
        }
        y[i] = (float) (sum / (double) juce::jmax (1, n));
    }
}

bool computeErpForTag (const std::vector<Recording::Channel>& channels,
                       double sampleRate,
                       const std::vector<Recording::Marker>& markers,
                       const RenderOptions& options,
                       const juce::String& tag,
                       ErpCurve& out)
{
    out = {};
    if (sampleRate <= 0.0 || channels.empty() || markers.empty())
        return false;

    const int nSamples = [&] {
        int m = 0;
        for (const auto& ch : channels)
            if (! ch.excluded)
                m = juce::jmax (m, (int) (! ch.samples.empty() ? ch.samples.size() : ch.originalSamples.size()));
        return m;
    }();

    if (nSamples < 8)
        return false;

    const int preSamp = (int) std::lround ((options.tPreMs / 1000.0) * sampleRate);
    const int postSamp = (int) std::lround ((options.tPostMs / 1000.0) * sampleRate);
    const int base0 = (int) std::lround ((options.baselineStartMs / 1000.0) * sampleRate);
    const int base1 = (int) std::lround ((options.baselineEndMs / 1000.0) * sampleRate);
    const int epochLen = postSamp - preSamp + 1;

    if (epochLen < 8 || postSamp <= preSamp)
        return false;

    std::vector<int> usableCh;
    for (int c = 0; c < (int) channels.size(); ++c)
    {
        if (channels[(size_t) c].excluded)
            continue;
        const auto& src = ! channels[(size_t) c].samples.empty() ? channels[(size_t) c].samples
                                                                 : channels[(size_t) c].originalSamples;
        if (src.size() >= (size_t) epochLen)
            usableCh.push_back (c);
    }

    if (usableCh.empty())
        return false;

    std::vector<std::vector<float>> trials;
    trials.reserve (markers.size());

    for (const auto& mk : markers)
    {
        if (! markerMatchesTag (mk.text, tag))
            continue;

        const int t0 = (int) std::lround (mk.time * sampleRate);
        const int start = t0 + preSamp;
        const int end = t0 + postSamp;
        if (start < 0 || end >= nSamples)
            continue;

        const int bLo = juce::jlimit (start, end, t0 + juce::jmin (base0, base1));
        const int bHi = juce::jlimit (start, end, t0 + juce::jmax (base0, base1));
        if (bHi <= bLo)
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
            for (int t = bLo; t <= bHi; ++t)
                baseMean += src[(size_t) t];
            baseMean /= (double) (bHi - bLo + 1);

            for (int i = 0; i < epochLen; ++i)
                trial[(size_t) i] += (float) ((double) src[(size_t) (start + i)] - baseMean);

            ++chCount;
        }

        if (chCount <= 0)
            continue;

        const float inv = 1.0f / (float) chCount;
        for (float& v : trial)
            v *= inv;

        trials.push_back (std::move (trial));
    }

    if ((int) trials.size() < options.minTrials)
        return false;

    out.timeMs.resize ((size_t) epochLen);
    for (int i = 0; i < epochLen; ++i)
        out.timeMs[(size_t) i] = options.tPreMs + (float) i * (float) (1000.0 / sampleRate);

    out.mean.assign ((size_t) epochLen, 0.0f);
    out.sem.assign ((size_t) epochLen, 0.0f);

    for (const auto& tr : trials)
        for (int i = 0; i < epochLen; ++i)
            out.mean[(size_t) i] += tr[(size_t) i];

    const float invN = 1.0f / (float) trials.size();
    for (float& v : out.mean)
        v *= invN;

    if (trials.size() >= 2)
    {
        for (int i = 0; i < epochLen; ++i)
        {
            double var = 0.0;
            for (const auto& tr : trials)
            {
                const double d = (double) tr[(size_t) i] - (double) out.mean[(size_t) i];
                var += d * d;
            }
            var /= (double) juce::jmax (1, (int) trials.size() - 1);
            out.sem[(size_t) i] = (float) (std::sqrt (var) / std::sqrt ((double) trials.size()));
        }
    }

    if (options.smoothMs > 0.0f)
    {
        const int halfWin = juce::jmax (1, (int) std::lround (options.smoothMs * 0.001 * sampleRate * 0.5));
        smoothMovingAverage (out.mean, halfWin);
        if (options.showSemBand)
            smoothMovingAverage (out.sem, halfWin);
    }

    out.nTrials = (int) trials.size();
    return true;
}

void normalizeCurve (ErpCurve& curve)
{
    float peak = 0.0f;
    for (float v : curve.mean)
        peak = juce::jmax (peak, std::abs (v));
    if (peak <= 1.0e-12f)
        return;
    const float inv = 1.0f / peak;
    for (float& v : curve.mean)
        v *= inv;
    for (float& v : curve.sem)
        v *= inv;
}

void drawCurve (juce::Graphics& g,
                const ErpCurve& curve,
                juce::Colour colour,
                float plotX,
                float plotY,
                float plotW,
                float plotH,
                float tMin,
                float tMax,
                float yMin,
                float yMax,
                bool showSem)
{
    if (curve.mean.size() < 2 || curve.timeMs.size() != curve.mean.size())
        return;

    auto mapX = [=] (float tMs) { return plotX + (tMs - tMin) / (tMax - tMin) * plotW; };
    auto mapY = [=] (float y) { return plotY + plotH - (y - yMin) / (yMax - yMin) * plotH; };

    if (showSem && curve.sem.size() == curve.mean.size())
    {
        juce::Path band;
        bool started = false;
        for (size_t i = 0; i < curve.mean.size(); ++i)
        {
            const float x = mapX (curve.timeMs[i]);
            const float yTop = mapY (curve.mean[i] + curve.sem[i]);
            if (! started)
            {
                band.startNewSubPath (x, yTop);
                started = true;
            }
            else
                band.lineTo (x, yTop);
        }
        for (int i = (int) curve.mean.size() - 1; i >= 0; --i)
        {
            const float x = mapX (curve.timeMs[(size_t) i]);
            const float yBot = mapY (curve.mean[(size_t) i] - curve.sem[(size_t) i]);
            band.lineTo (x, yBot);
        }
        band.closeSubPath();
        g.setColour (colour.withAlpha (0.22f));
        g.fillPath (band);
    }

    juce::Path line;
    for (size_t i = 0; i < curve.mean.size(); ++i)
    {
        const float x = mapX (curve.timeMs[i]);
        const float y = mapY (curve.mean[i]);
        if (i == 0)
            line.startNewSubPath (x, y);
        else
            line.lineTo (x, y);
    }
    g.setColour (colour);
    g.strokePath (line, juce::PathStrokeType (2.0f));
}
} // namespace

bool renderErpWaveform (const std::vector<Recording::Channel>& channels,
                      double sampleRate,
                      const std::vector<Recording::Marker>& markers,
                      const RenderOptions& options,
                      const int widthPx,
                      const int heightPx,
                      juce::Image& outImage)
{
    ErpCurve curveA, curveB;
    const bool hasA = computeErpForTag (channels, sampleRate, markers, options, options.eventTagA, curveA);
    bool hasB = false;
    if (options.overlayConditionB && options.eventTagB.trim().isNotEmpty())
        hasB = computeErpForTag (channels, sampleRate, markers, options, options.eventTagB, curveB);

    if (! hasA)
        return false;

    if (options.normalizeAmplitude)
    {
        normalizeCurve (curveA);
        if (hasB)
            normalizeCurve (curveB);
    }

    float tMin = curveA.timeMs.front();
    float tMax = curveA.timeMs.back();
    if (hasB)
    {
        tMin = juce::jmin (tMin, curveB.timeMs.front());
        tMax = juce::jmax (tMax, curveB.timeMs.back());
    }

    float yMin = std::numeric_limits<float>::max();
    float yMax = std::numeric_limits<float>::lowest();
    auto scanY = [&] (const ErpCurve& c, bool withSem) {
        for (size_t i = 0; i < c.mean.size(); ++i)
        {
            float lo = c.mean[i];
            float hi = c.mean[i];
            if (withSem && i < c.sem.size())
            {
                lo -= c.sem[i];
                hi += c.sem[i];
            }
            yMin = juce::jmin (yMin, lo);
            yMax = juce::jmax (yMax, hi);
        }
    };
    scanY (curveA, options.showSemBand);
    if (hasB)
        scanY (curveB, options.showSemBand);

    if (yMax <= yMin)
        yMax = yMin + 1.0f;
    const float yPad = (yMax - yMin) * 0.08f;
    yMin -= yPad;
    yMax += yPad;

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (96, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround (44.0f * ls);
    const int marginR = (int) std::lround (8.0f * ls);
    const int marginT = (int) std::lround (12.0f * ls);
    const int marginB = (int) std::lround (24.0f * ls);
    const int plotW = imgW - marginL - marginR;
    const int plotH = imgH - marginT - marginB;

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1a1b20));

    const auto plotArea = juce::Rectangle<float> ((float) marginL, (float) marginT, (float) plotW, (float) plotH);

    g.setColour (juce::Colour (0xff2e3038));
    for (int gi = 0; gi <= 4; ++gi)
    {
        const float y = plotArea.getY() + plotArea.getHeight() * (float) gi / 4.0f;
        g.drawHorizontalLine ((int) y, plotArea.getX(), plotArea.getRight());
    }

    const float x0 = plotArea.getX() + (0.0f - tMin) / (tMax - tMin) * plotArea.getWidth();
    g.setColour (juce::Colour (0xffffffff).withAlpha (0.35f));
    g.drawVerticalLine ((int) std::lround (x0), plotArea.getY(), plotArea.getBottom());

    const float bx0 = plotArea.getX() + (options.baselineStartMs - tMin) / (tMax - tMin) * plotArea.getWidth();
    const float bx1 = plotArea.getX() + (options.baselineEndMs - tMin) / (tMax - tMin) * plotArea.getWidth();
    g.setColour (juce::Colour (0xff6a6a78).withAlpha (0.25f));
    g.fillRect (juce::Rectangle<float> (bx0, plotArea.getY(), bx1 - bx0, plotArea.getHeight()));

    drawCurve (g, curveA, juce::Colour (0xff5eb8ff), plotArea.getX(), plotArea.getY(),
               plotArea.getWidth(), plotArea.getHeight(), tMin, tMax, yMin, yMax, options.showSemBand);
    if (hasB)
        drawCurve (g, curveB, juce::Colour (0xffe8a04c), plotArea.getX(), plotArea.getY(),
                   plotArea.getWidth(), plotArea.getHeight(), tMin, tMax, yMin, yMax, options.showSemBand);

    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText (juce::String ((int) std::lround (tMin)) + " ms",
                (int) plotArea.getX() - 4, (int) plotArea.getBottom() + 4, 40, 12,
                juce::Justification::centred);
    g.drawText (juce::String ((int) std::lround (tMax)) + " ms",
                (int) plotArea.getRight() - 36, (int) plotArea.getBottom() + 4, 40, 12,
                juce::Justification::centred);
    g.drawText ("0", (int) x0 - 8, (int) plotArea.getBottom() + 4, 16, 12, juce::Justification::centred);

    g.drawText (BuilderStrings::erpAmplitudeUnit(), 4, (int) plotArea.getY(), marginL - 8, 12,
                juce::Justification::centredRight);

    juce::String legend = "n=" + juce::String (curveA.nTrials);
    if (hasB)
        legend += " / " + juce::String (curveB.nTrials);
    g.drawText (legend, (int) plotArea.getX(), 2, plotW, 12, juce::Justification::centredRight);

    return true;
}
} // namespace BuilderErpRenderer
