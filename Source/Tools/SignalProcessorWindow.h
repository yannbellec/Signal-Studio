#pragma once
#include <JuceHeader.h>
#include "ModernLookAndFeel.h"
#include "SignalProcessorColours.h"
#include "GlassmorphismContainer.h"
#include "VerticalLevelMeter.h"
#include "SignalProcessorLayout.h" // Inclure pour le système de grille
#include "SkeletonPlaceholder.h" // Inclure pour le système de loading states
#include "CircularTrack.h" // Inclure pour le track circulaire externe
#include "Recording.h" // Inclure pour le struct Recording
#include "SignalVisualizerTab.h" // Inclure le nouvel onglet de visualisation

class SignalProcessorWindow : public juce::DocumentWindow
{
public:
    void minimiseButtonPressed() override;

public:
    std::function<void()> onParameterChanged;

    struct MainTabContent : public juce::Component
{
    GlassmorphismContainer testContainer; // Instance du conteneur Glassmorphism
    VerticalLevelMeter testLevelMeter; // Instance de la barre de niveau
    SkeletonPlaceholder testPlaceholder; // Instance du placeholder squelette
    CircularTrack testCircularTrack; // Instance du track circulaire externe
    juce::TextButton skipLinkButton; // Bouton pour les "skip links" d'accessibilité

    MainTabContent();
    ~MainTabContent() override = default;
    void resized() override;
};

struct ContentComponent : public juce::Component, public juce::Timer
    {
        juce::String toolName;
        ModernLookAndFeel modernLookAndFeel;

        juce::Image backgroundSnapshot; // Pour le glassmorphism
        bool needsSnapshotUpdate = true;
        juce::Image noiseTexture; // Pour la texture de bruit subtile
        juce::Image filmGrainTexture; // Pour le grain filmique procédural
        float filmGrainPhase = 0.0f; // Pour animer le grain filmique

        juce::TabbedComponent tabs; // Le composant à onglets

        MainTabContent mainTabContent; // Conteneur pour les éléments de l'onglet principal
        SignalVisualizerTab visualizerTabContent; // Contenu de l'onglet Visualizer

        bool isLoading = true; // État de chargement
        float revealProgress = 0.0f; // Progression de la révélation (0.0 à 1.0)
        std::vector<juce::Component*> visibleComponents; // Composants à révéler progressivement

        Recording* currentRecording = nullptr; // Pointeur non-owning vers l'enregistrement EEG
        
        ContentComponent(const juce::String& name, Recording* initialRecording = nullptr);
        ~ContentComponent() override;
        
        void paint(juce::Graphics& g) override;
        void resized() override;
        void timerCallback() override; // Pour rafraîchir le snapshot
        bool keyPressed(const juce::KeyPress& key) override; // Pour l'accessibilité et les skip links

        void setGlobalHealthScore(float score); // Méthode pour mettre à jour le score
        void setRecording(Recording* newRecording); // Méthode pour définir l'enregistrement

    private:
        void updateBackgroundSnapshot(); // Capture et traite l'arrière-plan
        void generateNoiseTexture(); // Génère la texture de bruit
        void generateFilmGrainTexture(); // Génère la texture de film grain

    };

    SignalProcessorWindow(const juce::String& name, Recording* initialRecording);
    void closeButtonPressed() override;
    std::function<void()> onClose;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SignalProcessorWindow)
};
