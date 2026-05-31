#include "BuilderSourceEstimateBrainRenderer.h"
#include "BuilderMonitorPlotRender.h"

namespace BuilderSourceEstimateBrainRenderer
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
    out = src.rescaled (juce::jmax (160, targetW), juce::jmax (120, targetH));
    return out.isValid();
}

void drawStats (juce::Graphics& g, const BuilderSourceEstimateMonitorData& data, juce::Rectangle<int> area)
{
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff2a3548));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    juce::StringArray lines;
    lines.add (data.method + " · SNR " + juce::String (data.snr, 1));
    lines.add (juce::String (data.nVertices) + " vertices · " + juce::String (data.nTimes) + " times");
    lines.add ("Peak " + juce::String (data.peakAmp * 1e9f, 1) + " nAm @ "
               + juce::String (data.peakTimeS * 1000.0f, 0) + " ms");
    if (data.evokedFile.isNotEmpty())
        lines.add ("Evoked: " + data.evokedFile);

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

bool renderSourceEstimateBrain (const BuilderSourceEstimateMonitorData& data,
                                const juce::File& cachedPng,
                                const RenderOptions& options,
                                const int widthPx,
                                const int heightPx,
                                juce::Image& outImage)
{
    outImage = juce::Image (juce::Image::ARGB, juce::jmax (160, widthPx), juce::jmax (120, heightPx), true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1a2030));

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
                auto stats = plotArea.removeFromBottom (juce::jmin (88, plotArea.getHeight() / 3));
                drawStats (g, data, stats.reduced (4, 0));
            }
            return true;
        }
    }

    const float lsP = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    g.setColour (juce::Colours::white.withAlpha (0.7f));
    g.setFont (juce::Font (juce::FontOptions (14.0f * lsP, juce::Font::plain)));
    g.drawText ("Run Source Estimate, link VIEW IN", plotArea, juce::Justification::centred);

    if (options.showStatsOverlay)
        drawStats (g, data, plotArea.removeFromBottom (juce::jmin (88, plotArea.getHeight() / 3)).reduced (4, 0));

    return true;
}
} // namespace BuilderSourceEstimateBrainRenderer
