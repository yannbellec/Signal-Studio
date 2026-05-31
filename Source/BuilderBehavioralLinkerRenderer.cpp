#include "BuilderBehavioralLinkerRenderer.h"
#include <algorithm>
#include <cmath>

namespace BuilderBehavioralLinkerRenderer
{
namespace
{
struct Span
{
    double t0 = 0.0;
    double t1 = 0.0;
};

float timeToX (double t, double tStart, double tEnd, juce::Rectangle<float> chart)
{
    const double span = juce::jmax (0.001, tEnd - tStart);
    return chart.getX() + (float) ((t - tStart) / span) * chart.getWidth();
}

double durationFromMarkers (const std::vector<Recording::Marker>& markers, const double hintSec)
{
    double tMax = hintSec;
    for (const auto& m : markers)
        tMax = juce::jmax (tMax, m.time);
    return juce::jmax (tMax, 1.0);
}
} // namespace

void paintRulePreview (juce::Graphics& g,
                       juce::Rectangle<float> bounds,
                       const std::vector<Recording::Marker>& beforeMarkers,
                       const std::vector<Recording::Marker>& afterMarkers,
                       const BehavioralLinker::RuleConfig& config,
                       const double totalDurationSec)
{
    if (bounds.isEmpty())
        return;

    const double tEnd = durationFromMarkers (afterMarkers, totalDurationSec);
    const double tStart = 0.0;
    const double minSec = juce::jmin (config.windowMinMs, config.windowMaxMs) / 1000.0;
    const double maxSec = juce::jmax (config.windowMinMs, config.windowMaxMs) / 1000.0;

    auto chart = bounds.reduced (4.0f, 14.0f);
    const float laneH = chart.getHeight() / 4.0f;
    const auto laneA = chart.removeFromTop (laneH);
    const auto laneWin = chart.removeFromTop (laneH);
    const auto laneB = chart.removeFromTop (laneH);
    const auto laneMeta = chart;

    g.setColour (juce::Colour (0xff1e1f24));
    g.fillRoundedRectangle (bounds, 4.0f);

    auto drawLaneLabel = [&] (juce::Rectangle<float> lane, const char* text)
    {
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.setColour (juce::Colour (0xff8a8a94));
        g.drawText (text, lane.withWidth (52.0f), juce::Justification::centredLeft, true);
    };

    drawLaneLabel (laneA, "A");
    drawLaneLabel (laneWin, "win");
    drawLaneLabel (laneB, "B");
    drawLaneLabel (laneMeta, "meta");

    auto plot = [&] (juce::Rectangle<float> lane)
    {
        return lane.withTrimmedLeft (54.0f).reduced (0.0f, 2.0f);
    };

    const auto chartA = plot (laneA);
    const auto chartWin = plot (laneWin);
    const auto chartB = plot (laneB);
    const auto chartMeta = plot (laneMeta);

    g.setColour (juce::Colour (0xff2a2a30));
    for (auto* c : { &chartA, &chartWin, &chartB, &chartMeta })
        g.fillRect (*c);

    for (const auto& m : beforeMarkers)
    {
        if (! BehavioralLinker::markerMatchesPattern (m.text, config.eventTriggerA, config.brainVisionTrim))
            continue;

        const float x0 = timeToX (m.time + minSec, tStart, tEnd, chartWin);
        const float x1 = timeToX (m.time + maxSec, tStart, tEnd, chartWin);
        g.setColour (juce::Colour (0xff4a5a7a).withAlpha (0.35f));
        g.fillRect (x0, chartWin.getY(), x1 - x0, chartWin.getHeight());

        g.setColour (juce::Colour (0xff5eb8ff));
        const float x = timeToX (m.time, tStart, tEnd, chartA);
        g.drawLine (x, chartA.getY(), x, chartA.getBottom(), 2.0f);
    }

    if (! config.conditionNot)
    {
        for (const auto& m : beforeMarkers)
        {
            if (! BehavioralLinker::markerMatchesPattern (m.text, config.eventConditionB, config.brainVisionTrim))
                continue;
            g.setColour (juce::Colour (0xffffb347));
            const float x = timeToX (m.time, tStart, tEnd, chartB);
            g.drawLine (x, chartB.getY(), x, chartB.getBottom(), 1.5f);
        }
    }

    juce::String outName = config.outputEventName.trim();
    for (const auto& m : afterMarkers)
    {
        if (! m.text.trim().equalsIgnoreCase (outName))
            continue;
        g.setColour (juce::Colour (0xff6ecf8a));
        const float x = timeToX (m.time, tStart, tEnd, chartMeta);
        g.drawLine (x, chartMeta.getY(), x, chartMeta.getBottom(), 2.5f);
        g.fillEllipse (x - 3.0f, chartMeta.getY(), 6.0f, 6.0f);
    }

    g.setFont (juce::FontOptions (11.0f));
    g.setColour (juce::Colour (0xff6a6a72));
    g.drawText ("0", chartA.getX() - 14.0f, chartA.getBottom() - 2.0f, 20.0f, 10.0f, juce::Justification::centredRight);
    juce::String endLabel = tEnd >= 60.0 ? juce::String (tEnd / 60.0, 1) + " min" : juce::String (tEnd, 1) + " s";
    g.drawText (endLabel, chartA.getRight() - 28.0f, chartA.getBottom() - 2.0f, 40.0f, 10.0f, juce::Justification::centredLeft);
}

} // namespace BuilderBehavioralLinkerRenderer
