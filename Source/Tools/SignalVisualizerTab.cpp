#include "SignalVisualizerTab.h"

//==============================================================================

SignalVisualizerTab::SignalVisualizerTab(Recording* initialRecording)
    : currentRecording(initialRecording)
{
    startTimerHz(15); // Réduit à 15 Hz pour améliorer les performances
    loadDataFromRecording(); // Load data on initialization

    // Setup scroll bars, etc.
    scrollBar.setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    scrollBar.setColour (juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha (0.15f));
    addAndMakeVisible (scrollBar);
    scrollBar.addListener (this);

    vScrollBar.setColour (juce::ScrollBar::backgroundColourId, juce::Colours::transparentBlack);
    vScrollBar.setColour (juce::ScrollBar::thumbColourId, juce::Colours::white.withAlpha (0.15f));
    addAndMakeVisible (vScrollBar);
    vScrollBar.addListener (this);
}

SignalVisualizerTab::~SignalVisualizerTab()
{
    stopTimer();
    // Remove recording listener if present
    if (currentRecording != nullptr && qualityListenerId_ >= 0)
        currentRecording->removeElectrodeQualityListener(qualityListenerId_);
}

void SignalVisualizerTab::paint(juce::Graphics& g)
{
    g.fillAll (juce::Colour(0xff252528)); // Panel background color

    if (channels.empty())
    {
        g.setColour (juce::Colours::white.withAlpha (0.4f));
        g.setFont (juce::FontOptions (18.0f));
        g.drawText ("No EEG data loaded. Load a CSV file in the main window.", getLocalBounds(), juce::Justification::centred, true);
        return;
    }

    // Placeholder visualization: Draw channel names and a simple line
    float channelHeight = 30.0f * verticalZoom;
    // vScrollOffset est maintenant en pixels, calculer l'index de départ
    int startIndex = static_cast<int>(vScrollOffset / channelHeight);
    float yOffset = startIndex * channelHeight - vScrollOffset; // Offset pour compenser le scroll

    for (size_t i = startIndex; i < channels.size(); ++i)
    {
        if (yOffset + channelHeight > getHeight()) break;

        auto& channel = channels[i];
        juce::Rectangle<float> channelArea (0, yOffset, (float)getWidth(), channelHeight);

        // Zone du nom du canal (60 pixels de largeur)
        auto nameArea = channelArea.removeFromLeft(60.0f).reduced(5, 0);

        // Ne pas dessiner le nom si on est en train de l'éditer
        if (editingChannelIndex != static_cast<int>(i))
        {
            if (channel.excluded)
                g.setColour (juce::Colours::white.withAlpha (0.12f));
            else
                g.setColour (juce::Colours::white.withAlpha (0.2f));
            g.drawText (channel.name, nameArea, juce::Justification::centredLeft, true);
        }

        // Simple line representation
        if (!channel.samples.empty())
        {
            if (!channel.excluded)
            {
                juce::Path p;
                float x = 0.0f;
                float samplesPerPixel = (float)channel.samples.size() / getWidth();
                
                p.startNewSubPath(x, channelArea.getCentreY());
                for (int s = 0; s < getWidth(); ++s)
                {
                    int sampleIdx = static_cast<int>(s * samplesPerPixel);
                    if (sampleIdx < channel.samples.size())
                    {
                        float sampleValue = channel.samples[sampleIdx];
                        // Scale sampleValue to fit channelArea
                        float scaledY = channelArea.getCentreY() - (sampleValue * 50.0f * amplitudeMultiplier);
                        p.lineTo(x, scaledY);
                    }
                    x++;
                }
                g.setColour (juce::Colours::cyan);
                g.strokePath(p, juce::PathStrokeType(1.0f));
            }
        }

        yOffset += channelHeight;
    }

    // Update scroll bar ranges dynamically
    double totalHeightNeeded = channels.size() * channelHeight;
    vScrollBar.setRangeLimits(0.0, totalHeightNeeded);
    // vScrollOffset est maintenant en pixels, pas en index
    vScrollBar.setCurrentRange(juce::Range<double>(vScrollOffset, vScrollOffset + getHeight()), juce::dontSendNotification);
}

void SignalVisualizerTab::resized()
{
    scrollBar.setBounds (getLocalBounds().removeFromBottom (20));
    vScrollBar.setBounds (getLocalBounds().removeFromRight (20));
    
    // Mettre à jour la position de l'éditeur si ouvert
    if (channelNameEditor != nullptr && editingChannelIndex >= 0)
    {
        auto bounds = getChannelNameBounds(editingChannelIndex);
        channelNameEditor->setBounds(bounds);
    }
}

void SignalVisualizerTab::timerCallback()
{
    // In a real scenario, you'd update visibleStartTime and vScrollOffset based on scrollBar positions
    // Ne repaint() que si la fenêtre est visible
    if (isVisible())
    {
    repaint();
    }
}

void SignalVisualizerTab::setRecording(Recording* newRecording)
{
    Recording* prevRecording = currentRecording;
    // Remove listener from previous recording if present
    if (prevRecording != nullptr && qualityListenerId_ >= 0)
        prevRecording->removeElectrodeQualityListener(qualityListenerId_);

    currentRecording = newRecording;
    
    // Fermer l'éditeur si ouvert
    if (channelNameEditor != nullptr)
    {
        channelNameEditor.reset();
        editingChannelIndex = -1;
    }
    
    loadDataFromRecording(); // Load data whenever the recording changes
    if (currentRecording)
    {
        // Register to receive electrode quality changes so we can refresh when channels are marked Bad.
        qualityListenerId_ = currentRecording->addElectrodeQualityListener([this](int idx, int state){
            // Reload the local copy and repaint on the message thread.
            juce::MessageManager::callAsync([this]() {
                loadDataFromRecording();
                repaint();
            });
        });

        // Reset visualization parameters when a new recording is set
        visibleStartTime = 0.0;
        vScrollOffset = 0;
        scrollBar.setRangeLimits(0.0, currentRecording->totalDuration);
        scrollBar.setCurrentRange(juce::Range<double>(0.0, juce::jmin(10.0, currentRecording->totalDuration)), juce::dontSendNotification);

        // Set vertical scrollbar range based on number of channels (en pixels)
        float channelHeight = 30.0f * verticalZoom;
        double totalHeight = currentRecording->channels.size() * channelHeight;
        vScrollBar.setRangeLimits(0.0, totalHeight);
        vScrollBar.setCurrentRange(juce::Range<double>(0.0, juce::jmin((double)getHeight(), totalHeight)), juce::dontSendNotification);
        vScrollOffset = 0; // Réinitialiser l'offset en pixels
    }
    repaint();
}

void SignalVisualizerTab::loadDataFromRecording()
{
    if (currentRecording)
    {
        channels = currentRecording->channels;
        markers = currentRecording->markers;
        totalDuration = currentRecording->totalDuration;
        totalSamples = currentRecording->totalSamples;
        sampleRate = currentRecording->sampleRate;
    }
    else
    {
        channels.clear();
        markers.clear();
        totalDuration = 0.0;
        totalSamples = 0;
        sampleRate = 250.0;
    }
}

void SignalVisualizerTab::scrollBarMoved (juce::ScrollBar* bar, double newRangeStart)
{
    if (bar == &scrollBar)
    {
        visibleStartTime = newRangeStart;
    }
    else if (bar == &vScrollBar)
    {
        // newRangeStart est maintenant en pixels (offset vertical)
        vScrollOffset = static_cast<int>(newRangeStart);
    }
    repaint();
}

int SignalVisualizerTab::getChannelIndexAtPosition(int x, int y)
{
    if (channels.empty()) return -1;
    
    // vScrollOffset est maintenant en pixels
    float channelHeight = 30.0f * verticalZoom;
    float totalY = static_cast<float>(y) + static_cast<float>(vScrollOffset);
    int index = static_cast<int>(totalY / channelHeight);
    
    // Vérifier que le clic est dans la zone du nom (x < 60)
    if (index >= 0 && index < static_cast<int>(channels.size()) && x < 60)
        return index;
    
    return -1;
}

juce::Rectangle<int> SignalVisualizerTab::getChannelNameBounds(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= static_cast<int>(channels.size()))
        return juce::Rectangle<int>();
    
    float channelHeight = 30.0f * verticalZoom;
    float yOffset = (channelIndex - vScrollOffset) * channelHeight;
    
    return juce::Rectangle<int>(5, static_cast<int>(yOffset), 55, static_cast<int>(channelHeight));
}

void SignalVisualizerTab::startRenamingChannel(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= static_cast<int>(channels.size()))
        return;
    
    // Fermer l'éditeur précédent s'il existe
    if (channelNameEditor != nullptr)
    {
        channelNameEditor.reset();
    }
    
    editingChannelIndex = channelIndex;
    
    // Créer l'éditeur de texte
    channelNameEditor = std::make_unique<juce::TextEditor>();
    channelNameEditor->setText(channels[channelIndex].name);
    channelNameEditor->setMultiLine(false);
    channelNameEditor->setReturnKeyStartsNewLine(false);
    channelNameEditor->setSelectAllWhenFocused(true);
    channelNameEditor->setFont(juce::Font(12.0f));
    channelNameEditor->setColour(juce::TextEditor::textColourId, juce::Colours::white);
    channelNameEditor->setColour(juce::TextEditor::backgroundColourId, juce::Colour(0xff2a2a2e));
    channelNameEditor->setColour(juce::TextEditor::outlineColourId, juce::Colours::cyan);
    channelNameEditor->setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::cyan.brighter());
    
    auto bounds = getChannelNameBounds(channelIndex);
    channelNameEditor->setBounds(bounds);
    addAndMakeVisible(channelNameEditor.get());
    channelNameEditor->grabKeyboardFocus();
    
    // Callback pour valider le nouveau nom
    channelNameEditor->onReturnKey = [this]() {
        if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()))
        {
            juce::String newName = channelNameEditor->getText().trim();
            if (newName.isNotEmpty())
            {
                // Mettre à jour le nom dans la copie locale
                channels[editingChannelIndex].name = newName;
                
                // Mettre à jour le nom dans le Recording original
                if (currentRecording && editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                {
                    currentRecording->channels[editingChannelIndex].name = newName;
                }
            }
        }
        
        // Fermer l'éditeur
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
    
    // Callback pour annuler (Escape)
    channelNameEditor->onEscapeKey = [this]() {
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
    
    // Callback pour perdre le focus
    channelNameEditor->onFocusLost = [this]() {
        if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()))
        {
            juce::String newName = channelNameEditor->getText().trim();
            if (newName.isNotEmpty())
            {
                // Mettre à jour le nom dans la copie locale
                channels[editingChannelIndex].name = newName;
                
                // Mettre à jour le nom dans le Recording original
                if (currentRecording && editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                {
                    currentRecording->channels[editingChannelIndex].name = newName;
                }
            }
        }
        
        channelNameEditor.reset();
        editingChannelIndex = -1;
        repaint();
    };
}

void SignalVisualizerTab::mouseDown(const juce::MouseEvent& e)
{
    // Si on clique ailleurs que sur l'éditeur, fermer l'édition en cours
    if (editingChannelIndex >= 0 && channelNameEditor != nullptr)
    {
        if (!channelNameEditor->getBounds().contains(e.getPosition()))
        {
            // Valider le nom
            if (editingChannelIndex >= 0 && editingChannelIndex < static_cast<int>(channels.size()))
            {
                juce::String newName = channelNameEditor->getText().trim();
                if (newName.isNotEmpty())
                {
                    channels[editingChannelIndex].name = newName;
                    if (currentRecording && editingChannelIndex < static_cast<int>(currentRecording->channels.size()))
                    {
                        currentRecording->channels[editingChannelIndex].name = newName;
                    }
                }
            }
            
            channelNameEditor.reset();
            editingChannelIndex = -1;
            repaint();
        }
    }
}

void SignalVisualizerTab::mouseDoubleClick(const juce::MouseEvent& e)
{
    int channelIndex = getChannelIndexAtPosition(e.x, e.y);
    if (channelIndex >= 0)
    {
        startRenamingChannel(channelIndex);
    }
}
