#include "BuilderFunctionalConnectivityRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace BuilderFunctionalConnectivityRenderer
{
namespace
{
juce::Colour viridisColour (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    const float r = juce::jlimit (0.0f, 1.0f, 0.15f + 0.75f * t);
    const float g = juce::jlimit (0.0f, 1.0f, 0.05f + 0.85f * std::sin (t * juce::MathConstants<float>::pi * 0.5f));
    const float b = juce::jlimit (0.0f, 1.0f, 0.25f + 0.55f * (1.0f - t));
    return juce::Colour::fromFloatRGBA (r, g, b, 1.0f);
}

juce::Colour jetColour (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    const float r = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 3.0f));
    const float g = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 2.0f));
    const float b = juce::jlimit (0.0f, 1.0f, 1.5f - std::abs (4.0f * t - 1.0f));
    return juce::Colour::fromFloatRGBA (r, g, b, 1.0f);
}

juce::Colour divergingColour (float t)
{
    t = juce::jlimit (0.0f, 1.0f, t);
    if (t < 0.5f)
        return juce::Colour (0xff2166ac).interpolatedWith (juce::Colour (0xfff7f7f7), t * 2.0f);
    return juce::Colour (0xfff7f7f7).interpolatedWith (juce::Colour (0xffb2182b), (t - 0.5f) * 2.0f);
}

juce::Colour mapColour (int cmap, float t, bool diverging)
{
    if (diverging)
        return divergingColour (t);
    if (cmap == 1)
        return jetColour (t);
    if (cmap == 2)
        return juce::Colour (0xff440154).interpolatedWith (juce::Colour (0xfffde725), t);
    return viridisColour (t);
}

bool loadPngIntoImage (const juce::File& png, juce::Image& out, int targetW, int heightPx)
{
    if (! png.existsAsFile())
        return false;
    const auto src = juce::ImageFileFormat::loadFrom (png);
    if (! src.isValid())
        return false;
    const int wantW = juce::jmax (targetW, 1);
    const int wantH = juce::jmax (heightPx, 1);
    out = BuilderMonitorPlotRender::resampleAspectFit (src, wantW, wantH);
    return out.isValid();
}

bool drawMatrixHeatmap (const BuilderFunctionalConnectivityMonitorData& data,
                        const RenderOptions& options,
                        int widthPx,
                        int heightPx,
                        juce::Image& outImage)
{
    if (data.matrix.empty() || data.matrix[0].empty())
        return false;

    const int n = (int) data.matrix.size();
    const int imgW = juce::jmax (200, widthPx);
    const int imgH = juce::jmax (160, heightPx);
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);

    float zMin = std::numeric_limits<float>::infinity();
    float zMax = -std::numeric_limits<float>::infinity();
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (j < (int) data.matrix[(size_t) i].size())
            {
                const float v = data.matrix[(size_t) i][(size_t) j];
                zMin = juce::jmin (zMin, v);
                zMax = juce::jmax (zMax, v);
            }
    if (! std::isfinite (zMin) || ! std::isfinite (zMax))
        return false;

    const bool diverging = zMin < -0.05f;
    const float absLim = juce::jmax (std::abs (zMin), std::abs (zMax));
    const float vMin = diverging ? -juce::jmax (absLim, 1e-6f) : 0.0f;
    const float vMax = diverging ? -vMin : juce::jmax (zMax, 1.0f);

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff0e0e12));

    auto bounds = juce::Rectangle<float> (0.0f, 0.0f, (float) imgW, (float) imgH).reduced (6.0f * scale);
    const float headerH = 34.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);

    g.setColour (juce::Colour (0xffe8e8ec));
    g.setFont (juce::FontOptions (16.0f * scale, juce::Font::bold));
    g.drawText ("Functional connectivity", titleArea.removeFromTop (18.0f * scale),
                juce::Justification::centredLeft, true);

    g.setFont (juce::FontOptions (13.0f * scale));
    g.setColour (juce::Colour (0xffa0a0ac));
    juce::String sub = data.methodLabel;
    if (sub.isEmpty())
        sub = data.method;
    if (data.method != "attention")
        sub += "  |  " + data.band + " (" + juce::String (data.fminHz, 0) + "-" + juce::String (data.fmaxHz, 0) + " Hz)";
    g.drawText (sub, titleArea, juce::Justification::centredLeft, true);

    const float labelColW = 44.0f * scale;
    const float labelRowH = 22.0f * scale;
    const float colorBarW = 18.0f * scale;
    auto heat = bounds.reduced (1.0f);
    heat.removeFromLeft (labelColW);
    heat.removeFromBottom (labelRowH);
    heat.removeFromRight (colorBarW + 6.0f * scale);

    const float side = juce::jmax (80.0f, juce::jmin (heat.getWidth(), heat.getHeight()));
    const float ox = heat.getX() + (heat.getWidth() - side) * 0.5f;
    const float oy = heat.getY() + (heat.getHeight() - side) * 0.5f;
    heat = { ox, oy, side, side };

    juce::Image::BitmapData bmp (outImage, juce::Image::BitmapData::writeOnly);
    for (int py = 0; py < (int) side; ++py)
    {
        const int ri = juce::jlimit (0, n - 1, (int) ((float) py * (float) n / side));
        for (int px = 0; px < (int) side; ++px)
        {
            const int ci = juce::jlimit (0, n - 1, (int) ((float) px * (float) n / side));
            float v = 0.0f;
            if (ri < n && ci < (int) data.matrix[(size_t) ri].size())
                v = data.matrix[(size_t) ri][(size_t) ci];
            const float t = diverging ? (v - vMin) / (vMax - vMin) : (v - vMin) / juce::jmax (vMax - vMin, 1e-6f);
            bmp.setPixelColour ((int) heat.getX() + px, (int) heat.getY() + py,
                                mapColour (options.colormap, juce::jlimit (0.0f, 1.0f, t), diverging));
        }
    }

    g.setColour (juce::Colour (0xff2a2a34));
    g.drawRect (heat, 1.0f * scale);

    const int step = juce::jmax (1, n / 10);
    const float tickFs = juce::jmax (11.0f, juce::jmin (14.0f, 14.0f * scale * 28.0f / (float) juce::jmax (n, 1)));
    g.setFont (juce::FontOptions (tickFs));
    g.setColour (juce::Colour (0xffb8b8c4));
    for (int i = 0; i < n; i += step)
    {
        const juce::String lab = i < (int) data.chNames.size() ? data.chNames[(size_t) i] : ("Ch" + juce::String (i + 1));
        const int x = (int) (heat.getX() + (float) i * heat.getWidth() / (float) juce::jmax (1, n - 1));
        const int y = (int) (heat.getY() + (float) i * heat.getHeight() / (float) juce::jmax (1, n - 1));
        g.drawText (lab, x - 24, (int) heat.getBottom() + 2, 48, (int) labelRowH - 2, juce::Justification::centred, true);
        g.drawText (lab, (int) heat.getX() - labelColW + 2, y - 8, (int) labelColW - 4, 16, juce::Justification::centredRight, true);
    }

    const auto bar = juce::Rectangle<float> (heat.getRight() + 4.0f * scale, heat.getY(),
                                             colorBarW, heat.getHeight());
    for (int py = 0; py < (int) bar.getHeight(); ++py)
    {
        const float t = 1.0f - (float) py / juce::jmax (1.0f, bar.getHeight() - 1.0f);
        for (int px = 0; px < (int) bar.getWidth(); ++px)
            bmp.setPixelColour ((int) bar.getX() + px, (int) bar.getY() + py,
                                mapColour (options.colormap, t, diverging));
    }
    g.setColour (juce::Colour (0xff808088));
    g.setFont (juce::FontOptions (11.0f * scale));
    g.drawText (diverging ? "+" : "1", (int) bar.getX() - 2, (int) bar.getY() - 1, (int) bar.getWidth() + 4, 10,
                juce::Justification::centred, true);
    g.drawText (diverging ? "0" : "0", (int) bar.getX() - 2, (int) bar.getCentreY() - 5, (int) bar.getWidth() + 4, 10,
                juce::Justification::centred, true);
    g.drawText (diverging ? "-" : "0", (int) bar.getX() - 2, (int) bar.getBottom() - 9, (int) bar.getWidth() + 4, 10,
                juce::Justification::centred, true);

    return true;
}
} // namespace

bool renderFunctionalConnectivity (const BuilderFunctionalConnectivityMonitorData& data,
                                   const juce::File& heatmapPng,
                                   const juce::File& chordPng,
                                   const RenderOptions& options,
                                   const int widthPx,
                                   const int heightPx,
                                   juce::Image& outImage)
{
    const bool wantChord = options.viewMode == 1;

    if (data.valid && ! data.matrix.empty() && ! wantChord)
        return drawMatrixHeatmap (data, options, widthPx, heightPx, outImage);

    if (options.preferCachedPng)
    {
        const auto& png = wantChord ? chordPng : heatmapPng;
        if (loadPngIntoImage (png, outImage, widthPx, heightPx))
            return true;
        if (! wantChord && chordPng.existsAsFile() && loadPngIntoImage (chordPng, outImage, widthPx, heightPx))
            return true;
    }

    if (data.valid && ! data.matrix.empty())
        return drawMatrixHeatmap (data, options, widthPx, heightPx, outImage);

    if (wantChord && chordPng.existsAsFile())
        return loadPngIntoImage (chordPng, outImage, widthPx, heightPx);

    if (heatmapPng.existsAsFile())
        return loadPngIntoImage (heatmapPng, outImage, widthPx, heightPx);

    return false;
}
} // namespace BuilderFunctionalConnectivityRenderer
