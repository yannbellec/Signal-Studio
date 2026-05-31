#include "BuilderBasicStatsReportRenderer.h"
#include "BuilderMonitorPlotRender.h"

namespace BuilderBasicStatsReportRenderer
{
namespace
{
juce::String formatP (const float p)
{
    if (p < 0.0001f)
        return "< 0.0001";
    if (p < 0.001f)
        return juce::String (p, 4);
    return juce::String (p, 3);
}

void drawGauge (juce::Graphics& g, juce::Rectangle<int> area, const bool significant)
{
    const auto fillCol = significant ? juce::Colour (0xff3dba6d) : juce::Colour (0xffd45a52);
    const auto trackCol = juce::Colour (0xff2a3548);
    g.setColour (trackCol);
    g.fillRoundedRectangle (area.toFloat(), 5.0f);
    auto fill = area.reduced (2);
    fill.setWidth (juce::jmax (8, (int) (fill.getWidth() * (significant ? 1.0f : 0.35f))));
    g.setColour (fillCol);
    g.fillRoundedRectangle (fill.toFloat(), 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText (significant ? "p < 0.05 — significant" : "p >= 0.05 — not significant",
                area, juce::Justification::centred);
}
} // namespace

bool renderBasicStatsReport (const BuilderBasicStatsMonitorData& data,
                             const RenderOptions& options,
                             const int widthPx,
                             const int heightPx,
                             juce::Image& outImage)
{
    outImage = juce::Image (juce::Image::ARGB, juce::jmax (200, widthPx), juce::jmax (140, heightPx), true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1e2630));

    if (! data.valid)
        return false;

    auto bounds = outImage.getBounds().reduced (12);
    g.setColour (juce::Colours::white.withAlpha (0.94f));
    g.fillRoundedRectangle (bounds.toFloat(), 8.0f);
    g.setColour (juce::Colour (0xff2a3548));
    g.drawRoundedRectangle (bounds.toFloat(), 8.0f, 1.0f);
    bounds = bounds.reduced (14);

    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    g.setColour (juce::Colour (0xff1a2430));
    g.setFont (juce::FontOptions (16.0f * ls, juce::Font::bold));
    g.drawText ("Basic Stats (T-Test)", bounds.removeFromTop ((int) (22.0f * ls)), juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (13.0f * ls, juce::Font::plain));
    juce::String condLine = data.conditionA + " vs " + data.conditionB;
    if (condLine.trim().isEmpty() || condLine == " vs ")
        condLine = "Condition A vs B";
    g.drawText (condLine, bounds.removeFromTop (16), juce::Justification::centredLeft);

    juce::String chLine = "Channel: " + data.channel
                           + "   Window: " + juce::String (data.tminMs, 0) + "–"
                           + juce::String (data.tmaxMs, 0) + " ms";
    g.drawText (chLine, bounds.removeFromTop (16), juce::Justification::centredLeft);

    const juce::String typeLabel = data.testType.equalsIgnoreCase ("paired") ? "Paired (ttest_rel)"
                                                                             : "Independent (ttest_ind)";
    g.drawText ("Type: " + typeLabel + "   n(A)=" + juce::String (data.nEpochsA)
                + "  n(B)=" + juce::String (data.nEpochsB),
                bounds.removeFromTop (16),
                juce::Justification::centredLeft);

    bounds.removeFromTop (6);
    g.setFont (juce::FontOptions (16.0f * ls, juce::Font::bold));
    const juce::String mainLine = "t = " + juce::String (data.tStatistic, 2)
                                  + ",  p = " + formatP (data.pValue)
                                  + ",  df = " + juce::String (data.df, 0);
    g.drawText (mainLine, bounds.removeFromTop (22), juce::Justification::centredLeft);

    g.setFont (juce::FontOptions (13.0f * ls, juce::Font::plain));
    g.drawText ("Mean A: " + juce::String (data.meanA, 2) + " µV   Mean B: " + juce::String (data.meanB, 2) + " µV",
                bounds.removeFromTop (16),
                juce::Justification::centredLeft);

    if (options.showGauge && bounds.getHeight() >= 28)
    {
        bounds.removeFromTop (8);
        drawGauge (g, bounds.removeFromTop (26), data.significant);
    }

    return true;
}
} // namespace BuilderBasicStatsReportRenderer
