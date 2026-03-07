#include "PreferencesWindow.h"
#include "ModernLookAndFeel.h"

namespace {
    const juce::Font& prefsFont() {
        static const juce::Font f("Segoe UI Variable", 10.5f, juce::Font::plain);
        return f;
    }
    const juce::Colour kBgDark   { 0xff0d0d0f };
    const juce::Colour kStripDark{ 0xff141418 };
    const juce::Colour kText     { 0xffe0e0e4 };
    const juce::Colour kTextDim  { 0xff909098 };
    const int kFormWidthPercent = 33;
    const int kFormMinWidth = 130;
}

//==============================================================================
PreferencesWindow::MovingTab::MovingTab(int initialPan, int initialPanButton, int initialZoom, int initialZoomButtonPercent,
                                        std::function<void(int)> onPanChanged,
                                        std::function<void(int)> onPanButtonChanged,
                                        std::function<void(int)> onZoomChanged,
                                        std::function<void(int)> onZoomButtonChanged)
    : onPanChanged_(std::move(onPanChanged))
    , onPanButtonChanged_(std::move(onPanButtonChanged))
    , onZoomChanged_(std::move(onZoomChanged))
    , onZoomButtonChanged_(std::move(onZoomButtonChanged))
{
    setOpaque(true);

    panLabel_.setText("Pan sensitivity (Shift + drag)", juce::dontSendNotification);
    panLabel_.setColour(juce::Label::textColourId, kTextDim);
    panLabel_.setFont(prefsFont());
    addAndMakeVisible(panLabel_);

    panInfo_.setText("i", juce::dontSendNotification);
    panInfo_.setColour(juce::Label::textColourId, kText.withAlpha(0.6f));
    panInfo_.setFont(juce::Font(10.0f, juce::Font::plain));
    panInfo_.setTooltip("How much the view moves when panning with Shift + drag. 1 = low, 16 = high. Integer value from 1 to 16.");
    addAndMakeVisible(panInfo_);

    panSlider_.setRange(1.0, 16.0, 1.0);
    panSlider_.setValue((double)juce::jlimit(1, 16, initialPan), juce::dontSendNotification);
    panSlider_.setSliderStyle(juce::Slider::IncDecButtons);
    panSlider_.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 40, 18);
    panSlider_.setColour(juce::Slider::textBoxTextColourId, kText);
    panSlider_.setColour(juce::Slider::textBoxBackgroundColourId, kStripDark);
    panSlider_.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    panSlider_.onValueChange = [this]() {
        if (onPanChanged_)
            onPanChanged_((int)panSlider_.getValue());
    };
    addAndMakeVisible(panSlider_);

    panButtonLabel_.setText("Pan (secondary bar button) sensitivity", juce::dontSendNotification);
    panButtonLabel_.setColour(juce::Label::textColourId, kTextDim);
    panButtonLabel_.setFont(prefsFont());
    addAndMakeVisible(panButtonLabel_);

    panButtonInfo_.setText("i", juce::dontSendNotification);
    panButtonInfo_.setColour(juce::Label::textColourId, kText.withAlpha(0.6f));
    panButtonInfo_.setFont(juce::Font(10.0f, juce::Font::plain));
    panButtonInfo_.setTooltip("Sensitivity when panning with the second toolbar button (4-arrows icon). 1 = low, 16 = high. Integer 1 to 16.");
    addAndMakeVisible(panButtonInfo_);

    panButtonSlider_.setRange(1.0, 16.0, 1.0);
    panButtonSlider_.setValue((double)juce::jlimit(1, 16, initialPanButton), juce::dontSendNotification);
    panButtonSlider_.setSliderStyle(juce::Slider::IncDecButtons);
    panButtonSlider_.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 40, 18);
    panButtonSlider_.setColour(juce::Slider::textBoxTextColourId, kText);
    panButtonSlider_.setColour(juce::Slider::textBoxBackgroundColourId, kStripDark);
    panButtonSlider_.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    panButtonSlider_.onValueChange = [this]() {
        if (onPanButtonChanged_)
            onPanButtonChanged_((int)panButtonSlider_.getValue());
    };
    addAndMakeVisible(panButtonSlider_);

    zoomLabel_.setText("Scroll wheel zoom (%)", juce::dontSendNotification);
    zoomLabel_.setColour(juce::Label::textColourId, kTextDim);
    zoomLabel_.setFont(prefsFont());
    addAndMakeVisible(zoomLabel_);

    zoomInfo_.setText("i", juce::dontSendNotification);
    zoomInfo_.setColour(juce::Label::textColourId, kText.withAlpha(0.6f));
    zoomInfo_.setFont(juce::Font(10.0f, juce::Font::plain));
    zoomInfo_.setTooltip("Zoom amount per scroll wheel notch. 1% = fine, 25% = fast. Integer value from 1 to 25.");
    addAndMakeVisible(zoomInfo_);

    zoomSlider_.setRange(1.0, 25.0, 1.0);
    zoomSlider_.setValue((double)juce::jlimit(1, 25, initialZoom), juce::dontSendNotification);
    zoomSlider_.setSliderStyle(juce::Slider::IncDecButtons);
    zoomSlider_.setTextValueSuffix(" %");
    zoomSlider_.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 44, 18);
    zoomSlider_.setColour(juce::Slider::textBoxTextColourId, kText);
    zoomSlider_.setColour(juce::Slider::textBoxBackgroundColourId, kStripDark);
    zoomSlider_.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    zoomSlider_.onValueChange = [this]() {
        if (onZoomChanged_)
            onZoomChanged_((int)zoomSlider_.getValue());
    };
    addAndMakeVisible(zoomSlider_);

    zoomButtonLabel_.setText("Secondary bar zoom step (%)", juce::dontSendNotification);
    zoomButtonLabel_.setColour(juce::Label::textColourId, kTextDim);
    zoomButtonLabel_.setFont(prefsFont());
    addAndMakeVisible(zoomButtonLabel_);

    zoomButtonInfo_.setText("i", juce::dontSendNotification);
    zoomButtonInfo_.setColour(juce::Label::textColourId, kText.withAlpha(0.6f));
    zoomButtonInfo_.setFont(juce::Font(10.0f, juce::Font::plain));
    zoomButtonInfo_.setTooltip("Zoom step when clicking the [+] and [-] buttons on the second toolbar. 10% = subtle, 50% = strong. Integer 10 to 50.");
    addAndMakeVisible(zoomButtonInfo_);

    zoomButtonSlider_.setRange(10.0, 50.0, 1.0);
    zoomButtonSlider_.setValue((double)juce::jlimit(10, 50, initialZoomButtonPercent), juce::dontSendNotification);
    zoomButtonSlider_.setSliderStyle(juce::Slider::IncDecButtons);
    zoomButtonSlider_.setTextValueSuffix(" %");
    zoomButtonSlider_.setTextBoxStyle(juce::Slider::TextBoxLeft, false, 44, 18);
    zoomButtonSlider_.setColour(juce::Slider::textBoxTextColourId, kText);
    zoomButtonSlider_.setColour(juce::Slider::textBoxBackgroundColourId, kStripDark);
    zoomButtonSlider_.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    zoomButtonSlider_.onValueChange = [this]() {
        if (onZoomButtonChanged_)
            onZoomButtonChanged_((int)zoomButtonSlider_.getValue());
    };
    addAndMakeVisible(zoomButtonSlider_);
}

//==============================================================================
PreferencesWindow::UITab::UITab(bool initialPipelineStripEnabled, std::function<void(bool)> onPipelineStripEnabledChanged)
    : onPipelineStripEnabledChanged_(std::move(onPipelineStripEnabledChanged))
{
    setOpaque(true);

    pipelineStripLabel_.setText("Hide pipeline bar", juce::dontSendNotification);
    pipelineStripLabel_.setColour(juce::Label::textColourId, kTextDim);
    pipelineStripLabel_.setFont(prefsFont());
    addAndMakeVisible(pipelineStripLabel_);

    // Corriger inversion : coché = barre visible (JUCE peut afficher l’état inverse selon le L&F)
    pipelineStripToggle_.setToggleState(!initialPipelineStripEnabled, juce::dontSendNotification);
    pipelineStripToggle_.onStateChange = [this]() {
        if (onPipelineStripEnabledChanged_)
            onPipelineStripEnabledChanged_(!pipelineStripToggle_.getToggleState());
    };
    addAndMakeVisible(pipelineStripToggle_);
}

void PreferencesWindow::UITab::paint(juce::Graphics& g)
{
    g.fillAll(kBgDark);
    auto r = getLocalBounds();
    int formW = juce::jmax(kFormMinWidth, (r.getWidth() * kFormWidthPercent) / 100);
    g.setColour(kStripDark);
    g.fillRect(r.removeFromLeft(formW));
}

void PreferencesWindow::UITab::resized()
{
    auto full = getLocalBounds();
    int formW = juce::jmax(kFormMinWidth, (full.getWidth() * kFormWidthPercent) / 100);
    auto r = full.removeFromLeft(formW).reduced(10, 8);
    const int rowH = 24;
    auto labelRow = r.removeFromTop(rowH);
    pipelineStripLabel_.setBounds(labelRow.removeFromLeft(labelRow.getWidth() - 28));
    pipelineStripToggle_.setBounds(labelRow.reduced(0, 2));
}

//==============================================================================
void PreferencesWindow::MovingTab::paint(juce::Graphics& g)
{
    g.fillAll(kBgDark);
    auto r = getLocalBounds();
    int formW = juce::jmax(kFormMinWidth, (r.getWidth() * kFormWidthPercent) / 100);
    g.setColour(kStripDark);
    g.fillRect(r.removeFromLeft(formW));
}

void PreferencesWindow::MovingTab::resized()
{
    auto full = getLocalBounds();
    int formW = juce::jmax(kFormMinWidth, (full.getWidth() * kFormWidthPercent) / 100);
    auto r = full.removeFromLeft(formW).reduced(10, 8);
    const int rowH = 20;
    const int gap = 6;
    const int infoW = 14;

    auto panRow = r.removeFromTop(rowH);
    panLabel_.setBounds(panRow.removeFromLeft(panRow.getWidth() - infoW));
    panInfo_.setBounds(panRow.reduced(0, 2));
    panSlider_.setBounds(r.removeFromTop(20).reduced(0, 1));
    r.removeFromTop(gap);

    auto panBtnRow = r.removeFromTop(rowH);
    panButtonLabel_.setBounds(panBtnRow.removeFromLeft(panBtnRow.getWidth() - infoW));
    panButtonInfo_.setBounds(panBtnRow.reduced(0, 2));
    panButtonSlider_.setBounds(r.removeFromTop(20).reduced(0, 1));
    r.removeFromTop(gap);

    auto zoomRow = r.removeFromTop(rowH);
    zoomLabel_.setBounds(zoomRow.removeFromLeft(zoomRow.getWidth() - infoW));
    zoomInfo_.setBounds(zoomRow.reduced(0, 2));
    zoomSlider_.setBounds(r.removeFromTop(20).reduced(0, 1));
    r.removeFromTop(gap);

    auto zoomBtnRow = r.removeFromTop(rowH);
    zoomButtonLabel_.setBounds(zoomBtnRow.removeFromLeft(zoomBtnRow.getWidth() - infoW));
    zoomButtonInfo_.setBounds(zoomBtnRow.reduced(0, 2));
    zoomButtonSlider_.setBounds(r.removeFromTop(20).reduced(0, 1));
}

//==============================================================================
PreferencesWindow::ContentComponent::ContentComponent(int initialPan, int initialPanButton, int initialZoom, int initialZoomButtonPercent,
                                                     bool initialPipelineStripEnabled,
                                                     std::function<void(int)> onPanChanged,
                                                     std::function<void(int)> onPanButtonChanged,
                                                     std::function<void(int)> onZoomChanged,
                                                     std::function<void(int)> onZoomButtonChanged,
                                                     std::function<void(bool)> onPipelineStripEnabledChanged)
    : uiTab_(initialPipelineStripEnabled, std::move(onPipelineStripEnabledChanged))
    , movingTab_(initialPan, initialPanButton, initialZoom, initialZoomButtonPercent, std::move(onPanChanged), std::move(onPanButtonChanged), std::move(onZoomChanged), std::move(onZoomButtonChanged))
{
    setOpaque(true);
    tabs_.setTabBarDepth(22);
    tabs_.addTab("UI", juce::Colours::transparentBlack, &uiTab_, false);
    tabs_.addTab("Moving", juce::Colours::transparentBlack, &movingTab_, false);
    addAndMakeVisible(tabs_);
}

void PreferencesWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(kBgDark);
    g.setColour(kTextDim);
    g.setFont(juce::Font("Segoe UI Variable", 11.0f, juce::Font::plain));
    g.drawText("Preferences", getLocalBounds().removeFromTop(36).reduced(12, 0), juce::Justification::centredLeft, true);
}

void PreferencesWindow::ContentComponent::resized()
{
    auto r = getLocalBounds().reduced(12);
    r.removeFromTop(38);
    tabs_.setBounds(r);
}

//==============================================================================
PreferencesWindow::PreferencesWindow(int initialPanSensitivity,
                                     int initialPanButtonSensitivity,
                                     int initialZoomSensitivity,
                                     int initialZoomButtonPercent,
                                     bool initialPipelineStripEnabled,
                                     std::function<void(int)> onPanSensitivityChanged,
                                     std::function<void(int)> onPanButtonSensitivityChanged,
                                     std::function<void(int)> onZoomSensitivityChanged,
                                     std::function<void(int)> onZoomButtonFactorChanged,
                                     std::function<void(bool)> onPipelineStripEnabledChanged)
    : DocumentWindow("Preferences", kBgDark, DocumentWindow::allButtons),
      content(initialPanSensitivity,
              juce::jlimit(1, 16, initialPanButtonSensitivity),
              juce::jlimit(1, 25, initialZoomSensitivity),
              juce::jlimit(10, 50, initialZoomButtonPercent),
              initialPipelineStripEnabled,
              std::move(onPanSensitivityChanged),
              std::move(onPanButtonSensitivityChanged),
              std::move(onZoomSensitivityChanged),
              std::move(onZoomButtonFactorChanged),
              std::move(onPipelineStripEnabledChanged))
{
    setUsingNativeTitleBar(false);
    setAlwaysOnTop(false);
    setContentNonOwned(&content, true);
    setResizable(true, true);
    // Window size: base (400×220) at 300% (was 600%, reduced by 300%)
    const int baseW = 400, baseH = 220;
    const int w = baseW * 3, h = baseH * 3;
    setResizeLimits(baseW, baseH, 3000, 1600);
    centreWithSize(w, h);
    addToDesktop(0);
    setVisible(true);
    toBack();
}

PreferencesWindow::~PreferencesWindow() = default;

void PreferencesWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}
