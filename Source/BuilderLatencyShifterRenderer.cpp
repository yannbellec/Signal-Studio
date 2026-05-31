#include "BuilderLatencyShifterRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "Tools/LatencyShifter.h"
#include <limits>

namespace BuilderLatencyShifterRenderer
{
namespace
{
constexpr double kShiftFractionOfChart = 0.38;

struct PreviewEvent
{
    double beforeSec = 0.0;
    double afterSec = 0.0;
    int indexInFile = 0;
};

std::vector<double> matchingTimes (const std::vector<Recording::Marker>& markers,
                                    const juce::String& targetLabel)
{
    std::vector<double> times;
    for (const auto& m : markers)
    {
        if (! LatencyShifter::markerMatchesTarget (m.text, targetLabel))
            continue;
        times.push_back (m.time);
    }
    std::sort (times.begin(), times.end());
    return times;
}

size_t pickExemplarIndex (const std::vector<double>& times)
{
    if (times.size() <= 1)
        return 0;

    size_t best = 0;
    double bestGap = std::numeric_limits<double>::max();
    for (size_t i = 0; i + 1 < times.size(); ++i)
    {
        const double gap = times[i + 1] - times[i];
        if (gap < bestGap)
        {
            bestGap = gap;
            best = i;
        }
    }
    return best;
}

PreviewEvent buildExemplar (const std::vector<double>& times, const double offsetSec)
{
    PreviewEvent ev;
    if (times.empty())
        return ev;

    const size_t idx = pickExemplarIndex (times);
    ev.indexInFile = (int) idx + 1;
    ev.beforeSec = times[idx];
    ev.afterSec = ev.beforeSec + offsetSec;
    return ev;
}

struct ViewRange
{
    double startSec = 0.0;
    double endSec = 1.0;
};

ViewRange viewRangeForShift (const PreviewEvent& ev, const float offsetMs)
{
    ViewRange vr;
    const double offsetSec = std::abs ((double) offsetMs / 1000.0);
    const double windowSpan = juce::jmax (0.10, offsetSec / kShiftFractionOfChart);
    const double mid = (ev.beforeSec + ev.afterSec) * 0.5;
    vr.startSec = juce::jmax (0.0, mid - windowSpan * 0.5);
    vr.endSec = vr.startSec + windowSpan;
    return vr;
}

float timeToX (const double timeSec, const ViewRange& vr, juce::Rectangle<float> chart)
{
    const double span = juce::jmax (0.001, vr.endSec - vr.startSec);
    return chart.getX() + (float) ((timeSec - vr.startSec) / span) * chart.getWidth();
}

void drawTimeAxis (juce::Graphics& g, juce::Rectangle<float> chart, const ViewRange& vr, const float ls)
{
    g.setColour (juce::Colour (0xff2e2e34));
    for (int i = 1; i < 4; ++i)
    {
        const float x = chart.getX() + chart.getWidth() * (float) i / 4.0f;
        g.drawVerticalLine ((int) std::lround (x), (int) chart.getY(), (int) chart.getBottom());
    }

    g.setColour (juce::Colour (0xff45454e));
    g.drawLine (chart.getX(), chart.getBottom(), chart.getRight(), chart.getBottom(), 1.0f * ls);

    auto fmt = [] (double t) -> juce::String
    {
        return juce::String (t, 3) + "s";
    };

    g.setFont (juce::FontOptions (11.0f * ls));
    g.setColour (juce::Colour (0xff6a6a74));
    g.drawText (fmt (vr.startSec),
                chart.withWidth (44.0f * ls),
                juce::Justification::centredLeft,
                true);
    g.drawText (fmt (vr.endSec),
                chart.withWidth (44.0f * ls).withX (chart.getRight() - 44.0f * ls),
                juce::Justification::centredRight,
                true);
}

void drawShiftBracket (juce::Graphics& g,
                       const float x0,
                       const float x1,
                       const float y,
                       const juce::String& label,
                       const float ls)
{
    const float left = juce::jmin (x0, x1);
    const float right = juce::jmax (x0, x1);
    const float w = right - left;
    if (w < 3.0f * ls)
        return;

    g.setColour (juce::Colour (0xffb8b8c0));
    const float tickH = 4.0f * ls;
    g.drawLine (left, y, right, y, 1.2f * ls);
    g.drawLine (left, y - tickH, left, y + tickH, 1.2f * ls);
    g.drawLine (right, y - tickH, right, y + tickH, 1.2f * ls);

    g.setFont (juce::FontOptions (11.0f * ls, juce::Font::bold));
    g.setColour (juce::Colour (0xffe8e8f0));
    g.drawText (label,
                juce::Rectangle<float> (left, y - 11.0f * ls, w, 10.0f * ls),
                juce::Justification::centred,
                true);
}

void drawLane (juce::Graphics& g,
               juce::Rectangle<float> area,
               const juce::String& title,
               const PreviewEvent& ev,
               const ViewRange& vr,
               const bool afterLane,
               const float offsetMs,
               const float ls)
{
    const float pad = 4.0f * ls;
    const float corner = 4.0f * ls;
    const float stroke = 0.8f * ls;

    g.setColour (juce::Colour (0xff252528));
    g.fillRoundedRectangle (area, corner);
    g.setColour (juce::Colour (0xff3a3a42));
    g.drawRoundedRectangle (area, corner, stroke);

    auto inner = area.reduced (pad, 3.0f * ls);
    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::bold));
    g.setColour (juce::Colour (0xffa8a8b4));
    g.drawText (title, inner.removeFromTop (11.0f * ls), juce::Justification::centredLeft, true);

    auto chart = inner.reduced (1.0f * ls, 0.0f);
    drawTimeAxis (g, chart, vr, ls);

    const float stemTop = chart.getY() + 4.0f * ls;
    const float stemBottom = chart.getBottom() - (afterLane ? 14.0f * ls : 3.0f * ls);
    const float xBefore = timeToX (ev.beforeSec, vr, chart);
    const float xAfter = timeToX (ev.afterSec, vr, chart);

    if (afterLane)
    {
        g.setColour (juce::Colour (0xff5a8ab8).withAlpha (0.45f));
        g.drawLine (xBefore, stemTop, xBefore, stemBottom, 1.5f * ls);
        for (float dy = 0.0f; dy <= stemBottom - stemTop; dy += 4.0f * ls)
            g.drawLine (xBefore, stemTop + dy, xBefore + 2.0f * ls, stemTop + dy, 1.0f * ls);

        g.setColour (juce::Colour (0xffd4a04a));
        g.drawLine (xAfter, stemTop, xAfter, stemBottom, 3.0f * ls);

        const juce::String delta = juce::String (std::abs (offsetMs), 0) + " ms";
        drawShiftBracket (g, xBefore, xAfter, chart.getBottom() - 6.0f * ls, delta, ls);
    }
    else
    {
        g.setColour (juce::Colour (0xff5a8ab8));
        g.drawLine (xBefore, stemTop, xBefore, stemBottom, 3.0f * ls);
    }
}
} // namespace

void paintShiftTimeline (juce::Graphics& g,
                         juce::Rectangle<float> bounds,
                         const std::vector<Recording::Marker>& before,
                         const std::vector<Recording::Marker>& after,
                         const juce::String& targetLabel,
                         const float offsetMs,
                         const double totalDurationSec)
{
    juce::ignoreUnused (after, totalDurationSec);

    if (bounds.isEmpty())
        return;

    const float ls = BuilderMonitorPlotRender::layoutScaleForBounds (bounds);
    auto inner = bounds.reduced (2.0f * ls);
    g.setColour (juce::Colour (0xff1a1a1e));
    g.fillRect (inner);

    const double offsetSec = (double) offsetMs / 1000.0;
    const auto times = matchingTimes (before, targetLabel);
    if (times.empty())
    {
        g.setFont (juce::FontOptions (13.0f * ls));
        g.setColour (juce::Colour (0xff6a6a74));
        g.drawText ("No matching events", inner, juce::Justification::centred, true);
        return;
    }

    const PreviewEvent exemplar = buildExemplar (times, offsetSec);
    const ViewRange vr = viewRangeForShift (exemplar, offsetMs);

    const int totalCount = (int) times.size();
    const juce::String offStr = juce::String (offsetMs >= 0.0f ? "+" : "")
                                + juce::String (offsetMs, std::abs (offsetMs - (float) (int) offsetMs) < 0.05f ? 0 : 1)
                                + " ms";

    const juce::String sampleNote = totalCount > 1
                                        ? "  #" + juce::String (exemplar.indexInFile) + "/" + juce::String (totalCount)
                                        : juce::String();

    const float gap = 6.0f * ls;
    const float halfH = (inner.getHeight() - gap) * 0.5f;
    drawLane (g,
              inner.withHeight (halfH),
              "Before (sample" + sampleNote + ")",
              exemplar,
              vr,
              false,
              offsetMs,
              ls);
    drawLane (g,
              inner.withY (inner.getY() + gap + halfH).withHeight (halfH),
              "After " + offStr + sampleNote,
              exemplar,
              vr,
              true,
              offsetMs,
              ls);
}

juce::Image renderShiftTimeline (const std::vector<Recording::Marker>& before,
                                 const std::vector<Recording::Marker>& after,
                                 const juce::String& targetLabel,
                                 const float offsetMs,
                                 const double totalDurationSec,
                                 const int widthPx,
                                 const int heightPx)
{
    const int w = juce::jmax (32, widthPx);
    const int h = juce::jmax (48, heightPx);
    juce::Image img (juce::Image::ARGB, w, h, true);
    juce::Graphics g (img);
    paintShiftTimeline (g,
                        { 0.0f, 0.0f, (float) w, (float) h },
                        before,
                        after,
                        targetLabel,
                        offsetMs,
                        totalDurationSec);
    return img;
}

} // namespace BuilderLatencyShifterRenderer
