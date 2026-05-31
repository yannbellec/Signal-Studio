#include "BuilderCanvasHud.h"
#include "BuilderCanvas.h"
#include "MainComponent.h"

BuilderCanvasHud::BuilderCanvasHud (BuilderCanvas& canvas)
    : canvas_ (canvas)
{
    setInterceptsMouseClicks (false, false);
    startTimerHz (4);
}

void BuilderCanvasHud::paint (juce::Graphics& g)
{
    const double nowMs = juce::Time::getMillisecondCounterHiRes();
    if (lastPaintTimeMs_ > 0.0)
    {
        const double dtMs = nowMs - lastPaintTimeMs_;
        if (dtMs > 0.0)
        {
            const float instantFps = (float) (1000.0 / dtMs);
            fpsSmoothed_ = fpsSmoothed_ <= 0.0f ? instantFps : fpsSmoothed_ * 0.88f + instantFps * 0.12f;
        }
    }
    lastPaintTimeMs_ = nowMs;

    const auto line = canvas_.parent_.formatBuilderCanvasHudLine (fpsSmoothed_);

    auto bounds = getLocalBounds();
    const auto brandRow = bounds.removeFromBottom (11);
    const auto metricsRow = bounds;

    g.setFont (juce::FontOptions (11.0f));
    g.setColour (juce::Colour (0xff6a6a74));
    g.drawText (line, metricsRow, juce::Justification::bottomLeft, true);

    g.setFont (juce::FontOptions (10.0f));
    g.setColour (juce::Colour (0xff5a5a62));
    g.drawText ("Signal Studio Desktop", brandRow, juce::Justification::bottomLeft, true);
}

void BuilderCanvasHud::timerCallback()
{
    repaint();
}
