#include "BuilderSidePanel.h"
#include "MainComponent.h"

namespace
{
const juce::Colour kBg { 0xff16161a };
} // namespace

BuilderSidePanel::BuilderSidePanel (MainComponent& main)
    : main_ (main),
      filesPanel_ (main)
{
    addChildComponent (filesPanel_);
    addChildComponent (nodesPanel_);
    addChildComponent (consolePanel_);
    addChildComponent (placeholderLabel_);
    nodesPanel_.onNewUserCardRequested = [this] { main_.promptNewUserCard(); };
    placeholderLabel_.setFont (juce::FontOptions (12.0f));
    placeholderLabel_.setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.45f));
    placeholderLabel_.setJustificationType (juce::Justification::centred);
}

void BuilderSidePanel::refreshFilesPanel()
{
    if (filesPanel_.isVisible())
        filesPanel_.refreshFromMain();
}

void BuilderSidePanel::reloadUserCards()
{
    nodesPanel_.reloadUserCards();
}

void BuilderSidePanel::openPanel (const juce::String& panelId)
{
    if (panelId.isEmpty() || panelId == "logo")
    {
        closePanel();
        return;
    }
    openPanelId_ = panelId;
    setVisible (true);
    showContentFor (panelId);
    resized();
    repaint();
}

void BuilderSidePanel::closePanel()
{
    openPanelId_.clear();
    setVisible (false);
    filesPanel_.setVisible (false);
    nodesPanel_.setVisible (false);
    consolePanel_.setVisible (false);
    placeholderLabel_.setVisible (false);
}

void BuilderSidePanel::setConsoleLogText (const juce::String& text)
{
    consolePanel_.setLogText (text);
}

void BuilderSidePanel::appendConsoleLogText (const juce::String& chunk)
{
    consolePanel_.appendLogText (chunk);
}

void BuilderSidePanel::clearConsoleLog()
{
    consolePanel_.clearLog();
}

void BuilderSidePanel::togglePanel (const juce::String& panelId)
{
    if (panelId == "logo")
    {
        closePanel();
        return;
    }
    if (isOpen() && openPanelId_ == panelId)
    {
        closePanel();
        return;
    }
    openPanel (panelId);
}

void BuilderSidePanel::showContentFor (const juce::String& panelId)
{
    filesPanel_.setVisible (false);
    nodesPanel_.setVisible (false);
    consolePanel_.setVisible (false);
    placeholderLabel_.setVisible (false);

    if (panelId == "files")
    {
        filesPanel_.setVisible (true);
        filesPanel_.refreshFromMain();
        return;
    }

    if (panelId == "carte")
    {
        nodesPanel_.setVisible (true);
        return;
    }

    if (panelId == "console")
    {
        consolePanel_.setVisible (true);
        return;
    }

    juce::String title = panelId.substring (0, 1).toUpperCase() + panelId.substring (1);
    placeholderLabel_.setText (title + "\n(coming soon)", juce::dontSendNotification);
    placeholderLabel_.setVisible (true);
}

void BuilderSidePanel::resized()
{
    const auto bounds = getLocalBounds();
    filesPanel_.setBounds (bounds);
    nodesPanel_.setBounds (bounds);
    consolePanel_.setBounds (bounds);
    placeholderLabel_.setBounds (bounds);
}

void BuilderSidePanel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
}
