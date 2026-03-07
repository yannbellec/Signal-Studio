#pragma once
#include <JuceHeader.h>
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"

/**
 * @brief Structure pour représenter une particule d'avertissement.
 */
struct WarningParticle
{
    juce::Point<float> position;
    juce::Point<float> velocity;
    float lifeTime = 0.0f; // Durée de vie actuelle
    float maxLifeTime = 1.0f; // Durée de vie maximale en secondes
    float initialSize = 3.0f;
    juce::Colour colour;
};

/**
 * @brief Structure pour représenter une particule d'explosion pour l'easter egg.
 */
struct ExplosionParticle
{
    juce::Point<float> position;
    juce::Point<float> velocity;
    float lifeTime = 0.0f;
    float maxLifeTime;
    float initialSize;
    juce::Colour colour;
};

/**
 * @brief Composant affichant un track circulaire externe avec un effet de canal creusé.
 */
class CircularTrack : public juce::Component, public juce::Timer
{
public:
    CircularTrack();
    ~CircularTrack() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void setProgress(float newProgress);

    void timerCallback() override;
    void mouseDoubleClick(const juce::MouseEvent& event) override; // Détecter le double-clic

private:
    float currentProgress = 0.0f; // This will now be the animated value
    float targetProgress = 0.0f; // The value we are animating towards
    float animationVelocity = 0.0f; // Velocity for the spring animation

    // Pour l'animation des chiffres
    std::vector<int> currentDigits; // Chiffres actuellement affichés
    std::vector<int> targetDigits;  // Chiffres vers lesquels animer
    std::vector<float> digitAnimationOffsets; // Décalage Y pour chaque chiffre
    float digitAnimationProgress = 0.0f; // Progression globale de l'animation des chiffres (0.0 à 1.0)

    float decorativeRingRotation = 0.0f; // Angle de rotation pour les anneaux décoratifs

    // Pour l'état "pulse critique"
    bool isCriticalPulseActive = false;
    float criticalPulseScale = 1.0f;
    float criticalPulseGlowIntensity = 1.0f;
    float needleTrembleOffset = 0.0f;
    juce::Random random; // Générateur de nombres aléatoires pour le tremblement de l'aiguille

    // Pour les particules d'avertissement
    std::vector<WarningParticle> warningParticles;
    double lastParticleEmissionTime = 0.0;
    bool isWarningParticleActive = false;

    // Pour l'easter egg
    bool isEasterEggActive = false;
    float easterEggNeedleRotation = 0.0f;
    float easterEggNeedleVelocity = 0.0f;
    float easterEggDigitAnimationProgress = 0.0f; // Progression des chiffres pour l'easter egg
    float easterEggTargetProgress = 0.0f; // Valeur à laquelle revenir après l'easter egg
    float easterEggStartTime = 0.0f; // Temps de début de l'easter egg
    std::vector<ExplosionParticle> explosionParticles;
    double lastExplosionParticleEmissionTime = 0.0;

    // Pour l'indicateur LED de statut
    float ledRadius = 6.0f; // Rayon du cercle LED
    juce::Colour ledColour; // Couleur dynamique de la LED
    float ledGlowIntensity = 1.0f; // Intensité du glow de la LED


           JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(CircularTrack)
       };
