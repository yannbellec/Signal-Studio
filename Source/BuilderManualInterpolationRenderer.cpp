#include "BuilderManualInterpolationRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace BuilderManualInterpolationRenderer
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

void drawSensorTopo (juce::Graphics& g,
                     const BuilderManualInterpolationMonitorData& data,
                     juce::Rectangle<int> area)
{
    if (data.chPositions.size() < 2)
        return;

    float xMin = data.chPositions[0].xMm;
    float xMax = xMin;
    float yMin = data.chPositions[0].yMm;
    float yMax = yMin;
    for (const auto& p : data.chPositions)
    {
        xMin = juce::jmin (xMin, p.xMm);
        xMax = juce::jmax (xMax, p.xMm);
        yMin = juce::jmin (yMin, p.yMm);
        yMax = juce::jmax (yMax, p.yMm);
    }
    const float pad = juce::jmax (10.0f, (xMax - xMin + yMax - yMin) * 0.08f);
    xMin -= pad;
    xMax += pad;
    yMin -= pad;
    yMax += pad;
    if (xMax <= xMin || yMax <= yMin)
        return;

    g.setColour (juce::Colour (0xff3a4558).withAlpha (0.35f));
    g.drawEllipse (area.toFloat(), 1.0f);

    auto isRepaired = [&data] (const juce::String& name)
    {
        for (const auto& r : data.repaired)
            if (r.equalsIgnoreCase (name))
                return true;
        return false;
    };

    for (const auto& p : data.chPositions)
    {
        const float nx = (p.xMm - xMin) / (xMax - xMin);
        const float ny = (p.yMm - yMin) / (yMax - yMin);
        const float px = area.getX() + nx * (float) area.getWidth();
        const float py = area.getBottom() - ny * (float) area.getHeight();
        const bool rep = isRepaired (p.name);
        const float r = rep ? 6.0f : 3.5f;
        g.setColour (rep ? juce::Colour (0xffe85a4c) : juce::Colour (0xff5a7ab0));
        g.fillEllipse (px - r, py - r, r * 2.0f, r * 2.0f);
        if (rep)
        {
            g.setColour (juce::Colour (0xff8b2020));
            g.drawEllipse (px - r, py - r, r * 2.0f, r * 2.0f, 1.2f);
        }
    }
}

void drawStats (juce::Graphics& g, const BuilderManualInterpolationMonitorData& data, juce::Rectangle<int> area)
{
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff2a3548));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    juce::StringArray lines;
    lines.add ("Manual interpolation (spherical spline)");
    lines.add (juce::String (data.nRepaired) + " repaired / " + juce::String (data.nChannels) + " channels");
    if (! data.repaired.empty())
    {
        juce::String repTxt;
        for (size_t i = 0; i < data.repaired.size() && i < 6; ++i)
        {
            if (i > 0)
                repTxt << ", ";
            repTxt << data.repaired[i];
        }
        if (data.repaired.size() > 6)
            repTxt << " (+" + juce::String ((int) data.repaired.size() - 6) + ")";
        lines.add ("Repaired: " + repTxt);
    }
    if (data.epochsUpdated)
        lines.add ("Epochs updated (" + juce::String (data.nEpochs) + ")");

    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (area.getWidth());
    g.setColour (juce::Colour (0xff1a2430));
    g.setFont (juce::Font (juce::FontOptions (13.0f * ls, juce::Font::plain)));
    int y = area.getY() + 8;
    for (const auto& line : lines)
    {
        g.drawText (line, area.getX() + 10, y, area.getWidth() - 20, (int) (18.0f * ls), juce::Justification::centredLeft);
        y += (int) (20.0f * ls);
    }
}
} // namespace

bool renderManualInterpolationTopo (const BuilderManualInterpolationMonitorData& data,
                                      const juce::File& cachedPng,
                                      const RenderOptions& options,
                                      const int widthPx,
                                      const int heightPx,
                                      juce::Image& outImage)
{
    outImage = juce::Image (juce::Image::ARGB, juce::jmax (160, widthPx), juce::jmax (96, heightPx), true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1e2630));

    if (! data.valid)
        return false;

    auto plotArea = outImage.getBounds().reduced (8);
    if (options.preferCachedPng && data.plotOk)
    {
        juce::Image png;
        if (loadPngIntoImage (cachedPng, png, plotArea.getWidth(), plotArea.getHeight()))
        {
            g.drawImageAt (png, plotArea.getX(), plotArea.getY());
            if (options.showStatsOverlay)
            {
                auto stats = plotArea.removeFromBottom (juce::jmin (100, plotArea.getHeight() / 3));
                drawStats (g, data, stats.reduced (4, 0));
            }
            return true;
        }
    }

    drawSensorTopo (g, data, plotArea.reduced (12));
    if (options.showStatsOverlay)
        drawStats (g, data, plotArea.removeFromBottom (juce::jmin (100, plotArea.getHeight() / 3)).reduced (4, 0));
    return true;
}
} // namespace BuilderManualInterpolationRenderer
