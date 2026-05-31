#pragma once

#include "BuilderConsolePanel.h"
#include "BuilderFilesPanel.h"
#include "BuilderNodesPanel.h"
#include "BuilderSideRail.h"
#include <JuceHeader.h>

class MainComponent;

/** BUILDER left side panel (3x icon rail width), attached to BuilderSideRail. */
class BuilderSidePanel : public juce::Component
{
public:
    static constexpr int preferredWidth = BuilderSideRail::preferredWidth * 3;

    explicit BuilderSidePanel (MainComponent& main);

    void paint (juce::Graphics& g) override;
    void resized() override;

    void openPanel (const juce::String& panelId);
    void closePanel();
    void togglePanel (const juce::String& panelId);
    bool isOpen() const noexcept { return openPanelId_.isNotEmpty(); }
    juce::String getOpenPanelId() const { return openPanelId_; }

    void refreshFilesPanel();
    void reloadUserCards();
    void setConsoleLogText (const juce::String& text);
    void appendConsoleLogText (const juce::String& chunk);
    void clearConsoleLog();

private:
    void showContentFor (const juce::String& panelId);

    MainComponent& main_;
    juce::String openPanelId_;
    BuilderFilesPanel filesPanel_;
    BuilderNodesPanel nodesPanel_;
    BuilderConsolePanel consolePanel_;
    juce::Label placeholderLabel_;
};
