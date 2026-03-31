#pragma once

#include <JuceHeader.h>
#include <functional>
#include <cmath>
#include <vector>
#include <algorithm>
#include <map>
#include "Recording.h"
#include "ModernLookAndFeel.h"
#include "SignalProcessor.h"
#include "TopoEngine.h"

//==============================================================================
// Fenêtre RE-REF : même famille visuelle que les autres tools (hat sombre, fenêtre flottante).
// Permet d'activer/désactiver le re-referencing global (Common Average Reference).
//==============================================================================
class ReRefWindow : public juce::DocumentWindow
{
public:
    ReRefWindow(const juce::String& name, Recording* initialRecording);
    ~ReRefWindow() override;

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    /** Callback: sélection d'une bande δ/θ/α/β/γ pour les topos. */
    std::function<void(float lowHz, float highHz)> onTopoBandSelected;
    /** Callback: bypass visuel (true = afficher original visuellement). */
    std::function<void(bool visualBypassEnabled)> onVisualBypassChanged;
    /** Callback: toggle LINES (contamination) sur topo APRÈS. */
    std::function<void(bool showLines)> onLinesToggled;
    /** Callback: toggle DELTA (3e tête différentielle). */
    std::function<void(bool showDeltaHead)> onDeltaHeadToggled;

    class ContentComponent : public juce::Component
    {
    public:
        ContentComponent(const juce::String& name, Recording* initialRecording);
        ~ContentComponent() override = default;

        void paint(juce::Graphics&) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;

        void setRecording(Recording* newRecording);
        void setToolIndex(int index);
        // À appeler après toute mise à jour de Recording (apply RE-REF, bypass, etc.)
        // pour recalculer les valeurs topo et rafraîchir les trois canvases.
        void refreshToposFromRecording();

    private:
        Recording* currentRecording_ = nullptr;
        int toolIndex_ = -1;

        // X positions des séparateurs verticaux dans la titlebar.
        int sepAfterTitleX_ = 0;
        int sepAfterRefX_   = 0;
        int sepAfterBandsX_ = 0;

        // Canvas topo : dessine toujours fond #080808 + ellipse tête (#2a2a2a) ; reçoit Recording via setRecording().
        // Seul le canvas APRÈS dessine le point de référence orange (en coordonnées locales).
        struct TopoCanvas : public juce::Component
        {
            enum class DataSource { Before, After, Delta };
            enum class RefMode { CAR, M1, M2, LINK, REST };

            explicit TopoCanvas(DataSource src)
                : dataSource_(src),
                  useOriginal_(src == DataSource::Before) // topo AVANT lit originalSamples si disponibles
            {}
            void paint(juce::Graphics& g) override;
            void setRecording(Recording* r) { recording_ = r; updateTopoValuesFromRecording(); repaint(); }
            Recording* getRecording() const { return recording_; }
            void setReferenceState(bool bypass, RefMode mode, float normX, float normY)
            {
                refDisplayBypass_ = bypass;
                refMode_ = mode;
                refNormX_ = normX;
                refNormY_ = normY;
            }
            // À appeler quand le Recording a été modifié (nouvel apply, bypass, etc.).
            void refreshFromRecording() { updateTopoValuesFromRecording(); repaint(); }
        private:
            // Pour la topo AVANT, utiliser originalSamples si non vides, sinon samples (état initial identique).
            const std::vector<float>& getBaseSamples(const Recording::Channel& ch) const
            {
                if (useOriginal_)
                    return ch.originalSamples.empty() ? ch.samples : ch.originalSamples;
                return ch.samples;
            }

            // Met à jour topoValues_ en fonction de dataSource_ (Before / After / Delta).
            void updateTopoValuesFromRecording();

            Recording* recording_ = nullptr;
            DataSource dataSource_;
            bool refDisplayBypass_ = false;
            RefMode refMode_ = RefMode::CAR;
            float refNormX_ = 0.5f;
            float refNormY_ = 0.42f;
            bool useOriginal_ = false;

            // Moteur d'interpolation topo (IDW + colormap) partagé avec le tool template.
            TopoEngine topoEngine_;
            // Valeur scalaire par canal (Before / After / Delta) utilisée pour la topo.
            std::vector<float> topoValues_;
        };

        // Canvases topo internes (AVANT / APRÈS / DELTA) pour aligner la géométrie exacte.
        TopoCanvas topoBeforeCanvas_{ TopoCanvas::DataSource::Before };
        TopoCanvas topoAfterCanvas_{ TopoCanvas::DataSource::After };
        TopoCanvas topoDeltaCanvas_{ TopoCanvas::DataSource::Delta };

        // Zone topo (y=46, h=210) et slider A/B (y=256) — composants séparés pour limiter la zone noire.
        juce::Component topoZoneContainer_;
        juce::Component sliderABStrip_;
        juce::Slider   abSlider_;

        // Info strip entre la top bar et la zone topo (y=26, h=20).
        juce::Label infoLabel_;

        // Panneau droite : trois sous-zones (score qualité, mini PSD, stats delta) pour setBounds dans resized().
        juce::Component scoreQualitePanel_;
        juce::Component miniPsdPanel_;
        juce::Component statsDeltaPanel_;
        // Label du score de qualité (grand nombre au centre de scoreQualitePanel_).
        juce::Label qualityScoreLabel_;

        struct ExclusionButton
        {
            juce::Rectangle<int> bounds;
            int channelIndex = -1;
            bool clickable = false;
        };
        std::vector<ExclusionButton> exclusionButtons_;

        enum class RefMode { CAR, M1, M2, LINK, REST };

        float computeReferenceScore(RefMode mode) const;
        void updateQualityScoreDisplay();

        struct RefModeButton : public juce::Component
        {
            RefModeButton(RefMode m, const juce::String& text);
            void paint(juce::Graphics& g) override;
            void mouseUp(const juce::MouseEvent& e) override;

            void setSelected(bool s);
            bool isSelected() const { return selected_; }
            RefMode getMode() const { return mode_; }

            std::function<void(RefMode)> onClicked;

        private:
            RefMode mode_;
            juce::String text_;
            bool selected_ = false;
        };

        RefModeButton carButton_  { RefMode::CAR,  "CAR" };
        RefModeButton m1Button_   { RefMode::M1,   "M1" };
        RefModeButton m2Button_   { RefMode::M2,   "M2" };
        RefModeButton linkButton_ { RefMode::LINK, "LINK" };
        RefModeButton restButton_ { RefMode::REST, "REST" };

        struct BandButton : public juce::Component
        {
            BandButton(const juce::String& textUtf8, juce::Colour c, float lowHz, float highHz);
            void paint(juce::Graphics& g) override;
            void mouseUp(const juce::MouseEvent& e) override;
            void setSelected(bool s);
            bool isSelected() const { return selected_; }
            float getLowHz() const { return lowHz_; }
            float getHighHz() const { return highHz_; }
            juce::Colour getColour() const { return colour_; }
            std::function<void(float lowHz, float highHz)> onClicked;
        private:
            juce::String text_;
            juce::Colour colour_;
            float lowHz_ = 0.0f;
            float highHz_ = 0.0f;
            bool selected_ = false;
        };

        BandButton deltaBand_ { juce::String::fromUTF8("\xce" "\xb4"), juce::Colour(0xff7766ff), 0.5f, 4.0f };
        BandButton thetaBand_ { juce::String::fromUTF8("\xce" "\xb8"), juce::Colour(0xff00cfff), 4.0f, 8.0f };
        BandButton alphaBand_ { juce::String::fromUTF8("\xce" "\xb1"), juce::Colour(0xff00e87a), 8.0f, 13.0f };
        BandButton betaBand_  { juce::String::fromUTF8("\xce" "\xb2"), juce::Colour(0xffffe100), 13.0f, 30.0f };
        BandButton gammaBand_ { juce::String::fromUTF8("\xce" "\xb3"), juce::Colour(0xffff3d6e), 30.0f, 80.0f };

        void setTopoBand(float lowHz, float highHz, bool fromUserClick);
        void setSelectedBandButton(float lowHz, float highHz);

        struct OnBypButton : public juce::Component
        {
            OnBypButton(const juce::String& text, juce::Colour accent);
            void paint(juce::Graphics& g) override;
            void mouseUp(const juce::MouseEvent& e) override;
            void setSelected(bool s);
            bool isSelected() const { return selected_; }
            std::function<void()> onClicked;
        private:
            juce::String text_;
            juce::Colour accent_;
            bool selected_ = false;
        };

        OnBypButton onButton_  { "ON",  juce::Colour(0xff00e87a) };
        OnBypButton bypButton_ { "BYP", juce::Colour(0xffff3d6e) };
        bool visualBypass_ = false;
        void setVisualBypass(bool enabled, bool fromUserClick);

        struct SmallToggleButton : public juce::Component
        {
            SmallToggleButton(const juce::String& text, juce::Colour accent);
            void paint(juce::Graphics& g) override;
            void mouseUp(const juce::MouseEvent& e) override;
            void setToggled(bool t);
            bool isToggled() const { return toggled_; }
            std::function<void(bool)> onToggled;
        private:
            juce::String text_;
            juce::Colour accent_;
            bool toggled_ = false;
        };

        SmallToggleButton linesToggle_ { "LINES", juce::Colour(0xffff8c00) };
        SmallToggleButton deltaToggle_ { "DELTA", juce::Colour(0xffffe100) };
        bool showLines_ = false;
        bool showDeltaHead_ = false;  // DELTA masqué par défaut ; visible quand l'utilisateur active le bouton DELTA
        void setShowLines(bool enabled, bool fromUserClick);
        void setShowDeltaHead(bool enabled, bool fromUserClick);

        void setMode(RefMode m, bool fromUserClick);
        RefMode getModeFromRecording() const;
        void updateM1M2EnabledFromRecording();
        static bool hasChannelOriginalName(const Recording& rec, const juce::String& targetUpper);
        static int findChannelIndexByOriginalName(const Recording& rec, const juce::String& targetUpper);

        void syncFromRecording();
        void applyParamsToRecording();

        static constexpr int kStatusBarH = 20;
        std::pair<juce::String, juce::String> getActiveReferenceStatusText() const;
    };

    std::function<void()> onClose;
    std::function<void()> onParameterChanged;
    ContentComponent content;

private:
    ModernLookAndFeel modernLookAndFeel_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ReRefWindow)
};

#if !defined(SIGNAL_STUDIO_REREF_WINDOW_HEADER_ONLY)
#define SIGNAL_STUDIO_REREF_WINDOW_HEADER_ONLY 1

//==============================================================================
// Header-only implementation (avoids touching build scripts)
//==============================================================================
inline ReRefWindow::ContentComponent::RefModeButton::RefModeButton(RefMode m, const juce::String& text)
    : mode_(m), text_(text)
{
    setWantsKeyboardFocus(false);
}

inline void ReRefWindow::ContentComponent::RefModeButton::setSelected(bool s)
{
    if (selected_ == s) return;
    selected_ = s;
    repaint();
}

inline void ReRefWindow::ContentComponent::RefModeButton::mouseUp(const juce::MouseEvent& e)
{
    if (!isEnabled()) return;
    if (!e.mouseWasClicked()) return;
    if (onClicked) onClicked(mode_);
}

inline void ReRefWindow::ContentComponent::RefModeButton::paint(juce::Graphics& g)
{
    // Couleur d'accent du groupe référence (même teinte que le titre RE—REF / bouton ON)
    const auto accent = juce::Colour(0xff00e87a);
    const auto inactiveBorder = juce::Colour(0xff1a1a1a);
    const auto inactiveText = juce::Colour(0xff2e2e2e);

    const bool enabled = isEnabled();
    const bool active = selected_;

    juce::Colour fill = juce::Colours::transparentBlack;
    juce::Colour border = inactiveBorder;
    juce::Colour textC = inactiveText;

    if (active)
    {
        fill = accent.withAlpha(0.13f);
        border = accent.withAlpha(0.34f);
        textC = accent;
    }

    if (!enabled)
    {
        fill = fill.withMultipliedAlpha(0.35f);
        border = border.withMultipliedAlpha(0.35f);
        textC = textC.withMultipliedAlpha(0.35f);
    }

    auto r = getLocalBounds().toFloat();
    g.setColour(fill);
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(border);
    g.drawRoundedRectangle(r, 2.0f, 1.0f);

    g.setColour(textC);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText(text_, getLocalBounds(), juce::Justification::centred, true);
}

inline ReRefWindow::ContentComponent::BandButton::BandButton(const juce::String& textUtf8, juce::Colour c, float lowHz, float highHz)
    : text_(textUtf8), colour_(c), lowHz_(lowHz), highHz_(highHz)
{
    setWantsKeyboardFocus(false);
}

inline void ReRefWindow::ContentComponent::BandButton::setSelected(bool s)
{
    if (selected_ == s) return;
    selected_ = s;
    repaint();
}

inline void ReRefWindow::ContentComponent::BandButton::mouseUp(const juce::MouseEvent& e)
{
    if (!isEnabled()) return;
    if (!e.mouseWasClicked()) return;
    if (onClicked) onClicked(lowHz_, highHz_);
}

inline void ReRefWindow::ContentComponent::BandButton::paint(juce::Graphics& g)
{
    const auto inactiveBorder = juce::Colour(0xff1a1a1a);
    const auto inactiveText = juce::Colour(0xff2e2e2e);

    juce::Colour fill = juce::Colours::transparentBlack;
    juce::Colour border = inactiveBorder;
    juce::Colour textC = inactiveText;

    if (selected_)
    {
        fill = colour_.withAlpha(0.13f);
        border = colour_.withAlpha(0.34f);
        textC = colour_;
    }

    auto r = getLocalBounds().toFloat();
    g.setColour(fill);
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(border);
    g.drawRoundedRectangle(r, 2.0f, 1.0f);

    g.setColour(textC);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText(text_, getLocalBounds(), juce::Justification::centred, true);
}

inline ReRefWindow::ContentComponent::OnBypButton::OnBypButton(const juce::String& text, juce::Colour accent)
    : text_(text), accent_(accent)
{
    setWantsKeyboardFocus(false);
}

inline void ReRefWindow::ContentComponent::OnBypButton::setSelected(bool s)
{
    if (selected_ == s) return;
    selected_ = s;
    repaint();
}

inline void ReRefWindow::ContentComponent::OnBypButton::mouseUp(const juce::MouseEvent& e)
{
    if (!isEnabled()) return;
    if (!e.mouseWasClicked()) return;
    if (onClicked) onClicked();
}

inline void ReRefWindow::ContentComponent::OnBypButton::paint(juce::Graphics& g)
{
    const auto inactiveBorder = juce::Colour(0xff1a1a1a);
    const auto inactiveText = juce::Colour(0xff2e2e2e);

    juce::Colour fill = juce::Colours::transparentBlack;
    juce::Colour border = inactiveBorder;
    juce::Colour textC = inactiveText;

    if (selected_)
    {
        fill = accent_.withAlpha(0.13f);
        border = accent_.withAlpha(0.34f);
        textC = accent_;
    }

    auto r = getLocalBounds().toFloat();
    g.setColour(fill);
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(border);
    g.drawRoundedRectangle(r, 2.0f, 1.0f);

    g.setColour(textC);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText(text_, getLocalBounds(), juce::Justification::centred, true);
}

inline ReRefWindow::ContentComponent::SmallToggleButton::SmallToggleButton(const juce::String& text, juce::Colour accent)
    : text_(text), accent_(accent)
{
    setWantsKeyboardFocus(false);
}

inline void ReRefWindow::ContentComponent::SmallToggleButton::setToggled(bool t)
{
    if (toggled_ == t) return;
    toggled_ = t;
    repaint();
}

inline void ReRefWindow::ContentComponent::SmallToggleButton::mouseUp(const juce::MouseEvent& e)
{
    if (!isEnabled()) return;
    if (!e.mouseWasClicked()) return;
    toggled_ = !toggled_;
    repaint();
    if (onToggled) onToggled(toggled_);
}

inline void ReRefWindow::ContentComponent::SmallToggleButton::paint(juce::Graphics& g)
{
    const auto inactiveBorder = juce::Colour(0xff1a1a1a);
    const auto inactiveText = juce::Colour(0xff2e2e2e);

    juce::Colour fill = juce::Colours::transparentBlack;
    juce::Colour border = inactiveBorder;
    juce::Colour textC = inactiveText;

    if (toggled_)
    {
        fill = accent_.withAlpha(0.13f);
        border = accent_.withAlpha(0.34f);
        textC = accent_;
    }

    auto r = getLocalBounds().toFloat();
    g.setColour(fill);
    g.fillRoundedRectangle(r, 2.0f);
    g.setColour(border);
    g.drawRoundedRectangle(r, 2.0f, 1.0f);

    g.setColour(textC);
    g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
    g.drawText(text_, getLocalBounds(), juce::Justification::centred, true);
}

inline ReRefWindow::ReRefWindow(const juce::String& name, Recording* initialRecording)
    : DocumentWindow(name, juce::Colour(0xff1B1B1E), 0),
      content(name, initialRecording)
{
    setLookAndFeel(&modernLookAndFeel_);
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0);
    setTitleBarButtonsRequired(0, false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content, false);
    setResizable(false, false);
    setSize(680, 344);
    centreWithSize(680, 344);
    setVisible(true);
    toBack();
    setMinimised(false);
}

inline ReRefWindow::~ReRefWindow()
{
    setLookAndFeel(nullptr);
}

inline void ReRefWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

inline void ReRefWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

inline ReRefWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : currentRecording_(initialRecording)
{
    (void)name;
    setOpaque(true);

    // Zone topo (y=46, h=210) — conteneur qui limite strictement la zone à 210px de haut (transparent, fond déjà dans parent).
    addAndMakeVisible(topoZoneContainer_);
    topoZoneContainer_.addAndMakeVisible(topoBeforeCanvas_);
    topoZoneContainer_.addAndMakeVisible(topoAfterCanvas_);
    topoZoneContainer_.addChildComponent(topoDeltaCanvas_);
    topoDeltaCanvas_.setVisible(showDeltaHead_);
    scoreQualitePanel_.setOpaque(false);
    miniPsdPanel_.setOpaque(false);
    statsDeltaPanel_.setOpaque(false);
    topoZoneContainer_.addAndMakeVisible(scoreQualitePanel_);
    topoZoneContainer_.addAndMakeVisible(miniPsdPanel_);
    topoZoneContainer_.addAndMakeVisible(statsDeltaPanel_);

    // Label du score de qualité (affiché dans scoreQualitePanel_).
    qualityScoreLabel_.setJustificationType(juce::Justification::centred);
    qualityScoreLabel_.setFont(juce::Font("Courier New", 20.0f, juce::Font::bold));
    qualityScoreLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff00e87a));
    qualityScoreLabel_.setText("--", juce::dontSendNotification);
    addAndMakeVisible(qualityScoreLabel_);

    // Slider A/B immédiatement sous la zone topo (y=256) — fond dessiné dans paint().
    addAndMakeVisible(sliderABStrip_);

    // Slider A/B (AVANT ↔ APRÈS) entre topo et barre d'exclusion.
    abSlider_.setRange(0.0, 1.0, 0.01);
    abSlider_.setValue(1.0);
    abSlider_.setSliderStyle(juce::Slider::LinearHorizontal);
    abSlider_.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 0, 0);
    abSlider_.setColour(juce::Slider::trackColourId, juce::Colour(0xff00e87a).withAlpha(0.35f));
    abSlider_.setColour(juce::Slider::thumbColourId, juce::Colour(0xff00e87a));
    abSlider_.setColour(juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
    addAndMakeVisible(abSlider_);

    // Info strip (texte explicatif entre top bar et zone topo).
    infoLabel_.setJustificationType(juce::Justification::centredLeft);
    infoLabel_.setFont(juce::Font("Courier New", 7.0f, juce::Font::plain));
    infoLabel_.setColour(juce::Label::textColourId, juce::Colour(0xff1e1e1e));
    infoLabel_.setText("", juce::dontSendNotification);
    addAndMakeVisible(infoLabel_);

    auto hook = [this](RefMode m) { setMode(m, true); };
    carButton_.onClicked = hook;
    m1Button_.onClicked = hook;
    m2Button_.onClicked = hook;
    linkButton_.onClicked = hook;
    restButton_.onClicked = hook;

    addAndMakeVisible(carButton_);
    addAndMakeVisible(m1Button_);
    addAndMakeVisible(m2Button_);
    addAndMakeVisible(linkButton_);
    addAndMakeVisible(restButton_);

    auto bandHook = [this](float lowHz, float highHz) { setTopoBand(lowHz, highHz, true); };
    deltaBand_.onClicked = bandHook;
    thetaBand_.onClicked = bandHook;
    alphaBand_.onClicked = bandHook;
    betaBand_.onClicked = bandHook;
    gammaBand_.onClicked = bandHook;
    addAndMakeVisible(deltaBand_);
    addAndMakeVisible(thetaBand_);
    addAndMakeVisible(alphaBand_);
    addAndMakeVisible(betaBand_);
    addAndMakeVisible(gammaBand_);

    onButton_.onClicked = [this]() { setVisualBypass(false, true); };
    bypButton_.onClicked = [this]() { setVisualBypass(true, true); };
    addAndMakeVisible(onButton_);
    addAndMakeVisible(bypButton_);

    linesToggle_.onToggled = [this](bool on) { setShowLines(on, true); };
    deltaToggle_.onToggled = [this](bool on) { setShowDeltaHead(on, true); };
    addAndMakeVisible(linesToggle_);
    addAndMakeVisible(deltaToggle_);

    // Par défaut : α (8–13 Hz)
    setSelectedBandButton(8.0f, 13.0f);

    topoBeforeCanvas_.setRecording(initialRecording);
    topoAfterCanvas_.setRecording(initialRecording);
    topoDeltaCanvas_.setRecording(initialRecording);
    syncFromRecording();
}

// Positions standard 10-05 pour le dessin des électrodes (même référentiel que TestWindow).
namespace {
    const std::map<juce::String, std::pair<float, float>>& getReRefStandardPositions()
    {
        static const std::map<juce::String, std::pair<float, float>> m = {
            {"FP1", {0.3680f, 0.1237f}}, {"FPZ", {0.5005f, 0.1001f}}, {"FP2", {0.6324f, 0.1238f}},
            {"AF7", {0.2520f, 0.1899f}}, {"AF3", {0.3478f, 0.1529f}}, {"AFZ", {0.5009f, 0.1684f}}, {"AF4", {0.6578f, 0.1565f}}, {"AF8", {0.7481f, 0.1899f}},
            {"F9", {0.2068f, 0.3258f}}, {"F7", {0.1609f, 0.2950f}}, {"F5", {0.1868f, 0.2666f}}, {"F3", {0.2938f, 0.2820f}}, {"F1", {0.3992f, 0.2914f}},
            {"FZ", {0.5011f, 0.2932f}}, {"F2", {0.6080f, 0.2891f}}, {"F4", {0.7122f, 0.2777f}}, {"F6", {0.8185f, 0.2663f}}, {"F8", {0.8384f, 0.2942f}}, {"F10", {0.7957f, 0.3275f}},
            {"FT9", {0.1607f, 0.4412f}}, {"FT7", {0.1096f, 0.4317f}}, {"FC5", {0.1458f, 0.4145f}}, {"FC3", {0.2699f, 0.4131f}}, {"FC1", {0.3880f, 0.4145f}},
            {"FCZ", {0.5012f, 0.4142f}}, {"FC2", {0.6155f, 0.4122f}}, {"FC4", {0.7343f, 0.4108f}}, {"FC6", {0.8560f, 0.4108f}}, {"FT8", {0.8895f, 0.4266f}}, {"FT10", {0.8393f, 0.4421f}},
            {"T9", {0.1557f, 0.5634f}}, {"T7", {0.1094f, 0.5743f}}, {"C5", {0.1535f, 0.5594f}}, {"C3", {0.2741f, 0.5402f}}, {"C1", {0.3907f, 0.5302f}},
            {"CZ", {0.5011f, 0.5261f}}, {"C2", {0.6150f, 0.5294f}}, {"C4", {0.7316f, 0.5376f}}, {"C6", {0.8505f, 0.5537f}}, {"T8", {0.8916f, 0.5691f}}, {"T10", {0.8436f, 0.5657f}},
            {"TP9", {0.1818f, 0.6729f}}, {"TP7", {0.1493f, 0.6902f}}, {"CP5", {0.1916f, 0.6803f}}, {"CP3", {0.2978f, 0.6496f}}, {"CP1", {0.4011f, 0.6317f}},
            {"CPZ", {0.5010f, 0.6272f}}, {"CP2", {0.6068f, 0.6310f}}, {"CP4", {0.7094f, 0.6466f}}, {"CP6", {0.8144f, 0.6739f}}, {"TP8", {0.8521f, 0.6875f}}, {"TP10", {0.8181f, 0.6736f}},
            {"P9", {0.2383f, 0.7644f}}, {"P7", {0.2192f, 0.7847f}}, {"P5", {0.2539f, 0.7791f}}, {"P3", {0.3339f, 0.7468f}}, {"P1", {0.4187f, 0.7288f}},
            {"PZ", {0.5009f, 0.7224f}}, {"P2", {0.5893f, 0.7252f}}, {"P4", {0.6722f, 0.7430f}}, {"P6", {0.7486f, 0.7779f}}, {"P8", {0.7827f, 0.7828f}}, {"P10", {0.7624f, 0.7641f}},
            {"PO7", {0.2829f, 0.8860f}}, {"PO3", {0.3793f, 0.8333f}}, {"POZ", {0.5007f, 0.8183f}}, {"PO4", {0.6221f, 0.8348f}}, {"PO8", {0.7195f, 0.8849f}},
            {"PO9", {0.2600f, 0.8900f}}, {"PO10", {0.7400f, 0.8900f}},
            {"O1", {0.3916f, 0.9143f}}, {"OZ", {0.5004f, 0.9136f}}, {"O2", {0.6101f, 0.9139f}},
            {"OI1", {0.4400f, 0.8800f}}, {"OI2", {0.5600f, 0.8800f}}, {"IZ", {0.5000f, 0.9000f}}, {"I1", {0.4400f, 0.8800f}}, {"I2", {0.5600f, 0.8800f}},
            {"M1", {0.1200f, 0.5500f}}, {"M2", {0.8800f, 0.5500f}}
        };
        return m;
    }
}

inline void ReRefWindow::ContentComponent::TopoCanvas::paint(juce::Graphics& g)
{
    // Toujours dessiner le fond (ne jamais afficher un rectangle noir vide).
    g.fillAll(juce::Colour(0xff080808));

    const int w = getWidth();
    const int h = getHeight();
    if (w <= 0 || h <= 0)
        return;

    const float centerX = (float)w * 0.5f;
    const float centerY = (float)h * 0.5f;
    const float radius = juce::jmin((float)w, (float)h) * 0.4f;

    // ---------------------------------------------------------------------
    // Rendu IDW de la carte topo (fond coloré) via TopoEngine, si données dispo.
    // ---------------------------------------------------------------------
    if (recording_ != nullptr && !recording_->channels.empty() && !topoValues_.empty())
    {
        const auto& chs = recording_->channels;
        const auto& stdPos = getReRefStandardPositions();

        std::vector<std::pair<float, float>> positions;
        std::vector<bool> includeFlags;
        positions.reserve(chs.size());
        includeFlags.reserve(chs.size());

        const size_t nCh = chs.size();
        for (size_t i = 0; i < nCh; ++i)
        {
            const auto& ch = chs[i];
            float nx = 0.5f, ny = 0.5f;

            if (ch.hasPosition)
            {
                nx = ch.positionX;
                ny = ch.positionY;
            }
            else
            {
                juce::String nameUpper = ch.name.toUpperCase().trim();
                if (nameUpper.isEmpty())
                    nameUpper = (ch.originalName.toUpperCase().trim());
                auto it = stdPos.find(nameUpper);
                if (it != stdPos.end())
                {
                    nx = it->second.first;
                    ny = it->second.second;
                }
                else
                {
                    // Fallback : placer sur un cercle autour de la tête.
                    const float angle = (float)i / (float)juce::jmax<size_t>(1, nCh) * juce::MathConstants<float>::twoPi
                                       - juce::MathConstants<float>::halfPi;
                    const float r = 0.48f;
                    nx = 0.5f + std::cos(angle) * r;
                    ny = 0.5f + std::sin(angle) * r;
                }
            }

            positions.emplace_back(nx, ny);

            // Inclure uniquement les canaux non exclus dans l'interpolation.
            const bool include = !ch.excluded;
            includeFlags.push_back(include);
        }

        topoEngine_.setElectrodes(positions, includeFlags);
        topoEngine_.setValues(topoValues_);
        const bool isDelta = (dataSource_ == DataSource::Delta);
        topoEngine_.setMode(isDelta);
        topoEngine_.ensureIdwReady();

        juce::Image img;
        if (topoEngine_.render(img) && img.isValid())
        {
            const int dstX = (int)std::round(centerX - radius);
            const int dstY = (int)std::round(centerY - radius);
            const int dstW = (int)std::round(radius * 2.0f);
            const int dstH = (int)std::round(radius * 2.0f);

            g.setOpacity(1.0f);
            g.drawImageWithin(img, dstX, dstY, dstW, dstH, juce::RectanglePlacement::stretchToFit);
        }
    }

    // Ellipse tête (toujours visible)
    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawEllipse(centerX - radius, centerY - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    // Nez (triangle en haut)
    juce::Path nose;
    const float noseX = centerX;
    const float noseY = centerY - radius;
    const float noseSize = radius * 0.12f;
    nose.startNewSubPath(noseX, noseY);
    nose.lineTo(noseX - noseSize * 0.5f, noseY - noseSize);
    nose.lineTo(noseX + noseSize * 0.5f, noseY - noseSize);
    nose.closeSubPath();
    g.strokePath(nose, juce::PathStrokeType(1.0f));

    // Oreilles
    const float earRadius = radius * 0.18f;
    const float earY = centerY;
    g.drawEllipse(centerX - radius - earRadius * 0.5f, earY - earRadius, earRadius * 2.0f, earRadius * 2.0f, 1.0f);
    g.drawEllipse(centerX + radius - earRadius * 1.5f, earY - earRadius, earRadius * 2.0f, earRadius * 2.0f, 1.0f);

    // Électrodes en gris #333333 à leurs positions (même si originalSamples vide ou PSD échoue).
    const float electrodeRadius = 3.5f;
    const juce::Colour electrodeGrey(0xff333333);
    const auto& stdPos = getReRefStandardPositions();

    if (recording_ != nullptr && !recording_->channels.empty())
    {
        const size_t nCh = recording_->channels.size();
        for (size_t i = 0; i < nCh; ++i)
        {
            const auto& ch = recording_->channels[i];
            float nx, ny;
            if (ch.hasPosition)
            {
                nx = ch.positionX;
                ny = ch.positionY;
            }
            else
            {
                juce::String nameUpper = ch.name.toUpperCase().trim();
                if (nameUpper.isEmpty())
                    nameUpper = (ch.originalName.toUpperCase().trim());
                auto it = stdPos.find(nameUpper);
                if (it != stdPos.end())
                {
                    nx = it->second.first;
                    ny = it->second.second;
                }
                else
                {
                    const float angle = (float)i / (float)juce::jmax<size_t>(1, nCh) * juce::MathConstants<float>::twoPi
                                       - juce::MathConstants<float>::halfPi;
                    const float r = 0.48f;
                    nx = 0.5f + std::cos(angle) * r;
                    ny = 0.5f + std::sin(angle) * r;
                }
            }
            const float px = centerX + (nx - 0.5f) * radius * 2.0f;
            const float py = centerY + (ny - 0.5f) * radius * 2.0f;
            g.setColour(electrodeGrey);
            g.drawEllipse(px - electrodeRadius, py - electrodeRadius, electrodeRadius * 2.0f, electrodeRadius * 2.0f, 1.0f);
        }
    }
    else
    {
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.setFont(juce::FontOptions(12.0f, juce::Font::plain));
        g.drawText("No file loaded", 0, 0, w, h, juce::Justification::centred);
    }

    // Point de référence orange (uniquement pour le canvas APRÈS), en coordonnées locales.
    if (dataSource_ == DataSource::After)
    {
        // Couleur de base pour le point de référence (orange).
        const juce::Colour refColBase(0xffff8c00);
        const float headCenterX = (float)w * 0.5f;
        const float headCenterY = (float)h * 0.42f;
        const float radius = juce::jmin((float)w, (float)h) * 0.4f;

        float refPx, refPy;
        if (refMode_ == RefMode::CAR || refMode_ == RefMode::REST)
        {
            refPx = headCenterX;
            refPy = headCenterY;
        }
        else
        {
            refPx = centerX + (refNormX_ - 0.5f) * radius * 2.0f;
            refPy = centerY + (refNormY_ - 0.5f) * radius * 2.0f;
        }

        if (refDisplayBypass_)
        {
            g.setFont(juce::Font("Courier New", 10.0f, juce::Font::bold));
            g.setColour(refColBase);
            g.drawText("x", (int)(refPx - 8.0f), (int)(refPy - 8.0f), 16, 16, juce::Justification::centred, true);
        }
        else if (refMode_ == RefMode::CAR || refMode_ == RefMode::REST)
        {
            const float ringR = radius * 0.88f;
            const int nPts = 16;
            const float dotR = 2.5f;
            // 16 points CAR : petits cercles (r=2.5) à 25% d'opacité pour ne pas écraser les électrodes.
            g.setColour(refColBase.withAlpha(0.25f));
            for (int k = 0; k < nPts; ++k)
            {
                const float theta = juce::MathConstants<float>::twoPi * (float)k / (float)nPts;
                const float x = headCenterX + std::cos(theta) * ringR;
                const float y = headCenterY + std::sin(theta) * ringR;
                g.fillEllipse(x - dotR, y - dotR, dotR * 2.0f, dotR * 2.0f);
            }
        }
        else
        {
            const float haloR = 20.0f;
            juce::ColourGradient haloGrad(refColBase.withAlpha(0.4f), refPx, refPy,
                                          refColBase.withAlpha(0.0f), refPx + haloR, refPy, true);
            g.setGradientFill(haloGrad);
            g.fillEllipse(refPx - haloR, refPy - haloR, haloR * 2.0f, haloR * 2.0f);
            const float r6 = 6.0f;
            g.setColour(refColBase);
            g.fillEllipse(refPx - r6, refPy - r6, r6 * 2.0f, r6 * 2.0f);
        }
    }
}

inline void ReRefWindow::ContentComponent::TopoCanvas::updateTopoValuesFromRecording()
{
    topoValues_.clear();

    if (recording_ == nullptr || recording_->channels.empty())
        return;

    const auto& chs   = recording_->channels;
    const auto& origs = recording_->originalChannels;
    const size_t nCh  = chs.size();

    topoValues_.resize(nCh, 0.0f);

    // RMS simple sur la fenêtre complète (ou sous-ensemble si besoin plus tard).
    auto computeRms = [](const std::vector<float>& samples) -> float
    {
        if (samples.empty())
            return 0.0f;
        const size_t n = samples.size();
        double acc = 0.0;
        for (size_t i = 0; i < n; ++i)
            acc += (double)samples[i] * (double)samples[i];
        return (float)std::sqrt(acc / (double)n);
    };

    for (size_t i = 0; i < nCh; ++i)
    {
        const auto& ch = chs[i];

        if (dataSource_ == DataSource::Before)
        {
            const auto& base = getBaseSamples(ch);
            topoValues_[i] = computeRms(base);
        }
        else if (dataSource_ == DataSource::After)
        {
            topoValues_[i] = computeRms(ch.samples);
        }
        else // DataSource::Delta
        {
            const std::vector<float>* after = &ch.samples;
            const std::vector<float>* before = nullptr;

            if (i < origs.size())
            {
                const auto& o = origs[i];
                if (!o.samples.empty())
                    before = &o.samples;
            }

            if (before == nullptr)
                before = after;

            const float a = computeRms(*after);
            const float b = computeRms(*before);
            topoValues_[i] = a - b;
        }
    }
}

inline void ReRefWindow::ContentComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    const int titleH = 36;
    auto titleBar = bounds.removeFromTop(titleH);

    // Mettre à jour l'état du point de référence pour le canvas APRÈS (coordonnées locales au canvas).
    RefMode mode = RefMode::CAR;
    if (carButton_.isSelected())           mode = RefMode::CAR;
    else if (m1Button_.isSelected())       mode = RefMode::M1;
    else if (m2Button_.isSelected())      mode = RefMode::M2;
    else if (linkButton_.isSelected())     mode = RefMode::LINK;
    else if (restButton_.isSelected())     mode = RefMode::REST;

    float refNormX = 0.5f;
    float refNormY = 0.42f;
    if (!visualBypass_ && currentRecording_ != nullptr && (mode == RefMode::M1 || mode == RefMode::M2 || mode == RefMode::LINK))
    {
        const int idxM1 = findChannelIndexByOriginalName(*currentRecording_, "M1");
        const int idxM2 = findChannelIndexByOriginalName(*currentRecording_, "M2");
        if (mode == RefMode::LINK && idxM1 >= 0 && idxM2 >= 0)
        {
            const auto& ch1 = currentRecording_->channels[(size_t)idxM1];
            const auto& ch2 = currentRecording_->channels[(size_t)idxM2];
            if (ch1.hasPosition && ch2.hasPosition)
            {
                refNormX = 0.5f * (ch1.positionX + ch2.positionX);
                refNormY = 0.5f * (ch1.positionY + ch2.positionY);
            }
        }
        else
        {
            const int idx = (mode == RefMode::M1) ? idxM1 : idxM2;
            if (idx >= 0 && idx < (int)currentRecording_->channels.size())
            {
                const auto& ch = currentRecording_->channels[(size_t)idx];
                if (ch.hasPosition)
                {
                    refNormX = ch.positionX;
                    refNormY = ch.positionY;
                }
            }
        }
    }
    topoAfterCanvas_.setReferenceState(visualBypass_, static_cast<TopoCanvas::RefMode>(static_cast<int>(mode)), refNormX, refNormY);

    // Fond global du contenu (hors canvases topo) : #070707
    g.setColour(juce::Colour(0xff070707));
    g.fillAll();
    // Info strip entre top bar et zone topo : {0, 26, getWidth(), 20}
    g.setColour(juce::Colour(0xff080808));
    g.fillRect(0, 26, getWidth(), 20);
    // Bande slider A/B (y=256, h=22) légèrement plus claire
    g.setColour(juce::Colour(0xff0a0a0a));
    g.fillRect(0, 256, getWidth(), 22);

    // Titlebar légèrement plus claire
    g.setColour(juce::Colour(0xff151515));
    g.fillRect(titleBar);
    g.setColour(juce::Colour(0xff0b0b0b));
    g.fillRect(titleBar.getX(), titleBar.getBottom() - 1, titleBar.getWidth(), 1);

    const int leftPad = 10;
    const int dotDiameter = 8;
    const int dotGap = 6;
    const juce::Colour dotColours[3] = {
        juce::Colour(0xffff5f57), juce::Colour(0xfffebc2e), juce::Colour(0xff28c840)
    };
    for (int i = 0; i < 3; ++i)
    {
        float cx = (float)(leftPad + i * (dotDiameter + dotGap) + dotDiameter / 2);
        float cy = (float)titleBar.getCentreY();
        juce::Colour c = dotColours[i];
        // Glow subtil autour de chaque dot
        g.setColour(c.withAlpha(0.22f));
        g.fillEllipse(cx - dotDiameter * 0.5f - 2.0f, cy - dotDiameter * 0.5f - 2.0f,
                      (float)dotDiameter + 4.0f, (float)dotDiameter + 4.0f);
        g.setColour(c);
        g.fillEllipse(cx - dotDiameter * 0.5f, cy - dotDiameter * 0.5f, (float)dotDiameter, (float)dotDiameter);
    }

    {
        const juce::String title = juce::String::fromUTF8("RE" "\xe2" "\x80" "\x94" "REF");
        const int dotsBlockW = 3 * dotDiameter + 2 * dotGap;
        const int titleX = leftPad + dotsBlockW + 10;

        // Titre "RE—REF" en 9px Courier New bold #00e87a avec glow subtil
        g.setFont(juce::Font("Courier New", 9.0f, juce::Font::bold));
        juce::Rectangle<int> textArea(titleX, titleBar.getY(), 120, titleH);

        // Halo léger sous le texte
        g.setColour(juce::Colour(0xff00e87a).withAlpha(0.25f));
        g.drawText(title, textArea.translated(0, 1), juce::Justification::centredLeft, true);

        // Texte principal
        g.setColour(juce::Colour(0xff00e87a));
        g.drawText(title, textArea, juce::Justification::centredLeft, true);
    }

    // Séparateurs verticaux 1px #1e1e1e entre groupes de boutons
    g.setColour(juce::Colour(0xff1e1e1e));
    if (sepAfterTitleX_ > 0)
        g.fillRect(sepAfterTitleX_, titleBar.getY() + 6, 1, titleH - 12);
    if (sepAfterRefX_ > 0)
        g.fillRect(sepAfterRefX_, titleBar.getY() + 6, 1, titleH - 12);
    if (sepAfterBandsX_ > 0)
        g.fillRect(sepAfterBandsX_, titleBar.getY() + 6, 1, titleH - 12);

    // Status bar (bottom)
    auto statusBar = bounds.removeFromBottom(kStatusBarH);
    g.setColour(juce::Colour(0xff090909));
    g.fillRect(statusBar);
    g.setColour(juce::Colour(0xff0c0c0c));
    g.fillRect(statusBar.getX(), statusBar.getY(), statusBar.getWidth(), 1);

    // Left text: active ref name + description
    {
        auto [name, desc] = getActiveReferenceStatusText();
        const int padX = 10;
        auto textArea = statusBar.reduced(padX, 0);
        g.setFont(juce::Font("Courier New", 7.0f, juce::Font::bold));
        g.setColour(juce::Colour(0xff00e87a));
        const int nameW = 72;
        g.drawText(name, textArea.removeFromLeft(nameW), juce::Justification::centredLeft, true);
        g.setFont(juce::Font("Courier New", 7.0f, juce::Font::plain));
        g.setColour(juce::Colour(0xff282828));
        g.drawText(desc, textArea, juce::Justification::centredLeft, true);
    }

    // Right text: "X canaux inclus" (mis à jour en fonction des exclusions)
    {
        int included = 0;
        if (currentRecording_)
        {
            for (const auto& ch : currentRecording_->channels)
                if (!ch.excluded)
                    ++included;
        }

        juce::String rightText = juce::String(included) + " canaux inclus";
        auto rightArea = statusBar.withTrimmedLeft(statusBar.getRight() - 110).reduced(6, 0);
        g.setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
        g.setColour(juce::Colour(0xff1e1e1e));
        g.drawText(rightText, rightArea, juce::Justification::centredRight, true);
    }

    exclusionButtons_.clear();

    // BARRE D'EXCLUSION ------------------------------------------------------------
    // Exactement {0, 278, 680, 48} (largeur = getWidth() car fenêtre fixée à 680).
    const int exclBarH = 48;
    juce::Rectangle<int> exclBar(0, 278, getWidth(), exclBarH);

    // Fond et bordure
    g.setColour(juce::Colour(0xff090909));
    g.fillRect(exclBar);
    g.setColour(juce::Colour(0xff0c0c0c));
    g.fillRect(exclBar.getX(), exclBar.getY(), exclBar.getWidth(), 1);

    // Labels gauche/droite
    juce::Rectangle<int> exclContent = exclBar.reduced(10, 5);
    juce::Rectangle<int> leftArea = exclContent.removeFromLeft(exclContent.getWidth() / 2);
    juce::Rectangle<int> rightArea = exclContent;

    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
    g.setColour(juce::Colour(0xff1e1e1e));
    juce::Font f = g.getCurrentFont();
    f.setExtraKerningFactor(0.2f);
    g.setFont(f);
    g.drawText("EXCLURE DU CALCUL", leftArea, juce::Justification::centredLeft, true);

    int numExcluded = 0;
    int numTotal = 0;
    if (currentRecording_)
    {
        for (const auto& ch : currentRecording_->channels)
        {
            if (!ch.samples.empty())
            {
                ++numTotal;
                if (ch.excluded)
                    ++numExcluded;
            }
        }
    }
    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
    g.setColour(juce::Colour(0xff1a1a1a));
    juce::String exclText = juce::String(numExcluded) + " exclus";
    g.drawText(exclText, rightArea, juce::Justification::centredRight, true);

    // Boutons par canal (enroulement automatique)
    if (currentRecording_)
    {
        juce::Rectangle<int> btnRow = exclBar.reduced(10, 5);
        btnRow.removeFromTop(12); // espace pour les labels

        int x = btnRow.getX();
        const int y = btnRow.getY();
        const int h = 13;
        const int gapX = 2;

        const auto& channels = currentRecording_->channels;
        for (int i = 0; i < (int)channels.size(); ++i)
        {
            const auto& ch = channels[(size_t)i];
            juce::String channelDisplayName = ch.name;
            if (channelDisplayName.isEmpty())
                channelDisplayName = ch.originalName;
            juce::String upper = (ch.originalName.isNotEmpty() ? ch.originalName : ch.name).toUpperCase().trim();

            const bool isPhysio =
                upper.startsWith("EOG") || upper.startsWith("EMG") ||
                upper.startsWith("ECG") || upper.startsWith("RESP") ||
                upper.startsWith("GSR");
            const bool isRef = (upper == "M1" || upper == "M2");

            // Pré-exclusion des physiologiques et références
            if ((isPhysio || isRef) && !ch.excluded)
            {
                currentRecording_->channels[(size_t)i].excluded = true;
            }

            int w = juce::jmax(18, (int)std::round((float)channelDisplayName.length() * 7.0f) + 6);
            if (x + w > btnRow.getRight())
            {
                x = btnRow.getX();
            }
            juce::Rectangle<int> btn(x, y, w, h);
            x += w + gapX;

            ExclusionButton b;
            b.bounds = btn;
            b.channelIndex = i;
            b.clickable = !isPhysio && !isRef;

            // Style visuel
            juce::Colour fill = juce::Colours::transparentBlack;
            juce::Colour border;
            juce::Colour textCol;
            bool manualExcluded = (!isPhysio && !isRef && ch.excluded);

            if (isPhysio)
            {
                fill = juce::Colour(0x1aff8c00);
                border = juce::Colour(0x30ff8c00);
                textCol = juce::Colour(0xffff8c00);
            }
            else if (isRef)
            {
                fill = juce::Colour(0x10ffe100);
                border = juce::Colour(0x30ffe100);
                textCol = juce::Colour(0xffffe100).withAlpha(0.55f);
            }
            else if (manualExcluded)
            {
                fill = juce::Colour(0x14ff3d6e);
                border = juce::Colour(0x44ff3d6e);
                textCol = juce::Colour(0xffff3d6e);
            }
            else
            {
                border = juce::Colour(0xff141414);
                textCol = juce::Colour(0xff2a2a2a);
            }

            g.setColour(fill);
            g.fillRoundedRectangle(btn.toFloat(), 2.0f);
            g.setColour(border);
            g.drawRoundedRectangle(btn.toFloat(), 2.0f, 1.0f);

            g.setFont(juce::Font("Courier New", 7.0f, juce::Font::plain));
            g.setColour(textCol);
            g.drawText(channelDisplayName, btn.reduced(3, 0), juce::Justification::centred, true);

            // Strikethrough pour exclusion manuelle
            if (manualExcluded)
            {
                const int yMid = btn.getCentreY();
                g.drawLine((float)btn.getX() + 3.0f, (float)yMid,
                           (float)btn.getRight() - 3.0f, (float)yMid, 1.0f);
            }

            exclusionButtons_.push_back(b);
        }
    }

    // Labels au-dessus des canvas topo (en dehors des zones topo), coordonnées fixes
    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xff222222));
    g.drawText("AVANT", juce::Rectangle<int>(10, 36, 192, 10), juce::Justification::centred, true);
    g.drawText(juce::String::fromUTF8("APR" "\xc3" "\x88" "S"), juce::Rectangle<int>(254, 36, 192, 10), juce::Justification::centred, true);

    // "réf. originale" en bas à gauche de la zone AVANT (sous le canvas)
    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
    g.setColour(juce::Colour(0xff1e1e1e));
    g.drawText(juce::String::fromUTF8("r" "\xc3" "\xa9" "f. originale"), juce::Rectangle<int>(10, 256, 192, 12), juce::Justification::centredLeft, true);

    // Flèche "->" entre les deux topos (en dehors des canvas) : {206, 46+95, 44, 20}
    const juce::Rectangle<int> arrowBox(206, 46 + 95, 44, 20);
    g.setFont(juce::Font("Courier New", 14.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xff00e87a));
    g.drawText("->", arrowBox, juce::Justification::centred, true);

    // Sous la flèche : nom de la référence active ou "BYP"
    {
        juce::Rectangle<int> labelArea(arrowBox.getX(), arrowBox.getBottom() + 2, arrowBox.getWidth(), 14);
        g.setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
        juce::String refName = "CAR";
        if (visualBypass_)
        {
            refName = "BYP";
            g.setColour(juce::Colour(0xffff3d6e));
        }
        else
        {
            if (carButton_.isSelected())      refName = "CAR";
            else if (m1Button_.isSelected())  refName = "M1";
            else if (m2Button_.isSelected())  refName = "M2";
            else if (linkButton_.isSelected())refName = "LINK";
            else if (restButton_.isSelected())refName = "REST";
            g.setColour(juce::Colour(0xff1e1e1e));
        }
        g.drawText(refName, labelArea, juce::Justification::centred, true);
    }

    // 4) Topo DELTA (facultative) — dessin du label si visible
    if (showDeltaHead_)
    {
        juce::Rectangle<int> topoDelta(450, 46 + 10, 160, 210 - 20);
        juce::Rectangle<int> labelTop = topoDelta.withHeight(10);
        g.setFont(juce::Font("Courier New", 6.0f, juce::Font::bold));
        g.setColour(juce::Colour(0xff222222));
        g.drawText("DELTA", labelTop, juce::Justification::centred, true);
    }

    // 5) Panneau droite — coordonnées fixes pour que les trois sous-zones soient toujours visibles
    //    Panneau : {450, 46, 220, 210} ; score {450, 46, 220, 80} ; mini PSD {450, 130, 220, 60} ; stats {450, 194, 220, 62}
    juce::Rectangle<int> scoreZone(450, 46, 220, 80);
    juce::Rectangle<int> miniPsdZone(450, 130, 220, 60);
    juce::Rectangle<int> statsDeltaZone(450, 194, 220, 62);

    // SCORE QUALITÉ : placeholder visuel (contenu détaillé plus tard)
    g.setColour(juce::Colour(0xff151515));
    g.fillRoundedRectangle(scoreZone.toFloat(), 3.0f);
    g.setColour(juce::Colour(0xff262626));
    g.drawRoundedRectangle(scoreZone.toFloat(), 3.0f, 1.0f);
    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xff1e1e1e));
    g.drawText(juce::String::fromUTF8("SCORE QUALIT" "\xc3" "\x89"), scoreZone.reduced(4, 2), juce::Justification::topLeft, true);

    // MINI PSD DE RÉFÉRENCE --------------------------------------------------------
    g.setColour(juce::Colour(0xff151515));
    g.fillRoundedRectangle(miniPsdZone.toFloat(), 3.0f);
    g.setColour(juce::Colour(0xff262626));
    g.drawRoundedRectangle(miniPsdZone.toFloat(), 3.0f, 1.0f);

    // Label en haut à gauche
    juce::Rectangle<int> miniLabel = miniPsdZone.removeFromTop(10);
    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xff1e1e1e));
    g.drawText("MINI PSD", miniLabel.reduced(4, 0), juce::Justification::topLeft, true);

    // Zone de tracé interne
    juce::Rectangle<int> miniPlot = miniPsdZone.reduced(6, 4);

    if (currentRecording_ && currentRecording_->sampleRate > 0.0)
    {
        const double sr = currentRecording_->sampleRate;
        const int windowSamples = (int)std::round(sr * 4.0);

        // 1) Construire le signal de référence temporel selon le mode (CAR/M1/M2/LINK).
        std::vector<float> refSignal;
        const auto& channels = currentRecording_->channels;
        const int numCh = (int)channels.size();

        auto getBase = [](const Recording::Channel& ch) -> const std::vector<float>&
        {
            return ch.originalSamples.empty() ? ch.samples : ch.originalSamples;
        };

        RefMode mode = getModeFromRecording();

        auto findIdxByOriginalName = [&](const char* nameUpper) -> int
        {
            const juce::String target(nameUpper);
            for (int i = 0; i < numCh; ++i)
            {
                const juce::String on = channels[(size_t)i].originalName.toUpperCase().trim();
                if (on == target)
                    return i;
            }
            return -1;
        };

        if (mode == RefMode::M1 || mode == RefMode::M2)
        {
            const int idx = findIdxByOriginalName(mode == RefMode::M1 ? "M1" : "M2");
            if (idx >= 0 && idx < numCh)
            {
                const auto& base = getBase(channels[(size_t)idx]);
                const int n = (int)base.size();
                if (n > 0)
                {
                    const int win = std::min(windowSamples, n);
                    const int start = std::max(0, n - win);
                    refSignal.assign(base.begin() + start, base.begin() + start + win);
                }
            }
        }
        else if (mode == RefMode::LINK)
        {
            const int idx1 = findIdxByOriginalName("M1");
            const int idx2 = findIdxByOriginalName("M2");
            if (idx1 >= 0 && idx1 < numCh && idx2 >= 0 && idx2 < numCh)
            {
                const auto& b1 = getBase(channels[(size_t)idx1]);
                const auto& b2 = getBase(channels[(size_t)idx2]);
                int n = std::min((int)b1.size(), (int)b2.size());
                if (n > 0)
                {
                    const int win = std::min(windowSamples, n);
                    const int start = std::max(0, n - win);
                    refSignal.resize(win);
                    for (int i = 0; i < win; ++i)
                        refSignal[(size_t)i] = 0.5f * (b1[(size_t)(start + i)] + b2[(size_t)(start + i)]);
                }
            }
        }
        else // CAR / REST : moyenne des canaux non exclus
        {
            std::vector<int> actIdx;
            for (int i = 0; i < numCh; ++i)
            {
                if (!channels[(size_t)i].excluded && !getBase(channels[(size_t)i]).empty())
                    actIdx.push_back(i);
            }
            if (!actIdx.empty())
            {
                int minLen = std::numeric_limits<int>::max();
                for (int idx : actIdx)
                    minLen = std::min(minLen, (int)getBase(channels[(size_t)idx]).size());

                if (minLen > 0)
                {
                    const int win = std::min(windowSamples, minLen);
                    const int start = std::max(0, minLen - win);
                    refSignal.assign((size_t)win, 0.0f);
                    const float invN = 1.0f / (float)actIdx.size();
                    for (int idx : actIdx)
                    {
                        const auto& base = getBase(channels[(size_t)idx]);
                        for (int i = 0; i < win; ++i)
                            refSignal[(size_t)i] += base[(size_t)(start + i)] * invN;
                    }
                }
            }
        }

        // 2) Calculer la PSD si on a un signal de référence suffisamment long.
        if (refSignal.size() >= 16)
        {
            auto psdDb = SignalProcessor::calculateFFT(refSignal, sr, windowSamples);
            if (!psdDb.empty())
            {
                const int nFreq = (int)psdDb.size();
                const int nFft = nFreq * 2;

                // Pré-calcul du min/max en dB sur [0.5, 80] Hz
                float dbMin = std::numeric_limits<float>::infinity();
                float dbMax = -std::numeric_limits<float>::infinity();
                for (int k = 0; k < nFreq; ++k)
                {
                    const float f = (float)k * (float)sr / (float)nFft;
                    if (f < 0.5f || f > 80.0f)
                        continue;
                    const float v = psdDb[(size_t)k];
                    dbMin = std::min(dbMin, v);
                    dbMax = std::max(dbMax, v);
                }
                if (std::isfinite(dbMin) && std::isfinite(dbMax) && std::abs(dbMax - dbMin) > 1.0e-3f)
                {
                    // Couleur = couleur de la bande active
                    juce::Colour bandCol = alphaBand_.getColour();
                    if (deltaBand_.isSelected())      bandCol = deltaBand_.getColour();
                    else if (thetaBand_.isSelected()) bandCol = thetaBand_.getColour();
                    else if (betaBand_.isSelected())  bandCol = betaBand_.getColour();
                    else if (gammaBand_.isSelected()) bandCol = gammaBand_.getColour();

                    g.setColour(bandCol);
                    juce::Path curve;
                    bool first = true;

                    const float x0 = (float)miniPlot.getX();
                    const float w  = (float)miniPlot.getWidth();
                    const float y0 = (float)miniPlot.getBottom();
                    const float h  = (float)miniPlot.getHeight();

                    const float logFmin = std::log10(0.5f);
                    const float logFmax = std::log10(80.0f);

                    const int numSteps = juce::jmax(32, miniPlot.getWidth());
                    for (int ix = 0; ix < numSteps; ++ix)
                    {
                        const float t = (float)ix / (float)(numSteps - 1);
                        const float logF = logFmin + (logFmax - logFmin) * t;
                        const float f = std::pow(10.0f, logF);
                        const float binPos = f * (float)nFft / (float)sr;
                        const int k0 = (int)std::floor(binPos);
                        const int k1 = k0 + 1;
                        float vDb = 0.0f;
                        if (k0 >= 0 && k1 < nFreq)
                        {
                            const float frac = binPos - (float)k0;
                            const float v0 = psdDb[(size_t)k0];
                            const float v1 = psdDb[(size_t)k1];
                            vDb = v0 + (v1 - v0) * frac;
                        }
                        else if (k0 >= 0 && k0 < nFreq)
                        {
                            vDb = psdDb[(size_t)k0];
                        }

                        const float nx = x0 + t * w;
                        const float ny = y0 - (vDb - dbMin) / (dbMax - dbMin) * h;
                        if (first)
                        {
                            curve.startNewSubPath(nx, ny);
                            first = false;
                        }
                        else
                        {
                            curve.lineTo(nx, ny);
                        }
                    }

                    g.strokePath(curve, juce::PathStrokeType(1.2f));
                }
            }
        }
    }

    // STATS DELTA -----------------------------------------------------------------
    g.setColour(juce::Colour(0xff151515));
    g.fillRoundedRectangle(statsDeltaZone.toFloat(), 3.0f);
    g.setColour(juce::Colour(0xff262626));
    g.drawRoundedRectangle(statsDeltaZone.toFloat(), 3.0f, 1.0f);

    auto statsInner = statsDeltaZone.reduced(6, 4);
    juce::Rectangle<int> line1 = statsInner.removeFromTop(14);
    juce::Rectangle<int> line2 = statsInner.removeFromTop(14);

    // Ligne 1 : Δ α OCCIPITAL
    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
    g.setColour(juce::Colour(0xff1e1e1e));
    juce::Rectangle<int> label1 = line1.removeFromLeft(100);
    g.drawText(juce::String::fromUTF8("\xce" "\x94" " \xce" "\xb1" " OCCIPITAL"), label1, juce::Justification::centredLeft, true);

    juce::String deltaText = "-- dB";
    if (currentRecording_ && currentRecording_->sampleRate > 0.0)
    {
        auto computeBandPowerAlpha = [&](const std::vector<float>& samples, double sr) -> float
        {
            if (samples.empty() || sr <= 0.0)
                return 0.0f;
            const int winSmp = (int)std::round(sr * 2.0); // 2 s pour la métrique Alpha
            const int n = (int)samples.size();
            const int win = std::min(winSmp, n);
            const int start = std::max(0, n - win);
            std::vector<float> windowSamples(samples.begin() + start, samples.begin() + start + win);
            auto spec = SignalProcessor::calculateFFTComplex(windowSamples, win);
            if (spec.empty())
                return 0.0f;
            const int nF = (int)spec.size();
            const int nFft = nF * 2;
            double power = 0.0;
            for (int k = 0; k < nF; ++k)
            {
                const float f = (float)k * (float)sr / (float)nFft;
                if (f < 8.0f || f > 13.0f)
                    continue;
                const float re = spec[(size_t)k].real();
                const float im = spec[(size_t)k].imag();
                power += (double)re * (double)re + (double)im * (double)im;
            }
            return 10.0f * std::log10((float)power + 1.0e-10f);
        };

        const double sr = currentRecording_->sampleRate;
        const auto& chs = currentRecording_->channels;
        const auto& orig = currentRecording_->originalChannels;

        auto findIdx = [&](const char* nameUpper) -> int
        {
            const juce::String target(nameUpper);
            for (int i = 0; i < (int)chs.size(); ++i)
            {
                const juce::String n = chs[(size_t)i].name.toUpperCase().trim();
                if (n == target)
                    return i;
            }
            return -1;
        };

        int ozIdx = findIdx("OZ");
        int o1Idx = findIdx("O1");
        int o2Idx = findIdx("O2");

        auto getPair = [&](int idx) -> std::pair<const std::vector<float>*, const std::vector<float>*>
        {
            if (idx < 0 || idx >= (int)chs.size() || idx >= (int)orig.size())
                return { nullptr, nullptr };
            const auto& after = chs[(size_t)idx];
            const auto& before = orig[(size_t)idx];
            const auto& aS = after.samples;
            const auto& bS = before.samples;
            if (aS.empty() || bS.empty())
                return { nullptr, nullptr };
            return { &aS, &bS };
        };

        float dDb = 0.0f;
        bool ok = false;

        if (ozIdx >= 0)
        {
            auto [aS, bS] = getPair(ozIdx);
            if (aS && bS)
            {
                float pA = computeBandPowerAlpha(*aS, sr);
                float pB = computeBandPowerAlpha(*bS, sr);
                dDb = pA - pB;
                ok = true;
            }
        }
        else if (o1Idx >= 0 && o2Idx >= 0)
        {
            auto [a1, b1] = getPair(o1Idx);
            auto [a2, b2] = getPair(o2Idx);
            if (a1 && b1 && a2 && b2)
            {
                float pA1 = computeBandPowerAlpha(*a1, sr);
                float pB1 = computeBandPowerAlpha(*b1, sr);
                float pA2 = computeBandPowerAlpha(*a2, sr);
                float pB2 = computeBandPowerAlpha(*b2, sr);
                dDb = 0.5f * ((pA1 - pB1) + (pA2 - pB2));
                ok = true;
            }
        }

        if (ok)
        {
            const float val = dDb;
            juce::String s = (val >= 0.0f ? "+" : "") + juce::String(val, 1) + " dB";
            deltaText = s;
        }
    }

    g.setFont(juce::Font("Courier New", 9.0f, juce::Font::bold));
    g.setColour(juce::Colour(0xff00e87a));
    g.drawText(deltaText, line1, juce::Justification::centredRight, true);

    // Ligne 2 : CANAUX MODIFIÉS
    g.setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
    g.setColour(juce::Colour(0xff1e1e1e));
    juce::Rectangle<int> label2 = line2.removeFromLeft(100);
    g.drawText(juce::String::fromUTF8("CANAUX MODIFI" "\xc3" "\x89" "S"), label2, juce::Justification::centredLeft, true);

    juce::String modText = "--/--";
    if (currentRecording_)
    {
        int total = 0;
        int modified = 0;
        const auto& chs = currentRecording_->channels;
        const auto& orig = currentRecording_->originalChannels;

        for (size_t i = 0; i < chs.size() && i < orig.size(); ++i)
        {
            const auto& c = chs[i];
            const auto& o = orig[i];
            if (c.samples.empty() || o.samples.empty())
                continue;
            if (c.excluded)
                continue;
            ++total;

            const size_t len = std::min(c.samples.size(), o.samples.size());
            float maxDiff = 0.0f;
            for (size_t t = 0; t < len; ++t)
            {
                const float d = std::abs(c.samples[t] - o.samples[t]);
                if (d > maxDiff)
                    maxDiff = d;
                if (maxDiff > 1.0e-4f)
                    break;
            }
            if (maxDiff > 1.0e-4f)
                ++modified;
        }

        if (total > 0)
            modText = juce::String(modified) + "/" + juce::String(total);
    }

    // Couleur = couleur de la bande active
    juce::Colour bandCol = alphaBand_.getColour();
    if (deltaBand_.isSelected())      bandCol = deltaBand_.getColour();
    else if (thetaBand_.isSelected()) bandCol = thetaBand_.getColour();
    else if (betaBand_.isSelected())  bandCol = betaBand_.getColour();
    else if (gammaBand_.isSelected()) bandCol = gammaBand_.getColour();

    g.setFont(juce::Font("Courier New", 9.0f, juce::Font::bold));
    g.setColour(bandCol);
    g.drawText(modText, line2, juce::Justification::centredRight, true);
}

inline void ReRefWindow::ContentComponent::resized()
{
    auto area = getLocalBounds();
    const int titleH = 36;
    auto titleBar = area.removeFromTop(titleH);
    area.removeFromBottom(kStatusBarH);

    const int leftPad = 10;
    const int dotDiameter = 8;
    const int dotGap = 6;
    const int dotsBlockW = 3 * dotDiameter + 2 * dotGap;
    const int titleX = leftPad + dotsBlockW + 10;
    // Position fixe du séparateur après le titre pour stabiliser la zone de boutons
    const int afterTitleDividerX = 90;

    // 1) Groupe référence — positions explicites pour éviter tout chevauchement
    //    Spécification: x ≈ 100 à ≈ 320, 5 boutons de 38px avec 4px d'espacement.
    const int refBtnW   = 38;
    const int refBtnH   = 16;
    const int refBtnGap = 4;
    const int refBtnY   = titleBar.getY() + (titleH - refBtnH) / 2;

    int xRef = 100;
    carButton_.setBounds (xRef, refBtnY, refBtnW, refBtnH); xRef += refBtnW + refBtnGap;
    m1Button_.setBounds  (xRef, refBtnY, refBtnW, refBtnH); xRef += refBtnW + refBtnGap;
    m2Button_.setBounds  (xRef, refBtnY, refBtnW, refBtnH); xRef += refBtnW + refBtnGap;
    linkButton_.setBounds(xRef, refBtnY, refBtnW, refBtnH); xRef += refBtnW + refBtnGap;
    restButton_.setBounds(xRef, refBtnY, refBtnW, refBtnH);

    sepAfterTitleX_ = afterTitleDividerX;
    sepAfterRefX_   = 320; // bord logique du groupe référence

    // 2) Groupe affichage (LINES / DELTA) + état (ON / BYP) — positions explicites
    const int togH = 16;
    const int togY = titleBar.getY() + (titleH - togH) / 2;

    // LINES commence à x=332, largeur 42px.
    linesToggle_.setBounds(332, togY, 42, togH);
    // DELTA commence à x=378, largeur 46px.
    deltaToggle_.setBounds(378, togY, 46, togH);

    // ON commence à x=440, largeur 30px.
    const int onBypH = 16;
    const int onBypY = togY;
    onButton_.setBounds (440, onBypY, 30, onBypH);
    // BYP commence à x=474, largeur 36px.
    bypButton_.setBounds(474, onBypY, 36, onBypH);

    const int rightGroupLeftX = linesToggle_.getX();

    // 3) Groupe bandes (entre référence et groupe de droite, sans chevauchement horizontal)
    const int bandW = 20;
    const int bandH = 16;
    int bandGap = 8;
    const int by = titleBar.getY() + (titleH - bandH) / 2;

    // Point de départ nominal : juste après le groupe référence, avec une petite marge.
    const int bandStartX = restButton_.getRight() + 10;
    int bx = bandStartX;

    // Largeur max disponible avant le groupe de droite
    const int maxBandRight = rightGroupLeftX - 8;
    const int numBands = 5;
    const int minGap = 4;
    const int baseNeeded = numBands * bandW + (numBands - 1) * bandGap;

    if (bx + baseNeeded > maxBandRight)
    {
        const int available = juce::jmax(0, maxBandRight - bandStartX);
        const int minNeeded = numBands * bandW + (numBands - 1) * minGap;

        if (available >= minNeeded)
        {
            // On peut ajuster le gap entre [minGap, bandGap] pour faire tenir les boutons.
            const int maxGap = (available - numBands * bandW) / (numBands - 1);
            bandGap = juce::jlimit(minGap, bandGap, maxGap);

            const int needed = numBands * bandW + (numBands - 1) * bandGap;
            bx = bandStartX + (available - needed) / 2;
        }
        else
        {
            // Pas assez de place : coller les boutons à gauche avec l'écart minimal,
            // ils pourront déborder légèrement visuellement mais sans chevaucher REST / LINES.
            bandGap = minGap;
            bx = bandStartX;
        }
    }

    deltaBand_.setBounds(bx, by, bandW, bandH); bx += bandW + bandGap;
    thetaBand_.setBounds(bx, by, bandW, bandH); bx += bandW + bandGap;
    alphaBand_.setBounds(bx, by, bandW, bandH); bx += bandW + bandGap;
    betaBand_.setBounds(bx, by, bandW, bandH);  bx += bandW + bandGap;
    gammaBand_.setBounds(bx, by, bandW, bandH);

    // Séparateur après les boutons de bande
    sepAfterBandsX_ = bx + 6;

    // 4) Zone topo : conteneur strict (0, 46, w, 210) — se termine à y = 256.
    const int topoH = 210;
    topoZoneContainer_.setBounds(0, 46, getWidth(), topoH);
    // Enfants du conteneur en coordonnées locales (y depuis 0).
    topoBeforeCanvas_.setBounds(10, 0, 192, topoH);
    topoAfterCanvas_.setBounds(254, 0, 192, topoH);
    topoDeltaCanvas_.setBounds(450, 0, 160, topoH);
    scoreQualitePanel_.setBounds(450, 0, 220, 80);
    miniPsdPanel_.setBounds(450, 84, 220, 60);
    statsDeltaPanel_.setBounds(450, 148, 220, 62);

    // Label du score au centre de la box score qualité (coordonnées globales).
    qualityScoreLabel_.setBounds(450, 46 + 20, 220, 40);

    // 5) Slider A/B immédiatement sous la zone topo (y = 46 + 210 = 256).
    const int sliderY = 46 + topoH;
    sliderABStrip_.setBounds(0, sliderY, getWidth(), 22);
    // Slider lui-même : {10, 256, 660, 22} pour une fenêtre 680x344.
    abSlider_.setBounds(10, sliderY, getWidth() - 20, 22);

    // 6) Info strip (y = 26, h = 20), texte centré verticalement.
    infoLabel_.setBounds(60, 26, 500, 20);
}

inline void ReRefWindow::ContentComponent::mouseDown(const juce::MouseEvent& e)
{
    if (!currentRecording_)
        return;

    const auto pos = e.getPosition();
    for (const auto& b : exclusionButtons_)
    {
        if (!b.clickable || b.channelIndex < 0 || b.channelIndex >= (int)currentRecording_->channels.size())
            continue;
        if (!b.bounds.contains(pos))
            continue;

        auto& ch = currentRecording_->channels[(size_t)b.channelIndex];
        ch.excluded = !ch.excluded;

        // Si ON est actif, relancer immédiatement le recalcul (apply depuis originalSamples)
        if (!visualBypass_)
        {
            if (auto* w = findParentComponentOfClass<ReRefWindow>())
            {
                if (w->onParameterChanged)
                    w->onParameterChanged();
            }
        }

        repaint();
        break;
    }
}

inline void ReRefWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording_ = newRecording;
    exclusionButtons_.clear();
    topoBeforeCanvas_.setRecording(newRecording);
    topoAfterCanvas_.setRecording(newRecording);
    topoDeltaCanvas_.setRecording(newRecording);
    syncFromRecording();
    updateQualityScoreDisplay();
}

inline void ReRefWindow::ContentComponent::setToolIndex(int index)
{
    toolIndex_ = index;
    syncFromRecording();
}

inline void ReRefWindow::ContentComponent::refreshToposFromRecording()
{
    topoBeforeCanvas_.refreshFromRecording();
    topoAfterCanvas_.refreshFromRecording();
    topoDeltaCanvas_.refreshFromRecording();
    repaint();
}

inline void ReRefWindow::ContentComponent::setSelectedBandButton(float lowHz, float highHz)
{
    auto eq = [&](float a, float b) { return std::abs(a - b) < 1.0e-3f; };
    auto is = [&](const BandButton& b) { return eq(b.getLowHz(), lowHz) && eq(b.getHighHz(), highHz); };
    deltaBand_.setSelected(is(deltaBand_));
    thetaBand_.setSelected(is(thetaBand_));
    alphaBand_.setSelected(is(alphaBand_));
    betaBand_.setSelected(is(betaBand_));
    gammaBand_.setSelected(is(gammaBand_));
}

inline void ReRefWindow::ContentComponent::setTopoBand(float lowHz, float highHz, bool fromUserClick)
{
    setSelectedBandButton(lowHz, highHz);
    if (fromUserClick)
    {
        if (auto* w = findParentComponentOfClass<ReRefWindow>())
        {
            if (w->onTopoBandSelected) w->onTopoBandSelected(lowHz, highHz);
            if (w->onParameterChanged) w->onParameterChanged();
        }
    }
}

inline void ReRefWindow::ContentComponent::setVisualBypass(bool enabled, bool fromUserClick)
{
    if (visualBypass_ == enabled && fromUserClick)
        return;

    visualBypass_ = enabled;
    onButton_.setSelected(!visualBypass_);
    bypButton_.setSelected(visualBypass_);

    if (!visualBypass_ && currentRecording_ && toolIndex_ >= 0 && toolIndex_ < (int)currentRecording_->appliedTools.size())
        currentRecording_->appliedTools[(size_t)toolIndex_].order = 1;

    if (fromUserClick)
    {
        if (auto* w = findParentComponentOfClass<ReRefWindow>())
        {
            if (w->onVisualBypassChanged) w->onVisualBypassChanged(visualBypass_);
            if (w->onParameterChanged) w->onParameterChanged();
        }
    }

    repaint();
}

inline void ReRefWindow::ContentComponent::setShowLines(bool enabled, bool fromUserClick)
{
    if (showLines_ == enabled && fromUserClick) return;
    showLines_ = enabled;
    linesToggle_.setToggled(showLines_);
    if (fromUserClick)
        if (auto* w = findParentComponentOfClass<ReRefWindow>())
            if (w->onLinesToggled) w->onLinesToggled(showLines_);
}

inline void ReRefWindow::ContentComponent::setShowDeltaHead(bool enabled, bool fromUserClick)
{
    if (showDeltaHead_ == enabled && fromUserClick) return;
    showDeltaHead_ = enabled;
    deltaToggle_.setToggled(showDeltaHead_);
    topoDeltaCanvas_.setVisible(showDeltaHead_);
    if (fromUserClick)
        if (auto* w = findParentComponentOfClass<ReRefWindow>())
            if (w->onDeltaHeadToggled) w->onDeltaHeadToggled(showDeltaHead_);
}

inline bool ReRefWindow::ContentComponent::hasChannelOriginalName(const Recording& rec, const juce::String& targetUpper)
{
    for (const auto& ch : rec.originalChannels.empty() ? rec.channels : rec.originalChannels)
    {
        const juce::String on = ch.originalName.toUpperCase().trim();
        if (on == targetUpper) return true;
    }
    for (const auto& ch : rec.channels)
    {
        const juce::String on = ch.originalName.toUpperCase().trim();
        if (on == targetUpper) return true;
    }
    return false;
}

inline int ReRefWindow::ContentComponent::findChannelIndexByOriginalName(const Recording& rec, const juce::String& targetUpper)
{
    const auto& vec = rec.channels;
    for (int i = 0; i < (int)vec.size(); ++i)
    {
        const juce::String on = vec[(size_t)i].originalName.toUpperCase().trim();
        if (on == targetUpper) return i;
    }
    return -1;
}

inline void ReRefWindow::ContentComponent::updateM1M2EnabledFromRecording()
{
    const bool hasM1 = currentRecording_ ? hasChannelOriginalName(*currentRecording_, "M1") : false;
    const bool hasM2 = currentRecording_ ? hasChannelOriginalName(*currentRecording_, "M2") : false;
    m1Button_.setEnabled(hasM1);
    m2Button_.setEnabled(hasM2);
}

inline ReRefWindow::ContentComponent::RefMode ReRefWindow::ContentComponent::getModeFromRecording() const
{
    if (!currentRecording_ || toolIndex_ < 0 || toolIndex_ >= (int)currentRecording_->appliedTools.size())
        return RefMode::CAR;

    const auto& t = currentRecording_->appliedTools[(size_t)toolIndex_];
    const int v = (int)std::llround(t.value);
    if (v == -2) return RefMode::LINK;
    if (v == -3) return RefMode::REST;
    if (v >= 0)  return RefMode::M1;
    return RefMode::CAR;
}

inline void ReRefWindow::ContentComponent::setMode(RefMode m, bool fromUserClick)
{
    if (!currentRecording_ || toolIndex_ < 0 || toolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;

    updateM1M2EnabledFromRecording();
    if ((m == RefMode::M1 && !m1Button_.isEnabled()) || (m == RefMode::M2 && !m2Button_.isEnabled()))
        m = RefMode::CAR;

    carButton_.setSelected(m == RefMode::CAR);
    m1Button_.setSelected(m == RefMode::M1);
    m2Button_.setSelected(m == RefMode::M2);
    linkButton_.setSelected(m == RefMode::LINK);
    restButton_.setSelected(m == RefMode::REST);

    auto& t = currentRecording_->appliedTools[(size_t)toolIndex_];
    t.order = 1;

    if (m == RefMode::CAR)       t.value = -1.0;
    else if (m == RefMode::LINK) t.value = -2.0;
    else if (m == RefMode::REST) t.value = -3.0;
    else if (m == RefMode::M1)
    {
        const int idx = findChannelIndexByOriginalName(*currentRecording_, "M1");
        t.value = (idx >= 0) ? (double)idx : -1.0;
    }
    else if (m == RefMode::M2)
    {
        const int idx = findChannelIndexByOriginalName(*currentRecording_, "M2");
        t.value = (idx >= 0) ? (double)idx : -1.0;
    }

    if (fromUserClick)
    {
        if (auto* w = findParentComponentOfClass<ReRefWindow>())
            if (w->onParameterChanged) w->onParameterChanged();
    }

    updateQualityScoreDisplay();
    repaint();
}

inline void ReRefWindow::ContentComponent::syncFromRecording()
{
    if (!currentRecording_ || toolIndex_ < 0 || toolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;

    updateM1M2EnabledFromRecording();

    onButton_.setSelected(true);
    bypButton_.setSelected(false);
    visualBypass_ = false;

    linesToggle_.setToggled(showLines_);
    deltaToggle_.setToggled(showDeltaHead_);

    const auto& t = currentRecording_->appliedTools[(size_t)toolIndex_];
    RefMode m = RefMode::CAR;
    const int v = (int)std::llround(t.value);
    if (v == -2) m = RefMode::LINK;
    else if (v == -3) m = RefMode::REST;
    else if (v >= 0)
    {
        const juce::String on = currentRecording_->channels[(size_t)juce::jlimit(0, (int)currentRecording_->channels.size() - 1, v)]
                                    .originalName.toUpperCase().trim();
        if (on == "M2") m = RefMode::M2;
        else m = RefMode::M1;
    }
    carButton_.setSelected(m == RefMode::CAR);
    m1Button_.setSelected(m == RefMode::M1);
    m2Button_.setSelected(m == RefMode::M2);
    linkButton_.setSelected(m == RefMode::LINK);
    restButton_.setSelected(m == RefMode::REST);

    updateQualityScoreDisplay();
}

inline void ReRefWindow::ContentComponent::applyParamsToRecording()
{
}

inline float ReRefWindow::ContentComponent::computeReferenceScore(RefMode mode) const
{
    if (!currentRecording_)
        return 0.0f;

    const auto& channels = currentRecording_->channels;
    if (channels.empty())
        return 0.0f;

    const int numCh = (int)channels.size();

    auto getBaseSamples = [](const Recording::Channel& ch) -> const std::vector<float>&
    {
        return ch.originalSamples.empty() ? ch.samples : ch.originalSamples;
    };

    // Ensemble de canaux "actifs" pour les métriques (non exclus).
    std::vector<int> activeIdx;
    activeIdx.reserve((size_t)numCh);
    for (int i = 0; i < numCh; ++i)
    {
        if (!channels[(size_t)i].excluded)
            activeIdx.push_back(i);
    }
    if (activeIdx.empty())
        return 0.0f;

    // Canaux avec position connue (pour métrique 2 & 3).
    std::vector<int> activeWithPos;
    activeWithPos.reserve(activeIdx.size());
    for (int idx : activeIdx)
    {
        const auto& ch = channels[(size_t)idx];
        if (ch.hasPosition)
            activeWithPos.push_back(idx);
    }

    // Couverture spatiale : canaux avec position / total.
    const float coverage = (numCh > 0) ? (float)activeWithPos.size() / (float)numCh : 0.0f;

    // REST : score fixe basé sur la couverture spatiale uniquement.
    if (mode == RefMode::REST)
        return juce::jlimit(0.0f, 1.0f, coverage) * 100.0f;

    // Longueur minimale commune
    size_t minLen = std::numeric_limits<size_t>::max();
    for (int idx : activeIdx)
    {
        const auto& base = getBaseSamples(channels[(size_t)idx]);
        minLen = std::min(minLen, base.size());
    }
    if (minLen == 0 || minLen == std::numeric_limits<size_t>::max())
        return 0.0f;

    // Construire le signal de référence selon le mode.
    std::vector<float> refSignalOwned;
    const std::vector<float>* refSignalPtr = nullptr;

    auto findChannelByOriginalName = [&](const char* nameUpper) -> int
    {
        const juce::String target(nameUpper);
        for (int i = 0; i < numCh; ++i)
        {
            const juce::String on = channels[(size_t)i].originalName.toUpperCase().trim();
            if (on == target)
                return i;
        }
        return -1;
    };

    int m1Idx = -1, m2Idx = -1;
    if (mode == RefMode::M1 || mode == RefMode::LINK || mode == RefMode::CAR)
        m1Idx = findChannelByOriginalName("M1");
    if (mode == RefMode::M2 || mode == RefMode::LINK || mode == RefMode::CAR)
        m2Idx = findChannelByOriginalName("M2");

    if (mode == RefMode::M1 || mode == RefMode::M2)
    {
        const int refIdx = (mode == RefMode::M1) ? m1Idx : m2Idx;
        if (refIdx < 0 || refIdx >= numCh)
            return 0.0f;
        const auto& baseRef = getBaseSamples(channels[(size_t)refIdx]);
        if (baseRef.size() < minLen)
            minLen = baseRef.size();
        refSignalPtr = &baseRef;
    }
    else if (mode == RefMode::LINK)
    {
        if (m1Idx < 0 && m2Idx < 0)
            return 0.0f;
        if (m1Idx < 0 || m2Idx < 0)
        {
            // Fallback : un seul mastoïde disponible -> même logique que M1/M2.
            const int refIdx = (m1Idx >= 0) ? m1Idx : m2Idx;
            const auto& baseRef = getBaseSamples(channels[(size_t)refIdx]);
            if (baseRef.size() < minLen)
                minLen = baseRef.size();
            refSignalPtr = &baseRef;
        }
        else
        {
            const auto& b1 = getBaseSamples(channels[(size_t)m1Idx]);
            const auto& b2 = getBaseSamples(channels[(size_t)m2Idx]);
            minLen = std::min(minLen, std::min(b1.size(), b2.size()));
            if (minLen == 0)
                return 0.0f;
            refSignalOwned.resize(minLen);
            for (size_t t = 0; t < minLen; ++t)
                refSignalOwned[t] = 0.5f * (b1[t] + b2[t]);
            refSignalPtr = &refSignalOwned;
        }
    }
    else if (mode == RefMode::CAR)
    {
        // Référence CAR = moyenne des canaux actifs (non exclus).
        refSignalOwned.assign(minLen, 0.0f);
        int count = 0;
        for (int idx : activeIdx)
        {
            const auto& base = getBaseSamples(channels[(size_t)idx]);
            if (base.size() < minLen)
                continue;
            ++count;
            for (size_t t = 0; t < minLen; ++t)
                refSignalOwned[t] += base[t];
        }
        if (count == 0)
            return 0.0f;
        const float inv = 1.0f / (float)count;
        for (size_t t = 0; t < minLen; ++t)
            refSignalOwned[t] *= inv;
        refSignalPtr = &refSignalOwned;
    }

    if (refSignalPtr == nullptr || refSignalPtr->empty())
        return 0.0f;

    const auto& ref = *refSignalPtr;

    auto computeVariance = [&](const std::vector<float>& v, size_t len) -> double
    {
        if (len == 0)
            return 0.0;
        double mean = 0.0;
        double m2 = 0.0;
        size_t n = 0;
        for (size_t i = 0; i < len; ++i)
        {
            const double x = (double)v[i];
            ++n;
            const double delta = x - mean;
            mean += delta / (double)n;
            const double delta2 = x - mean;
            m2 += delta * delta2;
        }
        return (n > 1) ? (m2 / (double)(n - 1)) : 0.0;
    };

    // Métrique 1 : variance du signal de référence / variance moyenne des canaux actifs.
    const double varRef = computeVariance(ref, minLen);

    double sumVarCh = 0.0;
    int countVarCh = 0;
    for (int idx : activeIdx)
    {
        const auto& base = getBaseSamples(channels[(size_t)idx]);
        if (base.size() < minLen)
            continue;
        const double v = computeVariance(base, minLen);
        sumVarCh += v;
        ++countVarCh;
    }
    const double meanVar = (countVarCh > 0) ? (sumVarCh / (double)countVarCh) : 0.0;

    double ratio = 0.0;
    if (meanVar > 0.0)
        ratio = varRef / meanVar;
    else if (varRef > 0.0)
        ratio = 10.0;

    float metric1 = 0.0f;
    if (ratio <= 0.1)
        metric1 = 40.0f;
    else if (ratio >= 1.0)
        metric1 = 0.0f;
    else
    {
        const float t = (float)((ratio - 0.1) / 0.9);
        metric1 = 40.0f * (1.0f - juce::jlimit(0.0f, 1.0f, t));
    }

    // Métrique 2 : corrélation moyenne avec les 4 voisins les plus proches (par position).
    float metric2 = 0.0f;
    if (!activeWithPos.empty())
    {
        // Position de référence pour la recherche des voisins.
        float refX = 0.5f, refY = 0.5f;
        bool haveRefPos = false;

        if (mode == RefMode::M1 && m1Idx >= 0 && channels[(size_t)m1Idx].hasPosition)
        {
            refX = channels[(size_t)m1Idx].positionX;
            refY = channels[(size_t)m1Idx].positionY;
            haveRefPos = true;
        }
        else if (mode == RefMode::M2 && m2Idx >= 0 && channels[(size_t)m2Idx].hasPosition)
        {
            refX = channels[(size_t)m2Idx].positionX;
            refY = channels[(size_t)m2Idx].positionY;
            haveRefPos = true;
        }
        else if (mode == RefMode::LINK && m1Idx >= 0 && m2Idx >= 0
                 && channels[(size_t)m1Idx].hasPosition && channels[(size_t)m2Idx].hasPosition)
        {
            refX = 0.5f * (channels[(size_t)m1Idx].positionX + channels[(size_t)m2Idx].positionX);
            refY = 0.5f * (channels[(size_t)m1Idx].positionY + channels[(size_t)m2Idx].positionY);
            haveRefPos = true;
        }
        else if (mode == RefMode::CAR)
        {
            // Utiliser CZ si disponible comme proxy de la position de référence globale.
            int czIdx = -1;
            for (int i = 0; i < numCh; ++i)
            {
                const juce::String nm = channels[(size_t)i].name.toUpperCase().trim();
                if (nm == "CZ")
                {
                    czIdx = i;
                    break;
                }
            }
            if (czIdx >= 0 && channels[(size_t)czIdx].hasPosition)
            {
                refX = channels[(size_t)czIdx].positionX;
                refY = channels[(size_t)czIdx].positionY;
                haveRefPos = true;
            }
        }

        if (haveRefPos)
        {
            struct Neigh { int idx; float dist; };
            std::vector<Neigh> neighs;
            neighs.reserve(activeWithPos.size());

            for (int idx : activeWithPos)
            {
                const auto& ch = channels[(size_t)idx];
                const float dx = ch.positionX - refX;
                const float dy = ch.positionY - refY;
                const float d2 = dx * dx + dy * dy;
                if (d2 <= 0.0f)
                    continue;
                neighs.push_back({ idx, std::sqrt(d2) });
            }

            if (neighs.size() >= 2)
            {
                std::sort(neighs.begin(), neighs.end(),
                          [](const Neigh& a, const Neigh& b) { return a.dist < b.dist; });

                const size_t maxN = std::min<size_t>(4, neighs.size());
                double sumCorr = 0.0;
                int countCorr = 0;

                for (size_t k = 0; k < maxN; ++k)
                {
                    const int j = neighs[k].idx;
                    const auto& baseJ = getBaseSamples(channels[(size_t)j]);
                    const size_t len = std::min(minLen, baseJ.size());
                    if (len == 0)
                        continue;

                    double meanRef = 0.0, meanJ = 0.0;
                    for (size_t t = 0; t < len; ++t)
                    {
                        meanRef += (double)ref[t];
                        meanJ   += (double)baseJ[t];
                    }
                    meanRef /= (double)len;
                    meanJ   /= (double)len;

                    double num = 0.0, denR = 0.0, denJ = 0.0;
                    for (size_t t = 0; t < len; ++t)
                    {
                        const double dr = (double)ref[t]   - meanRef;
                        const double dj = (double)baseJ[t] - meanJ;
                        num  += dr * dj;
                        denR += dr * dr;
                        denJ += dj * dj;
                    }
                    const double denom = std::sqrt(denR * denJ) + 1.0e-12;
                    double corr = (denom > 0.0) ? (num / denom) : 0.0;
                    corr = std::max(-1.0, std::min(1.0, corr));
                    sumCorr += std::abs(corr);
                    ++countCorr;
                }

                if (countCorr > 0)
                {
                    const float meanCorr = (float)(sumCorr / (double)countCorr);
                    if (meanCorr <= 0.1f)
                        metric2 = 30.0f;
                    else if (meanCorr >= 0.7f)
                        metric2 = 0.0f;
                    else
                    {
                        const float t = (meanCorr - 0.1f) / 0.6f;
                        metric2 = 30.0f * (1.0f - juce::jlimit(0.0f, 1.0f, t));
                    }
                }
            }
        }
    }

    // Métrique 3 : nombre de canaux inclus (avec position) dans le calcul.
    float metric3 = 0.0f;
    const float nInc = (float)activeWithPos.size();
    if (nInc <= 0.0f)
        metric3 = 0.0f;
    else if (nInc >= 64.0f)
        metric3 = 30.0f;
    else
        metric3 = 30.0f * juce::jlimit(0.0f, 1.0f, nInc / 64.0f);

    const float total = juce::jlimit(0.0f, 100.0f, metric1 + metric2 + metric3);
    return total;
}

inline void ReRefWindow::ContentComponent::updateQualityScoreDisplay()
{
    if (!currentRecording_)
    {
        qualityScoreLabel_.setText("--", juce::dontSendNotification);
        return;
    }

    RefMode mode = RefMode::CAR;
    if (carButton_.isSelected())           mode = RefMode::CAR;
    else if (m1Button_.isSelected())       mode = RefMode::M1;
    else if (m2Button_.isSelected())       mode = RefMode::M2;
    else if (linkButton_.isSelected())     mode = RefMode::LINK;
    else if (restButton_.isSelected())     mode = RefMode::REST;

    const float score = computeReferenceScore(mode);
    const int   scoreInt = (int)std::round(score);
    qualityScoreLabel_.setText(juce::String(scoreInt), juce::dontSendNotification);
}

inline std::pair<juce::String, juce::String> ReRefWindow::ContentComponent::getActiveReferenceStatusText() const
{
    if (visualBypass_)
        return { "BYP", juce::String::fromUTF8("Signal original " "\xe2" "\x80" "\x94" " aucun re-r" "\xc3" "\xa9" "f" "\xc3" "\xa9" "rencement appliqu" "\xc3" "\xa9") };

    RefMode mode = RefMode::CAR;
    if (carButton_.isSelected()) mode = RefMode::CAR;
    else if (m1Button_.isSelected()) mode = RefMode::M1;
    else if (m2Button_.isSelected()) mode = RefMode::M2;
    else if (linkButton_.isSelected()) mode = RefMode::LINK;
    else if (restButton_.isSelected()) mode = RefMode::REST;

    switch (mode)
    {
        case RefMode::CAR:
            return { "CAR",  juce::String::fromUTF8("Soustrait la moyenne de tous les canaux actifs " "\xe2" "\x80" "\x94" " optimal pour haute densit" "\xc3" "\xa9") };
        case RefMode::M1:
            return { "M1",   juce::String::fromUTF8("Mastoid gauche comme r" "\xc3" "\xa9" "f" "\xc3" "\xa9" "rence " "\xe2" "\x80" "\x94" " standard clinique basses fr" "\xc3" "\xa9" "quences") };
        case RefMode::M2:
            return { "M2",   juce::String::fromUTF8("Mastoid droite " "\xe2" "\x80" "\x94" " pour analyses focalis" "\xc3" "\xa9" "es h" "\xc3" "\xa9" "misph" "\xc3" "\xa8" "re gauche") };
        case RefMode::LINK:
            return { "LINK", juce::String::fromUTF8("Moyenne (M1+M2)/2 " "\xe2" "\x80" "\x94" " r" "\xc3" "\xa9" "duit l'asym" "\xc3" "\xa9" "trie h" "\xc3" "\xa9" "misph" "\xc3" "\xa9" "rique") };
        case RefMode::REST:
            return { "REST", juce::String::fromUTF8("R" "\xc3" "\xa9" "f" "\xc3" "\xa9" "rence " "\xc3" "\xa0" " l'infini via mod" "\xc3" "\xa8" "le sph" "\xc3" "\xa9" "rique " "\xe2" "\x80" "\x94" " maximise la pr" "\xc3" "\xa9" "cision spatiale") };
    }
    return { "CAR", juce::String::fromUTF8("Soustrait la moyenne de tous les canaux actifs " "\xe2" "\x80" "\x94" " optimal pour haute densit" "\xc3" "\xa9") };
}

#endif // SIGNAL_STUDIO_REREF_WINDOW_HEADER_ONLY

