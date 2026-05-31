#include "BuilderMneThresholdMonitorRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <algorithm>
#include <cmath>

namespace BuilderMneThresholdMonitorRenderer
{
namespace
{
struct UsableChannel
{
    int index = 0;
    juce::String name;
    const std::vector<float>* samples = nullptr;
};

std::vector<UsableChannel> collectChannels (const std::vector<Recording::Channel>& channels)
{
    std::vector<UsableChannel> out;
    out.reserve (channels.size());
    for (int i = 0; i < (int) channels.size(); ++i)
    {
        if (channels[(size_t) i].excluded)
            continue;
        const auto& src = ! channels[(size_t) i].samples.empty() ? channels[(size_t) i].samples
                                                                   : channels[(size_t) i].originalSamples;
        if (src.size() < 8)
            continue;
        out.push_back ({ i, channels[(size_t) i].name, &src });
    }
    return out;
}

const UsableChannel* pickChannel (const std::vector<UsableChannel>& usable, int channelIndex)
{
    if (usable.empty())
        return nullptr;
    for (const auto& u : usable)
        if (u.index == channelIndex)
            return &u;
    return &usable[0];
}

bool isEpochDropped (const BuilderThresholdMonitorData& data, int epochIdx)
{
    for (int d : data.droppedEpochIndices)
        if (d == epochIdx)
            return true;
    return false;
}

void drawBadOverlays (juce::Graphics& g,
                      const juce::Rectangle<float>& plot,
                      double durationSec,
                      const BuilderThresholdMonitorData& data,
                      int onlyEpochIndex = -1)
{
    const auto badCol = juce::Colour (0x55ff6068);
    const auto dropCol = juce::Colour (0x44ff3038);

    for (const auto& seg : data.badSegments)
    {
        if (durationSec <= 0.0)
            continue;
        const float x0 = plot.getX() + (float) (seg.onsetSec / durationSec) * plot.getWidth();
        const float x1 = plot.getX()
                         + (float) ((seg.onsetSec + seg.durationSec) / durationSec) * plot.getWidth();
        g.setColour (badCol);
        g.fillRect (x0, plot.getY(), juce::jmax (2.0f, x1 - x0), plot.getHeight());
    }

    for (size_t ei = 0; ei < data.epochOnsetsSec.size(); ++ei)
    {
        if (! isEpochDropped (data, (int) ei))
            continue;
        if (onlyEpochIndex >= 0 && (int) ei != onlyEpochIndex)
            continue;
        const double t0 = data.epochOnsetsSec[ei] + (double) data.tminSec;
        const double t1 = data.epochOnsetsSec[ei] + (double) data.tmaxSec;
        if (durationSec <= 0.0)
            continue;
        const float x0 = plot.getX() + (float) (t0 / durationSec) * plot.getWidth();
        const float x1 = plot.getX() + (float) (t1 / durationSec) * plot.getWidth();
        g.setColour (dropCol);
        g.fillRect (x0, plot.getY(), juce::jmax (2.0f, x1 - x0), plot.getHeight());
    }
}

void drawThresholdGuides (juce::Graphics& g,
                          const juce::Rectangle<float>& plot,
                          float yMid,
                          float yScale,
                          float peakRejectUv,
                          float flatRejectUv,
                          float ls = 1.0f)
{
    if (peakRejectUv <= 0.0f)
        return;

    const float yHi = yMid - peakRejectUv * yScale;
    const float yLo = yMid + peakRejectUv * yScale;
    const auto col = juce::Colour (0x99e8b060);
    g.setColour (col);
    const float dash[] = { 5.0f, 4.0f };
    g.drawDashedLine ({ plot.getX(), yHi, plot.getRight(), yHi }, dash, 2);
    g.drawDashedLine ({ plot.getX(), yLo, plot.getRight(), yLo }, dash, 2);

    if (flatRejectUv > 0.0f)
    {
        const float yFlatHi = yMid - flatRejectUv * yScale;
        const float yFlatLo = yMid + flatRejectUv * yScale;
        g.setColour (juce::Colour (0x66a0a8b8));
        g.drawDashedLine ({ plot.getX(), yFlatHi, plot.getRight(), yFlatHi }, dash, 2);
        g.drawDashedLine ({ plot.getX(), yFlatLo, plot.getRight(), yFlatLo }, dash, 2);
    }

    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::plain));
    g.setColour (col.withAlpha (0.95f));
    g.drawText ("peak " + juce::String (peakRejectUv, 0) + " uV",
                (int) plot.getRight() - (int) (60.0f * ls), (int) yHi - (int) (12.0f * ls), (int) (58.0f * ls), (int) (12.0f * ls), juce::Justification::centredRight);
}

void drawTraceWindow (juce::Graphics& g,
                      const juce::Rectangle<float>& plot,
                      const UsableChannel& uc,
                      int sampleStart,
                      int sampleEnd,
                      double windowDurationSec,
                      juce::Colour traceCol,
                      float strokeW,
                      float peakRejectUv,
                      float flatRejectUv)
{
    const auto& src = *uc.samples;
    const int n = (int) src.size();
    const int start = juce::jlimit (0, n - 1, sampleStart);
    const int end = juce::jlimit (start + 1, n, sampleEnd);
    const int len = end - start;
    if (len < 2 || windowDurationSec <= 0.0)
        return;

    float minV = src[(size_t) start], maxV = src[(size_t) start];
    for (int i = start; i < end; i += juce::jmax (1, len / 2000))
    {
        minV = juce::jmin (minV, src[(size_t) i]);
        maxV = juce::jmax (maxV, src[(size_t) i]);
    }
    const float amp = juce::jmax (1.0f, (maxV - minV) * 0.5f);
    const float mid = (maxV + minV) * 0.5f;
    const float yMid = plot.getCentreY();
    const float yScale = plot.getHeight() * 0.44f / amp;

    juce::Path path;
    const int plotW = juce::jmax (8, (int) plot.getWidth());
    bool started = false;
    for (int px = 0; px < plotW; ++px)
    {
        const int si = start + juce::jlimit (0, len - 1, px * len / plotW);
        const float t = plot.getX() + (float) px;
        const float y = yMid - (src[(size_t) si] - mid) * yScale;
        if (! started)
        {
            path.startNewSubPath (t, y);
            started = true;
        }
        else
            path.lineTo (t, y);
    }
    g.setColour (traceCol);
    g.strokePath (path, juce::PathStrokeType (strokeW));

    if (peakRejectUv > 0.0f)
        drawThresholdGuides (g, plot, yMid, yScale, peakRejectUv, flatRejectUv);
}

void drawContinuousChannel (juce::Graphics& g,
                          const juce::Rectangle<float>& plot,
                          const UsableChannel& uc,
                          double sampleRate,
                          double durationSec,
                          const BuilderThresholdMonitorData& data,
                          float peakRejectUv,
                          float flatRejectUv)
{
    drawTraceWindow (g,
                     plot,
                     uc,
                     0,
                     (int) uc.samples->size(),
                     durationSec,
                     juce::Colour (0xff9ed4ff),
                     1.15f,
                     peakRejectUv,
                     flatRejectUv);
    drawBadOverlays (g, plot, durationSec, data);
}

void drawEpochChannel (juce::Graphics& g,
                       const juce::Rectangle<float>& plot,
                       const UsableChannel& uc,
                       double sampleRate,
                       const BuilderThresholdMonitorData& data,
                       int epochIndex,
                       float peakRejectUv,
                       float flatRejectUv)
{
    if (epochIndex < 0 || epochIndex >= (int) data.epochOnsetsSec.size())
        return;

    const double onset = data.epochOnsetsSec[(size_t) epochIndex];
    const int i0 = (int) std::floor ((onset + (double) data.tminSec) * sampleRate);
    const int i1 = (int) std::ceil ((onset + (double) data.tmaxSec) * sampleRate);
    const double winSec = (double) data.tmaxSec - (double) data.tminSec;

    drawTraceWindow (g,
                     plot,
                     uc,
                     i0,
                     i1,
                     juce::jmax (0.01, winSec),
                     juce::Colour (0xff9ed4ff),
                     1.15f,
                     peakRejectUv,
                     flatRejectUv);

    if (isEpochDropped (data, epochIndex))
    {
        g.setColour (juce::Colour (0x55ff4048));
        g.fillRect (plot);
    }
}
} // namespace

bool renderThresholdMonitor (const std::vector<Recording::Channel>& channels,
                             const double sampleRate,
                             const BuilderThresholdMonitorData& data,
                             const RenderOptions& options,
                             const int widthPx,
                             const int heightPx,
                             juce::Image& outImage)
{
    if (! data.valid || channels.empty() || sampleRate <= 0.0)
        return false;

    const auto usable = collectChannels (channels);
    if (usable.empty())
        return false;

    const UsableChannel* uc = pickChannel (usable, options.channelIndex);
    if (uc == nullptr)
        return false;

    const int nSamp = (int) uc->samples->size();
    const double durationSec = (double) nSamp / sampleRate;

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (120, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround (36.0f * ls);
    const int marginR = (int) std::lround (8.0f * ls);
    const int marginT = (int) std::lround (14.0f * ls);
    const int marginB = (int) std::lround (18.0f * ls);

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff121218));

    const auto plot = juce::Rectangle<float> ((float) marginL,
                                              (float) marginT,
                                              (float) (imgW - marginL - marginR),
                                              (float) (imgH - marginT - marginB));

    const int epIdx = juce::jlimit (0,
                                    juce::jmax (0, (int) data.epochOnsetsSec.size() - 1),
                                    options.epochIndex);

    if (options.inspectMode == InspectMode::epoch)
        drawEpochChannel (g, plot, *uc, sampleRate, data, epIdx, options.peakRejectUv, options.flatRejectUv);
    else
        drawContinuousChannel (g, plot, *uc, sampleRate, durationSec, data, options.peakRejectUv, options.flatRejectUv);

    g.setFont (juce::FontOptions (11.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xffa8a8b0));

    if (options.inspectMode == InspectMode::epoch)
    {
        g.drawText ("0 ms",
                    (int) plot.getX() - 2, (int) plot.getBottom() + 2, 40, 12,
                    juce::Justification::centred);
        const int winMs = (int) std::lround (((double) data.tmaxSec - (double) data.tminSec) * 1000.0);
        g.drawText (juce::String (winMs) + " ms",
                    (int) plot.getRight() - 44, (int) plot.getBottom() + 2, 48, 12,
                    juce::Justification::centred);
    }
    else
    {
        g.drawText ("0 s", (int) plot.getX() - 2, (int) plot.getBottom() + 2, 32, 12, juce::Justification::centred);
        g.drawText (juce::String (durationSec, 1) + " s",
                    (int) plot.getRight() - 36, (int) plot.getBottom() + 2, 40, 12,
                    juce::Justification::centred);
    }

    juce::String cap;
    if (options.inspectMode == InspectMode::epoch)
    {
        cap = "Epoch " + juce::String (epIdx + 1) + " / "
              + juce::String (juce::jmax (1, (int) data.epochOnsetsSec.size()));
        if (isEpochDropped (data, epIdx))
            cap += " dropped";
    }
    else
    {
        cap = "Full session " + juce::String (durationSec, 1) + " s";
        if (! data.droppedEpochIndices.empty())
            cap += ", red = rejected epochs";
    }

    if (uc->name.isNotEmpty())
        cap += " - " + uc->name;
    else
        cap += " - Ch " + juce::String (uc->index + 1);

    g.drawText (cap, (int) plot.getX(), 2, (int) plot.getWidth(), 10, juce::Justification::centredRight);

    return true;
}
} // namespace BuilderMneThresholdMonitorRenderer
