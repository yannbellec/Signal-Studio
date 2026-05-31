#pragma once

#include <JuceHeader.h>

class BuilderCanvas;

/** Bottom-left status line on the BUILDER 2D canvas (T / I / C / V / FPS). */
class BuilderCanvasHud : public juce::Component,
                         private juce::Timer
{
public:
    explicit BuilderCanvasHud (BuilderCanvas& canvas);

    void paint (juce::Graphics& g) override;

private:
    void timerCallback() override;

    BuilderCanvas& canvas_;
    float fpsSmoothed_ = 0.0f;
    double lastPaintTimeMs_ = 0.0;
};
