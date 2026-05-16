#include "TemplateWindow.h"
#include <map>
#include <memory>
#include <limits>
#include <cmath>

namespace
{
[[nodiscard]] juce::WebBrowserComponent::Options makeEegnetWebBrowserOptions()
{
    juce::WebBrowserComponent::Options opts;
#if JUCE_WINDOWS && JUCE_USE_WIN_WEBVIEW2
    opts = opts.withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
               .withWinWebView2Options (
                   juce::WebBrowserComponent::Options::WinWebView2{}.withBackgroundColour (juce::Colour (0xff2c2c2c)));
#endif
    return opts.withAppleWkWebViewOptions (
               juce::WebBrowserComponent::Options::AppleWkWebView{}.withAllowAccessToEnclosingDirectory (true))
        .withNativeIntegrationEnabled (true);
}

/** micro_drive.html : bundle Resources/EEGNet ou arborescence du dépôt (même logique que KNOB / JSAudioKnobs). */
[[nodiscard]] juce::File findEegNetMicroDriveHtml()
{
    juce::Array<juce::File> candidates;

    auto addIf = [&candidates] (const juce::File& f)
    {
        if (! f.existsAsFile())
            return;
        for (const auto& e : candidates)
            if (e == f)
                return;
        candidates.add (f);
    };

#if JUCE_MAC
    {
        const juce::File app (juce::File::getSpecialLocation (juce::File::currentApplicationFile));
        const juce::File html (app.getChildFile ("Contents")
                                   .getChildFile ("Resources")
                                   .getChildFile ("EEGNet")
                                   .getChildFile ("micro_drive.html"));
        addIf (html);
    }
#endif
    juce::File dir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    for (int i = 0; i < 24; ++i)
    {
        addIf (dir.getChildFile ("Resources").getChildFile ("EEGNet").getChildFile ("micro_drive.html"));
        addIf (dir.getChildFile ("EEGNet").getChildFile ("micro_drive.html"));
        dir = dir.getParentDirectory();
        if (! dir.exists())
            break;
    }

    juce::File best;
    juce::int64 bestMs = -1;
    for (const auto& f : candidates)
    {
        const juce::int64 ms = f.getLastModificationTime().toMilliseconds();
        if (ms > bestMs)
        {
            bestMs = ms;
            best = f;
        }
    }
    return best;
}
} // namespace

//==============================================================================
TemplateWindow::TemplateWindow(const juce::String& name, Recording* initialRecording)
    : DocumentWindow(name, juce::Colours::darkgrey, DocumentWindow::allButtons),
      content(name, initialRecording)
{
    setUsingNativeTitleBar(false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content, true);
    setResizable(true, true);
    if (name.equalsIgnoreCase ("EEGNET"))
        setResizeLimits (900, 880, 2400, 1600);
    else
        setResizeLimits (400, 300, 2000, 1500);

    if (name.equalsIgnoreCase ("EEGNET"))
        centreWithSize (1240, 940);
    else
        centreWithSize (800, 600);
    setVisible(true);
    toBack();
    setMinimised(false);
}

TemplateWindow::~TemplateWindow()
{
}

void TemplateWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void TemplateWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

//==============================================================================
TemplateWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : currentRecording(initialRecording), windowTitle_(name)
{
    setOpaque(true);

    if (windowTitle_.equalsIgnoreCase ("EEGNET"))
    {
        eegnetBrowser_ = std::make_unique<juce::WebBrowserComponent> (makeEegnetWebBrowserOptions());
        addAndMakeVisible (*eegnetBrowser_);
        const juce::File html = findEegNetMicroDriveHtml();
        if (html.existsAsFile())
        {
            juce::URL page (html);
            page = page.withParameter ("_k", juce::String (html.getLastModificationTime().toMilliseconds()));
            eegnetBrowser_->goToURL (page.toString (true));
        }
        else
        {
            juce::Logger::writeToLog ("EEGNET: Resources/EEGNet/micro_drive.html introuvable (relancez un build CMake).");
        }
    }
    else if (shouldShowTopoplot())
    {
        addAndMakeVisible(topoplotView);
        if (currentRecording)
            setRecording(currentRecording);
        startTimer(100);
    }
}

TemplateWindow::ContentComponent::~ContentComponent()
{
    stopTimer();
    if (eegnetBrowser_ != nullptr)
        eegnetBrowser_->goToURL ("about:blank");
}

void TemplateWindow::ContentComponent::paint(juce::Graphics& g)
{
    if (windowTitle_.equalsIgnoreCase ("EEGNET"))
        g.fillAll (juce::Colour (0xff2c2c2c));
    else
        g.fillAll (SignalProcessorColours::background());
}

void TemplateWindow::ContentComponent::resized()
{
    if (eegnetBrowser_ != nullptr)
        eegnetBrowser_->setBounds (getLocalBounds());
    else if (shouldShowTopoplot())
        topoplotView.setBounds(getLocalBounds());
}

void TemplateWindow::ContentComponent::timerCallback()
{
    if (! shouldShowTopoplot())
        return;
    if (currentRecording)
    {
        topoplotView.updateData();
        repaint();
    }
}

void TemplateWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    if (shouldShowTopoplot())
        topoplotView.setRecording(newRecording);
}

//==============================================================================
TemplateWindow::ContentComponent::TopoplotView::TopoplotView()
{
    setOpaque(false);
}

void TemplateWindow::ContentComponent::TopoplotView::paint(juce::Graphics& g)
{
    // Fond global du canvas topo
    g.fillAll(juce::Colour(0xff080808));

    auto bounds = getLocalBounds().toFloat();
    
    if (recording == nullptr || recording->channels.empty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.drawText("No data available", bounds, juce::Justification::centred);
        return;
    }
    
    if (electrodePositions.empty())
    {
        calculateElectrodePositions();
    }
    
    if (electrodePositions.empty())
    {
        g.setColour(juce::Colours::white.withAlpha(0.5f));
        g.drawText("Could not calculate electrode positions", bounds, juce::Justification::centred);
        return;
    }
    
    // Dessiner le fond (cercle représentant la tête)
    float centerX = bounds.getCentreX();
    float centerY = bounds.getCentreY();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;
    
    // Cercle de la tête (fond)
    g.setColour(SignalProcessorColours::panels().darker(0.2f));
    g.fillEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2);
    
    // Dessiner le contour de la tête avec nez et oreilles (comme MNE)
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.drawEllipse(centerX - radius, centerY - radius, radius * 2, radius * 2, 2.0f);
    
    // Dessiner le nez (petit triangle en haut, comme dans MNE)
    juce::Path nose;
    float noseX = centerX;
    float noseY = centerY - radius;
    float noseSize = radius * 0.12f;
    nose.startNewSubPath(noseX, noseY);
    nose.lineTo(noseX - noseSize * 0.5f, noseY - noseSize);
    nose.lineTo(noseX + noseSize * 0.5f, noseY - noseSize);
    nose.closeSubPath();
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.strokePath(nose, juce::PathStrokeType(2.0f));
    
    // Dessiner les oreilles (cercles sur les côtés, comme dans MNE)
    float earRadius = radius * 0.18f;
    float earY = centerY;
    
    // Oreille gauche
    g.setColour(juce::Colours::white.withAlpha(0.8f));
    g.drawEllipse(centerX - radius - earRadius * 0.5f, earY - earRadius, earRadius * 2, earRadius * 2, 2.0f);
    
    // Oreille droite
    g.drawEllipse(centerX + radius - earRadius * 1.5f, earY - earRadius, earRadius * 2, earRadius * 2, 2.0f);
    
    // Dessiner les électrodes comme des cercles (points) avec leurs noms.
    // On applique un culling global des labels pour éviter les chevauchements,
    // valable quel que soit le montage ou le nombre de canaux.
    std::vector<juce::Rectangle<int>> drawnLabelBounds;

    for (size_t i = 0; i < electrodePositions.size(); ++i)
    {
        float x = centerX + (electrodePositions[i].x - 0.5f) * radius * 2;
        float y = centerY + (electrodePositions[i].y - 0.5f) * radius * 2;
        
        // Cercle de l'électrode (point)
        g.setColour(electrodePositions[i].hasPosition ? juce::Colours::white : juce::Colours::grey);
        g.fillEllipse(x - 4, y - 4, 8, 8);
        
        // Bordure noire pour contraste
        g.setColour(juce::Colours::black);
        g.drawEllipse(x - 4, y - 4, 8, 8, 1.0f);
        
        // Nom affiché + originalName (diagnostic), avec largeur adaptée au texte
        g.setFont(9.0f);
        const juce::String label = (electrodePositions[i].originalName.isNotEmpty() && electrodePositions[i].originalName != electrodePositions[i].name)
            ? (electrodePositions[i].name + " (" + electrodePositions[i].originalName + ")")
            : electrodePositions[i].name;

        const int padding = 4;
        const int textWidth = juce::jlimit(20, 160, (int)g.getCurrentFont().getStringWidth(label) + padding * 2);
        const int textHeight = 12;
        auto textBounds = juce::Rectangle<int>((int)(x - textWidth / 2), (int)(y + 10), textWidth, textHeight);

        // Culling: si ce label chevauche un label déjà dessiné, on le masque
        bool overlaps = false;
        for (const auto& r : drawnLabelBounds)
        {
            if (r.intersects(textBounds))
            {
                overlaps = true;
                break;
            }
        }
        if (overlaps)
            continue;

        drawnLabelBounds.push_back(textBounds);

        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.fillRoundedRectangle(textBounds.toFloat(), 2.0f);
        g.setColour(juce::Colours::white.withAlpha(electrodePositions[i].hasPosition ? 1.0f : 0.75f));
        g.drawText(label, textBounds, juce::Justification::centred, false);
    }
}

void TemplateWindow::ContentComponent::TopoplotView::resized()
{
    // Pas besoin de repositionner quoi que ce soit, tout est dessiné dans paint()
}

void TemplateWindow::ContentComponent::TopoplotView::setRecording(Recording* rec)
{
    recording = rec;
    electrodePositions.clear();
    
    if (recording)
    {
        calculateElectrodePositions();
    }
    
    repaint();
}

void TemplateWindow::ContentComponent::TopoplotView::updateData()
{
    if (recording)
    {
        // Recompute each tick so renames reflect immediately
        calculateElectrodePositions();
        repaint();
    }
}

void TemplateWindow::ContentComponent::TopoplotView::calculateElectrodePositions()
{
    electrodePositions.clear();
    
    if (recording == nullptr)
        return;

    // Positions come from ingest (MontageResolver / BIDS / legacy JSON). Unresolved channels use an outer ring.
    std::vector<int> unresolvedIndices;
    unresolvedIndices.reserve(recording->channels.size());

    for (int i = 0; i < (int)recording->channels.size(); ++i)
    {
        const auto& ch = recording->channels[(size_t)i];

        // Filtrer les canaux auxiliaires / non-EEG (accéléromètres, EOG, etc.)
        const juce::String upperName = ch.name.toUpperCase().trim();
        if (upperName.startsWith("ACC_") ||
            upperName.startsWith("AUX")  ||
            upperName.startsWith("EOG")  ||
            upperName.startsWith("EMG")  ||
            upperName.startsWith("ECG")  ||
            upperName.startsWith("REF"))
        {
            continue;
        }

        if (!ch.hasPosition || std::isnan(ch.positionX) || std::isnan(ch.positionY))
            unresolvedIndices.push_back(i);
    }

    const int unresolvedCount = (int)unresolvedIndices.size();
    int unresolvedCursor = 0;

    for (int i = 0; i < (int)recording->channels.size(); ++i)
    {
        const auto& ch = recording->channels[(size_t)i];

        const juce::String upperName = ch.name.toUpperCase().trim();
        if (upperName.startsWith("ACC_") ||
            upperName.startsWith("AUX")  ||
            upperName.startsWith("EOG")  ||
            upperName.startsWith("EMG")  ||
            upperName.startsWith("ECG")  ||
            upperName.startsWith("REF"))
        {
            continue;
        }

        ElectrodePosition pos;
        pos.channelIndex = i;
        pos.name = ch.name;
        pos.originalName = ch.originalName;
        pos.hasPosition = ch.hasPosition && !std::isnan(ch.positionX) && !std::isnan(ch.positionY);

        if (pos.hasPosition)
        {
            pos.x = ch.positionX;
            pos.y = ch.positionY;
        }
        else
        {
            // Outer circle, uniform angles, nose at top
            const float t = (unresolvedCount > 0) ? ((float)unresolvedCursor / (float)unresolvedCount) : 0.0f;
            const float angle = (2.0f * (float)M_PI * t) - ((float)M_PI / 2.0f);
            const float r = 0.48f;
            pos.x = 0.5f + r * std::cos(angle);
            pos.y = 0.5f + r * std::sin(angle);
            ++unresolvedCursor;
        }

        electrodePositions.push_back(pos);
    }
}




