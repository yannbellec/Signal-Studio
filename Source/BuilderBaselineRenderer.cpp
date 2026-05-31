#include "BuilderBaselineRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace BuilderBaselineRenderer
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

void drawTrace (juce::Graphics& g,
                juce::Rectangle<int> area,
                const std::vector<float>& times,
                const std::vector<float>& values,
                juce::Colour colour)
{
    if (times.size() < 2 || values.size() != times.size())
        return;

    float tMin = times.front();
    float tMax = times.back();
    float vMin = values.front();
    float vMax = values.front();
    for (size_t i = 1; i < times.size(); ++i)
    {
        tMin = juce::jmin (tMin, times[i]);
        tMax = juce::jmax (tMax, times[i]);
        vMin = juce::jmin (vMin, values[i]);
        vMax = juce::jmax (vMax, values[i]);
    }
    if (tMax <= tMin)
        return;
    const float pad = juce::jmax (1.0f, (vMax - vMin) * 0.1f);
    vMin -= pad;
    vMax += pad;
    if (vMax <= vMin)
        vMax = vMin + 1.0f;

    juce::Path path;
    for (size_t i = 0; i < times.size(); ++i)
    {
        const float x = area.getX() + (times[i] - tMin) / (tMax - tMin) * (float) area.getWidth();
        const float y = area.getBottom() - (values[i] - vMin) / (vMax - vMin) * (float) area.getHeight();
        if (i == 0)
            path.startNewSubPath (x, y);
        else
            path.lineTo (x, y);
    }
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (1.5f));
}

void drawStats (juce::Graphics& g, const BuilderBaselineMonitorData& data, juce::Rectangle<int> area)
{
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff2a3548));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    juce::StringArray lines;
    lines.add ("Window: " + juce::String (data.baselineBmin, 2) + "…" + juce::String (data.baselineBmax, 2) + " s");
    lines.add (data.previewChName + ": " + juce::String (data.offsetBeforeUv, 1) + " → "
               + juce::String (data.offsetAfterUv, 1) + " µV");
    lines.add ("Epochs: " + juce::String (data.nEpochs));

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

bool renderBaselineCorrectionSummary (const BuilderBaselineMonitorData& data,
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
                auto stats = plotArea.removeFromBottom (juce::jmin (90, plotArea.getHeight() / 3));
                drawStats (g, data, stats.reduced (4, 0));
            }
            return true;
        }
    }

    auto traceArea = plotArea;
    if (options.showStatsOverlay)
        traceArea.removeFromBottom (juce::jmin (90, plotArea.getHeight() / 3));

    if (! data.meanAfterUv.empty() && data.timesSec.size() == data.meanAfterUv.size())
    {
        if (! data.meanBeforeUv.empty())
            drawTrace (g, traceArea.reduced (8), data.timesSec, data.meanBeforeUv, juce::Colour (0xff5a7ab0));
        drawTrace (g, traceArea.reduced (8), data.timesSec, data.meanAfterUv, juce::Colour (0xff3d8a5a));
    }

    if (options.showStatsOverlay)
        drawStats (g, data, plotArea.removeFromBottom (juce::jmin (90, plotArea.getHeight() / 3)).reduced (4, 0));

    return true;
}
} // namespace BuilderBaselineRenderer
