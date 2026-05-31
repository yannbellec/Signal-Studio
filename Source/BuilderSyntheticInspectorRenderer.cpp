#include "BuilderSyntheticInspectorRenderer.h"
#include "BuilderMonitorPlotRender.h"

SyntheticInspectorData BuilderSyntheticInspectorRenderer::loadFromJson (const juce::File& jsonFile)
{
    SyntheticInspectorData d;
    if (! jsonFile.existsAsFile())
        return d;
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return d;
    d.valid = (bool) parsed.getProperty ("valid", false);
    d.title = parsed.getProperty ("title", "").toString();
    d.viewMode = parsed.getProperty ("view_mode", "").toString();
    d.fidComputed = (bool) parsed.getProperty ("fid_computed", false);
    if (d.fidComputed)
        d.fid = (float) (double) parsed.getProperty ("fid", -1.0);

    if (auto* td = parsed.getProperty ("time_domain", juce::var()).getDynamicObject())
    {
        auto loadArr = [&] (const char* key, std::vector<float>& out)
        {
            if (auto* a = td->getProperty (key).getArray())
                for (const auto& v : *a)
                    out.push_back ((float) (double) v);
        };
        loadArr ("real", d.realSeries);
        loadArr ("synthetic", d.synthSeries);
    }
    if (auto* psd = parsed.getProperty ("psd", juce::var()).getDynamicObject())
    {
        auto loadArr = [&] (const char* key, std::vector<float>& out)
        {
            if (auto* a = psd->getProperty (key).getArray())
                for (const auto& v : *a)
                    out.push_back ((float) (double) v);
        };
        loadArr ("freqs", d.psdFreqs);
        loadArr ("real", d.psdReal);
        loadArr ("synthetic", d.psdSynth);
    }
    if (auto* proj = parsed.getProperty ("projection", juce::var()).getDynamicObject())
    {
        if (auto* pts = proj->getProperty ("points").getArray())
            for (const auto& row : *pts)
                if (auto* a = row.getArray(); a != nullptr && a->size() >= 2)
                    d.points.push_back ({ (float) (*a)[0], (float) (*a)[1] });
        if (auto* doms = proj->getProperty ("domains").getArray())
            for (const auto& v : *doms)
                d.domains.push_back ((int) v);
    }
    return d;
}

bool BuilderSyntheticInspectorRenderer::render (const SyntheticInspectorData& data, const int plotW, const int plotH,
                                              juce::Image& out)
{
    if (! data.valid || plotW < 16 || plotH < 16)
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
    g.drawText ("Synthetic EEG Inspector", titleArea.removeFromTop (headerH * 0.52f),
                juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (14.0f * scale));
    g.setColour (juce::Colour (0xffb8b8c4));
    juce::String sub = data.viewMode;
    if (data.fidComputed)
        sub << "  ·  FID " << juce::String (data.fid, 3);
    g.drawText (sub, titleArea, juce::Justification::centredLeft, true);

    const auto plotArea = bounds.reduced (6.0f * scale);

    auto drawPair = [&] (const std::vector<float>& y1, const std::vector<float>& y2, juce::Colour c1, juce::Colour c2)
    {
        if (y1.empty() || y2.empty())
            return;
        float ymin = y1[0], ymax = y1[0];
        for (float v : y1)
        {
            ymin = juce::jmin (ymin, v);
            ymax = juce::jmax (ymax, v);
        }
        for (float v : y2)
        {
            ymin = juce::jmin (ymin, v);
            ymax = juce::jmax (ymax, v);
        }
        const float span = juce::jmax (1e-6f, ymax - ymin);
        auto stroke = [&] (const std::vector<float>& y, juce::Colour col)
        {
            juce::Path path;
            for (size_t i = 0; i < y.size(); ++i)
            {
                const float nx = (float) i / (float) juce::jmax ((size_t) 1, y.size() - 1);
                const float ny = 1.0f - (y[i] - ymin) / span;
                const float px = plotArea.getX() + nx * plotArea.getWidth();
                const float py = plotArea.getY() + ny * plotArea.getHeight();
                if (i == 0)
                    path.startNewSubPath (px, py);
                else
                    path.lineTo (px, py);
            }
            g.setColour (col);
            g.strokePath (path, juce::PathStrokeType (2.0f * scale));
        };
        stroke (y1, c1);
        stroke (y2, c2);
    };

    if (! data.realSeries.empty() && ! data.synthSeries.empty())
        drawPair (data.realSeries, data.synthSeries, juce::Colour (0xff5eb8ff), juce::Colour (0xffff5a6a));
    else if (! data.psdReal.empty() && ! data.psdSynth.empty())
        drawPair (data.psdReal, data.psdSynth, juce::Colour (0xff5eb8ff), juce::Colour (0xffff5a6a));
    else if (data.points.size() >= 2)
    {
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
            const bool synth = i < data.domains.size() && data.domains[i] == 1;
            g.setColour (synth ? juce::Colour (0xffff5a6a).withAlpha (0.88f)
                               : juce::Colour (0xff5eb8ff).withAlpha (0.88f));
            g.fillEllipse (px - r, py - r, r * 2.0f, r * 2.0f);
        }
    }
    else
        return false;

    g.setColour (juce::Colour (0xff3a3e48));
    g.drawRect (plotArea, 1.0f * scale);
    return true;
}
