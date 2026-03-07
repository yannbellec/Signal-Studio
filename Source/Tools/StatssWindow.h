#pragma once

#include <JuceHeader.h>
#include "Recording.h"
#include "SignalProcessorColours.h" // For consistent styling
#include "SignalProcessorLayout.h" // For consistent layout
#include "ModernLookAndFeel.h" // For modern tab navigation

//==============================================================================
/*
    Cette classe représente le contenu interne de la fenêtre Statss.
    Elle gérera les composants de l'interface utilisateur pour afficher les statistiques.
*/
class StatssWindow  : public juce::DocumentWindow
{
public:
    StatssWindow(const juce::String& name, Recording* initialRecording);
    ~StatssWindow() override;

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    // Classe interne pour le composant de contenu de la fenêtre
    class ContentComponent  : public juce::Component,
                              public juce::Timer
    {
    public:
        ContentComponent(const juce::String& name, Recording* initialRecording);
        ~ContentComponent() override;

        void paint (juce::Graphics&) override;
        void resized() override;
        void timerCallback() override;

        void setRecording(Recording* newRecording);

    private:
        // Classe interne pour le premier onglet (Statistiques)
        class StatisticsTab : public juce::Component
        {
        public:
            StatisticsTab(ContentComponent* parent);
            ~StatisticsTab() override = default;
            
            void paint(juce::Graphics& g) override;
            void resized() override;
            
            // Références aux StatBox du parent
            ContentComponent* parentComponent;
        };
        
        // Classe interne pour le deuxième onglet (Power)
        class PowerTab : public juce::Component
        {
        public:
            PowerTab(ContentComponent* parent);
            ~PowerTab() override = default;
            
            void paint(juce::Graphics& g) override;
            void resized() override;
            
            ContentComponent* parentComponent;
            
            // Sous-onglets à l'intérieur de Power
            juce::TabbedComponent subTabs;
            ModernLookAndFeel subTabsLookAndFeel;
            
            // Premier sous-onglet : Power (contenu actuel)
            class PowerSubTab : public juce::Component
            {
            public:
                PowerSubTab(ContentComponent* parent);
                ~PowerSubTab() override = default;
                void paint(juce::Graphics& g) override;
                void resized() override;
                ContentComponent* parentComponent;
            };
            
            // Deuxième sous-onglet : Ratio
            class RatioSubTab : public juce::Component
            {
            public:
                RatioSubTab();
                ~RatioSubTab() override = default;
                void paint(juce::Graphics& g) override;
                void resized() override;
                
                ContentComponent* parentComponent = nullptr;
            };
            
            // Troisième sous-onglet : Frequencies
            class FrequenciesSubTab : public juce::Component
            {
            public:
                FrequenciesSubTab();
                ~FrequenciesSubTab() override = default;
                void paint(juce::Graphics& g) override;
                void resized() override;
                
                ContentComponent* parentComponent = nullptr;
            };
            
            PowerSubTab powerSubTab;
            RatioSubTab ratioSubTab;
            FrequenciesSubTab frequenciesSubTab;
        };
        
        // Classe interne pour le troisième onglet (Complexité et Entropie)
        class ComplexityTab : public juce::Component
        {
        public:
            ComplexityTab(ContentComponent* parent);
            ~ComplexityTab() override = default;
            void paint(juce::Graphics& g) override;
            void resized() override;
            ContentComponent* parentComponent;
        };
        
    private:
        // Classe interne pour afficher une statistique avec icône info
        class StatBox : public juce::Component
        {
        public:
            StatBox(const juce::String& label, const juce::String& tooltipText, const juce::String& unit = juce::String::fromUTF8("µV"), 
                    const juce::Colour& bandColour = juce::Colours::transparentBlack, bool showRelativePower = false, bool showCalculateButton = false);
            void paint(juce::Graphics& g) override;
            void resized() override;
            void mouseEnter(const juce::MouseEvent&) override;
            void mouseExit(const juce::MouseEvent&) override;
            void mouseMove(const juce::MouseEvent& e) override;
            void mouseDown(const juce::MouseEvent& e) override;
            
            void setValue(float newValue);
            void setRelativePower(float relativePower); // Pour la puissance relative (0.0 à 1.0)
            void setRatioBands(const juce::Colour& band1Colour, const juce::Colour& band2Colour); // Pour les ratios
            float getValue() const { return currentValue; }
            bool hasCalculateButton() const { return showCalculateButton; }
            void setOnCalculate(std::function<void()> callback) { onCalculateCallback = callback; }
            void setCalculating(bool isCalculating) { isCalculating_ = isCalculating; repaint(); }
            
        private:
            juce::String statLabel;
            juce::String tooltip;
            juce::String unitString;
            juce::Colour bandColour;
            juce::Colour ratioBand1Colour; // Première couleur pour les ratios
            juce::Colour ratioBand2Colour; // Deuxième couleur pour les ratios
            bool showRelativePower;
            bool isRatio = false; // Indique si c'est un ratio (fond divisé en deux)
            float currentValue = 0.0f;
            float relativePowerValue = 0.0f; // Puissance relative (0.0 à 1.0)
            bool isHovered = false;
            bool isInfoIconHovered = false;
            juce::Rectangle<float> infoIconBounds;
            bool showCalculateButton;
            bool isCalculating_ = false;
            float progress_ = 0.0f; // Progression du calcul (0.0 à 1.0)
            juce::Rectangle<float> calculateButtonBounds;
            std::function<void()> onCalculateCallback;
            
            void drawInfoIcon(juce::Graphics& g, juce::Rectangle<float> bounds);
            void drawCalculateButton(juce::Graphics& g, juce::Rectangle<float> bounds);
            void showTooltip();
            void hideTooltip();
            
            // Classe interne pour afficher les formules mathématiques de manière esthétique
            class FormulaTooltipComponent : public juce::Component
            {
            public:
                FormulaTooltipComponent(const juce::String& text);
                void paint(juce::Graphics& g) override;
                
            private:
                juce::String tooltipText;
                void drawFormula(juce::Graphics& g, const juce::String& formula, float x, float y, float width);
            };
            
            std::unique_ptr<juce::CallOutBox> tooltipCallout;
        };
        
        void updateBackgroundSnapshot();
        void generateNoiseTexture();
        void generateFilmGrainTexture();
        float calculateMeanAmplitude() const;
        float calculateStandardDeviation() const;
        float calculateVariance() const;
        float calculatePeakToPeak() const;
        float calculateRMS() const;
        float calculateSkewness() const;
        float calculateKurtosis() const;
        float calculateZeroCrossingRate() const;
        float calculateHjorthActivity() const;
        float calculateHjorthMobility() const;
        float calculateHjorthComplexity() const;
        
        // Calculs de puissance spectrale par bande EEG
        float calculateBandPower(float lowFreq, float highFreq) const;
                float calculateDeltaPower() const; // 0.5-4 Hz
                float calculateThetaPower() const; // 4-8 Hz
                float calculateAlphaPower() const; // 8-13 Hz
                float calculateBetaPower() const; // 13-30 Hz
                float calculateGammaPower() const; // >30 Hz
                
                // Calculs de fréquences spectrales
                float calculatePeakFrequency() const; // Fréquence dominante (pic FFT)
                float calculateMedianFrequency() const; // Fréquence médiane
                float calculateSpectralEdgeFrequency(float percentile) const; // SEF (90% ou 95%)
                
                // Calculs de complexité et d'entropie (domaine non-linéaire)
                float calculateShannonEntropy() const; // Entropie de Shannon
                float calculateSpectralEntropy() const; // Entropie spectrale
                float calculateSampleEntropy(int m, float r) const; // Sample Entropy (SampEn)
                float calculateApproximateEntropy(int m, float r) const; // Approximate Entropy (ApEn)
                float calculateKatzFractalDimension() const; // Dimension fractale de Katz
                float calculateHiguchiFractalDimension(int kMax) const; // Dimension fractale de Higuchi

        juce::String toolName;
        Recording* currentRecording = nullptr; // Pointeur vers l'enregistrement courant
        
        ModernLookAndFeel modernLookAndFeel; // Pour un système de navigation moderne
        juce::TabbedComponent tabs; // Le composant à onglets
        StatisticsTab statisticsTab; // Premier onglet avec les statistiques
        PowerTab powerTab; // Deuxième onglet avec l'analyse de puissance
        ComplexityTab complexityTab; // Troisième onglet avec les mesures de complexité
        
        // StatBox pour les bandes EEG
        StatBox deltaPowerBox; // Puissance Delta (0.5-4 Hz)
        StatBox thetaPowerBox; // Puissance Theta (4-8 Hz)
        StatBox alphaPowerBox; // Puissance Alpha (8-13 Hz)
        StatBox betaPowerBox; // Puissance Beta (13-30 Hz)
        StatBox gammaPowerBox; // Puissance Gamma (>30 Hz)
        
        // StatBox pour les ratios de bandes
        StatBox thetaBetaRatioBox; // Ratio Theta/Beta (TDAH)
        StatBox alphaThetaRatioBox; // Ratio Alpha/Theta
        StatBox betaAlphaRatioBox; // Ratio Beta/Alpha
        StatBox alphaBetaRatioBox; // Ratio Alpha/Beta
        StatBox deltaThetaRatioBox; // Ratio Delta/Theta
        
        // StatBox pour les fréquences spectrales
        StatBox peakFrequencyBox; // Fréquence dominante
        StatBox medianFrequencyBox; // Fréquence médiane
        StatBox sef90Box; // Spectral Edge Frequency 90%
        StatBox sef95Box; // Spectral Edge Frequency 95%
        
        // StatBox pour les mesures de complexité et d'entropie
        StatBox shannonEntropyBox; // Entropie de Shannon
        StatBox spectralEntropyBox; // Entropie spectrale
        StatBox sampleEntropyBox; // Sample Entropy (SampEn)
        StatBox approximateEntropyBox; // Approximate Entropy (ApEn)
        StatBox katzFractalDimensionBox; // Dimension fractale de Katz
        StatBox higuchiFractalDimensionBox; // Dimension fractale de Higuchi
        
        StatBox meanBox; // Box pour afficher la moyenne
        StatBox stdDevBox; // Box pour afficher l'écart-type
        StatBox varianceBox; // Box pour afficher la variance
        StatBox peakToPeakBox; // Box pour afficher l'amplitude crête à crête
        StatBox rmsBox; // Box pour afficher la valeur efficace (RMS)
        StatBox skewnessBox; // Box pour afficher l'asymétrie (Skewness)
        StatBox kurtosisBox; // Box pour afficher l'aplatissement (Kurtosis)
        StatBox zeroCrossingRateBox; // Box pour afficher le taux de passage par zéro
        StatBox hjorthActivityBox; // Box pour afficher l'activité de Hjorth
        StatBox hjorthMobilityBox; // Box pour afficher la mobilité de Hjorth
        StatBox hjorthComplexityBox; // Box pour afficher la complexité de Hjorth

        juce::Image backgroundSnapshot;
        bool needsSnapshotUpdate = true;
                juce::Image noiseTexture;
                juce::Image filmGrainTexture;
                float filmGrainPhase = 0.0f;
                
                // Cache pour les calculs FFT (pour éviter de recalculer à chaque frame)
                mutable std::vector<float> cachedPowerSpectrum;
                mutable size_t cachedSignalHash = 0;
                mutable double cachedSampleRate = 0.0;
                mutable int spectralUpdateCounter = 0; // Compteur pour réduire la fréquence de mise à jour
                
                // Barre de progression globale
                float globalProgress_ = 0.0f; // Progression globale (0.0 à 1.0)
                bool isGlobalCalculating_ = false; // Indique si un calcul est en cours

                JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ContentComponent)
    };

    std::function<void()> onClose;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StatssWindow)
};
