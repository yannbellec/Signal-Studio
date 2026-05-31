#include "BuilderDomainAlignmentRenderer.h"
#include "BuilderMonitorPlotRender.h"

DomainAlignmentData BuilderDomainAlignmentRenderer::loadFromJson (const juce::File& jsonFile)
{
    DomainAlignmentData d;
    if (! jsonFile.existsAsFile())
        return d;
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return d;
    d.valid = (bool) parsed.getProperty ("valid", false);
    d.title = parsed.getProperty ("title", "").toString();
    d.projection = parsed.getProperty ("projection", "PCA").toString();
    d.colorizeByDomain = (bool) parsed.getProperty ("colorize_by_domain", true);
    if (auto* pts = parsed.getProperty ("points", juce::var()).getArray())
        for (const auto& row : *pts)
            if (auto* a = row.getArray(); a != nullptr && a->size() >= 2)
                d.points.push_back ({ (float) (*a)[0], (float) (*a)[1] });
    if (auto* doms = parsed.getProperty ("domains", juce::var()).getArray())
        for (const auto& v : *doms)
            d.domains.push_back ((int) v);
    if (auto* labs = parsed.getProperty ("labels", juce::var()).getArray())
        for (const auto& v : *labs)
            d.labels.push_back ((int) v);
    return d;
}

bool BuilderDomainAlignmentRenderer::render (const DomainAlignmentData& data, const int plotW, const int plotH,
                                            juce::Image& out)
{
    if (! data.valid || plotW < 16 || plotH < 16 || data.points.size() < 2)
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
    g.drawText ("Domain Alignment Monitor", titleArea.removeFromTop (headerH * 0.52f),
                juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (14.0f * scale));
    g.setColour (juce::Colour (0xffb8b8c4));
    g.drawText (data.projection + (data.colorizeByDomain ? "  ·  by domain" : "  ·  by class"),
                titleArea, juce::Justification::centredLeft, true);

    const auto plotArea = bounds.reduced (6.0f * scale);
    float minX = data.points[0][0], maxX = minX, minY = data.points[0][1], maxY = minY;
    for (const auto& p : data.points)
    {
        minX = juce::jmin (minX, p[0]);
        maxX = juce::jmax (maxX, p[0]);
        minY = juce::jmin (minY, p[1]);
        maxY = juce::jmax (maxY, p[1]);
    }
    const float spanX = juce::jmax (1e-6f, maxX - minX);
    const float spanY = juce::jmax (1e-6f, maxY - minY);
    const float r = juce::jmax (4.0f * scale, plotArea.getWidth() * 0.012f);

    for (size_t i = 0; i < data.points.size(); ++i)
    {
        const float nx = (data.points[i][0] - minX) / spanX;
        const float ny = 1.0f - (data.points[i][1] - minY) / spanY;
        const float px = plotArea.getX() + nx * plotArea.getWidth();
        const float py = plotArea.getY() + ny * plotArea.getHeight();
        float hue = 0.12f;
        if (data.colorizeByDomain && i < data.domains.size())
            hue = data.domains[i] == 0 ? 0.58f : 0.48f;
        else if (i < data.labels.size() && data.labels[i] >= 0)
            hue = data.labels[i] == 0 ? 0.08f : 0.72f;
        g.setColour (juce::Colour::fromHSV (hue, 0.85f, 0.9f, 0.88f));
        g.fillEllipse (px - r, py - r, r * 2.0f, r * 2.0f);
    }

    g.setColour (juce::Colour (0xff3a3e48));
    g.drawRect (plotArea, 1.0f * scale);
    return true;
}
