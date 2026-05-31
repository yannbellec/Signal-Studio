#include "BuilderFbcspSelectionRenderer.h"
#include "BuilderMonitorPlotRender.h"

FbcspSelectionData BuilderFbcspSelectionRenderer::loadFromJson (const juce::File& jsonFile)
{
    FbcspSelectionData d;
    if (! jsonFile.existsAsFile())
        return d;
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return d;
    d.valid = (bool) parsed.getProperty ("valid", false);
    d.title = parsed.getProperty ("title", "").toString();
    d.topBandLabel = parsed.getProperty ("top_band_label", "").toString();
    d.nChannels = (int) parsed.getProperty ("n_channels", 0);
    if (auto* labs = parsed.getProperty ("band_labels", juce::var()).getArray())
        for (const auto& v : *labs)
            d.bandLabels.push_back (v.toString());
    if (auto* sc = parsed.getProperty ("band_scores", juce::var()).getArray())
        for (const auto& v : *sc)
            d.bandScores.push_back ((float) (double) v);
    if (auto* pats = parsed.getProperty ("patterns", juce::var()).getArray())
        for (const auto& row : *pats)
            if (auto* w = row.getProperty ("weights", juce::var()).getArray())
            {
                std::vector<float> weights;
                for (const auto& v : *w)
                    weights.push_back ((float) (double) v);
                d.patternWeights.push_back (std::move (weights));
            }
    return d;
}

bool BuilderFbcspSelectionRenderer::render (const FbcspSelectionData& data, const int plotW, const int plotH,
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
    const float headerH = 32.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);
    g.setColour (juce::Colour (0xfff0f0f4));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText ("FBCSP Selection Viewer", titleArea.removeFromTop (headerH * 0.55f),
                juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (13.0f * scale));
    g.setColour (juce::Colour (0xffb8b8c4));
    g.drawText ("Top band: " + data.topBandLabel, titleArea, juce::Justification::centredLeft, true);

    auto barArea = bounds.removeFromTop (bounds.getHeight() * 0.42f).reduced (4.0f * scale);
    const int n = (int) juce::jmin (data.bandScores.size(), data.bandLabels.size());
    if (n > 0)
    {
        const float maxS = juce::jmax (1e-6f, *std::max_element (data.bandScores.begin(), data.bandScores.end()));
        const float barW = barArea.getWidth() / (float) n;
        for (int i = 0; i < n; ++i)
        {
            const float h = (data.bandScores[(size_t) i] / maxS) * barArea.getHeight() * 0.85f;
            const float x = barArea.getX() + (float) i * barW + barW * 0.15f;
            const float w = barW * 0.7f;
            g.setColour (juce::Colour (0xff5eb8ff).withAlpha (0.9f));
            g.fillRect (x, barArea.getBottom() - h, w, h);
            g.setFont (juce::FontOptions (11.0f * scale));
            g.setColour (juce::Colour (0xff9090a0));
            g.drawText (data.bandLabels[(size_t) i],
                        juce::Rectangle<float> (x, barArea.getBottom() + 2.0f, w, 14.0f * scale),
                        juce::Justification::centred, true);
        }
        g.setColour (juce::Colour (0xff3a3e48));
        g.drawRect (barArea, 1.0f);
    }

    auto topoArea = bounds.reduced (4.0f * scale);
    const int nPat = (int) data.patternWeights.size();
    if (nPat > 0 && data.nChannels > 0)
    {
        const int cols = juce::jmin (4, nPat);
        const int rows = (nPat + cols - 1) / cols;
        const float cellW = topoArea.getWidth() / (float) cols;
        const float cellH = topoArea.getHeight() / (float) rows;
        for (int p = 0; p < nPat; ++p)
        {
            const int col = p % cols;
            const int row = p / cols;
            auto cell = juce::Rectangle<float> (
                topoArea.getX() + (float) col * cellW,
                topoArea.getY() + (float) row * cellH,
                cellW - 2.0f,
                cellH - 2.0f);
            const auto& w = data.patternWeights[(size_t) p];
            if ((int) w.size() < data.nChannels)
                continue;
            float vmin = w[0], vmax = w[0];
            for (float v : w)
            {
                vmin = juce::jmin (vmin, v);
                vmax = juce::jmax (vmax, v);
            }
            const float span = juce::jmax (1e-6f, vmax - vmin);
            const int nCh = data.nChannels;
            const int grid = (int) std::ceil (std::sqrt ((float) nCh));
            const float pw = cell.getWidth() / (float) grid;
            const float ph = cell.getHeight() / (float) grid;
            for (int ch = 0; ch < nCh; ++ch)
            {
                const float t = (w[(size_t) ch] - vmin) / span;
                const int gc = ch % grid;
                const int gr = ch / grid;
                g.setColour (juce::Colour::fromHSV (0.58f - t * 0.25f, 0.75f, 0.35f + t * 0.55f, 1.0f));
                g.fillRect (cell.getX() + (float) gc * pw, cell.getY() + (float) gr * ph, pw - 1.0f, ph - 1.0f);
            }
            g.setColour (juce::Colour (0xff606878));
            g.drawRect (cell, 1.0f);
            g.setFont (juce::FontOptions (12.0f * scale));
            g.drawText ("CSP " + juce::String (p), cell.removeFromTop (12.0f * scale),
                        juce::Justification::centredLeft, true);
        }
    }
    return true;
}
