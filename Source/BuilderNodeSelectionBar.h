#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>
#include <functional>

/** ComfyUI-style action bar above a selected BUILDER card. */
class BuilderNodeSelectionBar : public juce::Component
{
public:
    enum class Button
    {
        deleteNode,
        info,
        color,
        expand,
        settings,
        book,
        bypass
    };

    struct Host
    {
        std::function<BuilderGraph&()> graph;
        std::function<int&()> selectedNodeId;
        std::function<void()> pushUndo;
        std::function<void (const juce::String&)> updateStatus;
        std::function<void()> syncSelectionBar;
        std::function<void()> repaintCanvas;
        std::function<void (int nodeId)> openNodeInspector;
        std::function<void()> closeNodeInspector;
        std::function<void (int nodeId)> refreshNodeInspector;
        std::function<void()> rerunPipeline;
        std::function<int (const BuilderGraph::Node&)> cardHeightFor;
    };

    static constexpr int preferredHeight = 42;
    static int preferredWidth();

    explicit BuilderNodeSelectionBar (Host host);

    void syncToNode (int nodeId, const BuilderGraph::Node& node, int cardHeight);
    void hideBar();

    void paint (juce::Graphics& g) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    struct HitLayout
    {
        Button button = Button::deleteNode;
        juce::Rectangle<float> bounds;
        bool isDivider = false;
        bool enabled = true;
    };

    static bool isButtonEnabled (Button b);
    void showColourPickerAt (juce::Rectangle<int> anchorScreen);

    Host host_;
    int nodeId_ = -1;
    int hoverButton_ = -1;
    int pressedButton_ = -1;
    std::vector<HitLayout> layout_;

    void rebuildLayout();
    int hitTestButton (juce::Point<float> p) const;
    void performAction (Button btn);
    static juce::Rectangle<int> barBoundsForNode (const BuilderGraph::Node& node, int cardHeight);
};
