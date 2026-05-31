#include "BuilderMonitorPlotRender.h"

namespace BuilderMonitorPlotRender
{
namespace
{
constexpr int kMinPlotWidthPx = 64;
constexpr int kMinPlotHeightPx = 48;
constexpr int kMaxPlotDimensionPx = 4096;
constexpr float kReferenceCardWidthPt = 240.0f;

int scaledDimension (const int logicalPx, const float pixelsPerPoint)
{
    return juce::jlimit (kMinPlotWidthPx,
                         kMaxPlotDimensionPx,
                         (int) std::lround (juce::jmax (1.0f, (float) logicalPx) * pixelsPerPoint));
}
} // namespace

float displayScaleFactor()
{
    return juce::jmax (1.0f, juce::Desktop::getInstance().getGlobalScaleFactor());
}

float pixelsPerPoint (const juce::Graphics& g, const float viewZoom)
{
    float deviceScale = juce::jmax (displayScaleFactor(), g.getInternalContext().getPhysicalPixelScaleFactor());

    return deviceScale * juce::jmax (0.25f, viewZoom);
}

int plotPixelWidth (const float logicalWidthPx, const float viewZoom, const juce::Graphics& g)
{
    return scaledDimension ((int) std::lround (logicalWidthPx), pixelsPerPoint (g, viewZoom));
}

int plotPixelHeight (const float logicalHeightPx, const float viewZoom, const juce::Graphics& g)
{
    return juce::jlimit (kMinPlotHeightPx,
                         kMaxPlotDimensionPx,
                         (int) std::lround (juce::jmax (1.0f, logicalHeightPx) * pixelsPerPoint (g, viewZoom)));
}

void plotPixelSize (const int logicalWidthPx,
                    const int logicalHeightPx,
                    const float viewZoom,
                    const juce::Graphics& g,
                    int& outWidthPx,
                    int& outHeightPx)
{
    const float ppp = pixelsPerPoint (g, viewZoom);
    outWidthPx = scaledDimension (logicalWidthPx, ppp);
    outHeightPx = juce::jlimit (kMinPlotHeightPx,
                                kMaxPlotDimensionPx,
                                (int) std::lround (juce::jmax (1.0f, (float) logicalHeightPx) * ppp));
}

void plotPixelSize (const juce::Rectangle<int> logicalBounds,
                    const float viewZoom,
                    const juce::Graphics& g,
                    int& outWidthPx,
                    int& outHeightPx)
{
    plotPixelSize (logicalBounds.getWidth(), logicalBounds.getHeight(), viewZoom, g, outWidthPx, outHeightPx);
}

void monitorPlotPixelSize (const float logicalWidthPx,
                           const float logicalHeightPx,
                           const float viewZoom,
                           const juce::Graphics& g,
                           int& outWidthPx,
                           int& outHeightPx)
{
    plotPixelSize (logicalWidthPx, logicalHeightPx, viewZoom, g, outWidthPx, outHeightPx);
    if (outWidthPx < universalMonitorPlotRenderMinPx || outHeightPx < universalMonitorPlotRenderMinPx)
    {
        const float scaleUp = juce::jmax (
            (float) universalMonitorPlotRenderMinPx / (float) juce::jmax (1, outWidthPx),
            (float) universalMonitorPlotRenderMinPx / (float) juce::jmax (1, outHeightPx));
        outWidthPx = (int) std::ceil ((float) outWidthPx * scaleUp);
        outHeightPx = (int) std::ceil ((float) outHeightPx * scaleUp);
    }
}

float layoutScaleForBounds (const juce::Rectangle<float> bounds)
{
    return juce::jmax (1.0f, bounds.getWidth() / kReferenceCardWidthPt);
}

float layoutScaleForWidth (const int imageWidthPx)
{
    return juce::jmax (1.0f, (float) imageWidthPx / kReferenceCardWidthPt);
}

juce::Image resampleToSize (const juce::Image& source, const int targetWidthPx, const int targetHeightPx)
{
    if (! source.isValid() || targetWidthPx <= 0 || targetHeightPx <= 0)
        return {};

    if (source.getWidth() == targetWidthPx && source.getHeight() == targetHeightPx)
        return source;

    return source.rescaled (targetWidthPx,
                            targetHeightPx,
                            juce::Graphics::highResamplingQuality);
}

juce::Image resampleAspectFit (const juce::Image& source, const int maxWidthPx, const int maxHeightPx)
{
    if (! source.isValid() || maxWidthPx <= 0 || maxHeightPx <= 0)
        return {};

    const float srcAspect = (float) source.getWidth() / (float) juce::jmax (1, source.getHeight());
    const float boxAspect = (float) maxWidthPx / (float) juce::jmax (1, maxHeightPx);

    int outW = maxWidthPx;
    int outH = (int) std::lround ((float) outW / srcAspect);
    if (outH > maxHeightPx)
    {
        outH = maxHeightPx;
        outW = (int) std::lround ((float) outH * srcAspect);
    }

    outW = juce::jmax (1, outW);
    outH = juce::jmax (1, outH);
    return resampleToSize (source, outW, outH);
}

void drawAspectFitIntoBounds (juce::Graphics& g, const juce::Image& plot, juce::Rectangle<float> destBounds)
{
    if (! plot.isValid() || destBounds.isEmpty())
        return;

    auto dest = destBounds.reduced (1.0f);
    if (dest.isEmpty())
        return;

    const float srcAspect = (float) plot.getWidth() / (float) juce::jmax (1, plot.getHeight());
    const float boxAspect = dest.getWidth() / dest.getHeight();
    juce::Rectangle<float> fit = dest;

    if (srcAspect > boxAspect)
    {
        const float h = dest.getWidth() / srcAspect;
        fit = { dest.getX(), dest.getCentreY() - h * 0.5f, dest.getWidth(), h };
    }
    else
    {
        const float w = dest.getHeight() * srcAspect;
        fit = { dest.getCentreX() - w * 0.5f, dest.getY(), w, dest.getHeight() };
    }

    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (dest.toNearestInt());
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (plot, fit);
}

void drawPlotAreaChrome (juce::Graphics& g,
                         const juce::Rectangle<float> plotBounds,
                         const juce::Colour fillColour,
                         const juce::Colour borderColour,
                         const float cornerRadius)
{
    if (plotBounds.isEmpty())
        return;

    juce::Path panel;
    panel.addRoundedRectangle (plotBounds, cornerRadius);

    const juce::DropShadow shadow (juce::Colours::black.withAlpha (0.42f), 9, { 0, 3 });
    shadow.drawForPath (g, panel);

    g.setColour (fillColour);
    g.fillPath (panel);
    g.setColour (borderColour);
    g.strokePath (panel, juce::PathStrokeType (0.85f));
}

void drawIntoBounds (juce::Graphics& g, const juce::Image& plot, juce::Rectangle<float> destBounds)
{
    if (! plot.isValid() || destBounds.isEmpty())
        return;

    auto dest = destBounds.reduced (2.0f);
    if (dest.isEmpty())
        return;

    const float destW = dest.getWidth();
    const float destH = dest.getHeight();
    if (destW <= 0.0f || destH <= 0.0f)
        return;

    const float scaleX = (float) plot.getWidth() / destW;
    const float scaleY = (float) plot.getHeight() / destH;
    const bool nearIntegerScale = std::abs (scaleX - scaleY) < 0.02f
                                  && std::abs (scaleX - std::lround (scaleX)) < 0.02f;

    juce::Graphics::ScopedSaveState clip (g);
    g.reduceClipRegion (dest.toNearestInt());
    g.setImageResamplingQuality (nearIntegerScale ? juce::Graphics::lowResamplingQuality
                                                   : juce::Graphics::highResamplingQuality);
    g.drawImage (plot,
                 dest.getX(),
                 dest.getY(),
                 destW,
                 destH,
                 0.0f,
                 0.0f,
                 (float) plot.getWidth(),
                 (float) plot.getHeight());
}

} // namespace BuilderMonitorPlotRender
