#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

class MainComponent;

/** Right inspector: selected BUILDER card guide (markdown). UI: English ASCII (see Builder/BUILDER_UI_LOCALE.md). */
class BuilderNodeInfoPanel : public juce::Component
{
public:
    static constexpr int preferredWidth = 360;

    explicit BuilderNodeInfoPanel (MainComponent& main);

    void showNode (int nodeId);
    void clearNode();
    bool isInspectorOpen() const noexcept { return nodeId_ >= 0; }
    int getDisplayedNodeId() const noexcept { return nodeId_; }

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void rebuildContent();

    MainComponent& main_;
    int nodeId_ = -1;
    juce::String guideMarkdown_;
    juce::Label titleLabel_;
    juce::Viewport scroll_;
    struct ScrollContent : juce::Component
    {
        explicit ScrollContent (BuilderNodeInfoPanel& owner);
        void paint (juce::Graphics& g) override;

        BuilderNodeInfoPanel& owner_;
        int contentHeight_ = 0;
    };
    ScrollContent scrollContent_;
};
