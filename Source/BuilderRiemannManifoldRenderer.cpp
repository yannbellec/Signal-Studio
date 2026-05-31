#include "BuilderRiemannManifoldRenderer.h"

namespace
{
juce::Colour heatColour (const float t)
{
    const float x = juce::jlimit (0.0f, 1.0f, t);
    if (x < 0.5f)
        return juce::Colour::fromFloatRGBA (0.0f, x * 2.0f, 1.0f - x * 2.0f, 1.0f);
    const float u = (x - 0.5f) * 2.0f;
    return juce::Colour::fromFloatRGBA (u, 1.0f - u, 0.0f, 1.0f);
}

juce::Colour labelColour (const int label)
{
    static const juce::uint32 cols[] = { 0xff4fc3f7, 0xfff48fb1, 0xffaed581, 0xffffb74d };
    return juce::Colour (cols[(size_t) juce::jmax (0, label) % 4]);
}
} // namespace

RiemannManifoldMonitorData BuilderRiemannManifoldRenderer::loadFromJson (const juce::File& jsonFile)
{
    RiemannManifoldMonitorData d;
    if (! jsonFile.existsAsFile())
    {
        d.error = "Monitor JSON missing.";
        return d;
    }
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
    {
        d.error = "Invalid monitor JSON.";
        return d;
    }
    d.valid = (bool) parsed.getProperty ("valid", false);
    if (! d.valid)
    {
        d.error = "Monitor data not valid.";
        return d;
    }
    d.viewMode = (int) parsed.getProperty ("view_mode", 0);
    d.showMeans = (bool) parsed.getProperty ("show_means", true);
    d.nChannels = (int) parsed.getProperty ("n_channels", 0);
    d.trialIndex = (int) parsed.getProperty ("trial_index", 0);
    d.trialLabel = (int) parsed.getProperty ("trial_label", -1);
    d.bandIndex = (int) parsed.getProperty ("band_index", 0);

    if (auto* matVar = parsed.getProperty ("matrix", juce::var()).getArray())
    {
        for (const auto& rowVar : *matVar)
        {
            std::vector<float> row;
            if (auto* rowArr = rowVar.getArray())
                for (const auto& v : *rowArr)
                    row.push_back ((float) (double) v);
            if (! row.empty())
                d.matrix.push_back (std::move (row));
        }
    }

    if (auto* sc = parsed.getProperty ("scatter", juce::var()).getArray())
    {
        for (const auto& pt : *sc)
        {
            if (auto* o = pt.getDynamicObject())
            {
                d.scatter.emplace_back ((float) (double) o->getProperty ("x"),
                                      (float) (double) o->getProperty ("y"));
                d.scatterLabels.push_back ((int) o->getProperty ("label"));
            }
        }
    }

    if (auto* means = parsed.getProperty ("class_means_scatter", juce::var()).getArray())
    {
        for (const auto& pt : *means)
        {
            if (auto* o = pt.getDynamicObject())
            {
                d.classMeansScatter.emplace_back ((float) (double) o->getProperty ("x"),
                                                  (float) (double) o->getProperty ("y"));
                d.classMeansLabels.push_back ((int) o->getProperty ("label"));
            }
        }
    }
    return d;
}

bool BuilderRiemannManifoldRenderer::render (const RiemannManifoldMonitorData& data,
                                             const int plotW,
                                             const int plotH,
                                             juce::Image& out)
{
    if (! data.valid || plotW < 8 || plotH < 8)
        return false;

    out = juce::Image (juce::Image::ARGB, plotW, plotH, true);
    juce::Graphics g (out);
    g.fillAll (juce::Colour (0xff12141a));

    const auto plotR = juce::Rectangle<float> (48.0f, 28.0f, (float) plotW - 56.0f, (float) plotH - 40.0f);
    g.setColour (juce::Colour (0xff2a2e38));
    g.drawRect (plotR, 1.0f);

    if (data.viewMode == 0 && ! data.matrix.empty())
    {
        const int n = (int) data.matrix.size();
        const int m = (int) data.matrix[0].size();
        float vmin = data.matrix[0][0];
        float vmax = data.matrix[0][0];
        for (const auto& row : data.matrix)
            for (const float v : row)
            {
                vmin = juce::jmin (vmin, v);
                vmax = juce::jmax (vmax, v);
            }
        const float span = juce::jmax (1.0e-9f, vmax - vmin);
        const float cw = plotR.getWidth() / (float) juce::jmax (1, m);
        const float ch = plotR.getHeight() / (float) juce::jmax (1, n);
        for (int r = 0; r < n; ++r)
        {
            for (int c = 0; c < m && c < (int) data.matrix[(size_t) r].size(); ++c)
            {
                const float t = (data.matrix[(size_t) r][(size_t) c] - vmin) / span;
                g.setColour (heatColour (t));
                g.fillRect (plotR.getX() + (float) c * cw, plotR.getY() + (float) r * ch, cw + 0.5f, ch + 0.5f);
            }
        }
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.setFont (juce::Font (13.0f));
        juce::String sub = "Trial " + juce::String (data.trialIndex);
        if (data.trialLabel >= 0)
            sub += "  label " + juce::String (data.trialLabel);
        if (data.bandIndex > 0)
            sub += "  band " + juce::String (data.bandIndex);
        g.drawText (sub, 8, 6, plotW - 16, 18, juce::Justification::centredLeft, true);
        return true;
    }

    if (data.viewMode != 0 && ! data.scatter.empty())
    {
        float xmin = data.scatter[0].first;
        float xmax = data.scatter[0].first;
        float ymin = data.scatter[0].second;
        float ymax = data.scatter[0].second;
        for (const auto& p : data.scatter)
        {
            xmin = juce::jmin (xmin, p.first);
            xmax = juce::jmax (xmax, p.first);
            ymin = juce::jmin (ymin, p.second);
            ymax = juce::jmax (ymax, p.second);
        }
        for (const auto& p : data.classMeansScatter)
        {
            xmin = juce::jmin (xmin, p.first);
            xmax = juce::jmax (xmax, p.first);
            ymin = juce::jmin (ymin, p.second);
            ymax = juce::jmax (ymax, p.second);
        }
        const float xspan = juce::jmax (1.0e-6f, xmax - xmin);
        const float yspan = juce::jmax (1.0e-6f, ymax - ymin);
        auto mapX = [&] (float x) { return plotR.getX() + (x - xmin) / xspan * plotR.getWidth(); };
        auto mapY = [&] (float y) { return plotR.getBottom() - (y - ymin) / yspan * plotR.getHeight(); };

        for (size_t i = 0; i < data.scatter.size(); ++i)
        {
            const int lab = i < data.scatterLabels.size() ? data.scatterLabels[i] : 0;
            g.setColour (labelColour (lab).withAlpha (0.75f));
            g.fillEllipse (mapX (data.scatter[i].first) - 3.5f, mapY (data.scatter[i].second) - 3.5f, 7.0f, 7.0f);
        }
        if (data.showMeans)
        {
            for (size_t i = 0; i < data.classMeansScatter.size(); ++i)
            {
                const int lab = i < data.classMeansLabels.size() ? data.classMeansLabels[i] : 0;
                const float cx = mapX (data.classMeansScatter[i].first);
                const float cy = mapY (data.classMeansScatter[i].second);
                g.setColour (labelColour (lab));
                const float r = 9.0f;
                juce::Path star;
                for (int k = 0; k < 10; ++k)
                {
                    const float ang = (float) k * juce::MathConstants<float>::pi / 5.0f - juce::MathConstants<float>::halfPi;
                    const float rad = (k % 2 == 0) ? r : r * 0.42f;
                    const float px = cx + std::cos (ang) * rad;
                    const float py = cy + std::sin (ang) * rad;
                    if (k == 0)
                        star.startNewSubPath (px, py);
                    else
                        star.lineTo (px, py);
                }
                star.closeSubPath();
                g.fillPath (star);
            }
        }
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.setFont (juce::Font (13.0f));
        g.drawText ("Tangent space PCA", 8, 6, plotW - 16, 18, juce::Justification::centredLeft, true);
        return true;
    }
    return false;
}
