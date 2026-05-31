#include "BuilderClassificationReportRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace
{
constexpr float kRowGapPx = 16.0f;

// Global section
constexpr float kTitleFontPx = 16.0f;
constexpr float kGlobalLabelFontPx = 13.0f;
constexpr float kGlobalValueFontPx = 18.0f;
constexpr float kGlobalBarHeightPx = 5.0f;
constexpr float kGlobalRowContentHPx = 28.0f;

// Per-class table — numbers are the primary focus (≥ 14px / 1rem)
constexpr float kTableHeaderFontPx = 13.0f;
constexpr float kTableCellFontPx = 14.5f;
constexpr float kTableRowMinHPx = 36.0f;
constexpr float kGlobalToTableGapPx = 20.0f;

float layoutScale (const int widthPx, const int heightPx)
{
    return juce::jlimit (0.72f, 2.2f, BuilderMonitorPlotRender::layoutScaleForWidth (widthPx)
                                          * juce::jmin (1.15f, (float) heightPx / 280.0f));
}

juce::Font tableHeaderFont (const float scale)
{
    return juce::Font (juce::FontOptions (kTableHeaderFontPx * scale, juce::Font::bold));
}

juce::Font tableCellFont (const float scale, const bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), kTableCellFontPx * scale,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

juce::Font globalLabelFont (const float scale)
{
    return juce::Font (juce::FontOptions (kGlobalLabelFontPx * scale));
}

juce::Font globalValueFont (const float scale)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), kGlobalValueFontPx * scale,
                                          juce::Font::bold));
}

juce::String classDisplayLabel (const BuilderClassificationReportMonitorData& data,
                                const int index,
                                const int classId)
{
    if (index >= 0 && index < (int) data.classLabels.size())
    {
        const int lbl = data.classLabels[(size_t) index];
        if (lbl >= 0 && lbl <= 25)
            return juce::String::charToString ((juce::juce_wchar) ('A' + lbl));
        return juce::String (lbl);
    }
    if (classId >= 0 && classId <= 25)
        return juce::String::charToString ((juce::juce_wchar) ('A' + classId));
    return juce::String (classId);
}

void drawThinProgressBar (juce::Graphics& g,
                          juce::Rectangle<float> bounds,
                          const double value01,
                          const juce::Colour& fill)
{
    const float t = juce::jlimit (0.0f, 1.0f, (float) value01);
    g.setColour (juce::Colour (0xff2a2a32));
    g.fillRect (bounds);

    if (t > 0.001f)
    {
        auto fillR = bounds.withWidth (juce::jmax (1.0f, bounds.getWidth() * t));
        g.setColour (fill);
        g.fillRect (fillR);
    }
}

void drawGlobalMetricRow (juce::Graphics& g,
                          juce::Rectangle<float> row,
                          const juce::String& label,
                          const double value01,
                          const juce::String& valueText,
                          const juce::Colour& accent,
                          const float scale)
{
    const float labelW = juce::jmin (row.getWidth() * 0.36f, 112.0f * scale);
    const float valueW = juce::jmin (row.getWidth() * 0.28f, 88.0f * scale);
    const float barH = kGlobalBarHeightPx * scale;

    auto labelArea = row.removeFromLeft (labelW);
    auto valueArea = row.removeFromRight (valueW);

    g.setFont (globalLabelFont (scale));
    g.setColour (juce::Colour (0xffb0b8c4));
    g.drawText (label, labelArea, juce::Justification::centredLeft, false);

    g.setFont (globalValueFont (scale));
    g.setColour (juce::Colour (0xfff8fafc));
    g.drawText (valueText, valueArea, juce::Justification::centredRight, false);

    auto barArea = row.reduced (8.0f * scale, 0.0f);
    barArea = barArea.withSizeKeepingCentre (barArea.getWidth(), barH);
    drawThinProgressBar (g, barArea, value01, accent);
}

void drawClassBadge (juce::Graphics& g, juce::Rectangle<float> area, const juce::String& letter, const float scale)
{
    const float side = juce::jmin (area.getHeight() - 2.0f, 24.0f * scale);
    auto badge = area.withSizeKeepingCentre (side, side);
    g.setColour (juce::Colour (0xff1e293b));
    g.fillRoundedRectangle (badge, 4.0f * scale);
    g.setColour (juce::Colour (0xff67e8f9));
    g.drawRoundedRectangle (badge, 4.0f * scale, 1.0f);
    g.setFont (juce::FontOptions (12.0f * scale, juce::Font::bold));
    g.drawText (letter, badge, juce::Justification::centred, false);
}

void drawTableCellText (juce::Graphics& g,
                        juce::Rectangle<float> cell,
                        const juce::String& text,
                        const juce::Justification justification,
                        const float scale,
                        const bool bold = false)
{
    g.setFont (tableCellFont (scale, bold));
    g.setColour (juce::Colour (0xfff1f5f9));
    g.drawText (text, cell, justification, false);
}
} // namespace

bool BuilderClassificationReportRenderer::renderClassificationReport (
    const BuilderClassificationReportMonitorData& data,
    const int widthPx,
    const int heightPx,
    juce::Image& outImage)
{
    if (! data.valid || widthPx < 8 || heightPx < 8)
        return false;

    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.fillAll (juce::Colour (0xff0a0a0c));

    const float scale = layoutScale (widthPx, heightPx);
    const float rowGap = kRowGapPx * scale;
    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) widthPx, (float) heightPx).reduced (12.0f * scale);

    g.setColour (juce::Colour (0xfff0f0f4));
    g.setFont (juce::FontOptions (kTitleFontPx * scale, juce::Font::bold));
    g.drawText ("Classification Report", bounds.removeFromTop (24.0f * scale), juce::Justification::centredLeft, false);

    bounds.removeFromTop (rowGap);

    const juce::Colour accentCyan (0xff22d3ee);
    const juce::Colour accentMagenta (0xffe879f9);

    const double acc01 = juce::jlimit (0.0, 1.0, data.accuracy);
    drawGlobalMetricRow (g,
                         bounds.removeFromTop (kGlobalRowContentHPx * scale),
                         "Accuracy",
                         acc01,
                         juce::String (acc01 * 100.0, 1) + "%",
                         accentCyan,
                         scale);
    bounds.removeFromTop (rowGap);

    const double f101 = juce::jlimit (0.0, 1.0, data.macroF1);
    drawGlobalMetricRow (g,
                         bounds.removeFromTop (kGlobalRowContentHPx * scale),
                         "F1 (macro)",
                         f101,
                         juce::String (f101 * 100.0, 1) + "%",
                         accentMagenta,
                         scale);

    if (data.weightedF1 > 0.0 && std::isfinite (data.weightedF1))
    {
        bounds.removeFromTop (rowGap);
        const double wf1 = juce::jlimit (0.0, 1.0, data.weightedF1);
        drawGlobalMetricRow (g,
                             bounds.removeFromTop (kGlobalRowContentHPx * scale),
                             "F1 (weighted)",
                             wf1,
                             juce::String (wf1 * 100.0, 1) + "%",
                             accentMagenta.withAlpha (0.85f),
                             scale);
    }

    bounds.removeFromTop (kGlobalToTableGapPx * scale);

    auto panel = bounds;
    g.setColour (juce::Colour (0xff101218));
    g.fillRoundedRectangle (panel, 6.0f * scale);
    g.setColour (juce::Colour (0xff2a2a34).withAlpha (0.65f));
    g.drawRoundedRectangle (panel, 6.0f * scale, 1.0f);

    auto table = panel.reduced (12.0f * scale);

    const float badgeW = 32.0f * scale;
    const float supportW = 52.0f * scale;
    const float metricColW = (table.getWidth() - badgeW - supportW) / 3.0f;

    auto headerRow = table.removeFromTop (kTableRowMinHPx * scale);
    g.setFont (tableHeaderFont (scale));
    g.setColour (juce::Colour (0xff94a3b8));
    auto hBadge = headerRow.removeFromLeft (badgeW);
    juce::ignoreUnused (hBadge);
    g.drawText ("Precision", headerRow.removeFromLeft (metricColW), juce::Justification::centred, false);
    g.drawText ("Recall", headerRow.removeFromLeft (metricColW), juce::Justification::centred, false);
    g.drawText ("F1", headerRow.removeFromLeft (metricColW), juce::Justification::centred, false);
    g.drawText ("Support", headerRow, juce::Justification::centredRight, false);

    g.setColour (juce::Colour (0xff334155).withAlpha (0.7f));
    g.drawHorizontalLine ((int) table.getY(), table.getX(), table.getRight());

    table.removeFromTop (rowGap * 0.5f);

    const int n = (int) data.perClass.size();
    const float rowH = juce::jmax (kTableRowMinHPx * scale, kTableCellFontPx * scale + 10.0f * scale);

    for (int i = 0; i < n; ++i)
    {
        if (i > 0)
            table.removeFromTop (rowGap);

        const auto& c = data.perClass[(size_t) i];
        auto row = table.removeFromTop (juce::jmin (rowH, table.getHeight()));
        if (row.getHeight() < 8.0f)
            break;

        auto badgeCol = row.removeFromLeft (badgeW);
        drawClassBadge (g, badgeCol, classDisplayLabel (data, i, c.classId), scale);

        drawTableCellText (g, row.removeFromLeft (metricColW), juce::String (c.precision, 2),
                           juce::Justification::centred, scale);
        drawTableCellText (g, row.removeFromLeft (metricColW), juce::String (c.recall, 2),
                           juce::Justification::centred, scale);
        drawTableCellText (g, row.removeFromLeft (metricColW), juce::String (c.f1, 2),
                           juce::Justification::centred, scale, true);
        drawTableCellText (g, row, juce::String (c.support),
                           juce::Justification::centredRight, scale);
    }

    if (n == 0)
    {
        g.setFont (tableCellFont (scale));
        g.setColour (juce::Colour (0xff6b7280));
        g.drawText ("No per-class metrics.", table, juce::Justification::centred, false);
    }

    return true;
}
