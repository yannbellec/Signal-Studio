#include "BuilderExportRenderer.h"
#include "BuilderMonitorPlotRender.h"

namespace BuilderExportRenderer
{
namespace
{
void drawSummary (juce::Graphics& g, const BuilderExportMonitorData& data, juce::Rectangle<int> area)
{
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff2a3548));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    juce::StringArray lines;
    lines.add ("Export summary");
    if (data.objectType.isNotEmpty())
        lines.add ("MNE object: " + data.objectType);
    if (data.formatLabel.isNotEmpty())
        lines.add ("Format: " + data.formatLabel);
    lines.add ("Channels: " + juce::String (data.nChannels));
    if (data.nEpochs > 0)
        lines.add ("Epochs: " + juce::String (data.nEpochs));
    if (data.durationSec > 0.0f)
        lines.add ("Duration: " + juce::String (data.durationSec, 2) + " s");
    if (data.sfreq > 0.0f)
        lines.add ("Sample rate: " + juce::String (data.sfreq, 1) + " Hz");
    if (data.fileSizeMb > 0.0f)
        lines.add ("File size: " + juce::String (data.fileSizeMb, 1) + " MB");
    if (data.outputPath.isNotEmpty())
    {
        const auto name = juce::File (data.outputPath).getFileName();
        lines.add ("File: " + name);
    }
    if (data.sourceFile.isNotEmpty())
        lines.add ("Pipeline source: " + data.sourceFile);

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

bool renderExportSummary (const BuilderExportMonitorData& data,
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
    if (options.showStatsOverlay)
        drawSummary (g, data, plotArea.reduced (12));
    return true;
}
} // namespace BuilderExportRenderer
