#include "BuilderDlHistoryRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace
{
std::vector<float> smoothSeries (std::vector<float> v, const float alpha)
{
    if (alpha <= 0.0f || v.size() < 2)
        return v;
    for (size_t i = 1; i < v.size(); ++i)
        v[i] = alpha * v[i - 1] + (1.0f - alpha) * v[i];
    return v;
}

float mapY (const float v, const float minV, const float maxV, const juce::Rectangle<float>& plot, const bool logScale)
{
    if (logScale && maxV > minV && minV > 0.0f)
    {
        const float lo = std::log10 (juce::jmax (minV, 1.0e-8f));
        const float hi = std::log10 (juce::jmax (maxV, minV + 1.0e-8f));
        const float t = (std::log10 (juce::jmax (v, minV)) - lo) / juce::jmax (hi - lo, 1.0e-6f);
        return plot.getBottom() - plot.getHeight() * juce::jlimit (0.0f, 1.0f, t);
    }
    const float denom = juce::jmax (maxV - minV, 1.0e-6f);
    return plot.getBottom() - plot.getHeight() * (v - minV) / denom;
}

void drawSeries (juce::Graphics& g,
                 const std::vector<float>& ys,
                 const juce::Rectangle<float>& plot,
                 const float minV,
                 const float maxV,
                 const juce::Colour col,
                 const float strokeW,
                 const bool logScale)
{
    if (ys.empty() || plot.getWidth() < 2.0f || plot.getHeight() < 2.0f)
        return;
    juce::Path path;
    for (size_t i = 0; i < ys.size(); ++i)
    {
        const float xNorm = (float) i / (float) juce::jmax ((int) ys.size() - 1, 1);
        const float x = plot.getX() + plot.getWidth() * xNorm;
        const float y = mapY (ys[i], minV, maxV, plot, logScale);
        if (i == 0)
            path.startNewSubPath (x, y);
        else
            path.lineTo (x, y);
    }
    g.setColour (col);
    g.strokePath (path, juce::PathStrokeType (strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawGrid (juce::Graphics& g, const juce::Rectangle<float>& plot, const float scale)
{
    g.setColour (juce::Colour (0xff2a2a34).withAlpha (0.85f));
    for (int i = 1; i < 4; ++i)
    {
        const float t = (float) i / 4.0f;
        g.drawLine (plot.getX(), plot.getY() + plot.getHeight() * (1.0f - t),
                    plot.getRight(), plot.getY() + plot.getHeight() * (1.0f - t), 0.6f * scale);
        g.drawLine (plot.getX() + plot.getWidth() * t, plot.getY(),
                    plot.getX() + plot.getWidth() * t, plot.getBottom(), 0.6f * scale);
    }
    g.setColour (juce::Colour (0xff3a3a44));
    g.drawRect (plot, 0.8f * scale);
}

float rangeMin (const std::vector<float>& v)
{
    if (v.empty())
        return 0.0f;
    float m = v[0];
    for (float x : v)
        m = juce::jmin (m, x);
    return m;
}

float rangeMax (const std::vector<float>& v)
{
    if (v.empty())
        return 1.0f;
    float m = v[0];
    for (float x : v)
        m = juce::jmax (m, x);
    return m;
}
} // namespace

bool BuilderDlHistoryRenderer::renderHistoryPlot (const juce::File& historyJson,
                                                    const int widthPx,
                                                    const int heightPx,
                                                    juce::Image& outImage)
{
    return renderHistoryPlot (historyJson, widthPx, heightPx, outImage, RenderOptions{});
}

bool BuilderDlHistoryRenderer::renderHistoryPlot (const juce::File& historyJson,
                                                    const int widthPx,
                                                    const int heightPx,
                                                    juce::Image& outImage,
                                                    const RenderOptions& opts)
{
    if (! historyJson.existsAsFile() || widthPx < 16 || heightPx < 16)
        return false;

    const auto parsed = juce::JSON::parse (historyJson);
    if (! parsed.isObject())
        return false;

    const auto trainLoss = parsed.getProperty ("train_loss", juce::var());
    if (! trainLoss.isArray() || trainLoss.size() < 1)
        return false;

    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff0e0e12));

    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    const float margin = 8.0f * scale;
    auto bounds = juce::Rectangle<float> (margin, margin,
                                            (float) widthPx - 2.0f * margin,
                                            (float) heightPx - 2.0f * margin);

    const float headerH = 24.0f * scale;
    const float legendH = 18.0f * scale;
    const float xAxisH = 16.0f * scale;
    auto header = bounds.removeFromTop (headerH);
    bounds.removeFromBottom (xAxisH + legendH);
    const auto xLabelArea = juce::Rectangle<float> (bounds.getX(), bounds.getBottom() + 2.0f,
                                                    bounds.getWidth(), xAxisH);
    const auto legendArea = juce::Rectangle<float> (bounds.getX(), xLabelArea.getBottom(),
                                                    bounds.getWidth(), legendH - 2.0f);

    g.setColour (juce::Colour (0xffe8e8ec));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText ("Training History", header, juce::Justification::centredLeft, true);

    auto toFloats = [] (const juce::var& arr) -> std::vector<float>
    {
        std::vector<float> v;
        if (! arr.isArray())
            return v;
        for (int i = 0; i < arr.size(); ++i)
            v.push_back ((float) (double) arr[i]);
        return v;
    };

    auto tl = smoothSeries (toFloats (trainLoss), opts.smoothing);
    auto vl = smoothSeries (toFloats (parsed.getProperty ("val_loss", juce::var())), opts.smoothing);
    auto ta = smoothSeries (toFloats (parsed.getProperty ("train_acc", juce::var())), opts.smoothing);
    auto va = smoothSeries (toFloats (parsed.getProperty ("val_acc", juce::var())), opts.smoothing);

    const bool showLoss = opts.curveDisplay != 1;
    const bool showAcc = opts.curveDisplay != 0 && ! ta.empty();

    auto plotStack = bounds;
    juce::Rectangle<float> lossPlot, accPlot;
    if (showLoss && showAcc)
    {
        lossPlot = plotStack.removeFromTop (plotStack.getHeight() * 0.58f);
        accPlot = plotStack.reduced (0.0f, 4.0f * scale);
    }
    else if (showLoss)
        lossPlot = plotStack;
    else
        accPlot = plotStack;

    const float strokeW = juce::jmax (1.8f, 2.6f * scale);

    if (showLoss && ! lossPlot.isEmpty())
    {
        g.setFont (juce::FontOptions (12.0f * scale, juce::Font::bold));
        g.setColour (juce::Colour (0xff9090a0));
        g.drawText ("Loss", lossPlot.getX(), lossPlot.getY() - 12.0f * scale, 48.0f * scale, 12.0f * scale,
                    juce::Justification::centredLeft, true);

        const auto inner = lossPlot.reduced (2.0f * scale);
        drawGrid (g, inner, scale);
        float minV = rangeMin (tl);
        float maxV = rangeMax (tl);
        for (const auto& series : { vl })
        {
            if (series.empty())
                continue;
            minV = juce::jmin (minV, rangeMin (series));
            maxV = juce::jmax (maxV, rangeMax (series));
        }
        if (maxV <= minV)
            maxV = minV + 1.0f;
        const auto plot = inner.reduced (4.0f * scale);
        drawSeries (g, tl, plot, minV, maxV, juce::Colour (0xff40c8e8), strokeW, opts.logScale);
        if (! vl.empty())
            drawSeries (g, vl, plot, minV, maxV, juce::Colour (0xff6088d8), strokeW * 0.9f, opts.logScale);
    }

    if (showAcc && ! accPlot.isEmpty())
    {
        g.setFont (juce::FontOptions (12.0f * scale, juce::Font::bold));
        g.setColour (juce::Colour (0xff9090a0));
        g.drawText ("Accuracy", accPlot.getX(), accPlot.getY() - 12.0f * scale, 72.0f * scale, 12.0f * scale,
                    juce::Justification::centredLeft, true);

        const auto inner = accPlot.reduced (2.0f * scale);
        drawGrid (g, inner, scale);
        const auto plot = inner.reduced (4.0f * scale);
        drawSeries (g, ta, plot, 0.0f, 1.0f, juce::Colour (0xff70e070), strokeW, false);
        if (! va.empty())
            drawSeries (g, va, plot, 0.0f, 1.0f, juce::Colour (0xff48b848), strokeW * 0.9f, false);

        if (! ta.empty())
        {
            g.setColour (juce::Colour (0xffd8ffd8));
            g.setFont (juce::FontOptions (13.0f * scale, juce::Font::bold));
            g.drawText (juce::String (ta.back() * 100.0f, 1) + "%",
                        plot.getRight() - 56.0f * scale, plot.getY() + 2.0f,
                        52.0f * scale, 14.0f * scale, juce::Justification::centredRight, true);
        }
    }

    g.setColour (juce::Colour (0xffa8a8b0));
    g.setFont (juce::FontOptions (12.0f * scale));
    g.drawText ("Epochs", xLabelArea.toNearestInt(), juce::Justification::centred);

    g.setFont (juce::FontOptions (11.0f * scale));
    float lx = legendArea.getX();
    const float chipW = 52.0f * scale;
    const auto chip = [&] (const juce::String& text, juce::Colour col)
    {
        g.setColour (col);
        g.fillEllipse (lx, legendArea.getCentreY() - 3.0f * scale, 6.0f * scale, 6.0f * scale);
        g.setColour (juce::Colour (0xffc0c0c8));
        g.drawText (text, (int) (lx + 9.0f * scale), (int) legendArea.getY(),
                    (int) chipW, (int) legendArea.getHeight(), juce::Justification::centredLeft);
        lx += chipW + 6.0f * scale;
    };
    if (showLoss)
    {
        chip ("train L", juce::Colour (0xff40c8e8));
        chip ("val L", juce::Colour (0xff6088d8));
    }
    if (showAcc)
    {
        chip ("train acc", juce::Colour (0xff70e070));
        chip ("val acc", juce::Colour (0xff48b848));
    }

    return true;
}

bool BuilderDlHistoryRenderer::renderNotApplicable (const int widthPx, const int heightPx, juce::Image& outImage)
{
    if (widthPx < 16 || heightPx < 16)
        return false;
    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff12141a));
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    g.setColour (juce::Colour (0xffe8e8ec));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText ("Training History", 0, (int) (heightPx * 0.32f), widthPx, (int) (24.0f * scale),
                juce::Justification::centred, true);
    g.setFont (juce::FontOptions (13.0f * scale));
    g.setColour (juce::Colour (0xffa0a0b0));
    g.drawText ("Not applicable for this model\n(instant fit: SVM, Riemannian, etc.)",
                12, (int) (heightPx * 0.42f), widthPx - 24, (int) (48.0f * scale),
                juce::Justification::centred, true);
    return true;
}
