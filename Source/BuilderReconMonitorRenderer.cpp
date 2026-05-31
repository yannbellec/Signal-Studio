#include "BuilderReconMonitorRenderer.h"
#include "BuilderMonitorPlotRender.h"

ReconMonitorData BuilderReconMonitorRenderer::loadFromJson (const juce::File& jsonFile)
{
    ReconMonitorData d;
    if (! jsonFile.existsAsFile())
        return d;
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return d;
    d.valid = (bool) parsed.getProperty ("valid", false);
    d.title = parsed.getProperty ("title", "").toString();
    d.overlayMode = parsed.getProperty ("overlay_mode", "").toString();
    d.rmse = (float) (double) parsed.getProperty ("rmse", 0.0);
    d.correlation = (float) (double) parsed.getProperty ("correlation", 0.0);
    auto loadArr = [&] (const char* key, std::vector<float>& out)
    {
        if (auto* a = parsed.getProperty (key, juce::var()).getArray())
            for (const auto& v : *a)
                out.push_back ((float) (double) v);
    };
    loadArr ("times_sec", d.timesSec);
    loadArr ("original", d.original);
    loadArr ("reconstructed", d.reconstructed);
    loadArr ("residual", d.residual);
    return d;
}

bool BuilderReconMonitorRenderer::render (const ReconMonitorData& data, const int plotW, const int plotH,
                                          juce::Image& out)
{
    if (! data.valid || plotW < 16 || plotH < 16 || data.timesSec.empty())
        return false;

    out = juce::Image (juce::Image::ARGB, plotW, plotH, true);
    juce::Graphics g (out);
    g.fillAll (juce::Colour (0xff0c0e14));
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (plotW);
    auto bounds = juce::Rectangle<float> (10.0f * scale, 10.0f * scale,
                                          (float) plotW - 20.0f * scale, (float) plotH - 20.0f * scale);
    const float headerH = 36.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);
    g.setColour (juce::Colour (0xfff0f0f4));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText ("Signal Reconstruction Monitor", titleArea.removeFromTop (headerH * 0.52f),
                juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (14.0f * scale));
    g.setColour (juce::Colour (0xffb8b8c4));
    g.drawText (data.title + "  ·  " + data.overlayMode + "  ·  RMSE " + juce::String (data.rmse, 4)
                    + "  r=" + juce::String (data.correlation, 3),
                titleArea, juce::Justification::centredLeft, true);

    const auto plotArea = bounds.reduced (4.0f * scale);
    const bool residual = data.overlayMode.containsIgnoreCase ("Residual");
    const bool side = data.overlayMode.containsIgnoreCase ("Side");

    std::vector<float> y1 = residual ? data.residual : data.original;
    std::vector<float> y2 = data.reconstructed;
    if (y1.empty())
        return false;

    float ymin = y1[0], ymax = y1[0];
    for (float v : y1)
    {
        ymin = juce::jmin (ymin, v);
        ymax = juce::jmax (ymax, v);
    }
    if (! residual)
        for (float v : y2)
        {
            ymin = juce::jmin (ymin, v);
            ymax = juce::jmax (ymax, v);
        }
    const float span = juce::jmax (1e-6f, ymax - ymin);

    auto drawSeries = [&] (const std::vector<float>& y, juce::Colour col, juce::Rectangle<float> area)
    {
        juce::Path path;
        for (size_t i = 0; i < y.size() && i < data.timesSec.size(); ++i)
        {
            const float nx = (float) i / (float) juce::jmax ((size_t) 1, y.size() - 1);
            const float ny = 1.0f - (y[i] - ymin) / span;
            const float px = area.getX() + nx * area.getWidth();
            const float py = area.getY() + ny * area.getHeight();
            if (i == 0)
                path.startNewSubPath (px, py);
            else
                path.lineTo (px, py);
        }
        g.setColour (col);
        g.strokePath (path, juce::PathStrokeType (2.0f * scale));
    };

    if (side && ! residual)
    {
        auto plot = plotArea;
        auto left = plot.removeFromLeft (plot.getWidth() * 0.5f).reduced (2.0f * scale);
        auto right = plot.reduced (2.0f * scale);
        drawSeries (data.original, juce::Colour (0xff5eb8ff), left);
        drawSeries (data.reconstructed, juce::Colour (0xffff8c5a), right);
        g.setFont (juce::FontOptions (13.0f * scale));
        auto leftLabel = left;
        auto rightLabel = right;
        g.drawText ("Original", leftLabel.removeFromTop (14.0f * scale), juce::Justification::centredLeft, true);
        g.drawText ("Reconstructed", rightLabel.removeFromTop (14.0f * scale), juce::Justification::centredLeft, true);
    }
    else
    {
        drawSeries (residual ? data.residual : data.original,
                    residual ? juce::Colour (0xffc878ff) : juce::Colour (0xff5eb8ff),
                    plotArea);
        if (! residual)
            drawSeries (data.reconstructed, juce::Colour (0xffff8c5a).withAlpha (0.85f), plotArea);
    }

    g.setColour (juce::Colour (0xff3a3e48));
    g.drawRect (plotArea, 1.0f * scale);
    return true;
}
