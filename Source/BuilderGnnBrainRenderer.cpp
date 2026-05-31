#include "BuilderGnnBrainRenderer.h"
#include "BuilderMonitorPlotRender.h"

namespace BuilderGnnBrainRenderer
{
bool loadFromJson (const juce::File& jsonFile, GnnBrainPayload& out)
{
    out = {};
    if (! jsonFile.existsAsFile())
        return false;

    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return false;

    out.phaseLabel = parsed.getProperty ("phase", "Layer 1").toString();
    out.pulseOn = (bool) parsed.getProperty ("pulse", true);

    if (auto* posArr = parsed.getProperty ("node_pos", juce::var()).getArray())
    {
        for (const auto& row : *posArr)
        {
            if (auto* a = row.getArray(); a != nullptr && a->size() >= 2)
            {
                const float z = a->size() >= 3 ? (float) (*a)[2] : 0.0f;
                out.nodePos.push_back ({ (float) (*a)[0], (float) (*a)[1], z });
            }
        }
    }

    if (auto* edgeArr = parsed.getProperty ("edges", juce::var()).getArray())
    {
        for (const auto& e : *edgeArr)
        {
            if (auto* a = e.getArray(); a != nullptr && a->size() >= 2)
                out.edges.push_back ({ (int) (*a)[0], (int) (*a)[1] });
        }
    }

    if (auto* actArr = parsed.getProperty ("activation", juce::var()).getArray())
    {
        for (const auto& v : *actArr)
            out.nodeActivation.push_back ((float) v);
    }

    if (auto* names = parsed.getProperty ("ch_names", juce::var()).getArray())
    {
        for (const auto& n : *names)
            out.chNames.push_back (n.toString());
    }

    out.valid = out.nodePos.size() >= 2;
    return out.valid;
}

bool renderGnnBrain (const GnnBrainPayload& data,
                     const juce::File& cachedPng,
                     const int widthPx,
                     const int heightPx,
                     juce::Image& outImage,
                     const double pulsePhase01)
{
    if (cachedPng.existsAsFile())
    {
        const auto img = juce::ImageFileFormat::loadFrom (cachedPng);
        if (img.isValid())
        {
            outImage = img.rescaled (widthPx, heightPx, juce::Graphics::highResamplingQuality);
            return true;
        }
    }

    if (! data.valid || widthPx < 8 || heightPx < 8)
        return false;

    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1a1c22));

    const float margin = 24.0f;
    const auto bounds = juce::Rectangle<float> ((float) widthPx, (float) heightPx).reduced (margin);

    float minX = data.nodePos[0][0], maxX = minX, minY = data.nodePos[0][1], maxY = minY;
    for (const auto& p : data.nodePos)
    {
        minX = juce::jmin (minX, p[0]);
        maxX = juce::jmax (maxX, p[0]);
        minY = juce::jmin (minY, p[1]);
        maxY = juce::jmax (maxY, p[1]);
    }
    const float spanX = juce::jmax (1e-6f, maxX - minX);
    const float spanY = juce::jmax (1e-6f, maxY - minY);

    auto toScreen = [&] (const std::array<float, 3>& p) -> juce::Point<float>
    {
        const float nx = (p[0] - minX) / spanX;
        const float ny = (p[1] - minY) / spanY;
        return { bounds.getX() + nx * bounds.getWidth(),
                 bounds.getY() + (1.0f - ny) * bounds.getHeight() };
    };

    float actMax = 1e-6f;
    for (const float a : data.nodeActivation)
        actMax = juce::jmax (actMax, std::abs (a));

    const float pulse = data.pulseOn ? (0.55f + 0.45f * (float) std::sin (pulsePhase01 * juce::MathConstants<double>::twoPi)) : 1.0f;

    g.setColour (juce::Colour (0xffe88840).withAlpha (0.35f));
    for (const auto& e : data.edges)
    {
        if (e.first < 0 || e.second < 0
            || e.first >= (int) data.nodePos.size() || e.second >= (int) data.nodePos.size())
            continue;
        const auto a = toScreen (data.nodePos[(size_t) e.first]);
        const auto b = toScreen (data.nodePos[(size_t) e.second]);
        g.drawLine ({ a, b }, 1.2f);
    }

    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    const float nodeR = 5.0f * ls;

    for (size_t i = 0; i < data.nodePos.size(); ++i)
    {
        const float act = i < data.nodeActivation.size() ? data.nodeActivation[i] / actMax : 0.0f;
        const float t = juce::jlimit (0.0f, 1.0f, act * pulse);
        const auto c = juce::Colour::fromHSV (0.08f - t * 0.06f, 0.85f, 0.35f + t * 0.65f, 1.0f);
        g.setColour (c);
        const auto pt = toScreen (data.nodePos[i]);
        g.fillEllipse (pt.x - nodeR, pt.y - nodeR, nodeR * 2.0f, nodeR * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        if (i < data.chNames.size() && data.chNames[i].length() <= 4)
            g.setFont (juce::FontOptions (13.0f * ls));
        g.drawText (data.chNames[i], (int) (pt.x - 20.0f * ls), (int) (pt.y - 22.0f * ls), (int) (40.0f * ls), (int) (14.0f * ls), juce::Justification::centred);
    }

    g.setColour (juce::Colours::white.withAlpha (0.9f));
    g.setFont (juce::FontOptions (16.0f * ls, juce::Font::bold));
    g.drawText ("GNN XAI — " + data.phaseLabel, 8, 6, widthPx - 16, (int) (20.0f * ls), juce::Justification::centredLeft);
    return true;
}
} // namespace BuilderGnnBrainRenderer
