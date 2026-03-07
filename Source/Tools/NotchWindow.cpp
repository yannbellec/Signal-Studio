#include "NotchWindow.h"
#include "Recording.h"
#include "ModernLookAndFeel.h"

//==============================================================================
NotchWindow::NotchWindow(const juce::String& name, Recording* initialRecording)
    : DocumentWindow(name, juce::Colour(0xff1B1B1E), 0),
      content(name, initialRecording)
{
    setLookAndFeel(&modernLookAndFeel);
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0);
    setTitleBarButtonsRequired(0, false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content, true);
    setResizable(true, true);
    setResizeLimits(580, 400, 1600, 1200);
    centreWithSize(580, 600);
    setVisible(true);
    toBack();
    setMinimised(false);
}

NotchWindow::~NotchWindow()
{
    setLookAndFeel(nullptr);
}

void NotchWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void NotchWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

//==============================================================================
static juce::Path createPowerIconPath()
{
    juce::Path p;
    p.addEllipse(0.25f, 0.15f, 0.5f, 0.5f);
    p.addRectangle(0.47f, 0.05f, 0.06f, 0.25f);
    return p;
}

NotchWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : currentRecording(initialRecording),
      powerButton("Power", juce::Colour(0xff404050), juce::Colour(0xff606070), juce::Colour(0xff505060))
{
    (void)name;
    setOpaque(true);

    // Defaults at launch: Power ON, Freq 50Hz, Q 30, Harmonics 1x, Notch Gain 0dB, I/O Gain 0dB
    powerOn = true;
    mains50Hz = true;
    bypass_ = false;

    mainsLabel.setText("MAINS", juce::dontSendNotification);
    mainsLabel.setJustificationType(juce::Justification::centredLeft);
    mainsLabel.setColour(juce::Label::textColourId, juce::Colour(0xff333333));
    mainsLabel.setFont(juce::FontOptions(9.0f, juce::Font::plain));
    addAndMakeVisible(mainsLabel);

    freq50Button.setButtonText("50Hz");
    freq50Button.setClickingTogglesState(true);
    freq50Button.setRadioGroupId(1);
    freq50Button.setToggleState(true, juce::dontSendNotification);
    freq50Button.onClick = [this]() { mains50Hz = true; freq50Button.setToggleState(true, juce::dontSendNotification); freq60Button.setToggleState(false, juce::dontSendNotification); updateFreqButtonColours(); frequencyResponseCanvas.setCenterFrequency(50.0f); frequencyResponseCanvas.repaint(); applyParamsToRecording(); };
    addAndMakeVisible(freq50Button);

    freq60Button.setButtonText("60Hz");
    freq60Button.setClickingTogglesState(true);
    freq60Button.setRadioGroupId(1);
    freq60Button.setToggleState(false, juce::dontSendNotification);
    freq60Button.onClick = [this]() { mains50Hz = false; freq60Button.setToggleState(true, juce::dontSendNotification); freq50Button.setToggleState(false, juce::dontSendNotification); updateFreqButtonColours(); frequencyResponseCanvas.setCenterFrequency(60.0f); frequencyResponseCanvas.repaint(); applyParamsToRecording(); };
    addAndMakeVisible(freq60Button);

    updateFreqButtonColours();

    powerButton.setShape(createPowerIconPath(), false, true, true);
    powerButton.onClick = [this]() {
        bypass_ = !bypass_;
        updatePowerButtonAppearance();
        applyParamsToRecording();
        repaint();
    };
    addAndMakeVisible(powerButton);
    updatePowerButtonAppearance();

    frequencyResponseCanvas.setCenterFrequency(mains50Hz ? 50.0f : 60.0f);
    frequencyResponseCanvas.setSampleRate((initialRecording && initialRecording->sampleRate > 0.0)
                                             ? (float)initialRecording->sampleRate
                                             : 256.0f);
    frequencyResponseCanvas.setQ(30.0f);
    frequencyResponseCanvas.setHarmonics(1);
    frequencyResponseCanvas.setGain(0.0f);
    addAndMakeVisible(frequencyResponseCanvas);

    graphModeNormalButton.setButtonText("1-128 Hz");
    graphModeNormalButton.setClickingTogglesState(true);
    graphModeNormalButton.setRadioGroupId(2);
    graphModeNormalButton.setToggleState(true, juce::dontSendNotification);
    graphModeNormalButton.onClick = [this]() {
        harmonicsGraphMode_ = false;
        graphModeNormalButton.setToggleState(true, juce::dontSendNotification);
        graphModeHarmonicsButton.setToggleState(false, juce::dontSendNotification);
        updateGraphModeButtonColours();
        frequencyResponseCanvas.setHarmonicsView(false);
    };
    addAndMakeVisible(graphModeNormalButton);

    graphModeHarmonicsButton.setButtonText("Harmonics");
    graphModeHarmonicsButton.setClickingTogglesState(true);
    graphModeHarmonicsButton.setRadioGroupId(2);
    graphModeHarmonicsButton.setToggleState(false, juce::dontSendNotification);
    graphModeHarmonicsButton.onClick = [this]() {
        harmonicsGraphMode_ = true;
        graphModeHarmonicsButton.setToggleState(true, juce::dontSendNotification);
        graphModeNormalButton.setToggleState(false, juce::dontSendNotification);
        updateGraphModeButtonColours();
        frequencyResponseCanvas.setHarmonicsView(true);
    };
    graphModeHarmonicsButton.setTooltip("Affiche la r\u00e9ponse de 0 \u00e0 500 Hz (\u00e9chelle lin\u00e9aire) : toutes les harmoniques \u00e0 leur vraie position.");
    addAndMakeVisible(graphModeHarmonicsButton);
    updateGraphModeButtonColours();

    filterParamsLabel.setText("Filter Parameters", juce::dontSendNotification);
    filterParamsLabel.setFont(juce::FontOptions(11.0f));
    filterParamsLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    addAndMakeVisible(filterParamsPanel);
    filterParamsPanel.addAndMakeVisible(filterParamsLabel);
    filterParamsPanel.addAndMakeVisible(qFactorKnob);
    filterParamsPanel.addAndMakeVisible(harmonicsKnob);
    filterParamsPanel.addAndMakeVisible(notchGainKnob);
    filterParamsPanel.addAndMakeVisible(qFactorValueLabel);
    filterParamsPanel.addAndMakeVisible(harmonicsValueLabel);
    filterParamsPanel.addAndMakeVisible(notchGainValueLabel);
    auto setupFilterKnob = [this](juce::Slider& s, juce::Label& l, double minV, double maxV, double step, double init) {
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        s.setRange(minV, maxV, step);
        s.setValue(init);
        s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffe8a020));
        l.setJustificationType(juce::Justification::centred);
        l.setColour(juce::Label::backgroundColourId, juce::Colour(0xff1e1e22));
        l.setColour(juce::Label::outlineColourId, juce::Colour(0xff404050));
        l.setColour(juce::Label::textColourId, juce::Colours::white);
        l.setBorderSize(juce::BorderSize<int>(1));
    };
    // Q: largeur de l'entaille. Q faible = notch large (risque sur gamma); Q élevé (30+) = entaille étroite, recommandé en EEG
    setupFilterKnob(qFactorKnob, qFactorValueLabel, 1.0, 100.0, 0.5, 30.0);
    qFactorKnob.setTooltip("Notch width. Low Q (1-5) = wide cut, may affect nearby EEG (e.g. gamma). High Q (30+) = narrow notch, recommended for EEG.");
    setupFilterKnob(harmonicsKnob, harmonicsValueLabel, 1.0, 10.0, 1.0, 1.0);
    harmonicsKnob.setTooltip("Number of notches in cascade (1–10). 1x = 50 Hz only; 2x = 50 + 100 Hz; 3x = 50 + 100 + 150 Hz... Useful when the EEG amp is heavily exposed to mains interference.");
    setupFilterKnob(notchGainKnob, notchGainValueLabel, -24.0, 0.0, 0.5, 0.0);
    notchGainKnob.setTooltip("Depth of attenuation. 0 dB = maximum attenuation at center (full notch). Lower values = shallower notch.");
    qFactorKnob.onValueChange = [this]() {
        qFactorValueLabel.setText(juce::String(qFactorKnob.getValue(), 1), juce::dontSendNotification);
        frequencyResponseCanvas.setQ((float)qFactorKnob.getValue());
        applyParamsToRecording();
    };
    harmonicsKnob.onValueChange = [this]() {
        int val = juce::roundToInt((float)harmonicsKnob.getValue());
        harmonicsKnob.setValue((double)juce::jlimit(1, 10, val), juce::dontSendNotification);
        harmonicsValueLabel.setText(juce::String(val) + "x", juce::dontSendNotification);
        frequencyResponseCanvas.setHarmonics(juce::jlimit(1, 10, val));
        frequencyResponseCanvas.repaint();
        applyParamsToRecording();
    };
    notchGainKnob.onValueChange = [this]() {
        notchGainValueLabel.setText(juce::String(notchGainKnob.getValue(), 1), juce::dontSendNotification);
        frequencyResponseCanvas.setGain((float)notchGainKnob.getValue());
        applyParamsToRecording();
    };
    qFactorValueLabel.setText("30.0", juce::dontSendNotification);
    harmonicsValueLabel.setText("1x", juce::dontSendNotification);
    notchGainValueLabel.setText("0.0", juce::dontSendNotification);

    ioGainLabel.setText("I/O Gain", juce::dontSendNotification);
    ioGainLabel.setFont(juce::FontOptions(11.0f));
    ioGainLabel.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    addAndMakeVisible(ioGainPanel);
    ioGainPanel.addAndMakeVisible(ioGainLabel);
    ioGainPanel.addAndMakeVisible(inputGainKnob);
    ioGainPanel.addAndMakeVisible(outputGainKnob);
    ioGainPanel.addAndMakeVisible(vuMeters);
    inputGainKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    inputGainKnob.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    inputGainKnob.setRange(-12.0, 12.0, 0.5);
    inputGainKnob.setValue(0.0);
    inputGainKnob.setColour(juce::Slider::thumbColourId, juce::Colour(0xff4488ff));
    inputGainKnob.setTooltip("Input gain (dB). Amplify weak EEG signal before the filter to reduce quantization errors.");
    inputGainKnob.onValueChange = [this]() { applyParamsToRecording(); };
    outputGainKnob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    outputGainKnob.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    outputGainKnob.setRange(-12.0, 12.0, 0.5);
    outputGainKnob.setValue(0.0);
    outputGainKnob.setColour(juce::Slider::thumbColourId, juce::Colour(0xff3aff6a));
    outputGainKnob.setTooltip("Output gain (dB). Compensates notch attenuation and normalizes level before the next module.");
    outputGainKnob.onValueChange = [this]() { applyParamsToRecording(); };
    vuMeters.setVisible(showVuMeters_);
}

void NotchWindow::ContentComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    // ----- Title bar (36px): gradient, bordure, 3 dots, séparateur, "SS FILTERS PROCESSOR SUITE", LED + ACTIVE/BYPASS -----
    auto titleBarBounds = bounds.removeFromTop(customTitleBarHeight);
    juce::ColourGradient titleGrad(juce::Colour(0xff1e1e1e), 0.0f, (float)titleBarBounds.getY(),
                                   juce::Colour(0xff141414), 0.0f, (float)titleBarBounds.getBottom(), false);
    g.setGradientFill(titleGrad);
    g.fillRect(titleBarBounds);
    g.setColour(juce::Colour(0xff111111));
    g.fillRect(titleBarBounds.getX(), titleBarBounds.getBottom() - 1, titleBarBounds.getWidth(), 1);

    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const float glowRadius = 2.0f;
    const juce::Colour dotColours[3] = {
        juce::Colour(0xffff5f57), juce::Colour(0xfffebc2e), juce::Colour(0xff28c840)
    };
    for (int i = 0; i < 3; ++i)
    {
        float cx = (float)(leftPad + i * (dotDiameter + dotGap) + dotDiameter / 2);
        float cy = (float)titleBarBounds.getCentreY();
        juce::Colour c = dotColours[i];
        g.setColour(c.withAlpha(0.18f));
        g.fillEllipse(cx - dotDiameter * 0.5f - glowRadius, cy - dotDiameter * 0.5f - glowRadius,
                      (float)dotDiameter + 2.0f * glowRadius, (float)dotDiameter + 2.0f * glowRadius);
        g.setColour(c);
        g.fillEllipse(cx - dotDiameter * 0.5f, cy - dotDiameter * 0.5f, (float)dotDiameter, (float)dotDiameter);
    }

    const int sepX = leftPad + 3 * dotDiameter + 2 * dotGap + 8;
    g.setColour(juce::Colour(0xff222222));
    g.fillRect(sepX, titleBarBounds.getY() + 8, 1, customTitleBarHeight - 16);

    juce::String suiteText = "FILTER PROCESSOR SUITE";
    juce::Font suiteFont(9.0f);
    g.setColour(juce::Colour(0xff333333));
    float em = suiteFont.getHeight();
    float extra = 0.3f * em;
    float tx = (float)(sepX + 10);
    g.setFont(suiteFont);
    for (juce::juce_wchar c : suiteText)
    {
        float w = suiteFont.getStringWidth(juce::String::charToString(c));
        g.drawText(juce::String::charToString(c), juce::roundToInt(tx), titleBarBounds.getY(), juce::roundToInt(w + extra), customTitleBarHeight, juce::Justification::centredLeft, true);
        tx += w + extra;
    }

    const int viewW = 40;
    const int ledBlockW = 8 + 6 + 42;
    int rightX = getWidth() - 8;
    rightX -= ledBlockW + 8;
    int ledX = rightX;
    int ledY = titleBarBounds.getY() + (customTitleBarHeight - 8) / 2;
    g.setColour(bypass_ ? juce::Colour(0xff444444) : juce::Colour(0xff28c840));
    g.fillRect(ledX, ledY, 8, 8);
    g.setColour(juce::Colour(0xff333333));
    g.drawRect(ledX, ledY, 8, 8, 1);
    g.setFont(juce::FontOptions(9.0f));
    g.drawText(bypass_ ? "BYPASS" : "ACTIVE", ledX + 8 + 6, titleBarBounds.getY(), 44, customTitleBarHeight, juce::Justification::centredLeft, true);
    rightX -= 8;
    rightX -= viewW;
    g.setFont(juce::FontOptions(9.0f));
    g.setColour(juce::Colour(0xff666666));
    g.drawText("View", rightX, titleBarBounds.getY(), viewW, customTitleBarHeight, juce::Justification::centred, true);

    // ----- PLUGIN HEADER : fond #111→#0d0d0d, bordure basse #141414 -----
    auto headerBounds = bounds.removeFromTop(titleBarHeight - customTitleBarHeight);
    juce::ColourGradient headerGrad(juce::Colour(0xff111111), 0.0f, (float)headerBounds.getY(),
                                   juce::Colour(0xff0d0d0d), 0.0f, (float)headerBounds.getBottom(), false);
    g.setGradientFill(headerGrad);
    g.fillRect(headerBounds);
    g.setColour(juce::Colour(0xff141414));
    g.fillRect(headerBounds.getX(), headerBounds.getBottom() - 1, headerBounds.getWidth(), 1);

    const int margin = 12;
    const int headerH = headerBounds.getHeight();

    // Gauche : titre "NOTCH N1" 22px bold #e8a020 + glow orange
    const juce::String pluginTitle = "NOTCH N1";
    const juce::Font titleFont(22.0f, juce::Font::bold);
    const juce::Colour titleColour(0xffe8a020);
    const int titleY = headerBounds.getY() + 6;
    const int titleLineH = 26;
    g.setFont(titleFont);
    for (int o = 3; o >= 0; --o)
    {
        float alpha = 0.35f - o * 0.08f;
        int offset = 2 + o;
        g.setColour(juce::Colour(0xffe8a020).withAlpha(alpha));
        g.drawText(pluginTitle, margin + offset, titleY + offset, 220, titleLineH, juce::Justification::centredLeft, true);
    }
    g.setColour(titleColour);
    g.drawText(pluginTitle, margin, titleY, 220, titleLineH, juce::Justification::centredLeft, true);

    // Sous-titre "ADAPTIVE NOTCH FILTER" 9px letterspacing 0.4em #333
    const int subtitleY = headerBounds.getY() + 34;
    juce::String subtitleText = "ADAPTIVE NOTCH FILTER";
    juce::Font subtitleFont(9.0f);
    g.setFont(subtitleFont);
    g.setColour(juce::Colour(0xff333333));
    float subEm = subtitleFont.getHeight();
    float subExtra = 0.4f * subEm;
    float sx = (float)margin;
    for (juce::juce_wchar c : subtitleText)
    {
        float w = subtitleFont.getStringWidth(juce::String::charToString(c));
        g.drawText(juce::String::charToString(c), juce::roundToInt(sx), subtitleY, juce::roundToInt(w + subExtra), 14, juce::Justification::centredLeft, true);
        sx += w + subExtra;
    }

    // Zone principale sombre (au-dessus de la status bar)
    bounds.removeFromBottom(statusBarHeight);
    g.setColour(juce::Colour(0xff1B1B1E));
    g.fillRect(bounds);

    // ----- STATUS BAR : fond #080808, bordure haute 1px #111 -----
    auto statusBar = getLocalBounds().removeFromBottom(statusBarHeight);
    g.setColour(juce::Colour(0xff080808));
    g.fillRect(statusBar);
    g.setColour(juce::Colour(0xff111111));
    g.fillRect(statusBar.getX(), statusBar.getY(), statusBar.getWidth(), 1);

    const int sbPad = 12;
    g.setFont(juce::FontOptions(9.0f));
    g.setColour(juce::Colour(0xffaaaaaa));

    float freqHz = mains50Hz ? 50.0f : 60.0f;
    float qVal = (float)qFactorKnob.getValue();
    double attnDb = -(20.0 * std::log10(1.0 / (double)qVal) + 60.0);
    float bwHz = freqHz / qVal;
    int leftX = sbPad;
    g.drawText("FREQ " + juce::String(freqHz, 1) + " Hz", leftX, statusBar.getY(), 60, statusBar.getHeight(), juce::Justification::centredLeft, true);
    leftX += 64;
    g.drawText("Q " + juce::String(qVal, 1), leftX, statusBar.getY(), 36, statusBar.getHeight(), juce::Justification::centredLeft, true);
    leftX += 42;
    g.drawText("ATTN " + juce::String((int)attnDb) + " dB", leftX, statusBar.getY(), 56, statusBar.getHeight(), juce::Justification::centredLeft, true);
    leftX += 60;
    g.drawText("BW " + juce::String(bwHz, 2) + " Hz", leftX, statusBar.getY(), 52, statusBar.getHeight(), juce::Justification::centredLeft, true);

    const int sbLedSize = 8;
    const int rightW = sbLedSize + 6 + 72;
    int sbRightX = getWidth() - sbPad - rightW;
    int sbLedY = statusBar.getY() + (statusBarHeight - sbLedSize) / 2;
    g.setColour(juce::Colour(0xff28c840));
    g.fillRect(sbRightX, sbLedY, sbLedSize, sbLedSize);
    g.setColour(juce::Colour(0xffaaaaaa));
    g.drawText("256 Hz  -  24-bit", sbRightX + sbLedSize + 6, statusBar.getY(), 66, statusBar.getHeight(), juce::Justification::centredLeft, true);
}

void NotchWindow::ContentComponent::updatePowerButtonAppearance()
{
    powerOn = !bypass_;
    if (bypass_)
    {
        powerButton.setColours(juce::Colour(0xff303040), juce::Colour(0xff383848), juce::Colour(0xff282830));
    }
    else
    {
        powerButton.setColours(juce::Colour(0xff505060), juce::Colour(0xff606070), juce::Colour(0xff404050));
    }
}

void NotchWindow::ContentComponent::updateFreqButtonColours()
{
    const auto selectedBg = juce::Colour(0xff2a2820);
    const auto selectedText = juce::Colour(0xffE8B020);
    const auto unselectedBg = juce::Colour(0xff1e1e22);
    const auto unselectedText = juce::Colours::white.withAlpha(0.6f);
    freq50Button.setColour(juce::TextButton::buttonColourId, freq50Button.getToggleState() ? selectedBg : unselectedBg);
    freq50Button.setColour(juce::TextButton::textColourOffId, freq50Button.getToggleState() ? selectedText : unselectedText);
    freq60Button.setColour(juce::TextButton::buttonColourId, freq60Button.getToggleState() ? selectedBg : unselectedBg);
    freq60Button.setColour(juce::TextButton::textColourOffId, freq60Button.getToggleState() ? selectedText : unselectedText);
}

void NotchWindow::ContentComponent::updateGraphModeButtonColours()
{
    const auto selectedBg = juce::Colour(0xff2a2820);
    const auto selectedText = juce::Colour(0xffE8B020);
    const auto unselectedBg = juce::Colour(0xff1e1e22);
    const auto unselectedText = juce::Colours::white.withAlpha(0.6f);
    graphModeNormalButton.setColour(juce::TextButton::buttonColourId, graphModeNormalButton.getToggleState() ? selectedBg : unselectedBg);
    graphModeNormalButton.setColour(juce::TextButton::textColourOffId, graphModeNormalButton.getToggleState() ? selectedText : unselectedText);
    graphModeHarmonicsButton.setColour(juce::TextButton::buttonColourId, graphModeHarmonicsButton.getToggleState() ? selectedBg : unselectedBg);
    graphModeHarmonicsButton.setColour(juce::TextButton::textColourOffId, graphModeHarmonicsButton.getToggleState() ? selectedText : unselectedText);
}

void NotchWindow::ContentComponent::resized()
{
    const int margin = 12;
    const int freqBtnH = 28;
    const int powerSize = 42;
    const int freqBtnW = 48;

    auto bar = getLocalBounds().removeFromTop(titleBarHeight);
    bar.removeFromTop(customTitleBarHeight);
    const int bandH = bar.getHeight();

    int x = getWidth() - margin - powerSize;
    powerButton.setBounds(x, bar.getY() + (bandH - powerSize) / 2, powerSize, powerSize);
    x -= 8 + freqBtnW;
    freq60Button.setBounds(x, bar.getY() + (bandH - freqBtnH) / 2, freqBtnW, freqBtnH);
    x -= 6 + freqBtnW;
    freq50Button.setBounds(x, bar.getY() + (bandH - freqBtnH) / 2, freqBtnW, freqBtnH);
    x -= 10;
    mainsLabel.setBounds(x - 44, bar.getY(), 44, bandH);

    auto rest = getLocalBounds();
    rest.removeFromTop(titleBarHeight);
    const int pad = 12;
    rest.reduce(pad, pad);
    rest.removeFromBottom(statusBarHeight);
    const int graphSwitchH = 28;
    auto graphSwitchRow = rest.removeFromTop(graphSwitchH);
    int canvasW = juce::jmin(FrequencyResponseCanvas::preferredWidth, rest.getWidth());
    int btnW = 100;
    int gap = 6;
    graphModeNormalButton.setBounds(graphSwitchRow.getX(), graphSwitchRow.getY(), btnW, graphSwitchH - 4);
    graphModeHarmonicsButton.setBounds(graphSwitchRow.getX() + btnW + gap, graphSwitchRow.getY(), 88, graphSwitchH - 4);
    rest.removeFromTop(4);
    int canvasH = juce::jmin(FrequencyResponseCanvas::preferredHeight, rest.getHeight());
    frequencyResponseCanvas.setBounds(rest.getX(), rest.getY(), canvasW, canvasH);
    rest.removeFromTop(canvasH + 8);

    const int controlsRowHeight = 138;
    auto controlsRow = rest.removeFromTop(controlsRowHeight);
    if (controlsRow.getHeight() > 0)
    {
        const int ioPanelWidth = 120;
        auto rightPanel = controlsRow.removeFromRight(ioPanelWidth);
        ioGainPanel.setBounds(rightPanel);
        ioGainLabel.setBounds(0, 0, ioPanelWidth, 14);
        const int knobSize = 52;
        int ioY = 18;
        int ioX = (ioPanelWidth - knobSize * 2 - 4) / 2;
        inputGainKnob.setBounds(ioX, ioY, knobSize, knobSize);
        outputGainKnob.setBounds(ioX + knobSize + 4, ioY, knobSize, knobSize);
        const int vuH = VUMeters::numSegments * VUMeters::segmentH;
        const int vuW = VUMeters::segmentW * 2 + VUMeters::segmentGap;
        vuMeters.setBounds((ioPanelWidth - vuW) / 2, ioY + knobSize + 4, vuW, vuH);

        auto leftPanel = controlsRow;
        filterParamsPanel.setBounds(leftPanel);
        filterParamsLabel.setBounds(0, 0, leftPanel.getWidth(), 14);
        const int knobW = 72;
        const int knobH = 72;
        const int gapKnobToBox = 10;
        const int valueBoxH = 20;
        int totalKnobsW = knobW * 3 + 16;
        int startX = (leftPanel.getWidth() - totalKnobsW) / 2 + 8;
        int knobY = 18;
        int valueBoxY = knobY + knobH + gapKnobToBox;
        qFactorKnob.setBounds(startX, knobY, knobW, knobH);
        qFactorValueLabel.setBounds(startX, valueBoxY, knobW, valueBoxH);
        harmonicsKnob.setBounds(startX + knobW + 8, knobY, knobW, knobH);
        harmonicsValueLabel.setBounds(startX + knobW + 8, valueBoxY, knobW, valueBoxH);
        notchGainKnob.setBounds(startX + (knobW + 8) * 2, knobY, knobW, knobH);
        notchGainValueLabel.setBounds(startX + (knobW + 8) * 2, valueBoxY, knobW, valueBoxH);
    }
}

void NotchWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    if (currentRecording && currentRecording->sampleRate > 0.0)
        frequencyResponseCanvas.setSampleRate((float)currentRecording->sampleRate);
    if (currentRecording && notchToolIndex_ < 0)
    {
        for (int i = (int)currentRecording->appliedTools.size() - 1; i >= 0; --i)
            if (currentRecording->appliedTools[i].name.equalsIgnoreCase("NOTCH"))
                { notchToolIndex_ = i; break; }
    }
    if (currentRecording && notchToolIndex_ >= 0 && notchToolIndex_ < (int)currentRecording->appliedTools.size())
    {
        const auto& t = currentRecording->appliedTools[notchToolIndex_];
        mains50Hz = (t.value >= 55.0);
        freq50Button.setToggleState(mains50Hz, juce::dontSendNotification);
        freq60Button.setToggleState(!mains50Hz, juce::dontSendNotification);
        qFactorKnob.setValue(t.q > 0.01f ? t.q : 30.0, juce::dontSendNotification);
        qFactorValueLabel.setText(juce::String(qFactorKnob.getValue(), 1), juce::dontSendNotification);
        bypass_ = (t.order == 0);
        harmonicsKnob.setValue(t.harmonics >= 1 && t.harmonics <= 10 ? (double)t.harmonics : 1.0, juce::dontSendNotification);
        harmonicsValueLabel.setText(juce::String(juce::jlimit(1, 10, t.harmonics)) + "x", juce::dontSendNotification);
        frequencyResponseCanvas.setHarmonics(juce::jlimit(1, 10, t.harmonics));
        notchGainKnob.setValue((double)juce::jlimit(-24.0f, 0.0f, t.gain), juce::dontSendNotification);
        notchGainValueLabel.setText(juce::String(notchGainKnob.getValue(), 1), juce::dontSendNotification);
        frequencyResponseCanvas.setGain((float)notchGainKnob.getValue());
        inputGainKnob.setValue((double)juce::jlimit(-12.0f, 12.0f, t.inputGain), juce::dontSendNotification);
        outputGainKnob.setValue((double)juce::jlimit(-12.0f, 12.0f, t.outputGain), juce::dontSendNotification);
        updatePowerButtonAppearance();
        frequencyResponseCanvas.setCenterFrequency(mains50Hz ? 50.0f : 60.0f);
        frequencyResponseCanvas.setQ((float)qFactorKnob.getValue());
        updateFreqButtonColours();
    }
}

void NotchWindow::ContentComponent::setNotchToolIndex(int index)
{
    notchToolIndex_ = index;
}

void NotchWindow::ContentComponent::applyParamsToRecording()
{
    if (!currentRecording || notchToolIndex_ < 0 || notchToolIndex_ >= (int)currentRecording->appliedTools.size())
        return;
    auto& t = currentRecording->appliedTools[notchToolIndex_];
    t.value = mains50Hz ? 50.0 : 60.0;
    t.q = (float)qFactorKnob.getValue();
    t.order = bypass_ ? 0 : 1;
    t.harmonics = juce::jlimit(1, 10, juce::roundToInt((float)harmonicsKnob.getValue()));
    t.gain = (float)notchGainKnob.getValue();
    t.inputGain = (float)juce::jlimit(-12.0f, 12.0f, (float)inputGainKnob.getValue());
    t.outputGain = (float)juce::jlimit(-12.0f, 12.0f, (float)outputGainKnob.getValue());
    if (auto* w = findParentComponentOfClass<NotchWindow>())
        if (w->onParameterChanged) w->onParameterChanged();
}

void NotchWindow::ContentComponent::setBypass(bool bypass)
{
    if (bypass_ != bypass) { bypass_ = bypass; updatePowerButtonAppearance(); repaint(); }
}

juce::Rectangle<int> NotchWindow::ContentComponent::getDraggableTitleBarBounds() const
{
    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const int dragLeft = leftPad + 3 * (dotDiameter + dotGap) + dotDiameter + 8;
    const int viewW = 40;
    const int ledBlockW = 8 + 6 + 42;
    const int dragRight = getWidth() - 8 - ledBlockW - 8 - viewW;
    const int w = juce::jmax(0, dragRight - dragLeft);
    return juce::Rectangle<int>(dragLeft, 0, w, customTitleBarHeight);
}

int NotchWindow::ContentComponent::getTitleBarButtonIndexAt(int x, int y) const
{
    if (y < 0 || y >= customTitleBarHeight) return -1;
    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const float cy = customTitleBarHeight * 0.5f;
    const int hitRadius = dotDiameter / 2 + 4;
    for (int i = 0; i < 3; ++i)
    {
        float cx = (float)(leftPad + i * (dotDiameter + dotGap) + dotDiameter / 2);
        float dx = (float)x - cx;
        float dy = (float)y - cy;
        if (dx * dx + dy * dy <= (float)(hitRadius * hitRadius))
            return i;
    }
    return -1;
}

bool NotchWindow::ContentComponent::hitTestLedArea(int x, int y) const
{
    const int rightW = 8 + 6 + 42;
    return y >= 0 && y < customTitleBarHeight && x >= getWidth() - 8 - rightW;
}

juce::Rectangle<int> NotchWindow::ContentComponent::getViewMenuBounds() const
{
    const int viewW = 40;
    const int ledBlockW = 8 + 6 + 42;
    int x = getWidth() - 8 - ledBlockW - 8 - viewW;
    return juce::Rectangle<int>(x, 0, viewW, customTitleBarHeight);
}

void NotchWindow::ContentComponent::showViewMenu()
{
    juce::PopupMenu m;
    m.addItem(1, "Show VU meters", true, showVuMeters_, nullptr);
    m.addItem(2, "Graph: Real cascade (phase = ripples)", true, !frequencyResponseCanvas.isMagnitudeOnlyResponse(), nullptr);
    m.addItem(3, "Graph: Magnitude only (flat between notches)", true, frequencyResponseCanvas.isMagnitudeOnlyResponse(), nullptr);
    m.showMenuAsync(juce::PopupMenu::Options(), [this](int result) {
        if (result == 1) {
            showVuMeters_ = !showVuMeters_;
            vuMeters.setVisible(showVuMeters_);
            resized();
        } else if (result == 2) {
            frequencyResponseCanvas.setMagnitudeOnlyResponse(false);
        } else if (result == 3) {
            frequencyResponseCanvas.setMagnitudeOnlyResponse(true);
        }
    });
}

void NotchWindow::ContentComponent::mouseDown(const juce::MouseEvent& e)
{
    if (e.y >= customTitleBarHeight) return;
    int btn = getTitleBarButtonIndexAt(e.x, e.y);
    if (btn >= 0)
    {
        auto* w = findParentComponentOfClass<NotchWindow>();
        if (w)
        {
            if (btn == 0) w->minimiseButtonPressed();
            else if (btn == 1) w->maximiseButtonPressed();
            else if (btn == 2) w->closeButtonPressed();
        }
        return;
    }
    if (getViewMenuBounds().contains(e.getPosition()))
    {
        showViewMenu();
        return;
    }
    if (hitTestLedArea(e.x, e.y))
    {
        bypass_ = !bypass_;
        updatePowerButtonAppearance();
        applyParamsToRecording();
        repaint();
        return;
    }
    if (!getDraggableTitleBarBounds().contains(e.x, e.y)) return;
    dragStarted = false;
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw && rw->isOnDesktop())
    {
        dragStarted = true;
        windowDragger.startDraggingComponent(rw, e);
    }
}

void NotchWindow::ContentComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragStarted) return;
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw)
        windowDragger.dragComponent(rw, e, nullptr);
}

void NotchWindow::ContentComponent::mouseUp(const juce::MouseEvent&)
{
    dragStarted = false;
}

//==============================================================================
void NotchWindow::ContentComponent::VUMeters::timerCallback()
{
    levelL_ = juce::jlimit(0.0f, 1.0f, levelL_ + (juce::Random::getSystemRandom().nextFloat() * 0.30f - 0.15f));
    levelR_ = juce::jlimit(0.0f, 1.0f, levelR_ + (juce::Random::getSystemRandom().nextFloat() * 0.30f - 0.15f));
    repaint();
}

void NotchWindow::ContentComponent::VUMeters::paint(juce::Graphics& g)
{
    const juce::Colour segGreen(0xff3aff6a);
    const juce::Colour segOrange(0xffffaa00);
    const juce::Colour segRed(0xffff3333);
    auto segmentColour = [&](int index) -> juce::Colour {
        if (index <= 12) return segGreen;
        if (index <= 16) return segOrange;
        return segRed;
    };
    auto drawColumn = [&](int xOffset, float level) {
        int lit = juce::jlimit(0, numSegments, (int)(level * (float)numSegments));
        for (int i = 0; i < numSegments; ++i)
        {
            int y = (numSegments - 1 - i) * segmentH;
            bool on = i < lit;
            g.setColour(on ? segmentColour(i) : juce::Colour(0xff252528));
            g.fillRect(xOffset, y, segmentW, segmentH);
        }
    };
    drawColumn(0, levelL_);
    drawColumn(segmentW + segmentGap, levelR_);
}

//==============================================================================
void NotchWindow::ContentComponent::FrequencyResponseCanvas::setCenterFrequency(float hz)
{
    if (centerFreqHz_ != hz) { centerFreqHz_ = hz; repaint(); }
}

void NotchWindow::ContentComponent::FrequencyResponseCanvas::setQ(float q)
{
    if (q_ != q) { q_ = q; repaint(); }
}

void NotchWindow::ContentComponent::FrequencyResponseCanvas::singleNotchComplexHAt(float freqHz, float notchCenterHz, float& outRe, float& outIm, float useSampleRate) const
{
    float fs = (useSampleRate > 0) ? useSampleRate : sampleRate_;
    if (fs <= 0 || notchCenterHz <= 0) { outRe = 1.0f; outIm = 0.0f; return; }
    if (freqHz < 0) freqHz = 0.0f;
    const float w0 = 2.0f * (float)juce::MathConstants<double>::pi * notchCenterHz / fs;
    const float alpha = std::sin(w0) / (2.0f * q_);
    float b0 = 1.0f, b1 = -2.0f * std::cos(w0), b2 = 1.0f;
    float a0 = 1.0f + alpha, a1 = -2.0f * std::cos(w0), a2 = 1.0f - alpha;
    b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    const float omega = 2.0f * (float)juce::MathConstants<double>::pi * freqHz / fs;
    const float cos1 = std::cos(omega), cos2 = std::cos(2.0f * omega);
    const float sin1 = std::sin(omega), sin2 = std::sin(2.0f * omega);
    const float numR = b0 + b1 * cos1 + b2 * cos2;
    const float numI = -b1 * sin1 - b2 * sin2;
    const float denR = 1.0f + a1 * cos1 + a2 * cos2;
    const float denI = -a1 * sin1 - a2 * sin2;
    const float denMag2 = denR * denR + denI * denI;
    if (denMag2 <= 1.0e-10f) { outRe = 1.0f; outIm = 0.0f; return; }
    outRe = (numR * denR + numI * denI) / denMag2;
    outIm = (numI * denR - numR * denI) / denMag2;
}

float NotchWindow::ContentComponent::FrequencyResponseCanvas::singleNotchMagnitudeAt(float freqHz, float notchCenterHz, float useSampleRate) const
{
    float Hre, Him;
    singleNotchComplexHAt(freqHz, notchCenterHz, Hre, Him, useSampleRate);
    return std::sqrt(Hre * Hre + Him * Him);
}

float NotchWindow::ContentComponent::FrequencyResponseCanvas::notchMagnitudeAt(float freqHz, float useSampleRate, int maxHarmonic) const
{
    float fs = (useSampleRate > 0) ? useSampleRate : sampleRate_;
    const int hEnd = (maxHarmonic > 0) ? juce::jmin(harmonics_, maxHarmonic) : harmonics_;
    float totalDb;
    if (magnitudeOnlyResponse_)
    {
        float magProduct = 1.0f;
        for (int h = 1; h <= hEnd; ++h)
        {
            float notchFreq = centerFreqHz_ * (float)h;
            magProduct *= singleNotchMagnitudeAt(freqHz, notchFreq, fs);
        }
        totalDb = (magProduct <= 1.0e-6f) ? -60.0f : (20.0f * std::log10(magProduct));
    }
    else
    {
        float totalRe = 1.0f, totalIm = 0.0f;
        for (int h = 1; h <= hEnd; ++h)
        {
            float notchFreq = centerFreqHz_ * (float)h;
            float Hre, Him;
            singleNotchComplexHAt(freqHz, notchFreq, Hre, Him, fs);
            float newRe = totalRe * Hre - totalIm * Him;
            float newIm = totalRe * Him + totalIm * Hre;
            totalRe = newRe;
            totalIm = newIm;
        }
        float mag = std::sqrt(totalRe * totalRe + totalIm * totalIm);
        totalDb = (mag <= 1.0e-6f) ? -60.0f : (20.0f * std::log10(mag));
    }
    float depth = 1.0f + gainDb_ / 24.0f;
    depth = juce::jlimit(0.0f, 1.0f, depth);
    if (depth >= 1.0f) return totalDb;
    float notchedLinear = std::pow(10.0f, totalDb / 20.0f);
    float magLinear = (1.0f - depth) + depth * notchedLinear;
    if (magLinear <= 1.0e-6f) return -60.0f;
    return 20.0f * std::log10(magLinear);
}

void NotchWindow::ContentComponent::FrequencyResponseCanvas::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    juce::ColourGradient bgGrad(juce::Colour(0xff0e0e0e), 0.0f, 0.0f,
                                 juce::Colour(0xff080808), 0.0f, (float)bounds.getHeight(), false);
    g.setGradientFill(bgGrad);
    g.fillRect(bounds);

    const float freqMin = harmonicsView_ ? 0.0f : 1.0f;
    const float freqMax = harmonicsView_ ? 500.0f : 128.0f;
    // En vue 1-128 Hz : ne calculer la courbe qu'avec les harmoniques dont la fréquence est dans la plage (ex. 50+100 pour 50 Hz, 60+120 pour 60 Hz).
    const int plotMaxHarmonic = (!harmonicsView_ && centerFreqHz_ > 0)
        ? juce::jmax(1, (int)(freqMax / centerFreqHz_))
        : -1;
    // En vue Harmonics (0-500 Hz), utiliser un Fs virtuel >= 1000 Hz pour que la courbe soit correcte (au-dessus de Nyquist 128 Hz avec Fs=256 le calcul serait faux).
    const float plotSampleRate = (harmonicsView_ && freqMax > sampleRate_ * 0.5f)
        ? juce::jmax(sampleRate_, 2.0f * freqMax)
        : sampleRate_;
    const float dbMin = -60.0f, dbMax = 6.0f;
    const int leftMargin = 36;
    const int rightMargin = 12;
    const int topMargin = 10;
    const int bottomMargin = 24;
    const float plotX = (float)leftMargin;
    const float plotW = (float)(bounds.getWidth() - leftMargin - rightMargin);
    const float plotY = (float)topMargin;
    const float plotH = (float)(bounds.getHeight() - topMargin - bottomMargin);

    auto freqToX = [&](float f) {
        if (harmonicsView_)
        {
            float t = (freqMax > freqMin) ? (f - freqMin) / (freqMax - freqMin) : 0.0f;
            t = juce::jlimit(0.0f, 1.0f, t);
            return plotX + t * plotW;
        }
        if (f <= 0) return plotX;
        float logMin = std::log10(freqMin);
        float logMax = std::log10(freqMax);
        float t = (std::log10(f) - logMin) / (logMax - logMin);
        return plotX + t * plotW;
    };
    auto dbToY = [&](float db) {
        float t = (db - dbMin) / (dbMax - dbMin);
        t = juce::jlimit(0.0f, 1.0f, t);
        return plotY + (1.0f - t) * plotH;
    };

    const juce::Colour gridColour(0xff1e1e1e);
    const juce::Colour labelColour(0xff383838);
    g.setFont(juce::FontOptions(9.0f));

    if (harmonicsView_)
    {
        const int freqTicks[] = { 0, 100, 200, 300, 400, 500 };
        for (int f : freqTicks)
        {
            float x = freqToX((float)f);
            if (x >= plotX && x <= plotX + plotW)
            {
                g.setColour(gridColour);
                g.drawVerticalLine(juce::roundToInt(x), plotY, plotY + plotH);
                g.setColour(labelColour);
                g.drawText(juce::String(f) + " Hz", juce::roundToInt(x) - 22, bounds.getHeight() - bottomMargin + 2, 44, 14, juce::Justification::centred, true);
            }
        }
    }
    else
    {
        // Vue 1-128 Hz : grille avec 50, 60, 100, 120 pour repérer les notches secteur.
        const int freqTicks[] = { 1, 2, 5, 10, 20, 50, 60, 100, 120, 128 };
        for (int f : freqTicks)
        {
            float x = freqToX((float)f);
            if (x >= plotX && x <= plotX + plotW)
            {
                g.setColour(gridColour);
                g.drawVerticalLine(juce::roundToInt(x), plotY, plotY + plotH);
                g.setColour(labelColour);
                g.drawText(juce::String(f) + " Hz", juce::roundToInt(x) - 20, bounds.getHeight() - bottomMargin + 2, 40, 14, juce::Justification::centred, true);
            }
        }
    }
    for (int d = -60; d <= 6; d += 10)
    {
        float y = dbToY((float)d);
        g.setColour(gridColour);
        g.drawHorizontalLine(juce::roundToInt(y), plotX, plotX + plotW);
        g.setColour(labelColour);
        g.drawText(juce::String(d) + " dB", 2, juce::roundToInt(y) - 6, leftMargin - 6, 12, juce::Justification::centredRight, true);
    }

    const int nPoints = 512;
    auto sampleFreq = [&](float t) -> float {
        if (harmonicsView_)
            return freqMin + t * (freqMax - freqMin);
        float logMin = std::log10(freqMin);
        float logMax = std::log10(freqMax);
        return std::pow(10.0f, logMin + t * (logMax - logMin));
    };
    juce::Path curvePath;
    float prevX = 0, prevY = 0;
    bool first = true;
    for (int i = 0; i <= nPoints; ++i)
    {
        float t = (float)i / (float)nPoints;
        float freq = sampleFreq(t);
        float db = notchMagnitudeAt(freq, plotSampleRate, plotMaxHarmonic);
        db = juce::jlimit(dbMin, dbMax, db);
        float x = freqToX(freq);
        float y = dbToY(db);
        if (first) { curvePath.startNewSubPath(x, y); first = false; }
        else curvePath.lineTo(x, y);
        prevX = x; prevY = y;
    }
    curvePath.lineTo(prevX, plotY + plotH);
    curvePath.lineTo(plotX, plotY + plotH);
    curvePath.closeSubPath();

    juce::ColourGradient fillGrad(juce::Colour(0xffe8a020).withAlpha(0.06f), 0.0f, plotY,
                                   juce::Colour(0xffe8a020).withAlpha(0.0f), 0.0f, plotY + plotH, false);
    g.setGradientFill(fillGrad);
    g.fillPath(curvePath);

    juce::Path strokePath;
    first = true;
    for (int i = 0; i <= nPoints; ++i)
    {
        float t = (float)i / (float)nPoints;
        float freq = sampleFreq(t);
        float db = notchMagnitudeAt(freq, plotSampleRate, plotMaxHarmonic);
        db = juce::jlimit(dbMin, dbMax, db);
        float x = freqToX(freq);
        float y = dbToY(db);
        if (first) { strokePath.startNewSubPath(x, y); first = false; }
        else strokePath.lineTo(x, y);
    }

    const float glowBlur = 8.0f;
    const juce::Colour curveColour(0xffe8a020);
    for (int layer = 4; layer >= 1; --layer)
    {
        g.setColour(curveColour.withAlpha(0.12f / (float)layer));
        g.strokePath(strokePath, juce::PathStrokeType(1.8f + (float)layer * 2.0f));
    }
    g.setColour(curveColour);
    g.strokePath(strokePath, juce::PathStrokeType(1.8f));

    // En vue 1-128 Hz : n'afficher que les harmoniques dans la plage (ex. 50 et 100 pour 50 Hz, 60 et 120 pour 60 Hz).
    const float maxFreqDrawn = freqMax;
    for (int h = 1; h <= harmonics_; ++h)
    {
        float notchFreq = centerFreqHz_ * (float)h;
        if (notchFreq < freqMin || notchFreq > maxFreqDrawn)
            continue;
        float centerX = freqToX(notchFreq);
        if (centerX < plotX + 2.0f || centerX > plotX + plotW - 2.0f)
            continue;
        g.setColour(juce::Colour(0xffe8a020).withAlpha(0.6f));
        const float dashLen = 4.0f;
        for (float y = plotY; y < plotY + plotH; y += dashLen * 2.0f)
            g.drawLine(centerX, y, centerX, juce::jmin(y + dashLen, plotY + plotH), 1.0f);
        g.setFont(juce::FontOptions(9.0f));
        g.setColour(labelColour);
        juce::String freqLabel = (notchFreq >= 10.0f ? juce::String((int)notchFreq) : juce::String(notchFreq, 1)) + " Hz";
        int labelW = 48, labelH = 12;
        int labelX = juce::roundToInt(centerX) - labelW / 2;
        int labelY = (int)plotY - 2;
        labelX = juce::jlimit((int)plotX, (int)(plotX + plotW - labelW), labelX);
        g.drawText(freqLabel, labelX, labelY, labelW, labelH, juce::Justification::centred, true);
    }
}
