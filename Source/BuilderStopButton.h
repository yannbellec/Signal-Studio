#pragma once

#include <JuceHeader.h>
#include <functional>

/** Square stop control for BUILDER pipeline (pastel red, X icon). */
class BuilderStopButton : public juce::Component
{
public:
    BuilderStopButton();

    void paint (juce::Graphics& g) override;
    void mouseEnter (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

    std::function<void()> onStopClicked;

    static constexpr int preferredSize = 36;

private:
    bool hovered_ = false;
    bool pressed_ = false;
};
