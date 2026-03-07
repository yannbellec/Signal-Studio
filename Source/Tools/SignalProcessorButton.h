#pragma once
#include <JuceHeader.h>
#include "SignalProcessorColours.h"
#include "AnimationCurves.h"
#include "SignalProcessorLayout.h"

/**
 * Composant Button cliquable avec style défini
 * - width variable
 * - height 32px (standardisé par SignalProcessorLayout)
 * - background #2d2d30
 * - border-radius 4px
 * - border 1px solid rgba(255,255,255,0.1)
 * - hover: brightness +20% avec transition 180ms
 */
class SignalProcessorButton : public juce::Component, public juce::Timer
{
public:
    SignalProcessorButton(const juce::String& text = "");
    ~SignalProcessorButton() override;

    void paint(juce::Graphics& g) override;
    void mouseMove(const juce::MouseEvent& e) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void timerCallback() override;

    void paintOverChildren(juce::Graphics& g) override; // Pour dessiner l'outline de focus par-dessus
    void focusGained(FocusChangeType cause) override;    // Gérer le gain de focus
    void focusLost(FocusChangeType cause) override;      // Gérer la perte de focus

    void setText(const juce::String& newText);
    void setEnabled(bool shouldBeEnabled);
    bool isButtonEnabled() const { return enabled; }

    std::function<void()> onClick;

private:
    juce::String buttonText;
    bool enabled = true;
    bool isHovered = false;
    bool isPressed = false;
    bool isFocused = false;
    
    // Animation hover avec transition 180ms (micro-animation)
    float hoverProgress = 0.0f; // 0.0 = pas hover, 1.0 = hover complet
    float startProgress = 0.0f; // Valeur de départ de la transition hover
    juce::uint32 hoverStartTime = 0;
    static constexpr float transitionDuration = 180.0f; // ms
    
    // Animation pressed avec transition 120ms (micro-animation plus rapide)
    float pressProgress = 0.0f; // 0.0 = pas pressed, 1.0 = pressed complet
    float pressStartProgress = 0.0f; // Valeur de départ de la transition press
    juce::uint32 pressStartTime = 0;
    static constexpr float pressTransitionDuration = 120.0f; // ms
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SignalProcessorButton)
};
