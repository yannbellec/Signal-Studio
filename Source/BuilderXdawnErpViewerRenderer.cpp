#include "BuilderXdawnErpViewerRenderer.h"
#include "BuilderMonitorPlotRender.h"

XdawnErpData BuilderXdawnErpViewerRenderer::loadFromJson (const juce::File& jsonFile)
{
    XdawnErpData d;
    if (! jsonFile.existsAsFile())
        return d;
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return d;
    d.valid = (bool) parsed.getProperty ("valid", false);
    d.title = parsed.getProperty ("title", "").toString();
    d.displayMode = parsed.getProperty ("display_mode", "").toString();
    d.p300Ms = (float) (double) parsed.getProperty ("p300_ms", 300.0);
    if (auto* t = parsed.getProperty ("times_ms", juce::var()).getArray())
        for (const auto& v : *t)
            d.timesMs.push_back ((float) (double) v);
    if (auto* g = parsed.getProperty ("curve_target", juce::var()).getArray())
        for (const auto& v : *g)
            d.curveTarget.push_back ((float) (double) v);
    if (auto* r = parsed.getProperty ("curve_nontarget", juce::var()).getArray())
        for (const auto& v : *r)
            d.curveNontarget.push_back ((float) (double) v);
    return d;
}

bool BuilderXdawnErpViewerRenderer::render (const XdawnErpData& data, const int plotW, const int plotH,
                                            juce::Image& out)
{
    if (! data.valid || plotW < 16 || plotH < 16)
        return false;

    out = juce::Image (juce::Image::ARGB, plotW, plotH, true);
    juce::Graphics g (out);
    g.fillAll (juce::Colour (0xff0c0e14));
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (plotW);
    auto bounds = juce::Rectangle<float> (8.0f * scale, 8.0f * scale,
                                          (float) plotW - 16.0f * scale, (float) plotH - 16.0f * scale);
    const float headerH = 36.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);
    g.setColour (juce::Colour (0xfff0f0f4));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText ("ERP / xDAWN Enhancer", titleArea.removeFromTop (headerH * 0.55f),
                juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (13.0f * scale));
    g.setColour (juce::Colour (0xffb0b0bc));
    g.drawText (data.displayMode, titleArea, juce::Justification::centredLeft, true);

    auto plotArea = bounds.reduced (6.0f * scale);
    const int n = (int) juce::jmin (data.timesMs.size(), data.curveTarget.size(), data.curveNontarget.size());
    if (n < 2)
        return false;

    const float tMin = data.timesMs.front();
    const float tMax = data.timesMs.back();
    float yMin = data.curveTarget[0];
    float yMax = data.curveTarget[0];
    for (int i = 0; i < n; ++i)
    {
        yMin = juce::jmin (yMin, data.curveTarget[(size_t) i], data.curveNontarget[(size_t) i]);
        yMax = juce::jmax (yMax, data.curveTarget[(size_t) i], data.curveNontarget[(size_t) i]);
    }
    const float yPad = juce::jmax (1e-6f, (yMax - yMin) * 0.15f);
    yMin -= yPad;
    yMax += yPad;

    auto toX = [&] (const float t) -> float
    {
        return plotArea.getX() + (t - tMin) / juce::jmax (1e-6f, tMax - tMin) * plotArea.getWidth();
    };
    auto toY = [&] (const float v) -> float
    {
        return plotArea.getBottom() - (v - yMin) / juce::jmax (1e-6f, yMax - yMin) * plotArea.getHeight();
    };

    g.setColour (juce::Colour (0xff3a3e48));
    g.drawRect (plotArea, 1.0f);

    const float p300X = toX (data.p300Ms);
    if (p300X >= plotArea.getX() && p300X <= plotArea.getRight())
    {
        g.setColour (juce::Colour (0xff9090a8).withAlpha (0.5f));
        g.drawVerticalLine ((int) p300X, plotArea.getY(), plotArea.getBottom());
        g.setFont (juce::FontOptions (12.0f * scale));
        g.drawText ("300 ms", juce::Rectangle<float> (p300X - 28.0f, plotArea.getY() - 14.0f * scale, 56.0f, 12.0f * scale),
                    juce::Justification::centred, true);
    }

    auto drawCurve = [&] (const std::vector<float>& curve, juce::Colour col)
    {
        juce::Path path;
        path.startNewSubPath (toX (data.timesMs[0]), toY (curve[0]));
        for (int i = 1; i < n; ++i)
            path.lineTo (toX (data.timesMs[(size_t) i]), toY (curve[(size_t) i]));
        g.setColour (col);
        g.strokePath (path, juce::PathStrokeType (2.0f * scale));
    };

    drawCurve (data.curveNontarget, juce::Colour (0xffe85a5a));
    drawCurve (data.curveTarget, juce::Colour (0xff5ae88a));

    g.setFont (juce::FontOptions (12.0f * scale));
    g.setColour (juce::Colour (0xff5ae88a));
    g.drawText ("Target (P300)", plotArea.removeFromBottom (14.0f * scale).removeFromLeft (100.0f * scale),
                juce::Justification::centredLeft, true);
    g.setColour (juce::Colour (0xffe85a5a));
    g.drawText ("Non-target", plotArea.removeFromBottom (14.0f * scale).removeFromLeft (100.0f * scale),
                juce::Justification::centredLeft, true);

    return true;
}
