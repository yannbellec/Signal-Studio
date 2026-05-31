#include "BuilderDropChannelsRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace BuilderDropChannelsRenderer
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

void drawStats (juce::Graphics& g, const BuilderDropChannelsMonitorData& data, juce::Rectangle<int> area)
{
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff2a3548));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    juce::StringArray lines;
    lines.add (juce::String (data.nChannelsBefore) + " ch  ->  " + juce::String (data.nChannelsAfter) + " ch");
    if (! data.dropped.empty())
    {
        juce::String dropTxt;
        for (size_t i = 0; i < data.dropped.size() && i < 6; ++i)
        {
            if (i > 0)
                dropTxt << ", ";
            dropTxt << data.dropped[i];
        }
        if (data.dropped.size() > 6)
            dropTxt << " (+" + juce::String ((int) data.dropped.size() - 6) + ")";
        lines.add ("Dropped: " + dropTxt);
    }
    else
        lines.add ("No channels dropped");
    if (data.epochsDropped)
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

bool renderDropChannelsSummary (const BuilderDropChannelsMonitorData& data,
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
                auto stats = plotArea.removeFromBottom (juce::jmin (110, plotArea.getHeight() / 3));
                drawStats (g, data, stats.reduced (4, 0));
            }
            return true;
        }
    }

    if (options.showStatsOverlay)
        drawStats (g, data, plotArea.reduced (12));
    return true;
}
} // namespace BuilderDropChannelsRenderer
