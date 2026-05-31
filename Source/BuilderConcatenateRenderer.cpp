#include "BuilderConcatenateRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace BuilderConcatenateRenderer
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

void drawStats (juce::Graphics& g, const BuilderConcatenateMonitorData& data, juce::Rectangle<int> area)
{
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff2a3548));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    juce::StringArray lines;
    lines.add (juce::String (data.nEpochsBefore) + " epochs  ->  " + juce::String (data.nEpochsAfter));
    lines.add ("Inputs: " + juce::String (data.nInputs) + "  add_keys: "
               + (data.addKeys ? "On" : "Off") + "  annot: " + data.copyAnnotations);
    for (size_t i = 0; i < data.inputLabels.size() && i < data.nEpochsPerInput.size(); ++i)
        lines.add (data.inputLabels[i] + ": " + juce::String (data.nEpochsPerInput[i]) + " ep");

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

bool renderConcatenateSummary (const BuilderConcatenateMonitorData& data,
                                const juce::File& cachedPng,
                                const RenderOptions& options,
                                const int widthPx,
                                const int heightPx,
                                juce::Image& out)
{
    if (options.preferCachedPng && data.plotOk)
        if (loadPngIntoImage (cachedPng, out, widthPx, heightPx))
            return true;

    out = juce::Image (juce::Image::ARGB, juce::jmax (1, widthPx), juce::jmax (1, heightPx), true);
    juce::Graphics g (out);
    g.fillAll (juce::Colour (0xff1e2836));

    if (options.showStatsOverlay && data.valid)
    {
        const int boxH = juce::jmin (heightPx - 16, 90);
        drawStats (g, data, { 12, 12, juce::jmin (widthPx - 24, 320), boxH });
    }

    const float lsTitle = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.setFont (juce::Font (juce::FontOptions (16.0f * lsTitle, juce::Font::bold)));
    g.drawText ("Concatenate Epochs", 12, heightPx - (int) (32.0f * lsTitle), widthPx - 24, (int) (24.0f * lsTitle), juce::Justification::centredLeft);
    return true;
}
} // namespace BuilderConcatenateRenderer
