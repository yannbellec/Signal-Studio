#pragma once

#include <JuceHeader.h>
#include <functional>

/** BUILDER Run button: idle / hover / pressed / animated running state. */
class BuilderRunButton : public juce::Component,
                         private juce::Timer
{
public:
    BuilderRunButton();

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseEnter (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

    void setRunning (bool running);
    bool isRunning() const { return running_; }

    std::function<void()> onRunClicked;

    static constexpr int preferredWidth = 108;
    static constexpr int preferredHeight = 36;

private:
    void timerCallback() override;
    void drawSpinner (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour) const;

    bool running_ = false;
    bool hovered_ = false;
    bool pressed_ = false;
    float hoverAnim_ = 0.0f;
    float pressAnim_ = 0.0f;
    float runPulse_ = 0.0f;
    float spinnerAngle_ = 0.0f;
    float successFlash_ = 0.0f;
};
