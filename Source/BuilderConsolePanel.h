#pragma once

#include <JuceHeader.h>

/** BUILDER run log (Python stdout/stderr + per-card status). */
class BuilderConsolePanel : public juce::Component
{
public:
    BuilderConsolePanel();

    void paint (juce::Graphics& g) override;
    void resized() override;

    void setLogText (const juce::String& text);
    void appendLogText (const juce::String& chunk);
    void clearLog();

private:
    juce::TextEditor logEditor_;
    juce::TextButton clearButton_ { "Clear" };
};
