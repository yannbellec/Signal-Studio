#include "BuilderEventsStemRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include "Tools/EventsImporter.h"
#include <algorithm>
#include <cmath>
#include <map>

namespace BuilderEventsStemRenderer
{
namespace
{
struct StemEvent
{
    double timeSec = 0.0;
    int triggerId = 0;
    juce::String label;
};

int parseTriggerIdFromLabel (const juce::String& raw)
{
    juce::String s = EventsImporter::sanitizeMarkerText (raw);
    if (s.startsWithIgnoreCase ("EVT:"))
        s = s.fromFirstOccurrenceOf (":", false, false).trim();
    if (s.containsOnly ("0123456789+-"))
        return s.getIntValue();

    juce::String digits;
    for (auto c : s)
        if (juce::CharacterFunctions::isDigit (c))
            digits << c;
    if (digits.isNotEmpty())
        return digits.getIntValue();
    return 0;
}

std::vector<StemEvent> buildStemEvents (const std::vector<Recording::Marker>& markers)
{
    std::map<juce::String, int> labelToId;
    int nextSyntheticId = 1;
    std::vector<StemEvent> out;
    out.reserve (markers.size());

    for (const auto& m : markers)
    {
        if (m.time < 0.0)
            continue;

        StemEvent ev;
        ev.timeSec = m.time;
        ev.label = EventsImporter::sanitizeMarkerText (m.text);

        int id = parseTriggerIdFromLabel (ev.label);
        if (id == 0 && ev.label.isNotEmpty() && ev.label != "event")
        {
            if (auto it = labelToId.find (ev.label); it != labelToId.end())
                id = it->second;
            else
            {
                id = nextSyntheticId++;
                labelToId[ev.label] = id;
            }
        }
        if (id == 0)
            id = nextSyntheticId++;

        ev.triggerId = id;
        out.push_back (std::move (ev));
    }

    std::sort (out.begin(), out.end(), [] (const StemEvent& a, const StemEvent& b)
    {
        return a.timeSec < b.timeSec;
    });
    return out;
}

juce::Colour colourForTriggerId (int id)
{
    static const juce::uint32 palette[] = {
        0xff5eb8ff, 0xff6ecf8a, 0xffffb347, 0xffff6b6b, 0xffc77dff,
        0xff4dd0e1, 0xfff06292, 0xffaed581, 0xff9575cd, 0xff4fc3f7,
    };
    const int n = (int) (sizeof (palette) / sizeof (palette[0]));
    return juce::Colour (palette[(juce::jmax (0, id - 1)) % n]);
}
} // namespace

bool renderEventsStemPlot (const std::vector<Recording::Marker>& markers,
                           double durationSec,
                           const RenderOptions& options,
                           const int widthPx,
                           const int heightPx,
                           juce::Image& outImage)
{
    juce::ignoreUnused (options);

    const auto events = buildStemEvents (markers);
    if (events.empty())
        return false;

    double tMax = durationSec;
    for (const auto& ev : events)
        tMax = juce::jmax (tMax, ev.timeSec);
    if (tMax <= 0.0)
        tMax = events.back().timeSec + 1.0;
    tMax = juce::jmax (tMax, 0.001);

    int yMin = events.front().triggerId;
    int yMax = events.front().triggerId;
    for (const auto& ev : events)
    {
        yMin = juce::jmin (yMin, ev.triggerId);
        yMax = juce::jmax (yMax, ev.triggerId);
    }
    if (yMax <= yMin)
        yMax = yMin + 1;

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (96, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround (36.0f * ls);
    const int marginR = (int) std::lround (8.0f * ls);
    const int marginT = (int) std::lround (10.0f * ls);
    const int marginB = (int) std::lround (22.0f * ls);
    const int plotW = imgW - marginL - marginR;
    const int plotH = imgH - marginT - marginB;

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff1a1b20));

    const auto plotArea = juce::Rectangle<int> (marginL, marginT, plotW, plotH);
    const float ySpan = (float) juce::jmax (1, yMax - yMin);

    g.setColour (juce::Colour (0xff2e3038));
    for (int gi = 0; gi <= 4; ++gi)
    {
        const int y = plotArea.getY() + plotArea.getHeight() * gi / 4;
        g.drawHorizontalLine (y, (float) plotArea.getX(), (float) plotArea.getRight());
    }
    for (int gi = 0; gi <= 4; ++gi)
    {
        const int x = plotArea.getX() + plotArea.getWidth() * gi / 4;
        g.drawVerticalLine (x, (float) plotArea.getY(), (float) plotArea.getBottom());
    }

    const int baselineY = plotArea.getBottom();
    g.setColour (juce::Colour (0xff6a6b72));
    g.drawLine ((float) plotArea.getX(),
                (float) baselineY,
                (float) plotArea.getRight(),
                (float) baselineY,
                1.2f);

    for (const auto& ev : events)
    {
        const float tx = (float) ev.timeSec / (float) tMax;
        const float ty = ((float) ev.triggerId - (float) yMin) / ySpan;
        const int x = plotArea.getX() + (int) std::lround (tx * (float) plotArea.getWidth());
        const int yTop = plotArea.getBottom() - (int) std::lround (ty * (float) plotArea.getHeight());
        const juce::Colour col = colourForTriggerId (ev.triggerId);

        g.setColour (col.withAlpha (0.85f));
        g.drawLine ((float) x, (float) baselineY, (float) x, (float) yTop, 2.0f * ls);
        const float dotR = 3.5f * ls;
        g.fillEllipse ((float) x - dotR, (float) yTop - dotR, dotR * 2.0f, dotR * 2.0f);
    }

    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText ("0", plotArea.getX() - 32, plotArea.getBottom() - 6, 28, 12, juce::Justification::centredRight);

    juce::String tEndLabel;
    if (tMax >= 60.0)
        tEndLabel = juce::String (tMax / 60.0, 1) + " min";
    else
        tEndLabel = juce::String (tMax, 1) + " s";
    g.drawText (tEndLabel, plotArea.getRight() - 28, plotArea.getBottom() - 6, 40, 12, juce::Justification::centredLeft);
    g.drawText ("time", plotArea.getRight() - 20, plotArea.getBottom() + 6, 32, 12, juce::Justification::centred);

    g.drawText (juce::String (yMin), plotArea.getX() - 32, plotArea.getBottom() - 6, 28, 12, juce::Justification::centredRight);
    g.drawText (juce::String (yMax), plotArea.getX() - 32, plotArea.getY() - 2, 28, 12, juce::Justification::centredRight);
    g.drawText ("ID", 4, plotArea.getY() - 2, marginL - 8, 12, juce::Justification::centredRight);

    g.setColour (juce::Colour (0xff8a8a94));
    g.drawText (juce::String ((int) events.size()) + " events",
                plotArea.getX(),
                plotArea.getY() - 1,
                plotArea.getWidth(),
                12,
                juce::Justification::centredRight,
                true);

    return true;
}
} // namespace BuilderEventsStemRenderer
