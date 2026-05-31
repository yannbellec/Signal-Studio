#pragma once

#include "BuilderRunButton.h"
#include "BuilderStopButton.h"
#include <JuceHeader.h>
#include <functional>

/** Top-right black strip hosting Run + Stop controls. */
class BuilderRunToolbar : public juce::Component
{
public:
    BuilderRunToolbar();

    void paint (juce::Graphics& g) override;
    void resized() override;

    void setRunning (bool running);

    std::function<void()> onRunClicked;
    std::function<void()> onStopClicked;

    static constexpr int preferredWidth = 188;
    static constexpr int preferredHeight = 54;

private:
    BuilderRunButton runButton_;
    BuilderStopButton stopButton_;
};
