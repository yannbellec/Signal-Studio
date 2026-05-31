#include "BuilderClusterPermutationErpRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <cmath>

namespace BuilderClusterPermutationErpRenderer
{
namespace
{
bool maskAt (const BuilderClusterPermutationMonitorData& data, int ch, int t)
{
    if (data.statMask.empty())
        return true;
    if (ch < 0 || ch >= (int) data.statMask.size())
        return false;
    const auto& row = data.statMask[(size_t) ch];
    if (t < 0 || t >= (int) row.size())
        return false;
    return row[(size_t) t] != 0;
}

void drawMaskedButterfly (juce::Graphics& g,
                         const BuilderClusterPermutationMonitorData& data,
                         juce::Rectangle<float> plot)
{
    const auto& w = data.waveform;
    if (w.timesMs.size() < 2 || w.dataUv.empty())
        return;

    const int nT = (int) w.timesMs.size();
    const float t0 = w.timesMs.front();
    const float t1 = w.timesMs.back();
    const float tSpan = juce::jmax (1.0f, t1 - t0);

    float yMax = 1.0f;
    for (const auto& row : w.dataUv)
        for (float v : row)
            yMax = juce::jmax (yMax, std::abs (v));
    if (yMax < 1.0e-6f)
        yMax = 1.0f;

    const int nCh = (int) w.dataUv.size();
    const float yMid = plot.getCentreY();
    const float yScale = plot.getHeight() * 0.42f / yMax;

    for (int ci = 0; ci < nCh; ++ci)
    {
        const auto& row = w.dataUv[(size_t) ci];
        if ((int) row.size() < nT)
            continue;

        juce::Path pathSig;
        juce::Path pathNs;
        bool inSig = false;
        bool inNs = false;

        for (int ti = 0; ti < nT; ++ti)
        {
            const float x = plot.getX() + ((w.timesMs[(size_t) ti] - t0) / tSpan) * plot.getWidth();
            const float y = yMid - row[(size_t) ti] * yScale;
            const bool sig = maskAt (data, ci, ti);

            if (sig)
            {
                if (! inSig)
                {
                    pathSig.startNewSubPath (x, y);
                    inSig = true;
                }
                else
                    pathSig.lineTo (x, y);
                inNs = false;
            }
            else
            {
                if (! inNs)
                {
                    pathNs.startNewSubPath (x, y);
                    inNs = true;
                }
                else
                    pathNs.lineTo (x, y);
                inSig = false;
            }
        }

        const float hue = (float) ci / (float) juce::jmax (1, nCh);
        const auto colSig = juce::Colour::fromHSV (hue * 0.55f + 0.05f, 0.65f, 0.95f, 0.9f);
        const auto colNs = juce::Colour (0xff4a4a52).withAlpha (0.22f);

        if (! pathSig.isEmpty())
        {
            g.setColour (colSig);
            g.strokePath (pathSig, juce::PathStrokeType (1.4f));
        }
        if (! pathNs.isEmpty())
        {
            g.setColour (colNs);
            g.strokePath (pathNs, juce::PathStrokeType (0.8f));
        }
    }

    g.setColour (juce::Colour (0xff6a6a74));
    const int zeroX = (int) plot.getX() + (int) ((0.0f - t0) / tSpan * plot.getWidth());
    g.drawVerticalLine (zeroX, plot.getY(), plot.getBottom());
}

void drawHeader (juce::Graphics& g, juce::Rectangle<float> area, const BuilderClusterPermutationMonitorData& data, float ls)
{
    g.setColour (juce::Colour (0xffc8c8d0));
    g.setFont (juce::FontOptions (16.0f * ls, juce::Font::bold));
    juce::String title = "Cluster perm (A-B)";
    if (data.conditionA.isNotEmpty() || data.conditionB.isNotEmpty())
        title += " " + data.conditionA + " vs " + data.conditionB;
    title += "  p<" + juce::String (data.pValueThreshold, 2);
    title += "  n=" + juce::String (data.nPermutations);
    title += "  sig=" + juce::String (data.nSignificantClusters);
    g.drawText (title, area.removeFromTop (18.0f * ls), juce::Justification::centredLeft, true);

    g.setFont (juce::FontOptions (13.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xff8a8a94));
    const int pct = (int) std::lround (data.maskCoverage * 100.0f);
    g.drawText ("Colored = significant (mask 1); gray = non-significant (mask 0). Coverage "
                + juce::String (pct) + "%",
                area.removeFromTop (15.0f * ls),
                juce::Justification::centredLeft,
                true);
}
} // namespace

bool renderMaskedErpPlot (const BuilderClusterPermutationMonitorData& data,
                          const BuilderErpRenderer::RenderOptions&,
                          const int widthPx,
                          const int heightPx,
                          juce::Image& outImage)
{
    outImage = juce::Image (juce::Image::ARGB, juce::jmax (160, widthPx), juce::jmax (120, heightPx), true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1a1a1e));

    if (! data.valid())
        return false;

    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (juce::jmax (160, widthPx));
    auto bounds = outImage.getBounds().toFloat().reduced (6.0f);
    drawHeader (g, bounds.removeFromTop (36.0f * ls), data, ls);
    drawMaskedButterfly (g, data, bounds.reduced (2.0f));

    return true;
}
} // namespace BuilderClusterPermutationErpRenderer
