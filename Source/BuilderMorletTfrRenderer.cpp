#include "BuilderMorletTfrRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace BuilderMorletTfrRenderer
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

juce::Colour viridisColour (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    const float r = juce::jlimit (0.0f, 1.0f, 0.15f + 0.75f * t);
    const float g = juce::jlimit (0.0f, 1.0f, 0.05f + 0.85f * std::sin (t * juce::MathConstants<float>::pi * 0.5f));
    const float b = juce::jlimit (0.0f, 1.0f, 0.25f + 0.55f * (1.0f - t));
    return juce::Colour::fromFloatRGBA (r, g, b, 1.0f);
}

juce::Colour mapColour (int cmap, float t)
{
    if (cmap == 1)
        return jetColour (t);
    if (cmap == 2)
        return juce::Colour (0xff440154).interpolatedWith (juce::Colour (0xfffde725), t);
    return viridisColour (t);
}

bool loadPngIntoImage (const juce::File& png, juce::Image& out, int targetW, int heightPx)
{
    if (! png.existsAsFile())
        return false;
    const auto src = juce::ImageFileFormat::loadFrom (png);
    if (! src.isValid())
        return false;
    out = src.rescaled (juce::jmax (160, targetW), juce::jmax (96, heightPx));
    return out.isValid();
}
} // namespace

bool renderMorletTfrHeatmap (const BuilderMorletTfrMonitorData& data,
                             const juce::File& cachedPng,
                             const RenderOptions& options,
                             const int widthPx,
                             const int heightPx,
                             juce::Image& outImage)
{
    if (options.preferCachedPng && loadPngIntoImage (cachedPng, outImage, widthPx, heightPx))
        return true;

    if (! data.valid || data.powerDb.empty() || data.timesMs.empty() || data.freqsHz.empty())
        return false;

    const int nFreq = (int) data.powerDb.size();
    const int nTime = (int) data.powerDb[0].size();
    if (nTime < 2 || nFreq < 2)
        return false;

    float zMin = std::numeric_limits<float>::max();
    float zMax = std::numeric_limits<float>::lowest();
    for (const auto& row : data.powerDb)
        for (float v : row)
        {
            zMin = std::min (zMin, v);
            zMax = std::max (zMax, v);
        }
    if (zMax <= zMin)
        zMax = zMin + 1.0f;

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (96, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround (36.0f * ls);
    const int marginR = (int) std::lround (8.0f * ls);
    const int marginT = (int) std::lround (10.0f * ls);
    const int marginB = (int) std::lround (22.0f * ls);
    const int plotW = imgW - marginL - marginR;
    const int plotH = imgH - marginT - marginB;

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Image::BitmapData bmp (outImage, juce::Image::BitmapData::writeOnly);

    for (int px = 0; px < plotW; ++px)
    {
        const int ti = juce::jlimit (0, nTime - 1, px * nTime / plotW);
        for (int py = 0; py < plotH; ++py)
        {
            const int fi = juce::jlimit (0, nFreq - 1, (plotH - 1 - py) * nFreq / plotH);
            const float v = data.powerDb[(size_t) fi][(size_t) ti];
            const float t = (v - zMin) / (zMax - zMin);
            bmp.setPixelColour (marginL + px, marginT + py, mapColour (options.colormap, t));
        }
    }

    juce::Graphics g (outImage);
    const auto plotArea = juce::Rectangle<int> (marginL, marginT, plotW, plotH);

    if (options.showTimeZeroLine && data.tminMs <= 0.0f && data.tmaxMs >= 0.0f)
    {
        const float frac = (0.0f - data.tminMs) / juce::jmax (0.001f, data.tmaxMs - data.tminMs);
        const int x0 = plotArea.getX() + (int) std::lround (frac * (float) plotArea.getWidth());
        g.setColour (juce::Colours::white.withAlpha (0.75f));
        g.drawVerticalLine (x0, (float) plotArea.getY(), (float) plotArea.getBottom());
    }

    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText (juce::String ((int) std::lround (data.tminMs)),
                plotArea.getX() - 32, plotArea.getBottom() - 4, 28, 12, juce::Justification::centredRight);
    g.drawText (juce::String ((int) std::lround (data.tmaxMs)),
                plotArea.getRight() - 8, plotArea.getBottom() - 4, 28, 12, juce::Justification::centredLeft);
    g.drawText ("ms", plotArea.getRight() - 4, plotArea.getBottom() + 6, 20, 12, juce::Justification::centred);

    g.drawText (juce::String ((int) std::lround (data.freqsHz.front())),
                2, plotArea.getBottom() - 6, marginL - 4, 12, juce::Justification::centredRight);
    g.drawText (juce::String ((int) std::lround (data.freqsHz.back())),
                2, plotArea.getY() - 2, marginL - 4, 12, juce::Justification::centredRight);
    g.drawText ("Hz", 2, plotArea.getY() + plotArea.getHeight() / 2 - 6, marginL - 4, 12, juce::Justification::centredRight);

    if (data.nEpochs > 0)
    {
        juce::String sub = data.condition + " n=" + juce::String (data.nEpochs);
        g.drawText (sub, plotArea.getX(), 2, plotArea.getWidth(), 12, juce::Justification::centredLeft);
    }

    return true;
}
} // namespace BuilderMorletTfrRenderer
