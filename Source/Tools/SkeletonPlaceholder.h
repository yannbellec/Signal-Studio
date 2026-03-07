#pragma once
#include <JuceHeader.h>

/**
 * @brief Composant affichant un écran squelette avec un effet de shimmer animé.
 */
class SkeletonPlaceholder : public juce::Component, public juce::Timer
{
public:
    SkeletonPlaceholder();
    ~SkeletonPlaceholder() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;

private:
    float shimmerProgress = 0.0f; // Progression de l'animation du shimmer (0.0 à 1.0)
    float pulsePhase = 0.0f; // Progression de l'animation du pulse (0.0 à 1.0)
    static constexpr float animationDuration = 1500.0f; // 1.5s loop

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SkeletonPlaceholder)
};

