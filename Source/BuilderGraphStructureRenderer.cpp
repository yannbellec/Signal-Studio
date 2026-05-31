#include "BuilderGraphStructureRenderer.h"
#include "BuilderMonitorPlotRender.h"

namespace
{
GraphStructurePayload parseJsonObject (const juce::var& parsed)
{
    GraphStructurePayload out;
    if (! parsed.isObject())
        return out;

    out.valid = (bool) parsed.getProperty ("valid", false);
    out.title = parsed.getProperty ("title", "Graph").toString();
    out.layoutName = parsed.getProperty ("layout", "").toString();
    out.showLabels = (bool) parsed.getProperty ("show_labels", true);
    out.edgeThreshold = (float) (double) parsed.getProperty ("edge_threshold", 0.0);

    if (auto* pos = parsed.getProperty ("screen_pos", juce::var()).getArray())
    {
        for (const auto& row : *pos)
            if (auto* a = row.getArray(); a != nullptr && a->size() >= 2)
                out.screenPos.push_back ({ (float) (*a)[0], (float) (*a)[1] });
    }

    if (auto* edges = parsed.getProperty ("edges", juce::var()).getArray())
    {
        for (const auto& e : *edges)
            if (auto* a = e.getArray(); a != nullptr && a->size() >= 2)
                out.edges.push_back ({ (int) (*a)[0], (int) (*a)[1] });
    }

    if (auto* w = parsed.getProperty ("edge_weights", juce::var()).getArray())
        for (const auto& v : *w)
            out.edgeWeights.push_back ((float) (double) v);

    if (auto* act = parsed.getProperty ("activation", juce::var()).getArray())
        for (const auto& v : *act)
            out.nodeActivation.push_back ((float) (double) v);

    if (auto* names = parsed.getProperty ("ch_names", juce::var()).getArray())
        for (const auto& n : *names)
            out.chNames.push_back (n.toString());

    if (out.screenPos.size() >= 2 && out.edges.empty() && out.screenPos.size() > 1)
    {
        for (size_t i = 0; i + 1 < out.screenPos.size(); ++i)
            out.edges.push_back ({ (int) i, (int) i + 1 });
    }

    return out;
}
} // namespace

GraphStructurePayload BuilderGraphStructureRenderer::loadFromJson (const juce::File& jsonFile)
{
    if (! jsonFile.existsAsFile())
    {
        GraphStructurePayload err;
        err.error = "JSON missing.";
        return err;
    }
    return parseJsonObject (juce::JSON::parse (jsonFile));
}

bool BuilderGraphStructureRenderer::render (const GraphStructurePayload& data,
                                             const int plotW,
                                             const int plotH,
                                             juce::Image& outImage,
                                             const double pulsePhase01,
                                             const bool animatePulse,
                                             const juce::String& headerTitle)
{
    if (! data.valid || plotW < 16 || plotH < 16 || data.screenPos.size() < 2)
        return false;

    outImage = juce::Image (juce::Image::ARGB, plotW, plotH, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff0c0e14));

    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (plotW);
    auto bounds = juce::Rectangle<float> (10.0f * scale, 10.0f * scale,
                                          (float) plotW - 20.0f * scale, (float) plotH - 20.0f * scale);
    const float headerH = 36.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);
    g.setColour (juce::Colour (0xfff0f0f4));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText (headerTitle.isNotEmpty() ? headerTitle : "Graph Structure Viewer",
                titleArea.removeFromTop (headerH * 0.52f),
                juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (14.0f * scale));
    g.setColour (juce::Colour (0xffb8b8c4));
    juce::String sub = data.title;
    if (data.layoutName.isNotEmpty())
        sub << "  ·  " << data.layoutName;
    if (data.edgeThreshold > 0.0f)
        sub << "  ·  threshold " << juce::String (data.edgeThreshold, 2);
    g.drawText (sub, titleArea, juce::Justification::centredLeft, true);

    const auto plotArea = bounds.reduced (4.0f * scale);
    float minX = data.screenPos[0][0], maxX = minX, minY = data.screenPos[0][1], maxY = minY;
    for (const auto& p : data.screenPos)
    {
        minX = juce::jmin (minX, p[0]);
        maxX = juce::jmax (maxX, p[0]);
        minY = juce::jmin (minY, p[1]);
        maxY = juce::jmax (maxY, p[1]);
    }
    const float spanX = juce::jmax (1e-6f, maxX - minX);
    const float spanY = juce::jmax (1e-6f, maxY - minY);

    const float pulse = animatePulse
                            ? (0.55f + 0.45f * (float) std::sin (pulsePhase01 * juce::MathConstants<double>::twoPi))
                            : 1.0f;

    auto toScreen = [&] (const std::array<float, 2>& p) -> juce::Point<float>
    {
        const float nx = (p[0] - minX) / spanX;
        const float ny = (p[1] - minY) / spanY;
        return { plotArea.getX() + nx * plotArea.getWidth(),
                 plotArea.getY() + (1.0f - ny) * plotArea.getHeight() };
    };

    float actMax = 1e-6f;
    for (const float a : data.nodeActivation)
        actMax = juce::jmax (actMax, std::abs (a));
    if (data.nodeActivation.empty())
        actMax = 1.0f;

    for (size_t ei = 0; ei < data.edges.size(); ++ei)
    {
        const auto& e = data.edges[ei];
        if (e.first < 0 || e.second < 0
            || e.first >= (int) data.screenPos.size() || e.second >= (int) data.screenPos.size())
            continue;
        float w = 1.0f;
        if (ei < data.edgeWeights.size())
            w = data.edgeWeights[(size_t) ei];
        const float alpha = juce::jlimit (0.12f, 1.0f, w * pulse);
        const auto a = toScreen (data.screenPos[(size_t) e.first]);
        const auto b = toScreen (data.screenPos[(size_t) e.second]);
        g.setColour (juce::Colour (0xffe88840).withAlpha (alpha));
        g.drawLine ({ a, b }, 1.5f * scale + w * scale);
    }

    const float nodeR = juce::jmax (6.0f * scale, plotArea.getWidth() * 0.018f);
    for (size_t i = 0; i < data.screenPos.size(); ++i)
    {
        const float act = i < data.nodeActivation.size() ? data.nodeActivation[i] / actMax : 0.3f;
        const float t = juce::jlimit (0.0f, 1.0f, act * pulse);
        const auto col = juce::Colour::fromHSV (0.07f - t * 0.05f, 0.9f, 0.4f + t * 0.55f, 1.0f);
        const auto pt = toScreen (data.screenPos[i]);
        g.setColour (col);
        g.fillEllipse (pt.x - nodeR, pt.y - nodeR, nodeR * 2.0f, nodeR * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.9f));
        g.drawEllipse (pt.x - nodeR, pt.y - nodeR, nodeR * 2.0f, nodeR * 2.0f, 1.2f * scale);

        if (data.showLabels && i < data.chNames.size() && data.chNames[i].isNotEmpty())
        {
            g.setFont (juce::FontOptions (13.0f * scale, juce::Font::bold));
            g.drawText (data.chNames[i],
                        (int) (pt.x - nodeR * 2.5f),
                        (int) (pt.y - nodeR - 14.0f * scale),
                        (int) (nodeR * 5.0f),
                        (int) (12.0f * scale),
                        juce::Justification::centred);
        }
    }

    g.setColour (juce::Colour (0xff3a3e48));
    g.drawRect (plotArea, 1.0f * scale);
    return true;
}
