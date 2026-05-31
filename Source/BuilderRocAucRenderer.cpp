#include "BuilderRocAucRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace
{
constexpr int kGridDivisions = 5;
constexpr int kSegmentSubdivisions = 10;
constexpr float kCurveStrokePx = 2.5f;
constexpr float kChanceStrokePx = 1.6f;

juce::Point<float> mapRocPoint (const BuilderRocAucMonitorData::CurvePoint& pt,
                                const juce::Rectangle<float>& plot,
                                const bool swapAxesForPr)
{
    const double x = swapAxesForPr ? pt.tpr : pt.fpr;
    const double y = swapAxesForPr ? pt.fpr : pt.tpr;
    return { plot.getX() + (float) x * plot.getWidth(),
             plot.getBottom() - (float) y * plot.getHeight() };
}

std::vector<juce::Point<float>> mappedCurvePoints (const std::vector<BuilderRocAucMonitorData::CurvePoint>& pts,
                                                   const juce::Rectangle<float>& plot,
                                                   const bool swapAxesForPr)
{
    std::vector<juce::Point<float>> mapped;
    mapped.reserve (pts.size());
    for (const auto& pt : pts)
        mapped.push_back (mapRocPoint (pt, plot, swapAxesForPr));
    return mapped;
}

std::vector<juce::Point<float>> densifyMappedPoints (const std::vector<juce::Point<float>>& mapped)
{
    std::vector<juce::Point<float>> dense;
    if (mapped.size() < 2)
        return dense;

    dense.reserve (mapped.size() * (size_t) kSegmentSubdivisions);
    dense.push_back (mapped.front());

    for (size_t i = 0; i + 1 < mapped.size(); ++i)
    {
        const auto& a = mapped[i];
        const auto& b = mapped[i + 1];
        for (int s = 1; s <= kSegmentSubdivisions; ++s)
        {
            const float t = (float) s / (float) kSegmentSubdivisions;
            dense.push_back (a + (b - a) * t);
        }
    }
    return dense;
}

/** Denser polyline so curved stroke reads smooth instead of chunky steps. */
juce::Path pathFromMappedPoints (const std::vector<juce::Point<float>>& mapped)
{
    juce::Path path;
    const auto dense = densifyMappedPoints (mapped);
    if (dense.size() < 2)
        return path;

    path.startNewSubPath (dense.front());
    for (size_t i = 1; i < dense.size(); ++i)
        path.lineTo (dense[i]);
    return path;
}

juce::Path pathFromCurve (const std::vector<BuilderRocAucMonitorData::CurvePoint>& pts,
                         const juce::Rectangle<float>& plot,
                         const bool swapAxesForPr)
{
    return pathFromMappedPoints (mappedCurvePoints (pts, plot, swapAxesForPr));
}

/** Closed path: curve + baseline along plot bottom (area under ROC). */
juce::Path areaPathUnderMappedCurve (const std::vector<juce::Point<float>>& mapped,
                                    const juce::Rectangle<float>& plot)
{
    juce::Path area;
    if (mapped.size() < 2)
        return area;

    area.startNewSubPath (mapped.front().getX(), plot.getBottom());
    area.lineTo (mapped.front());
    for (size_t i = 1; i < mapped.size(); ++i)
        area.lineTo (mapped[i]);
    area.lineTo (mapped.back().getX(), plot.getBottom());
    area.closeSubPath();
    return area;
}

void drawPlotGrid (juce::Graphics& g, const juce::Rectangle<float>& plot)
{
    g.setColour (juce::Colours::white.withAlpha (0.1f));
    for (int i = 1; i < kGridDivisions; ++i)
    {
        const float t = (float) i / (float) kGridDivisions;
        const float y = plot.getY() + plot.getHeight() * (1.0f - t);
        const float x = plot.getX() + plot.getWidth() * t;
        g.drawLine (plot.getX(), y, plot.getRight(), y, 0.75f);
        g.drawLine (x, plot.getY(), x, plot.getBottom(), 0.75f);
    }
}

void drawChanceDiagonal (juce::Graphics& g, const juce::Rectangle<float>& plot)
{
    juce::Path chance;
    chance.startNewSubPath (plot.getX(), plot.getBottom());
    chance.lineTo (plot.getRight(), plot.getY());

    const float dashPattern[] = { 7.0f, 5.0f };
    juce::Path dashed;
    juce::PathStrokeType (kChanceStrokePx, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)
        .createDashedStroke (dashed, chance, dashPattern, 2);
    g.setColour (juce::Colour (0xff9ca3af).withAlpha (0.72f));
    g.strokePath (dashed, juce::PathStrokeType (kChanceStrokePx, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void fillAreaUnderCurve (juce::Graphics& g,
                        const std::vector<juce::Point<float>>& mapped,
                        const juce::Rectangle<float>& plot,
                        const juce::Colour& lineColour)
{
    const auto area = areaPathUnderMappedCurve (mapped, plot);
    if (area.isEmpty())
        return;

    const float topY = juce::jmin (mapped.front().y, area.getBounds().getY());
    juce::ColourGradient gradient (lineColour.withAlpha (0.22f),
                                   plot.getCentreX(),
                                   topY,
                                   lineColour.withAlpha (0.0f),
                                   plot.getCentreX(),
                                   plot.getBottom(),
                                   false);
    g.setGradientFill (gradient);
    g.fillPath (area);
}

void strokeRocCurve (juce::Graphics& g, const juce::Path& path, const juce::Colour& colour, const float width)
{
    g.setColour (colour);
    g.strokePath (path,
                  juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void fillBootstrapBand (juce::Graphics& g,
                       const std::vector<BuilderRocAucMonitorData::CurvePoint>& pts,
                       const juce::Rectangle<float>& plot)
{
    if (pts.empty() || pts[0].bandLo.empty() || pts[0].bandHi.empty())
        return;
    const size_t n = juce::jmin (pts.size(), pts[0].bandLo.size(), pts[0].bandHi.size());
    juce::Path band;
    for (size_t i = 0; i < n; ++i)
    {
        const float x = plot.getX() + (float) pts[i].fpr * plot.getWidth();
        const float yLo = plot.getBottom() - (float) pts[i].bandLo[i] * plot.getHeight();
        if (i == 0)
            band.startNewSubPath (x, yLo);
        else
            band.lineTo (x, yLo);
    }
    for (int i = (int) n - 1; i >= 0; --i)
    {
        const float x = plot.getX() + (float) pts[(size_t) i].fpr * plot.getWidth();
        const float yHi = plot.getBottom() - (float) pts[(size_t) i].bandHi[(size_t) i] * plot.getHeight();
        band.lineTo (x, yHi);
    }
    band.closeSubPath();
    g.setColour (juce::Colour (0xff00e5ff).withAlpha (0.12f));
    g.fillPath (band);
}
} // namespace

bool BuilderRocAucRenderer::renderRocPlot (const BuilderRocAucMonitorData& data,
                                           const int widthPx,
                                           const int heightPx,
                                           juce::Image& outImage)
{
    return renderRocPlot (data, widthPx, heightPx, outImage, RenderOptions{});
}

bool BuilderRocAucRenderer::renderRocPlot (const BuilderRocAucMonitorData& data,
                                           const int widthPx,
                                           const int heightPx,
                                           juce::Image& outImage,
                                           const RenderOptions& opts)
{
    if (! data.valid || widthPx < 8 || heightPx < 8)
        return false;

    const bool isPr = opts.curveKind != 0;

    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.fillAll (juce::Colour (0xff0a0a0c));

    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) widthPx, (float) heightPx).reduced (8.0f);
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);

    const float headerH = 28.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);

    g.setColour (juce::Colour (0xfff0f0f4));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText (isPr ? "Precision-Recall" : "Probability Monitor",
                titleArea.removeFromLeft (titleArea.getWidth() * 0.52f),
                juce::Justification::centredLeft,
                true);

    juce::String aucLabel = "AUC n/a";
    if (data.displayAucValid)
        aucLabel = "AUC " + juce::String (data.displayAuc, 3);
    else if (data.macroAucValid)
        aucLabel = "AUC macro " + juce::String (data.macroAucOvr, 3);

    g.setFont (juce::FontOptions (14.0f * scale, juce::Font::plain));
    g.setColour (juce::Colour (0xff5eead4));
    g.drawText (aucLabel, titleArea, juce::Justification::centredRight, true);

    const float axisLabelH = 22.0f * scale;
    auto plotArea = bounds.reduced (4.0f * scale);
    plotArea.removeFromBottom (axisLabelH);
    plotArea.removeFromLeft (axisLabelH * 0.85f);

    g.setColour (juce::Colour (0xff101218));
    g.fillRoundedRectangle (plotArea, 6.0f * scale);
    g.setColour (juce::Colour (0xff2a2a34).withAlpha (0.7f));
    g.drawRoundedRectangle (plotArea, 6.0f * scale, 1.0f);

    const auto plotInner = plotArea.reduced (6.0f * scale);

    drawPlotGrid (g, plotInner);

    if (! isPr)
        drawChanceDiagonal (g, plotInner);

    const int nCurves = (int) data.curvesOvr.size();
    const juce::Colour primaryCol (0xffe0f7fa);
    const juce::Colour curveCyan (0xff22d3ee);

    for (int i = 0; i < nCurves; ++i)
    {
        const auto& c = data.curvesOvr[(size_t) i];
        if (c.curve.size() < 2)
            continue;

        const bool isPrimary = i == data.primaryCurveIndex || nCurves == 1;
        if (opts.confidenceBand && isPrimary)
            fillBootstrapBand (g, c.curve, plotInner);

        const auto mapped = mappedCurvePoints (c.curve, plotInner, isPr);
        const auto dense = densifyMappedPoints (mapped);
        const auto path = pathFromMappedPoints (mapped);
        if (isPrimary)
            fillAreaUnderCurve (g, dense, plotInner, curveCyan);

        const auto strokeCol = isPrimary ? primaryCol : curveCyan.withAlpha (0.38f);
        const float strokeW = isPrimary ? kCurveStrokePx : 1.4f;
        strokeRocCurve (g, path, strokeCol, strokeW);
    }

    g.setColour (juce::Colour (0xff9ca3af));
    g.setFont (juce::FontOptions (12.5f * scale));
    const juce::String xLab = isPr ? "Recall" : "False positive rate";
    const juce::String yLab = isPr ? "Precision" : "True positive rate";
    g.drawText (xLab,
                plotInner.getX(),
                bounds.getBottom() - axisLabelH + 2.0f,
                plotInner.getWidth(),
                axisLabelH,
                juce::Justification::centred,
                true);

    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi,
                                                     10.0f * scale,
                                                     plotInner.getCentreY()));
    g.drawText (yLab,
                0.0f,
                plotInner.getCentreY() - 40.0f * scale,
                80.0f * scale,
                16.0f * scale,
                juce::Justification::centred,
                true);
    g.restoreState();

    return true;
}
