#include "BuilderScatterRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace BuilderScatterRenderer
{
namespace
{
constexpr int kImgW = 320;
constexpr int kImgH = 160;
constexpr int kMarginL = 36;
constexpr int kMarginR = 10;
constexpr int kMarginT = 14;
constexpr int kMarginB = 22;

juce::Colour classColour (int classId)
{
    return classId == 0 ? juce::Colour (0xff5a9fd4) : juce::Colour (0xffe8a04c);
}

void drawEllipseForClass (juce::Graphics& g,
                          const std::vector<CspEngine::ScatterPoint>& points,
                          int classId,
                          float plotX,
                          float plotY,
                          float plotW,
                          float plotH,
                          double xMin,
                          double xMax,
                          double yMin,
                          double yMax)
{
    double sx = 0, sy = 0, sxx = 0, syy = 0, sxy = 0;
    int n = 0;
    for (const auto& p : points)
    {
        if (p.classId != classId)
            continue;
        sx += p.x;
        sy += p.y;
        sxx += p.x * p.x;
        syy += p.y * p.y;
        sxy += p.x * p.y;
        ++n;
    }
    if (n < 3)
        return;

    const double mx = sx / (double) n;
    const double my = sy / (double) n;
    double vx = sxx / (double) n - mx * mx;
    double vy = syy / (double) n - my * my;
    vx = juce::jmax (vx, 1.0e-12);
    vy = juce::jmax (vy, 1.0e-12);

    const float cx = plotX + (float) ((mx - xMin) / (xMax - xMin)) * plotW;
    const float cy = plotY + plotH - (float) ((my - yMin) / (yMax - yMin)) * plotH;
    const float rx = (float) (std::sqrt (vx) / (xMax - xMin)) * plotW * 1.5f;
    const float ry = (float) (std::sqrt (vy) / (yMax - yMin)) * plotH * 1.5f;

    g.setColour (classColour (classId).withAlpha (0.22f));
    g.drawEllipse (cx - rx, cy - ry, rx * 2.0f, ry * 2.0f, 1.0f);
}

void mapPoint (const CspEngine::ScatterPoint& p,
               float plotX,
               float plotY,
               float plotW,
               float plotH,
               double xMin,
               double xMax,
               double yMin,
               double yMax,
               float& outX,
               float& outY)
{
    outX = plotX + (float) ((p.x - xMin) / (xMax - xMin)) * plotW;
    outY = plotY + plotH - (float) ((p.y - yMin) / (yMax - yMin)) * plotH;
}
} // namespace

void resolveDefaultScatterAxes (const std::vector<Recording::Channel>& channels,
                                int& axisXOut,
                                int& axisYOut,
                                juce::String& labelXOut,
                                juce::String& labelYOut)
{
    std::vector<int> usable;
    std::vector<int> cspIdx;
    for (int i = 0; i < (int) channels.size(); ++i)
    {
        if (channels[(size_t) i].excluded || channels[(size_t) i].samples.size() < 8)
            continue;
        usable.push_back (i);
        if (channels[(size_t) i].name.trim().toUpperCase().startsWith ("CSP"))
            cspIdx.push_back ((int) usable.size() - 1);
    }

    int ax = 0;
    int ay = usable.size() > 1 ? 1 : 0;
    if (cspIdx.size() >= 2)
    {
        ax = cspIdx[0];
        ay = cspIdx[1];
    }

    axisXOut = ax;
    axisYOut = ay;
    const int chX = usable.empty() ? 0 : usable[(size_t) ax];
    const int chY = usable.size() > (size_t) ay ? usable[(size_t) ay] : chX;
    labelXOut = channels[(size_t) chX].name.isEmpty() ? "Ch 1" : channels[(size_t) chX].name;
    labelYOut = channels[(size_t) chY].name.isEmpty() ? "Ch 2" : channels[(size_t) chY].name;
}

bool renderScatterPlot (const std::vector<Recording::Channel>& channels,
                        double sampleRate,
                        const std::vector<Recording::Marker>& markers,
                        double totalDurationSec,
                        const RenderOptions& options,
                        const int widthPx,
                        const int heightPx,
                        juce::Image& outImage)
{
    CspEngine::ScatterAxisOptions axes;
    axes.channelIndexX = options.axisChannelIndexX;
    axes.channelIndexY = options.axisChannelIndexY;
    axes.log10Power = options.log10Power;

    const auto points = CspEngine::computeLabeledScatterPoints (
        channels, sampleRate, options.cspParams, markers, totalDurationSec, axes);

    if (points.size() < 2)
        return false;

    double xMin = std::numeric_limits<double>::max();
    double xMax = std::numeric_limits<double>::lowest();
    double yMin = std::numeric_limits<double>::max();
    double yMax = std::numeric_limits<double>::lowest();
    for (const auto& p : points)
    {
        xMin = std::min (xMin, p.x);
        xMax = std::max (xMax, p.x);
        yMin = std::min (yMin, p.y);
        yMax = std::max (yMax, p.y);
    }
    if (xMax <= xMin)
        xMax = xMin + 1.0;
    if (yMax <= yMin)
        yMax = yMin + 1.0;

    const double padX = (xMax - xMin) * 0.08;
    const double padY = (yMax - yMin) * 0.08;
    xMin -= padX;
    xMax += padX;
    yMin -= padY;
    yMax += padY;

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (96, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround ((float) kMarginL * ls);
    const int marginR = (int) std::lround ((float) kMarginR * ls);
    const int marginT = (int) std::lround ((float) kMarginT * ls);
    const int marginB = (int) std::lround ((float) kMarginB * ls);

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff141416));

    const float plotX = (float) marginL;
    const float plotY = (float) marginT;
    const float plotW = (float) (imgW - marginL - marginR);
    const float plotH = (float) (imgH - marginT - marginB);

    g.setColour (juce::Colour (0xff2a2a30));
    g.fillRect (plotX, plotY, plotW, plotH);

    g.setColour (juce::Colour (0xff3a3a42));
    for (int i = 1; i < 4; ++i)
    {
        const float fx = plotX + plotW * (float) i / 4.0f;
        const float fy = plotY + plotH * (float) i / 4.0f;
        g.drawVerticalLine ((int) fx, plotY, plotY + plotH);
        g.drawHorizontalLine ((int) fy, plotX, plotX + plotW);
    }

    if (options.showEllipses)
    {
        drawEllipseForClass (g, points, 0, plotX, plotY, plotW, plotH, xMin, xMax, yMin, yMax);
        drawEllipseForClass (g, points, 1, plotX, plotY, plotW, plotH, xMin, xMax, yMin, yMax);
    }

    for (const auto& p : points)
    {
        float px = 0, py = 0;
        mapPoint (p, plotX, plotY, plotW, plotH, xMin, xMax, yMin, yMax, px, py);
        g.setColour (classColour (p.classId));
        g.fillEllipse (px - 3.0f, py - 3.0f, 6.0f, 6.0f);
    }

    g.setColour (juce::Colour (0xff909098));
    g.setFont (juce::FontOptions (13.0f * ls));
    const juce::String xLab = options.axisLabelX.isEmpty() ? "X" : options.axisLabelX;
    const juce::String yLab = options.axisLabelY.isEmpty() ? "Y" : options.axisLabelY;
    g.drawText (xLab, (int) plotX, kImgH - kMarginB + 2, (int) plotW, kMarginB - 2,
                juce::Justification::centred, true);

    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (
        -juce::MathConstants<float>::halfPi, 4.0f, plotY + plotH * 0.5f));
    g.drawText (yLab, -((int) plotH / 2), 0, (int) plotH, 12, juce::Justification::centred, true);
    g.restoreState();

    g.setColour (classColour (0));
    g.fillEllipse (plotX + plotW - 36.0f, plotY + 4.0f, 6.0f, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.drawText ("A", (int) (plotX + plotW - 28), (int) (plotY + 2), 20, 10, juce::Justification::left, true);
    g.setColour (classColour (1));
    g.fillEllipse (plotX + plotW - 36.0f, plotY + 14.0f, 6.0f, 6.0f);
    g.setColour (juce::Colours::white.withAlpha (0.85f));
    g.drawText ("B", (int) (plotX + plotW - 28), (int) (plotY + 12), 20, 10, juce::Justification::left, true);

    g.drawText ("n=" + juce::String ((int) points.size()),
                (int) plotX, (int) (plotY + 2), (int) plotW - 40, 10, juce::Justification::left, true);

    return true;
}
} // namespace BuilderScatterRenderer
