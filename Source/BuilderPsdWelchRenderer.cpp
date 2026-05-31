#include "BuilderPsdWelchRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderStrings.h"
#include <cmath>
#include <limits>

namespace BuilderPsdWelchRenderer
{
namespace
{
bool loadPngIntoImage (const juce::File& png, juce::Image& out, int targetW, int targetH)
{
    if (! png.existsAsFile())
        return false;
    const auto src = juce::ImageFileFormat::loadFrom (png);
    if (! src.isValid())
        return false;
    out = src.rescaled (juce::jmax (160, targetW), juce::jmax (96, targetH));
    return out.isValid();
}

const std::vector<float>& pickSpectrum (const BuilderPsdWelchMonitorData& data,
                                        const RenderOptions& options)
{
    static const std::vector<float> empty;
    if (! data.valid || data.freqsHz.empty())
        return empty;

    if (! options.allChannels)
    {
        const int idx = juce::jlimit (0, juce::jmax (0, (int) data.powerUv2Hz.size() - 1),
                                    options.channelIndex);
        if (options.scaleDb && idx < (int) data.powerDb.size() && ! data.powerDb[(size_t) idx].empty())
            return data.powerDb[(size_t) idx];
        if (idx < (int) data.powerUv2Hz.size() && ! data.powerUv2Hz[(size_t) idx].empty())
            return data.powerUv2Hz[(size_t) idx];
    }

    if (options.scaleDb)
    {
        if (! data.grandAvgDb.empty())
            return data.grandAvgDb;
    }
    else if (! data.grandAvgUv2Hz.empty())
        return data.grandAvgUv2Hz;

    if (! data.powerUv2Hz.empty() && ! data.powerUv2Hz[0].empty())
        return data.powerUv2Hz[0];
    return empty;
}
} // namespace

bool renderPsdWelchPlot (const BuilderPsdWelchMonitorData& data,
                         const juce::File& cachedPng,
                         const RenderOptions& options,
                         const int widthPx,
                         const int heightPx,
                         juce::Image& outImage)
{
    if (options.preferCachedPng && loadPngIntoImage (cachedPng, outImage, widthPx, heightPx))
        return true;

    const auto& spectrum = pickSpectrum (data, options);
    if (spectrum.empty() || data.freqsHz.size() != spectrum.size())
        return false;

    const float fMax = juce::jmax (1.0f, options.fMaxHz > 0.0f ? options.fMaxHz : data.fmaxHz);
    int lastBin = 0;
    for (int k = 0; k < (int) data.freqsHz.size(); ++k)
    {
        if (data.freqsHz[(size_t) k] <= fMax)
            lastBin = k;
        else
            break;
    }
    if (lastBin < 1)
        return false;

    std::vector<float> plotY ((size_t) (lastBin + 1));
    float yMin = std::numeric_limits<float>::max();
    float yMax = std::numeric_limits<float>::lowest();

    for (int k = 0; k <= lastBin; ++k)
    {
        const float y = spectrum[(size_t) k];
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
        const float fx = data.freqsHz[(size_t) k] / fMax;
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

    if (data.nEpochs > 0)
    {
        juce::String subtitle = data.condition + " n=" + juce::String (data.nEpochs);
        g.drawText (subtitle, plotArea.getX(), 2, plotArea.getWidth(), 12, juce::Justification::centredLeft);
    }

    return true;
}
} // namespace BuilderPsdWelchRenderer
