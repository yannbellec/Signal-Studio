#pragma once
#include <JuceHeader.h>
#include "ModernLookAndFeel.h" // Inclure pour les constantes UI/UX

/**
 * @brief Composant de jauge circulaire pour afficher un score global.
 * 
 * Cette jauge affichera un score de 0 à 100% avec un design circulaire
 * inspiré des SVG, centré dans son espace alloué.
 */
class CircularGauge : public juce::Component,
                      public juce::Timer
{
public:
    CircularGauge();
    ~CircularGauge() override;

    void paint(juce::Graphics& g) override;
    void resized() override;
    void timerCallback() override;
    void mouseDown (const juce::MouseEvent& event) override;

    /**
     * @brief Définit le score global à afficher sur la jauge.
     * @param newScore Le nouveau score, entre 0.0 et 1.0.
     */
    void setScore (float newScore);
    juce::String getTooltip();

    void setLoadingState(bool isLoading);

private:
    bool loadingState = false; // Nouveau: indique si la jauge est en état de chargement
    float loadingArcAngle = 0.0f; // Nouveau: angle de rotation de l'arc de chargement

    float currentScore = 0.0f; // Score actuel affiché
    float animatedScore = 0.0f; // Score utilisé pour l'animation de l'arc
    float arcStartScore = 0.0f;
    float arcTargetScore = 0.0f;
    long long arcStartTimeMs = 0;
    long long arcDurationMs = 600; // Durée de la transition de l'arc: 600ms
    bool arcAnimationRunning = false;

    float animatedCounterValue = 0.0f; // Nouveau: valeur du compteur numérique animée
    float counterStartValue = 0.0f;
    float counterTargetValue = 0.0f;
    long long counterStartTimeMs = 0;
    long long counterDurationMs = 800; // Nouveau: durée de l'animation du compteur: 800ms
    bool counterAnimationRunning = false;

    juce::Label qualityLabel; // Nouveau label pour "QUALITY SCORE"

    float pulseAlpha = 0.0f; // Pour l'animation de pulsation de la LED
    bool pulseIncreasing = true; // Direction de l'animation de pulsation

    bool displayBreakdown = false; // Nouveau: Pour basculer l'affichage de la répartition
    float impedancePercentage = 0.30f; // 30%
    float noisePercentage = 0.40f; // 40%
    float artifactsPercentage = 0.30f; // 30%

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CircularGauge)
};

