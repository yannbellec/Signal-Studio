#pragma once

#include <JuceHeader.h>

//==============================================================================
/** Fenêtre outil KNOB : galerie des styles [JSAudioKnobs](https://github.com/ColinBD/JSAudioKnobs) dans une WebView. */
class KnobWindow final : public juce::DocumentWindow
{
public:
    KnobWindow();
    ~KnobWindow() override;

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    std::function<void()> onClose;

private:
    struct Content final : public juce::Component
    {
        Content();
        void resized() override;

        juce::WebBrowserComponent browser;
    };

    Content content_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KnobWindow)
};
