#include "BuilderAveragingJointRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <algorithm>
#include <cmath>

namespace BuilderAveragingJointRenderer
{
namespace
{
bool blitImageFit (const juce::Image& src, juce::Image& dest, int plotW, int plotH)
{
    if (! src.isValid() || plotW < 4 || plotH < 4)
        return false;

    dest = juce::Image (juce::Image::ARGB, plotW, plotH, true);
    juce::Graphics g (dest);
    g.fillAll (juce::Colour (0xff1a1a1e));

    const float scale = juce::jmin ((float) plotW / (float) src.getWidth(),
                                    (float) plotH / (float) src.getHeight());
    const int dw = (int) std::lround (src.getWidth() * scale);
    const int dh = (int) std::lround (src.getHeight() * scale);
    const int dx = (plotW - dw) / 2;
    const int dy = (plotH - dh) / 2;
    g.drawImage (src, dx, dy, dw, dh, 0, 0, src.getWidth(), src.getHeight());
    return true;
}

void drawButterfly (juce::Graphics& g,
                    const BuilderAveragingMonitorData& data,
                    juce::Rectangle<float> plot)
{
    if (data.timesMs.size() < 2 || data.dataUv.empty())
        return;

    const int nT = (int) data.timesMs.size();
    const float t0 = data.timesMs.front();
    const float t1 = data.timesMs.back();
    const float tSpan = juce::jmax (1.0f, t1 - t0);

    float yMax = 1.0f;
    for (const auto& row : data.dataUv)
        for (float v : row)
            yMax = juce::jmax (yMax, std::abs (v));
    if (yMax < 1.0e-6f)
        yMax = 1.0f;

    const int nCh = (int) data.dataUv.size();
    const float yMid = plot.getCentreY();
    const float yScale = plot.getHeight() * 0.42f / yMax;

    for (int ci = 0; ci < nCh; ++ci)
    {
        const auto& row = data.dataUv[(size_t) ci];
        if ((int) row.size() < nT)
            continue;

        const float hue = (float) ci / (float) juce::jmax (1, nCh);
        const auto col = juce::Colour::fromHSV (hue * 0.55f + 0.05f, 0.55f, 0.92f, 0.75f);

        juce::Path path;
        for (int ti = 0; ti < nT; ++ti)
        {
            const float x = plot.getX() + ((data.timesMs[(size_t) ti] - t0) / tSpan) * plot.getWidth();
            const float y = yMid - row[(size_t) ti] * yScale;
            if (ti == 0)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }
        g.setColour (col);
        g.strokePath (path, juce::PathStrokeType (1.0f));
    }

    g.setColour (juce::Colour (0xff6a6a74));
    g.drawVerticalLine ((int) plot.getX() + (int) ((0.0f - t0) / tSpan * plot.getWidth()),
                        plot.getY(),
                        plot.getBottom());
}

void drawHeader (juce::Graphics& g, juce::Rectangle<float> area, const BuilderAveragingMonitorData& data, float ls)
{
    g.setColour (juce::Colour (0xffc8c8d0));
    g.setFont (juce::FontOptions (16.0f * ls, juce::Font::bold));
    juce::String title = "Evoked";
    if (data.condition.isNotEmpty())
        title += " (" + data.condition + ")";
    title += " n=" + juce::String (data.nEpochs);
    g.drawText (title, area.removeFromTop (18.0f * ls), juce::Justification::centredLeft, true);
}
} // namespace

bool renderAveragingJointPlot (const BuilderAveragingMonitorData& data,
                               const juce::File& jointPngFile,
                               const RenderOptions& options,
                               const int plotW,
                               const int plotH,
                               juce::Image& out)
{
    if (plotW < 8 || plotH < 8 || ! data.valid)
        return false;

    if (options.preferJointPng && data.plotJointOk && jointPngFile.existsAsFile())
    {
        juce::Image png = juce::ImageFileFormat::loadFrom (jointPngFile);
        if (png.isValid())
            return blitImageFit (png, out, plotW, plotH);
    }

    if (! options.drawButterflyFallback)
        return false;

    out = juce::Image (juce::Image::ARGB, plotW, plotH, true);
    juce::Graphics g (out);
    g.fillAll (juce::Colour (0xff1a1a1e));

    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (plotW);
    auto area = juce::Rectangle<float> (0.0f, 0.0f, (float) plotW, (float) plotH).reduced (6.0f);
    drawHeader (g, area, data, ls);
    drawButterfly (g, data, area);

    g.setFont (juce::FontOptions (13.0f * ls));
    g.setColour (juce::Colour (0xff8a8a94));
    if (! data.plotJointOk && data.plotJointRequested)
        g.drawText ("plot_joint unavailable (install matplotlib); butterfly fallback",
                    area.removeFromBottom (12.0f),
                    juce::Justification::centredLeft,
                    true);

    return true;
}
} // namespace BuilderAveragingJointRenderer
