#include "TestWindow.h"
#include "ModernLookAndFeel.h"
#include "SignalProcessor.h"
#include <map>
#include <limits>
#include <cmath>
#include <algorithm>

// Forward declaration for colormap helper used in TopoplotView
static void jetColormap(float v01, uint8_t& r, uint8_t& g, uint8_t& b);

//==============================================================================
TestWindow::TestWindow(const juce::String& name, Recording* initialRecording)
    : DocumentWindow(name, juce::Colours::darkgrey, DocumentWindow::allButtons),
      content(name, initialRecording)
{
    setUsingNativeTitleBar(false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content, true);
    setResizable(true, true);
    setResizeLimits(400, 300, 2000, 1500);
    
    centreWithSize(800, 600);
    setVisible(true);
    toBack();
    setMinimised(false);
}

TestWindow::~TestWindow()
{
}

void TestWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void TestWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

//==============================================================================
TestWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : currentRecording(initialRecording)
{
    setOpaque(true);
    
    addAndMakeVisible(topoplotViewBefore);
    addAndMakeVisible(topoplotViewAfter);
    addAndMakeVisible(topoplotViewDelta);
    addAndMakeVisible(statusLabel);
    addAndMakeVisible(summaryText);
    addAndMakeVisible(rotaryKnob);
    addAndMakeVisible(rotaryKnobContainer);
    addAndMakeVisible(flStudioKnob);
    addAndMakeVisible(infoButton);
    
    statusLabel.setText("Ready", juce::dontSendNotification);
    statusLabel.setJustificationType(juce::Justification::centred);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    
    summaryText.setMultiLine(true);
    summaryText.setReadOnly(true);
    summaryText.setFont(juce::Font(12.0f));
    
    // Setup info button for FOOOF explanation
    infoButton.setButtonText("i");
    infoButton.setColour(juce::TextButton::buttonColourId, juce::Colour(0xFF3A3A3A));
    infoButton.setColour(juce::TextButton::textColourOffId, juce::Colour(0xFF888888));
    infoButton.setColour(juce::TextButton::textColourOnId, juce::Colour(0xFFCCCCCC));
    infoButton.setSize(20, 20);
    infoButton.onClick = [this]() {
        showFOOOFInfoDialog();
    };
    infoButton.setTooltip("Click for FOOOF information and credits");
    
    // Setup rotary knob (not connected to any value yet)
    rotaryKnob.setKnobSize(80);
    rotaryKnob.setMetallicColor(juce::Colour(0xFF5A5A5A));
    rotaryKnob.setRange(0.0, 1.0);
    rotaryKnob.setValue(0.5);
    rotaryKnob.setTooltip("3D Rotary Knob (not connected)");
    
    // Setup rotary knob container with arc (not connected to any value yet)
    RotaryKnobWithArc& knobWithArc = rotaryKnobContainer.getKnob();
    knobWithArc.setKnobSize(80);
    knobWithArc.setArcColor(juce::Colour(0xFF4DA3FF)); // Blue accent
    knobWithArc.setArcThickness(4.0f);
    knobWithArc.setRange(0.0, 1.0);
    knobWithArc.setValue(0.3);
    knobWithArc.setTooltip("Rotary Knob with Arc (not connected)");
    rotaryKnobContainer.setLabel("Parameter");
    
    // Setup FL Studio knob
    flStudioKnob.setLabel("FL Knob");
    flStudioKnob.setRange(0.0, 1.0);
    flStudioKnob.setValue(0.5);
    flStudioKnob.setDefaultValue(0.5);
    
    topoplotViewBefore.setParentComponent(this);
    topoplotViewAfter.setParentComponent(this);
    topoplotViewDelta.setParentComponent(this);
    
    if (currentRecording)
        setRecording(currentRecording);
    
    startTimer(40); // 25 FPS: smooth enough without wasting resources
}

TestWindow::ContentComponent::~ContentComponent()
{
    stopTimer();
}

void TestWindow::ContentComponent::setActiveBand(float lowHz, float highHz)
{
    topoplotViewBefore.setTopoMode(TopoplotView::TopoMode::BandPower);
    topoplotViewAfter.setTopoMode(TopoplotView::TopoMode::BandPower);
    topoplotViewDelta.setTopoMode(TopoplotView::TopoMode::BandPower);
    topoplotViewBefore.setBand(lowHz, highHz);
    topoplotViewAfter.setBand(lowHz, highHz);
    topoplotViewDelta.setBand(lowHz, highHz);
}

void TestWindow::ContentComponent::setShowDeltaHead(bool show)
{
    showDeltaHead_ = show;
    topoplotViewDelta.setVisible(showDeltaHead_);
    resized();
}

void TestWindow::ContentComponent::setShowContaminationLinesAfter(bool show)
{
    showContaminationLinesAfter_ = show;
    topoplotViewAfter.setShowContaminationLines(showContaminationLinesAfter_);
    repaint();
}

void TestWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(SignalProcessorColours::background());
}

void TestWindow::ContentComponent::resized()
{
    auto bounds = getLocalBounds();
    int summaryHeight = bounds.getHeight() / 3;
    int topoplotHeight = bounds.getHeight() - summaryHeight - 30;
    
    auto topoArea = juce::Rectangle<int>(0, 0, bounds.getWidth(), topoplotHeight);
    const int gap = 6;
    int numHeads = showDeltaHead_ ? 3 : 2;
    int headW = (topoArea.getWidth() - gap * (numHeads - 1)) / numHeads;
    auto a = topoArea;
    topoplotViewBefore.setBounds(a.removeFromLeft(headW));
    a.removeFromLeft(gap);
    topoplotViewAfter.setBounds(a.removeFromLeft(headW));
    if (showDeltaHead_)
    {
        a.removeFromLeft(gap);
        topoplotViewDelta.setBounds(a);
    }
    
    // Position rotary knobs in top-right corner (side by side)
    int knobSize = 80;
    int containerWidth = 80;
    int containerHeight = 100;
    int knobSpacing = 10;
    rotaryKnob.setBounds(bounds.getWidth() - knobSize - knobSpacing, knobSpacing, knobSize, knobSize);
    rotaryKnobContainer.setBounds(bounds.getWidth() - containerWidth - knobSpacing, knobSpacing, containerWidth, containerHeight);
    
    // Position FL Studio knob next to the other knobs
    int flKnobWidth = 80;
    int flKnobHeight = 100; // 80px knob + 20px label
    flStudioKnob.setBounds(bounds.getWidth() - flKnobWidth - containerWidth - knobSpacing * 2, 
                          knobSpacing, flKnobWidth, flKnobHeight);
    
    summaryText.setBounds(5, topoplotHeight + 5, bounds.getWidth() - 10, summaryHeight - 25);
    
    // Position info button in top-left corner of summary area
    int infoButtonSize = 20;
    infoButton.setBounds(5, topoplotHeight + 5, infoButtonSize, infoButtonSize);
    
    statusLabel.setBounds(5, bounds.getHeight() - 20, bounds.getWidth() - 10, 15);
}

void TestWindow::ContentComponent::timerCallback()
{
    if (currentRecording)
    {
        topoplotViewBefore.updateData();
        topoplotViewAfter.updateData();
        topoplotViewDelta.updateData();
        repaint();
    }
}

void TestWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    topoplotViewBefore.setRecording(newRecording);
    topoplotViewAfter.setRecording(newRecording);
    topoplotViewDelta.setRecording(newRecording);
    topoplotViewAfter.setShowContaminationLines(showContaminationLinesAfter_);
}

void TestWindow::ContentComponent::updateQualitySummary(const juce::String& summary)
{
    summaryText.setText(summary, juce::dontSendNotification);
}

void TestWindow::ContentComponent::updateStatus(const juce::String& status)
{
    statusLabel.setText(status, juce::dontSendNotification);
}

void TestWindow::ContentComponent::showFOOOFInfoDialog()
{
    juce::String infoText = 
        "FOOOF (Fitting Oscillations & One Over F)\n\n"
        "FOOOF is a method for parameterizing neural power spectra into periodic and aperiodic components. "
        "The aperiodic component (1/f slope) is used here as a proxy for signal quality and electrode impedance.\n\n"
        "The exponent value indicates the decay rate of the background noise:\n"
        "- Good channels: exponent between 0.7 and 2.5\n"
        "- Bad channels: exponent < 0.5 or > 3.0\n\n"
        "Credits:\n"
        "Developed by Dr. Bradley Voytek and colleagues\n"
        "Donoghue T, Haller M, Peterson EJ, et al. (2020). "
        "Parameterizing neural power spectra into periodic and aperiodic components. "
        "Nature Neuroscience, 23, 1655-1665.\n\n"
        "GitHub: https://github.com/fooof-tools/fooof\n"
        "Documentation: https://fooof-tools.github.io/fooof/";
    
    juce::AlertWindow::showMessageBoxAsync(
        juce::AlertWindow::InfoIcon,
        "About FOOOF",
        infoText);
}

void TestWindow::ContentComponent::updateFromFOOOFResults(const juce::String& jsonOutput, const std::vector<int>& electrodeToChannelMap)
{
    topoplotViewBefore.parseFOOOFResults(jsonOutput, this, electrodeToChannelMap);
    topoplotViewAfter.parseFOOOFResults(jsonOutput, this, electrodeToChannelMap);
    topoplotViewDelta.parseFOOOFResults(jsonOutput, this, electrodeToChannelMap);
}

void TestWindow::ContentComponent::updateProgress(float progress)
{
    analysisProgress = juce::jlimit(0.0f, 1.0f, progress);
    analysisInProgress = (progress > 0.0f && progress < 1.0f);
    repaint();
}

//==============================================================================
TestWindow::ContentComponent::TopoplotView::TopoplotView(DataSource src)
    : shouldContinueAnalysis(std::make_shared<std::atomic<bool>>(true))
{
    dataSource_ = src;
    setOpaque(false);
}

TestWindow::ContentComponent::TopoplotView::~TopoplotView()
{
    if (shouldContinueAnalysis)
        shouldContinueAnalysis->store(false);
    
    int timeout = 0;
    while (qualityAnalysisInProgress.load() && timeout < 100)
    {
        juce::Thread::sleep(10);
        timeout++;
    }
}

void TestWindow::ContentComponent::TopoplotView::paint(juce::Graphics& g)
{
    // Fond global du canvas topo
    g.fillAll(juce::Colour(0xff080808));

    auto bounds = getLocalBounds().toFloat();

    // Always draw the head outline, even without data (structural mode).
    const bool hasRecording = (recording != nullptr && !recording->channels.empty());

    if (hasRecording && electrodePositions.empty())
        calculateElectrodePositions();

    // Build IDW + interpolated image only when we have a recording and computed topo values.
    const bool canInterpolate = (hasRecording && !topoValuesSmoothed.empty());
    juce::Image topoImage;
    if (canInterpolate)
    {
        // Préparer les positions normalisées et flags d'inclusion pour le moteur topo.
        std::vector<std::pair<float, float>> positions;
        std::vector<bool> includeFlags;
        positions.reserve(electrodePositions.size());
        includeFlags.reserve(electrodePositions.size());
        for (const auto& ep : electrodePositions)
        {
            positions.emplace_back(ep.x, ep.y);
            includeFlags.push_back(ep.includeInTopo);
        }

        topoEngine.setElectrodes(positions, includeFlags);
        topoEngine.setValues(topoValuesSmoothed);
        const bool isDelta = (topoMode == TopoMode::BandPower && dataSource_ == DataSource::Delta);
        topoEngine.setMode(isDelta);
        topoEngine.ensureIdwReady();
        if (!topoEngine.render(topoImage))
            topoImage = juce::Image();
    }
    
    // Dessiner le fond (cercle représentant la tête)
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;
    
    // Cercle de la tête (fond)
    g.setColour(SignalProcessorColours::panels().darker(0.2f));
    g.fillEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2);

    // Continuous scalp map (low-res image scaled up)
    if (canInterpolate && topoImage.isValid())
    {
        g.setOpacity(1.0f);
        g.drawImageWithin(topoImage,
                          (int)std::round(centerX - radius),
                          (int)std::round(centerY - radius),
                          (int)std::round(radius * 2.0f),
                          (int)std::round(radius * 2.0f),
                          juce::RectanglePlacement::stretchToFit);
    }
    
    // Dessiner le contour de la tête avec nez et oreilles
    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2, 1.0f);
    
    // Dessiner le nez (petit triangle en haut)
    juce::Path nose;
    float noseX = centerX;
    float noseY = centerY - radius;
    float noseSize = radius * 0.12f;
    nose.startNewSubPath(noseX, noseY);
    nose.lineTo(noseX - noseSize * 0.5f, noseY - noseSize);
    nose.lineTo(noseX + noseSize * 0.5f, noseY - noseSize);
    nose.closeSubPath();
    g.setColour(juce::Colour(0xff2a2a2a));
    g.strokePath(nose, juce::PathStrokeType(1.0f));
    
    // Dessiner les oreilles (cercles sur les côtés)
    float earRadius = radius * 0.18f;
    float earY = centerY;
    
    // Oreille gauche
    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawEllipse(centerX - radius - earRadius * 0.5f, earY - earRadius, earRadius * 2, earRadius * 2, 1.0f);
    
    // Oreille droite
    g.drawEllipse(centerX + radius - earRadius * 1.5f, earY - earRadius, earRadius * 2, earRadius * 2, 1.0f);
    
    // In structural mode (no file), just show the empty head.
    if (!hasRecording)
    {
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.setFont(juce::FontOptions(12.0f, juce::Font::plain));
        g.drawText("No file loaded", bounds, juce::Justification::centred);
        return;
    }

    if (electrodePositions.empty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.35f));
        g.setFont(juce::FontOptions(12.0f, juce::Font::plain));
        g.drawText("No electrodes detected", bounds, juce::Justification::centred);
        return;
    }

    // Get quality data if available
    std::vector<QualityData> localQualityData;
    bool localQualityDataAvailable = false;
    std::vector<float> localTopo;
    {
        juce::ScopedLock lock(dataLock);
        localQualityDataAvailable = qualityDataAvailable;
        if (localQualityDataAvailable)
            localQualityData = qualityData;
        localTopo = topoValuesSmoothed;
    }

    float topoMin = 0.0f, topoMax = 0.0f;
    bool topoHas = (canInterpolate && !localTopo.empty() && localTopo.size() == electrodePositions.size());
    if (topoHas)
    {
        topoMin = std::numeric_limits<float>::infinity();
        topoMax = -std::numeric_limits<float>::infinity();
        for (size_t i = 0; i < electrodePositions.size(); ++i)
        {
            if (!electrodePositions[i].includeInTopo)
                continue; // exclude non-EEG from scale
            const float v = localTopo[i];
            topoMin = std::min(topoMin, v);
            topoMax = std::max(topoMax, v);
        }
        if (!std::isfinite(topoMin) || !std::isfinite(topoMax))
            topoHas = false;

        // Normalisation par frame : Before / After indépendants, Delta centré sur 0.
        if (topoHas)
        {
            if (topoMode == TopoMode::BandPower && dataSource_ == DataSource::Delta)
            {
                const float maxAbs = std::max(std::abs(topoMin), std::abs(topoMax));
                if (maxAbs < 1.0e-6f)
                {
                    topoHas = false;
                }
                else
                {
                    topoMin = -maxAbs;
                    topoMax = maxAbs;
                }
            }
            else if (std::abs(topoMax - topoMin) < 1.0e-6f)
            {
                topoHas = false;
            }
        }
    }
    
    // Dessiner les électrodes
    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        float x = centerX + (electrodePositions[i].x - 0.5f) * radius * 2;
        float y = centerY + (electrodePositions[i].y - 0.5f) * radius * 2;
        
        const float electrodeRadius = 3.5f;

        // Si le canal n'a pas de position topographique ou pas de topo, dessiner un cercle vide gris.
        const int chIdx = electrodePositions[i].channelIndex;
        const bool hasTopo = topoHas && electrodePositions[i].includeInTopo && i < localTopo.size();
        bool isExcluded = false;
        if (recording && chIdx >= 0 && chIdx < (int)recording->channels.size())
            isExcluded = recording->channels[(size_t)chIdx].excluded;

        if (!hasTopo || isExcluded)
        {
            g.setColour(juce::Colour(0xff333333));
            g.drawEllipse(x - electrodeRadius, y - electrodeRadius,
                          electrodeRadius * 2.0f, electrodeRadius * 2.0f, 1.0f);
            continue;
        }

        // Couleur = colormap appliqué à v_norm[i]
        const float v01 = (localTopo[i] - topoMin) / (topoMax - topoMin + 1.0e-6f);
        uint8_t rr, gg, bb;
        jetColormap(v01, rr, gg, bb);
        juce::Colour c(rr, gg, bb);

        g.setColour(c);
        g.fillEllipse(x - electrodeRadius, y - electrodeRadius,
                      electrodeRadius * 2.0f, electrodeRadius * 2.0f);
    }

    // Étape 8 — Dessin du point de référence (topo APRÈS uniquement)
    if (dataSource_ == DataSource::After && recording != nullptr)
    {
        // Déterminer le mode RE-REF courant à partir des outils appliqués.
        enum class RefMode { CAR, M1, M2, LINK, REST };
        RefMode refMode = RefMode::CAR;

        int refChannelIdx = -1;
        for (const auto& t : recording->appliedTools)
        {
            if (!t.name.equalsIgnoreCase("RE-REF") &&
                !t.name.equalsIgnoreCase("REREF") &&
                !t.name.equalsIgnoreCase("RE-REFERENCE") &&
                !t.name.equalsIgnoreCase("RE-REF."))
                continue;

            if (t.order == 0)
                break;

            const int v = (int)std::llround(t.value);
            if (v == -2)
            {
                refMode = RefMode::LINK;
            }
            else if (v == -3)
            {
                refMode = RefMode::REST;
            }
            else if (v >= 0 && v < (int)recording->channels.size())
            {
                refChannelIdx = v;
                // Tenter de distinguer M1/M2 via originalName
                const auto& ch = recording->channels[(size_t)v];
                const juce::String on = ch.originalName.toUpperCase().trim();
                if (on == "M2")
                    refMode = RefMode::M2;
                else
                    refMode = RefMode::M1;
            }
            else
            {
                refMode = RefMode::CAR;
            }
            break;
        }

        const juce::Colour refCol = juce::Colour(0xffff8c00);

        auto findElectrodeByOriginalName = [&](const juce::String& targetUpper) -> int
        {
            for (size_t i = 0; i < electrodePositions.size(); ++i)
            {
                int chIdx = electrodePositions[i].channelIndex;
                if (chIdx < 0 || chIdx >= (int)recording->channels.size())
                    continue;
                const juce::String on = recording->channels[(size_t)chIdx].originalName.toUpperCase().trim();
                if (on == targetUpper)
                    return (int)i;
            }
            return -1;
        };

        auto electrodeToPixel = [&](int ei, float& x, float& y)
        {
            x = centerX + (electrodePositions[(size_t)ei].x - 0.5f) * radius * 2.0f;
            y = centerY + (electrodePositions[(size_t)ei].y - 0.5f) * radius * 2.0f;
        };

        // Cas CAR / REST : couronne de 16 points
        const bool refAnchored = (refMode == RefMode::M1 || refMode == RefMode::M2 || refMode == RefMode::LINK);

        if (refMode == RefMode::CAR || refMode == RefMode::REST)
        {
            const float ringR = radius * 0.88f;
            const int nPts = 16;
            const float dotR = 2.5f;
            g.setColour(refCol);
            for (int k = 0; k < nPts; ++k)
            {
                const float theta = juce::MathConstants<float>::twoPi * (float)k / (float)nPts;
                const float x = centerX + std::cos(theta) * ringR;
                const float y = centerY + std::sin(theta) * ringR;
                g.fillEllipse(x - dotR, y - dotR, dotR * 2.0f, dotR * 2.0f);
            }
        }
        else
        {
            // Cas point ancré : M1 / M2 / LINK (ou autre canal ponctuel)
            float refX = centerX;
            float refY = centerY;
            bool havePos = false;

            if (refMode == RefMode::LINK)
            {
                const int eiM1 = findElectrodeByOriginalName("M1");
                const int eiM2 = findElectrodeByOriginalName("M2");
                if (eiM1 >= 0 && eiM2 >= 0)
                {
                    float x1, y1, x2, y2;
                    electrodeToPixel(eiM1, x1, y1);
                    electrodeToPixel(eiM2, x2, y2);
                    refX = 0.5f * (x1 + x2);
                    refY = 0.5f * (y1 + y2);
                    havePos = true;
                }
            }
            else if (refChannelIdx >= 0)
            {
                // Chercher l'électrode correspondant au canal refChannelIdx
                for (size_t ei = 0; ei < electrodePositions.size(); ++ei)
                {
                    if (electrodePositions[ei].channelIndex == refChannelIdx)
                    {
                        electrodeToPixel((int)ei, refX, refY);
                        havePos = true;
                        break;
                    }
                }
            }

            if (havePos)
            {
                // Halo radial gradient sur 20px
                const float haloR = 20.0f;
                juce::ColourGradient haloGrad(refCol.withAlpha(0.4f), refX, refY,
                                              refCol.withAlpha(0.0f), refX + haloR, refY, true);
                g.setGradientFill(haloGrad);
                g.fillEllipse(refX - haloR, refY - haloR, haloR * 2.0f, haloR * 2.0f);

                // Cercle plein rayon 6px
                const float r6 = 6.0f;
                g.setColour(refCol);
                g.fillEllipse(refX - r6, refY - r6, r6 * 2.0f, r6 * 2.0f);

                // Label 7px Courier New bold au‑dessus
                juce::String label = "REF";
                if (refMode == RefMode::M1)      label = "M1";
                else if (refMode == RefMode::M2) label = "M2";
                else if (refMode == RefMode::LINK) label = "LINK";

                g.setFont(juce::Font("Courier New", 7.0f, juce::Font::bold));
                g.setColour(refCol);
                juce::Rectangle<int> labelBounds((int)(refX - 24.0f), (int)(refY - 18.0f),
                                                 48, 10);
                g.drawText(label, labelBounds, juce::Justification::centred, false);

                // Étape 9 — Lignes de contamination : de chaque canal actif vers le point de référence
                if (showContaminationLines_ && refAnchored)
                {
                    juce::Path lines;
                    for (size_t ei = 0; ei < electrodePositions.size(); ++ei)
                    {
                        const int chIdx = electrodePositions[ei].channelIndex;
                        if (chIdx < 0 || chIdx >= (int)recording->channels.size())
                            continue;
                        const auto& ch = recording->channels[(size_t)chIdx];
                        if (ch.excluded || !ch.hasPosition)
                            continue;

                        float ex = centerX + (electrodePositions[ei].x - 0.5f) * radius * 2.0f;
                        float ey = centerY + (electrodePositions[ei].y - 0.5f) * radius * 2.0f;

                        lines.startNewSubPath(ex, ey);
                        lines.lineTo(refX, refY);
                    }

                    juce::PathStrokeType stroke(1.0f);
                    const float dash[] = { 2.0f, 4.0f };
                    stroke.createDashedStroke(lines, lines, dash, 2);
                    g.setColour(refCol.withAlpha(0.05f)); // opacity 5 %
                    g.strokePath(lines, stroke);
                }
            }
        }
    }

    // Colorbar (right side): couleur -> valeur pour le frame courant
    if (topoHas)
    {
        const int barW = 4;
        const int barH = (int)std::round(bounds.getHeight() - 28.0f);
        const int barX = bounds.getRight() - barW - 8;
        const int barY = (int)std::round(bounds.getY() + 14.0f);

        // Gradient complet du colormap, max en haut -> min en bas
        for (int y = 0; y < barH; ++y)
        {
            const float v01 = 1.0f - (float)y / (float)std::max(1, barH - 1);
            uint8_t rr, gg, bb;
            jetColormap(v01, rr, gg, bb);
            g.setColour(juce::Colour(rr, gg, bb));
            g.fillRect(barX, barY + y, barW, 1);
        }

        // Contour #1e1e1e 0.5px
        g.setColour(juce::Colour(0xff1e1e1e));
        g.drawRect((float)barX, (float)barY, (float)barW, (float)barH, 0.5f);

        // Labels min/max + unit (inchangés)
        auto unit = juce::String();
        if (topoMode == TopoMode::RMS) unit = " dB";
        else if (topoMode == TopoMode::BandPower) unit = " dB";
        else if (topoMode == TopoMode::ZScore) unit = " σ";

        g.setFont(10.0f);
        g.setColour(juce::Colours::white.withAlpha(0.85f));
        g.drawText(juce::String(topoMax, 1) + unit, barX + barW + 6, barY - 4, 60, 14, juce::Justification::centredLeft);
        g.drawText(juce::String(topoMin, 1) + unit, barX + barW + 6, barY + barH - 10, 60, 14, juce::Justification::centredLeft);
    }
}

// Forward declaration for colormap helper used above
static void jetColormap(float v01, uint8_t& r, uint8_t& g, uint8_t& b);

void TestWindow::ContentComponent::TopoplotView::resized()
{
    // Rebuild weight matrix if needed (size/montage dependent)
    idwValid = false;
}

static inline uint8_t clamp8(int v) { return (uint8_t)juce::jlimit(0, 255, v); }

static void jetColormap(float v01, uint8_t& r, uint8_t& g, uint8_t& b)
{
    v01 = juce::jlimit(0.0f, 1.0f, v01);
    // Simple "jet"-like: blue -> cyan -> green -> yellow -> red
    auto lerp = [](float a, float b, float t) { return a + (b - a) * t; };
    float rr = 0, gg = 0, bb = 0;
    if (v01 < 0.25f) {
        float t = v01 / 0.25f;
        rr = 0.0f; gg = lerp(0.0f, 1.0f, t); bb = 1.0f;
    } else if (v01 < 0.50f) {
        float t = (v01 - 0.25f) / 0.25f;
        rr = 0.0f; gg = 1.0f; bb = lerp(1.0f, 0.0f, t);
    } else if (v01 < 0.75f) {
        float t = (v01 - 0.50f) / 0.25f;
        rr = lerp(0.0f, 1.0f, t); gg = 1.0f; bb = 0.0f;
    } else {
        float t = (v01 - 0.75f) / 0.25f;
        rr = 1.0f; gg = lerp(1.0f, 0.0f, t); bb = 0.0f;
    }
    r = clamp8((int)std::round(rr * 255.0f));
    g = clamp8((int)std::round(gg * 255.0f));
    b = clamp8((int)std::round(bb * 255.0f));
}

void TestWindow::ContentComponent::TopoplotView::buildIdwWeightMatrix()
{
    // Use only localized EEG electrodes for IDW interpolation
    idwElectrodeToAll.clear();
    idwElectrodeToAll.reserve(electrodePositions.size());
    for (int i = 0; i < (int)electrodePositions.size(); ++i)
        if (electrodePositions[(size_t)i].includeInTopo)
            idwElectrodeToAll.push_back(i);

    const int nEl = (int)idwElectrodeToAll.size();
    if (nEl <= 0)
        return;

    if (idwValid && idwNumElectrodes == nEl && !idwWeights.empty() && !headMask.empty())
        return;

    idwNumElectrodes = nEl;
    idwValid = false;

    const int W = topoGridW;
    const int H = topoGridH;
    const int nPx = W * H;
    idwWeights.assign((size_t)nPx * (size_t)nEl, 0.0f);
    headMask.assign((size_t)nPx, 0);

    // Ellipse head mask in topo grid coordinates (matches user spec)
    const float cx = W * 0.5f;
    const float cy = H * 0.51f;
    const float rx = W * 0.42f;
    const float ry = H * 0.44f;

    // Precompute electrode pixel positions on topo grid
    std::vector<float> ex((size_t)nEl), ey((size_t)nEl);
    for (int e = 0; e < nEl; ++e)
    {
        const int allIdx = idwElectrodeToAll[(size_t)e];
        ex[(size_t)e] = electrodePositions[(size_t)allIdx].x * (float)W;
        ey[(size_t)e] = electrodePositions[(size_t)allIdx].y * (float)H;
    }

    // IDW power p=2 => weight = 1/(d^2 + 0.5) (décrit par la spec utilisateur)
    for (int py = 0; py < H; ++py)
    {
        for (int px = 0; px < W; ++px)
        {
            const float nx = ((float)px - cx) / rx;
            const float ny = ((float)py - cy) / ry;
            const int pxIdx = py * W + px;
            if (nx * nx + ny * ny > 1.0f)
                continue;
            headMask[(size_t)pxIdx] = 1;

            float sumW = 0.0f;
            float* row = idwWeights.data() + (size_t)pxIdx * (size_t)nEl;
            for (int e = 0; e < nEl; ++e)
            {
                const float dx = (float)px - ex[(size_t)e];
                const float dy = (float)py - ey[(size_t)e];
                const float d2 = dx * dx + dy * dy;
                const float w = 1.0f / (d2 + 0.5f);
                row[(size_t)e] = w;
                sumW += w;
            }
            const float inv = (sumW > 0.0f) ? (1.0f / sumW) : 0.0f;
            for (int e = 0; e < nEl; ++e)
                row[(size_t)e] *= inv;
        }
    }

    topoImage = juce::Image(juce::Image::ARGB, W, H, true);
    idwValid = true;
}

void TestWindow::ContentComponent::TopoplotView::renderTopoImage()
{
    if (!idwValid || topoValuesSmoothed.empty() || (int)electrodePositions.size() <= 0 || idwNumElectrodes <= 0)
        return;

    const int W = topoGridW;
    const int H = topoGridH;
    const int nPx = W * H;
    const int nEl = idwNumElectrodes;

    // Cas spécial topo DELTA (BandPower + DataSource::Delta) : palette divergente bleu/rouge centrée sur 0.
    if (topoMode == TopoMode::BandPower && dataSource_ == DataSource::Delta)
    {
        float vMin = std::numeric_limits<float>::infinity();
        float vMax = -std::numeric_limits<float>::infinity();
        for (int e = 0; e < nEl; ++e)
        {
            const int allIdx = idwElectrodeToAll[(size_t)e];
            const float v = topoValuesSmoothed[(size_t)allIdx]; // delta[i] = P_after - P_before
            vMin = std::min(vMin, v);
            vMax = std::max(vMax, v);
        }

        if (!std::isfinite(vMin) || !std::isfinite(vMax))
            return;

        const float deltaMax = std::max(std::abs(vMin), std::abs(vMax));
        if (deltaMax < 1.0e-6f)
            return;

        const float neutralThresh = 0.05f * deltaMax;

        // Préparer un tableau des delta[i] pour les électrodes IDW.
        std::vector<float> deltas((size_t)nEl, 0.0f);
        for (int e = 0; e < nEl; ++e)
        {
            const int allIdx = idwElectrodeToAll[(size_t)e];
            deltas[(size_t)e] = topoValuesSmoothed[(size_t)allIdx];
        }

        juce::Image::BitmapData bd(topoImage, juce::Image::BitmapData::writeOnly);
        for (int py = 0; py < H; ++py)
        {
            auto* line = bd.getLinePointer(py);
            for (int px = 0; px < W; ++px)
            {
                const int idx = py * W + px;
                if (!headMask[(size_t)idx])
                {
                    // transparent
                    line[px * 4 + 0] = 0;
                    line[px * 4 + 1] = 0;
                    line[px * 4 + 2] = 0;
                    line[px * 4 + 3] = 0;
                    continue;
                }

                const float* row = idwWeights.data() + (size_t)idx * (size_t)nEl;
                float d = 0.0f;
                for (int e = 0; e < nEl; ++e)
                    d += row[(size_t)e] * deltas[(size_t)e]; // interpolation IDW des delta[i]

                const float mag = std::abs(d);

                // Zone neutre autour de zéro
                if (mag < neutralThresh)
                {
                    line[px * 4 + 0] = 0x11;
                    line[px * 4 + 1] = 0x11;
                    line[px * 4 + 2] = 0x11;
                    line[px * 4 + 3] = 200;
                    continue;
                }

                const float denom = deltaMax - neutralThresh + 1.0e-6f;
                float t = (mag - neutralThresh) / denom;
                t = juce::jlimit(0.0f, 1.0f, t);

                int r = 0, g = 0, b = 0;
                if (d < 0.0f)
                {
                    // Négatif : bleu (0,0,220) -> (0,80,220)
                    const float gVal = 0.0f + (80.0f - 0.0f) * t;
                    r = 0;
                    g = (int)std::round(gVal);
                    b = 220;
                }
                else
                {
                    // Positif : rouge (220,30,30) -> (255,80,80)
                    const float rVal = 220.0f + (255.0f - 220.0f) * t;
                    const float gVal = 30.0f  + (80.0f  - 30.0f)  * t;
                    r = (int)std::round(rVal);
                    g = (int)std::round(gVal);
                    b = 30;
                }

                // BGRA
                line[px * 4 + 0] = (uint8_t)b;
                line[px * 4 + 1] = (uint8_t)g;
                line[px * 4 + 2] = (uint8_t)r;
                line[px * 4 + 3] = 200;
            }
        }
        return;
    }

    // Cas général (Before / After / ZScore / RMS) : normalisation [0,1] + colormap jet.
    float vMin = std::numeric_limits<float>::infinity();
    float vMax = -std::numeric_limits<float>::infinity();
    for (int e = 0; e < nEl; ++e)
    {
        const int allIdx = idwElectrodeToAll[(size_t)e];
        const float v = topoValuesSmoothed[(size_t)allIdx];
        vMin = std::min(vMin, v);
        vMax = std::max(vMax, v);
    }

    if (!std::isfinite(vMin) || !std::isfinite(vMax) || std::abs(vMax - vMin) < 1.0e-6f)
        return;

    const float denom = (vMax - vMin + 1.0e-6f);

    std::vector<float> normVals((size_t)nEl, 0.0f);
    for (int e = 0; e < nEl; ++e)
    {
        const int allIdx = idwElectrodeToAll[(size_t)e];
        normVals[(size_t)e] = (topoValuesSmoothed[(size_t)allIdx] - vMin) / denom;
    }

    juce::Image::BitmapData bd(topoImage, juce::Image::BitmapData::writeOnly);
    for (int py = 0; py < H; ++py)
    {
        auto* line = bd.getLinePointer(py);
        for (int px = 0; px < W; ++px)
        {
            const int idx = py * W + px;
            if (!headMask[(size_t)idx])
            {
                // transparent
                line[px * 4 + 0] = 0;
                line[px * 4 + 1] = 0;
                line[px * 4 + 2] = 0;
                line[px * 4 + 3] = 0;
                continue;
            }

            const float* row = idwWeights.data() + (size_t)idx * (size_t)nEl;
            float v = 0.0f;
            for (int e = 0; e < nEl; ++e)
                v += row[(size_t)e] * normVals[(size_t)e];

            uint8_t r, g, b;
            jetColormap(v, r, g, b);
            // JUCE ARGB byte order in BitmapData is platform dependent; use setPixelColour? too slow.
            // In JUCE's BitmapData for ARGB on macOS, bytes are BGRA.
            line[px * 4 + 0] = b;
            line[px * 4 + 1] = g;
            line[px * 4 + 2] = r;
            line[px * 4 + 3] = 200; // alpha défini par la spec utilisateur
        }
    }
}

void TestWindow::ContentComponent::TopoplotView::mouseMove(const juce::MouseEvent& e)
{
    auto bounds = getLocalBounds().toFloat();
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;
    
    float mouseX = (float)e.x;
    float mouseY = (float)e.y;
    
    // Check if mouse is over any electrode
    int closestElectrode = -1;
    float minDistance = 20.0f; // Maximum distance to consider hover (in pixels)
    
    juce::ScopedLock lock(dataLock);
    
    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        float x = centerX + (electrodePositions[i].x - 0.5f) * radius * 2;
        float y = centerY + (electrodePositions[i].y - 0.5f) * radius * 2;
        
        float distance = std::sqrt((mouseX - x) * (mouseX - x) + (mouseY - y) * (mouseY - y));
        
        if (distance < minDistance)
        {
            minDistance = distance;
            closestElectrode = (int)i;
        }
    }
    
    if (closestElectrode != hoveredElectrodeIndex)
    {
        hoveredElectrodeIndex = closestElectrode;
        
        if (hoveredElectrodeIndex >= 0 && hoveredElectrodeIndex < (int)electrodePositions.size())
        {
            // Build tooltip text
            const auto& electrode = electrodePositions[hoveredElectrodeIndex];
            tooltipText = electrode.name;
            
            // Add FOOOF data if available
            if (qualityDataAvailable && hoveredElectrodeIndex < (int)qualityData.size())
            {
                const auto& qd = qualityData[hoveredElectrodeIndex];
                tooltipText += "\nExponent: " + juce::String(qd.exponent, 3);
                
                // Add R² if available
                if (recording && recording->fooofResults.available)
                {
                    int channelIndex = electrode.channelIndex;
                    const auto& rSquared = recording->fooofResults.rSquared;
                    if (channelIndex >= 0 && channelIndex < (int)rSquared.size() && rSquared[channelIndex] >= 0.0f)
                    {
                        tooltipText += "\nR²: " + juce::String(rSquared[channelIndex], 3);
                        
                        // Add quality indicator
                        if (rSquared[channelIndex] > 0.95f)
                            tooltipText += " (Excellent)";
                        else if (rSquared[channelIndex] > 0.90f)
                            tooltipText += " (Good)";
                        else
                            tooltipText += " (Poor)";
                    }
                }
                
                // Add quality status
                tooltipText += "\nStatus: " + juce::String(qd.isGood ? "GOOD" : "BAD");
            }

            // Add topo scalar if available
            if (!topoValuesSmoothed.empty() && hoveredElectrodeIndex < (int)topoValuesSmoothed.size())
            {
                tooltipText += "\nTopo: " + juce::String(topoValuesSmoothed[(size_t)hoveredElectrodeIndex], 2);
            }
            
            // Set tooltip position (slightly offset from electrode)
            float x = centerX + (electrode.x - 0.5f) * radius * 2;
            float y = centerY + (electrode.y - 0.5f) * radius * 2;
            tooltipPosition = juce::Point<float>(x + 15, y - 15);
        }
        else
        {
            tooltipText = "";
        }
        
        repaint();
    }
}

void TestWindow::ContentComponent::TopoplotView::mouseExit(const juce::MouseEvent&)
{
    hoveredElectrodeIndex = -1;
    tooltipText = "";
    repaint();
}

void TestWindow::ContentComponent::TopoplotView::mouseDown(const juce::MouseEvent& e)
{
    if (recording == nullptr || electrodePositions.empty())
        return;

    auto bounds = getLocalBounds().toFloat();
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;

    const float mx = (float)e.x;
    const float my = (float)e.y;

    int closestElectrode = -1;
    float minDistance = 14.0f;

    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        float x = centerX + (electrodePositions[i].x - 0.5f) * radius * 2;
        float y = centerY + (electrodePositions[i].y - 0.5f) * radius * 2;
        float d = std::sqrt((mx - x) * (mx - x) + (my - y) * (my - y));
        if (d < minDistance)
        {
            minDistance = d;
            closestElectrode = (int)i;
        }
    }

    if (closestElectrode >= 0 && parentComponent && parentComponent->onElectrodeClicked)
    {
        parentComponent->onElectrodeClicked(electrodePositions[(size_t)closestElectrode].channelIndex);
    }
}

void TestWindow::ContentComponent::TopoplotView::setRecording(Recording* rec)
{
    recording = rec;
    electrodePositions.clear();
    topoValuesSmoothed.clear();
    baselineMean.clear();
    baselineStd.clear();
    baselineValid = false;
    idwValid = false;
    
    {
        juce::ScopedLock lock(dataLock);
        qualityData.clear();
        qualityDataAvailable = false;
        qualityAnalysisInProgress.store(false);
    }
    
    if (recording)
    {
        calculateElectrodePositions();
        
        // Always try to load FOOOF results (will show message if not available)
        loadFOOOFResultsFromRecording();
    }
    
    repaint();
}

void TestWindow::ContentComponent::TopoplotView::updateData()
{
    if (recording)
    {
        updateTopoValues();
        repaint();
    }
}

void TestWindow::ContentComponent::TopoplotView::setParentComponent(ContentComponent* parent)
{
    parentComponent = parent;
}

void TestWindow::ContentComponent::TopoplotView::setTopoMode(TopoMode m)
{
    if (topoMode == m)
        return;
    topoMode = m;
    baselineValid = false;
}

void TestWindow::ContentComponent::TopoplotView::setBand(float lowHz, float highHz)
{
    lowHz = std::max(0.0f, lowHz);
    highHz = std::max(lowHz, highHz);
    if (std::abs(bandLowHz - lowHz) < 1.0e-6f && std::abs(bandHighHz - highHz) < 1.0e-6f)
        return;
    bandLowHz = lowHz;
    bandHighHz = highHz;
    baselineValid = false;
}

static float computeBandPowerDb(const float* data, int nSamples, double sampleRate, float bandLow, float bandHigh)
{
    if (data == nullptr || nSamples <= 0 || sampleRate <= 0.0)
        return 0.0f;

    // Fenêtre glissante de longueur nSamples (déjà découpée autour de la position courante par l'appelant),
    // fenêtrée en Hanning à l'intérieur de calculateFFTComplex.
    std::vector<float> windowSamples;
    windowSamples.assign(data, data + nSamples);

    auto spec = SignalProcessor::calculateFFTComplex(windowSamples, nSamples);
    if (spec.empty())
        return 0.0f;

    const int n = (int)spec.size() * 2; // FFT taille nSamples => spec.size() = nSamples/2

    double powerSum = 0.0;
    for (int bin = 0; bin < (int)spec.size(); ++bin)
    {
        const float f = (float)bin * (float)sampleRate / (float)n;
        if (f >= bandLow && f <= bandHigh)
        {
            const float re = spec[(size_t)bin].real();
            const float im = spec[(size_t)bin].imag();
            powerSum += (double)re * (double)re + (double)im * (double)im;
        }
    }

    const float P = (float)powerSum;
    return 10.0f * std::log10(P + 1.0e-10f);
}

static float computeRmsDb(const float* data, int nSamples, double sampleRate)
{
    if (data == nullptr || nSamples <= 0 || sampleRate <= 0.0)
        return 0.0f;

    const int rmsSamples = std::max(1, (int)std::round(sampleRate * 0.2));
    const int start = std::max(0, nSamples - rmsSamples);
    double sumSq = 0.0;
    int count = 0;
    for (int i = start; i < nSamples; ++i)
    {
        const double v = (double)data[i];
        sumSq += v * v;
        ++count;
    }
    const double meanSq = (count > 0) ? (sumSq / (double)count) : 0.0;
    return 10.0f * std::log10((float)meanSq + 1.0e-12f);
}

void TestWindow::ContentComponent::TopoplotView::ensureTopoStateSized()
{
    const int n = (int)electrodePositions.size();
    if ((int)topoValuesSmoothed.size() != n)
        topoValuesSmoothed.assign((size_t)n, 0.0f);
    if ((int)baselineMean.size() != n)
        baselineMean.assign((size_t)n, 0.0f);
    if ((int)baselineStd.size() != n)
        baselineStd.assign((size_t)n, 1.0f);
}

void TestWindow::ContentComponent::TopoplotView::computeBaselineIfNeeded()
{
    if (baselineValid || recording == nullptr)
        return;

    if (topoMode != TopoMode::ZScore)
    {
        baselineValid = true;
        return;
    }

    ensureTopoStateSized();

    if (!recording->hasPsdBaseline())
    {
        baselineValid = true;
        return;
    }

    const double sr = recording->sampleRate;
    const int totalSamples = recording->totalSamples;
    if (sr <= 0.0 || totalSamples <= 0)
    {
        baselineValid = true;
        return;
    }

    const int startS = std::max(0, (int)std::floor(recording->psdBaselineStartSec * sr));
    const int endS = std::min(totalSamples, (int)std::ceil(recording->psdBaselineEndSec * sr));
    if (endS <= startS)
    {
        baselineValid = true;
        return;
    }

    const int win = std::max(16, (int)std::round(sr * 1.5));
    const int hop = std::max(1, (int)std::round(sr * 0.25));

    for (size_t ei = 0; ei < electrodePositions.size(); ++ei)
    {
        const int chIdx = electrodePositions[ei].channelIndex;
        if (chIdx < 0 || chIdx >= (int)recording->channels.size())
            continue;
        const auto& smp = recording->channels[(size_t)chIdx].samples;
        if ((int)smp.size() < endS)
            continue;

        double mean = 0.0;
        double m2 = 0.0;
        int n = 0;

        for (int s = startS; s + win <= endS; s += hop)
        {
            const float v = computeBandPowerDb(smp.data() + s, win, sr, bandLowHz, bandHighHz);
            ++n;
            const double delta = (double)v - mean;
            mean += delta / (double)n;
            const double delta2 = (double)v - mean;
            m2 += delta * delta2;
        }

        baselineMean[ei] = (float)mean;
        if (n > 1)
        {
            const double var = m2 / (double)(n - 1);
            baselineStd[ei] = (float)std::sqrt(std::max(0.0, var));
        }
        else
        {
            baselineStd[ei] = 1.0f;
        }
    }

    baselineValid = true;
}

void TestWindow::ContentComponent::TopoplotView::setShowContaminationLines(bool show)
{
    if (showContaminationLines_ == show) return;
    showContaminationLines_ = show;
    repaint();
}

void TestWindow::ContentComponent::TopoplotView::updateTopoValues()
{
    if (recording == nullptr || electrodePositions.empty())
        return;

    ensureTopoStateSized();
    computeBaselineIfNeeded();

    const double sr = recording->sampleRate;
    if (sr <= 0.0)
        return;

    // Fenêtre d'analyse de 2 secondes centrée approximativement sur la position courante
    const int windowSamples = std::max(1, (int)std::round(sr * 2.0));

    const auto& afterCh = recording->channels;
    const auto& beforeCh = recording->originalChannels;
    const bool reRefBypass = recording->reRefBypass;

    for (size_t ei = 0; ei < electrodePositions.size(); ++ei)
    {
        const int chIdx = electrodePositions[ei].channelIndex;
        if (chIdx < 0)
            continue;
        // Ne calculer la PSD que pour les canaux avec position valide et non exclus.
        if (chIdx >= 0 && chIdx < (int)recording->channels.size())
        {
            if (recording->channels[(size_t)chIdx].excluded)
                continue;
        }
        // Choix du signal de base selon la source (en BYPASS, APRÈS lit aussi les originaux)
        const auto& chosen = (dataSource_ == DataSource::Before ||
                              (dataSource_ == DataSource::After && reRefBypass))
                                 ? beforeCh
                                 : afterCh;
        if (chIdx >= (int)chosen.size()) continue;
        const auto& smp = chosen[(size_t)chIdx].samples;
        if (smp.empty()) continue;

        const int n = (int)smp.size();
        const int win = std::min(windowSamples, n);
        const int start = std::max(0, n - win);
        const float* data = smp.data() + start;

        float value = 0.0f;
        switch (topoMode)
        {
            case TopoMode::BandPower:
                if (dataSource_ == DataSource::Delta)
                {
                    if (reRefBypass)
                    {
                        value = 0.0f; // BYPASS: topo DELTA neutre
                        break;
                    }
                    if (chIdx >= (int)beforeCh.size() || chIdx >= (int)afterCh.size()) { value = 0.0f; break; }
                    const auto& smpB = beforeCh[(size_t)chIdx].samples;
                    const auto& smpA = afterCh[(size_t)chIdx].samples;
                    if (smpB.empty() || smpA.empty()) { value = 0.0f; break; }
                    const int nB = (int)smpB.size();
                    const int nA = (int)smpA.size();
                    const int winB = std::min(windowSamples, nB);
                    const int winA = std::min(windowSamples, nA);
                    const int startB = std::max(0, nB - winB);
                    const int startA = std::max(0, nA - winA);
                    const float pB = computeBandPowerDb(smpB.data() + startB, winB, sr, bandLowHz, bandHighHz);
                    const float pA = computeBandPowerDb(smpA.data() + startA, winA, sr, bandLowHz, bandHighHz);
                    value = pA - pB;
                }
                else if (dataSource_ == DataSource::Before)
                {
                    value = computeBandPowerDb(data, win, sr, bandLowHz, bandHighHz);
                }
                else // DataSource::After avec slider A/B
                {
                    // P_dB_before depuis original (Before), P_dB_after depuis signal courant (After)
                    float pB = 0.0f;
                    if (chIdx >= 0 && chIdx < (int)beforeCh.size() && !beforeCh[(size_t)chIdx].samples.empty())
                    {
                        const auto& smpB = beforeCh[(size_t)chIdx].samples;
                        const int nB = (int)smpB.size();
                        const int winB = std::min(windowSamples, nB);
                        const int startB = std::max(0, nB - winB);
                        pB = computeBandPowerDb(smpB.data() + startB, winB, sr, bandLowHz, bandHighHz);
                    }

                    const float pA = computeBandPowerDb(data, win, sr, bandLowHz, bandHighHz);
                    const float mix = reRefBypass ? 0.0f : abMix_;
                    value = pB + (pA - pB) * mix;
                }
                break;
            case TopoMode::RMS:
                value = (dataSource_ == DataSource::Delta) ? 0.0f : computeRmsDb(data, win, sr);
                break;
            case TopoMode::ZScore:
            {
                const float p = (dataSource_ == DataSource::Delta) ? 0.0f : computeBandPowerDb(data, win, sr, bandLowHz, bandHighHz);
                value = (p - baselineMean[ei]) / (baselineStd[ei] + 1.0e-6f);
                break;
            }
        }

        topoValuesSmoothed[ei] = topoValuesSmoothed[ei] * 0.70f + value * 0.30f;
    }
}

void TestWindow::ContentComponent::TopoplotView::calculateElectrodePositions()
{
    electrodePositions.clear();
    idwValid = false;
    
    if (recording == nullptr)
        return;
    
    // Mapping standard 10-05 pour les positions des électrodes
    // Positions exactes de MNE standard_1005 montage (projection azimuthale équidistante)
    // Y inversé: MNE a 0=nez (haut), 1=nuque (bas) -> nous avons 0=bas, 1=haut (nez)
    std::map<juce::String, std::pair<float, float>> standardPositions = {
        // Frontaux (Frontopolar)
        {"FP1", {0.3680f, 0.1237f}}, {"FPZ", {0.5005f, 0.1001f}}, {"FP2", {0.6324f, 0.1238f}},
        {"Fp1", {0.3680f, 0.1237f}}, {"Fpz", {0.5005f, 0.1001f}}, {"Fp2", {0.6324f, 0.1238f}},
        
        // Anterior Frontal
        {"AF7", {0.2520f, 0.1899f}}, {"AF3", {0.3478f, 0.1529f}}, {"AFZ", {0.5009f, 0.1684f}}, {"AF4", {0.6578f, 0.1565f}}, {"AF8", {0.7481f, 0.1899f}},
        {"Af7", {0.2520f, 0.1899f}}, {"Af3", {0.3478f, 0.1529f}}, {"Afz", {0.5009f, 0.1684f}}, {"Af4", {0.6578f, 0.1565f}}, {"Af8", {0.7481f, 0.1899f}},
        
        // Frontal - Système 10-20 standard
        {"F9", {0.2068f, 0.3258f}}, {"F7", {0.1609f, 0.2950f}}, {"F5", {0.1868f, 0.2666f}}, {"F3", {0.2938f, 0.2820f}}, {"F1", {0.3992f, 0.2914f}}, 
        {"FZ", {0.5011f, 0.2932f}}, {"F2", {0.6080f, 0.2891f}}, {"F4", {0.7122f, 0.2777f}}, {"F6", {0.8185f, 0.2663f}}, {"F8", {0.8384f, 0.2942f}}, {"F10", {0.7957f, 0.3275f}},
        {"Fz", {0.5011f, 0.2932f}},
        
        // Frontotemporal / Frontocentral
        {"FT9", {0.1607f, 0.4412f}}, {"FT7", {0.1096f, 0.4317f}}, {"FC5", {0.1458f, 0.4145f}}, {"FC3", {0.2699f, 0.4131f}}, {"FC1", {0.3880f, 0.4145f}}, 
        {"FCZ", {0.5012f, 0.4142f}}, {"FC2", {0.6155f, 0.4122f}}, {"FC4", {0.7343f, 0.4108f}}, {"FC6", {0.8560f, 0.4108f}}, {"FT8", {0.8895f, 0.4266f}}, {"FT10", {0.8393f, 0.4421f}},
        {"Fcz", {0.5012f, 0.4142f}},
        
        // Temporal / Central - Système 10-20 standard
        {"T9", {0.1557f, 0.5634f}}, {"T7", {0.1094f, 0.5743f}}, {"C5", {0.1535f, 0.5594f}}, {"C3", {0.2741f, 0.5402f}}, {"C1", {0.3907f, 0.5302f}}, 
        {"CZ", {0.5011f, 0.5261f}}, {"C2", {0.6150f, 0.5294f}}, {"C4", {0.7316f, 0.5376f}}, {"C6", {0.8505f, 0.5537f}}, {"T8", {0.8916f, 0.5691f}}, {"T10", {0.8436f, 0.5657f}},
        {"Cz", {0.5011f, 0.5261f}},
        
        // Temporoparietal / Centroparietal
        {"TP9", {0.1818f, 0.6729f}}, {"TP7", {0.1493f, 0.6902f}}, {"CP5", {0.1916f, 0.6803f}}, {"CP3", {0.2978f, 0.6496f}}, {"CP1", {0.4011f, 0.6317f}}, 
        {"CPZ", {0.5010f, 0.6272f}}, {"CP2", {0.6068f, 0.6310f}}, {"CP4", {0.7094f, 0.6466f}}, {"CP6", {0.8144f, 0.6739f}}, {"TP8", {0.8521f, 0.6875f}}, {"TP10", {0.8181f, 0.6736f}},
        {"Cpz", {0.5010f, 0.6272f}},
        
        // Parietal - Système 10-20 standard
        {"P9", {0.2383f, 0.7644f}}, {"P7", {0.2192f, 0.7847f}}, {"P5", {0.2539f, 0.7791f}}, {"P3", {0.3339f, 0.7468f}}, {"P1", {0.4187f, 0.7288f}}, 
        {"PZ", {0.5009f, 0.7224f}}, {"P2", {0.5893f, 0.7252f}}, {"P4", {0.6722f, 0.7430f}}, {"P6", {0.7486f, 0.7779f}}, {"P8", {0.7827f, 0.7828f}}, {"P10", {0.7624f, 0.7641f}},
        {"Pz", {0.5009f, 0.7224f}},
        
        // Parieto-occipital - Positions exactes de MNE
        {"PO7", {0.2829f, 0.8860f}}, {"PO3", {0.3793f, 0.8333f}}, {"POZ", {0.5007f, 0.8183f}}, {"PO4", {0.6221f, 0.8348f}}, {"PO8", {0.7195f, 0.8849f}},
        {"Poz", {0.5007f, 0.8183f}},
        // PO9 et PO10 ne sont pas dans standard_1005, positions approximatives basées sur PO7/PO8
        {"PO9", {0.2600f, 0.8900f}}, {"PO10", {0.7400f, 0.8900f}},
        
        // Occipital - Positions exactes de MNE
        {"O1", {0.3916f, 0.9143f}}, {"OZ", {0.5004f, 0.9136f}}, {"O2", {0.6101f, 0.9139f}},
        {"Oz", {0.5004f, 0.9136f}},
        {"OI1", {0.4400f, 0.8800f}}, {"OI2", {0.5600f, 0.8800f}}, {"IZ", {0.5000f, 0.9000f}},
        {"Iz", {0.5000f, 0.9000f}},
        {"I1", {0.4400f, 0.8800f}}, {"I2", {0.5600f, 0.8800f}}
    };
    
    for (size_t i = 0; i < recording->channels.size(); ++i)
    {
        const auto& channel = recording->channels[i];
        juce::String channelName = channel.name.toUpperCase().trim();
        const bool isNonEeg = (channelName.startsWith("AUX") || channelName.contains("AUX") ||
                               channelName.startsWith("EOG") || channelName.startsWith("EMG") ||
                               channelName.startsWith("ECG") || channelName.startsWith("REF") ||
                               channelName.startsWith("EEG "));
        
        // Chercher dans les positions standard
        auto it = standardPositions.find(channelName);
        if (it != standardPositions.end())
        {
            ElectrodePosition pos;
            pos.x = it->second.first;
            pos.y = it->second.second;
            pos.name = channel.name;
            pos.channelIndex = (int)i;
            pos.includeInTopo = !isNonEeg;
            electrodePositions.push_back(pos);
        }
        else
        {
            // Fallback: Si le canal n'est pas trouvé dans le mapping standard,
            // utiliser une position générique basée sur l'index pour permettre l'affichage
            // Cela permet d'afficher les canaux même s'ils n'ont pas de noms standards
            ElectrodePosition pos;
            // Non localisé : cercle extérieur uniforme
            float angle = (float)i / (float)juce::jmax<size_t>(1, recording->channels.size()) * juce::MathConstants<float>::twoPi
                          - juce::MathConstants<float>::halfPi;
            float r = 0.48f;
            pos.x = 0.5f + std::cos(angle) * r;
            pos.y = 0.5f + std::sin(angle) * r;
            pos.name = channel.name;
            pos.channelIndex = (int)i;
            pos.includeInTopo = false;
            electrodePositions.push_back(pos);
        }
    }
}

void TestWindow::ContentComponent::TopoplotView::runFOOOFAnalysis()
{
    // Not used - FOOOF is calculated in xdf_loader.py
}

void TestWindow::ContentComponent::TopoplotView::parseFOOOFResults(const juce::String& jsonOutput, ContentComponent* parent, const std::vector<int>& electrodeToChannelMap)
{
    // Not used - FOOOF results are loaded from Recording object
}

void TestWindow::ContentComponent::TopoplotView::loadFOOOFResultsFromRecording()
{
    juce::ScopedLock lock(dataLock);
    
    if (recording == nullptr)
    {
        qualityData.clear();
        qualityDataAvailable = false;
        if (parentComponent != nullptr)
        {
            parentComponent->updateQualitySummary("No recording loaded.");
            parentComponent->updateStatus("No data");
        }
        return;
    }
    
    if (!recording->fooofResults.available)
    {
        qualityData.clear();
        qualityDataAvailable = false;
        if (parentComponent != nullptr)
        {
            juce::String summary = "FOOOF Signal Quality Analysis:\n\n";
            summary += "FOOOF analysis is not available.\n\n";
            summary += "Possible reasons:\n";
            summary += "1. specparam/fooof library is not installed in Python\n";
            summary += "2. FOOOF analysis failed during file loading\n";
            summary += "3. No FOOOF results in the loaded file\n\n";
            summary += "To enable FOOOF analysis:\n";
            summary += "Install specparam: pip install specparam\n\n";
            summary += "Electrode positions are displayed, but quality colors are not available.";
            parentComponent->updateQualitySummary(summary);
            parentComponent->updateStatus("FOOOF not available");
        }
        return;
    }
    
    // Map FOOOF results to electrode positions
    qualityData.clear();
    qualityData.resize(electrodePositions.size());
    
    const auto& exponents = recording->fooofResults.exponents;
    const auto& qualityFlags = recording->fooofResults.qualityFlags;
    
    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        int channelIndex = electrodePositions[i].channelIndex;
        if (channelIndex >= 0 && channelIndex < (int)exponents.size() && channelIndex < (int)qualityFlags.size())
        {
            QualityData qd;
            qd.exponent = exponents[channelIndex];
            qd.isGood = qualityFlags[channelIndex];
            qualityData[i] = qd;
        }
        else
        {
            QualityData qd;
            qd.exponent = 1.0f;
            qd.isGood = false;
            qualityData[i] = qd;
        }
    }
    
    qualityDataAvailable = true;
    
    // Update summary if parent component exists
    if (parentComponent != nullptr)
    {
        std::vector<ElectrodePosition> localElectrodePositions;
        std::vector<QualityData> localQualityData;
        {
            localElectrodePositions = electrodePositions;
            localQualityData = qualityData;
        }
        
        int goodCount = 0;
        int totalCount = 0;
        juce::String summary = "FOOOF Signal Quality Analysis Results:\n\n";
        
        for (size_t i = 0; i < localElectrodePositions.size() && i < localQualityData.size(); ++i)
        {
            if (localQualityData[i].isGood)
                goodCount++;
            totalCount++;
        }
        
        summary += "Good Channels: " + juce::String(goodCount) + " / " + juce::String(totalCount) + "\n";
        summary += "Bad Channels: " + juce::String(totalCount - goodCount) + " / " + juce::String(totalCount) + "\n\n";
        summary += "Quality Criteria: Exponent between 0.7 and 2.5 = Good\n";
        summary += "Fit Quality: R² > 0.95 = Excellent, R² > 0.90 = Good, R² < 0.90 = Poor\n\n";
        summary += "Channel Details:\n";
        
        const auto& rSquared = recording->fooofResults.rSquared;
        bool hasRSquared = (rSquared.size() > 0);
        
        for (size_t i = 0; i < localElectrodePositions.size() && i < localQualityData.size(); ++i)
        {
            juce::String status = localQualityData[i].isGood ? "GOOD" : "BAD";
            summary += localElectrodePositions[i].name + ": " + status + 
                      " (exponent: " + juce::String(localQualityData[i].exponent, 3) + ")";
            
            // Add R² if available - use channelIndex to access rSquared array
            int channelIndex = localElectrodePositions[i].channelIndex;
            if (hasRSquared && channelIndex >= 0 && channelIndex < (int)rSquared.size() && rSquared[channelIndex] >= 0.0f)
            {
                juce::String r2Quality = "";
                if (rSquared[channelIndex] > 0.95f)
                    r2Quality = " [R²: " + juce::String(rSquared[channelIndex], 3) + " - Excellent]";
                else if (rSquared[channelIndex] > 0.90f)
                    r2Quality = " [R²: " + juce::String(rSquared[channelIndex], 3) + " - Good]";
                else
                    r2Quality = " [R²: " + juce::String(rSquared[channelIndex], 3) + " - Poor]";
                summary += r2Quality;
            }
            summary += "\n";
        }
        
        parentComponent->updateQualitySummary(summary);
        parentComponent->updateStatus("Completed");
    }
    
    repaint();
}
