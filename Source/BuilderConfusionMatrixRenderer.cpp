#include "BuilderConfusionMatrixRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace
{
juce::String classLetter (const int index)
{
    if (index == 0)
        return "A";
    if (index == 1)
        return "B";
    return juce::String (index + 1);
}

/** Relative luminance (sRGB) in [0, 1]. */
float relativeLuminance (juce::Colour c)
{
    auto lin = [] (const float channel) -> float
    {
        const float s = channel / 255.0f;
        return s <= 0.03928f ? s / 12.92f : std::pow ((s + 0.055f) / 1.055f, 2.4f);
    };
    const float r = lin ((float) c.getRed());
    const float g = lin ((float) c.getGreen());
    const float b = lin ((float) c.getBlue());
    return 0.2126f * r + 0.7152f * g + 0.0722f * b;
}

juce::Colour textColourForBackground (juce::Colour bg)
{
    return relativeLuminance (bg) > 0.42f ? juce::Colour (0xff1c1c22) : juce::Colour (0xfff8faf9);
}

/** Dark slate (0) → vibrant emerald (1). */
juce::Colour heatmapCellColour (const double norm01)
{
    const float t = juce::jlimit (0.0f, 1.0f, (float) norm01);
    const juce::Colour zero (0xff14161a);
    const juce::Colour mid (0xff1f3d32);
    const juce::Colour peak (0xff2ee59b);
    if (t < 0.55f)
        return zero.interpolatedWith (mid, t / 0.55f);
    return mid.interpolatedWith (peak, (t - 0.55f) / 0.45f);
}

float cellInset (const float scale) { return 2.5f * scale; }
float cellCornerRadius (const float scale) { return juce::jlimit (4.0f, 6.0f, 5.0f * scale); }
} // namespace

bool BuilderConfusionMatrixRenderer::renderConfusionHeatmap (const BuilderConfusionMatrixMonitorData& data,
                                                             const RenderOptions& opts,
                                                             const int widthPx,
                                                             const int heightPx,
                                                             juce::Image& outImage)
{
    if (! data.valid || data.matrixCounts.empty() || widthPx < 8 || heightPx < 8)
        return false;

    const int n = (int) data.matrixCounts.size();
    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colours::transparentBlack);

    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) widthPx, (float) heightPx).reduced (8.0f);
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);

    const float gap = cellInset (scale);
    const float corner = cellCornerRadius (scale);

    const float metricsH = (opts.overlayAccuracy || opts.overlayF1 || opts.overlayKappa) ? 24.0f * scale : 0.0f;
    const float headerH = 22.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);
    auto metricsArea = bounds.removeFromBottom (metricsH);

    g.setColour (juce::Colour (0xfff0f0f4));
    g.setFont (juce::FontOptions (17.0f * scale, juce::Font::bold));
    g.drawText ("Evaluation Monitor", titleArea, juce::Justification::centredLeft, true);

    g.setFont (juce::FontOptions (11.5f * scale));
    g.setColour (juce::Colour (0xff7a7a88));
    juce::String sub = (opts.showPercentInCells || data.normalize) ? "Percentages" : "Counts";
    g.drawText (sub, titleArea, juce::Justification::centredRight, true);

    if (metricsH > 0.0f)
    {
        juce::StringArray chips;
        if (opts.overlayAccuracy)
            chips.add ("Acc " + juce::String (opts.accuracyValue * 100.0f, 1) + "%");
        if (opts.overlayF1)
            chips.add ("F1 " + juce::String (opts.f1Value * 100.0f, 1) + "%");
        if (opts.overlayKappa)
            chips.add ("K " + juce::String (opts.kappaValue, 3));
        g.setFont (juce::FontOptions (12.5f * scale, juce::Font::bold));
        g.setColour (juce::Colour (0xff5eead4));
        g.drawText (chips.joinIntoString ("   |   "), metricsArea, juce::Justification::centredLeft, true);
    }

    const float labelColW = 38.0f * scale;
    const float labelRowH = 26.0f * scale;
    auto heatPanel = bounds.reduced (2.0f * scale);
    const float labelStripLeft = heatPanel.getX();
    const float labelStripBottom = heatPanel.getBottom();
    heatPanel.removeFromLeft (labelColW);
    heatPanel.removeFromBottom (labelRowH);
    heatPanel = heatPanel.withSize (juce::jmax (56.0f, heatPanel.getWidth()), juce::jmax (56.0f, heatPanel.getHeight()));

    g.setColour (juce::Colour (0xff0e0f12));
    g.fillRoundedRectangle (heatPanel, 8.0f * scale);
    g.setColour (juce::Colour (0xff2a2a34).withAlpha (0.65f));
    g.drawRoundedRectangle (heatPanel, 8.0f * scale, 1.0f);

    auto heat = heatPanel.reduced (6.0f * scale);

    const float gridW = heat.getWidth();
    const float gridH = heat.getHeight();
    const float cellW = (gridW - gap * (float) (n - 1)) / (float) n;
    const float cellH = (gridH - gap * (float) (n - 1)) / (float) n;
    const float cellMin = juce::jmin (cellW, cellH);
    const float valueFontSize = juce::jmax (14.0f * scale, cellMin * 0.44f);
    const float labelFontSize = juce::jmax (10.0f * scale, 11.0f * scale);

    int maxCount = 1;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (j < (int) data.matrixCounts[(size_t) i].size())
                maxCount = juce::jmax (maxCount, data.matrixCounts[(size_t) i][(size_t) j]);

    auto cellBounds = [&] (const int row, const int col) -> juce::Rectangle<float>
    {
        const float x = heat.getX() + (float) col * (cellW + gap);
        const float y = heat.getY() + (float) row * (cellH + gap);
        return { x, y, cellW, cellH };
    };

    for (int i = 0; i < n; ++i)
    {
        const auto rowLabelCell = cellBounds (i, 0);
        g.setColour (juce::Colour (0xff8b8b96));
        g.setFont (juce::FontOptions (labelFontSize));
        g.drawText ("T" + classLetter (i),
                    (int) labelStripLeft,
                    (int) rowLabelCell.getY(),
                    (int) (labelColW - 6.0f * scale),
                    (int) rowLabelCell.getHeight(),
                    juce::Justification::centredRight,
                    true);

        for (int j = 0; j < n; ++j)
        {
            const int count = (j < (int) data.matrixCounts[(size_t) i].size())
                                  ? data.matrixCounts[(size_t) i][(size_t) j]
                                  : 0;

            double norm = 0.0;
            if (i < (int) data.matrixRowNormalized.size()
                && j < (int) data.matrixRowNormalized[(size_t) i].size())
                norm = data.matrixRowNormalized[(size_t) i][(size_t) j];
            else if (maxCount > 0)
                norm = (double) count / (double) maxCount;

            const auto cell = cellBounds (i, j);
            const auto fillCell = cell.reduced (0.5f);
            const juce::Colour bg = heatmapCellColour (norm);
            g.setColour (bg);
            g.fillRoundedRectangle (fillCell, corner);

            juce::String txt;
            if (opts.showPercentInCells || data.normalize)
            {
                const double pct = (i < (int) data.matrixRowNormalized.size()
                                    && j < (int) data.matrixRowNormalized[(size_t) i].size())
                                       ? data.matrixRowNormalized[(size_t) i][(size_t) j] * 100.0
                                       : 0.0;
                txt = juce::String (pct, pct >= 10.0 ? 0 : 1) + "%";
            }
            else
                txt = juce::String (count);

            g.setColour (textColourForBackground (bg));
            g.setFont (juce::FontOptions (valueFontSize, juce::Font::bold));
            g.drawText (txt, fillCell.reduced (3.0f * scale), juce::Justification::centred, false);
        }
    }

    g.setColour (juce::Colour (0xff8b8b96));
    g.setFont (juce::FontOptions (labelFontSize));
    for (int j = 0; j < n; ++j)
    {
        const auto colCell = cellBounds (0, j);
        g.drawText ("P" + classLetter (j),
                    (int) colCell.getX(),
                    (int) (labelStripBottom - labelRowH + 2.0f * scale),
                    (int) colCell.getWidth(),
                    (int) (labelRowH - 4.0f * scale),
                    juce::Justification::centred,
                    true);
    }

    return true;
}
