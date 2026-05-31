#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>

/** BUILDER left icon rail (ComfyUI-style): icons and hover tooltips. */
class BuilderSideRail : public juce::Component,
                          private juce::Timer
{
public:
    enum class IconKind
    {
        logo,
        files,
        carte,
        models,
        workflows,
        datasets,
        nodesMap,
        favorite,
        templates,
        help,
        console,
        shortcuts,
        settings,
        custom
    };

    struct Item
    {
        juce::String id;
        /** Tooltip text (e.g. "Model Library"). */
        juce::String label;
        /** Shortcut shown in parentheses, e.g. "m". */
        juce::String shortcut;
        IconKind icon = IconKind::carte;
        bool bottomSection = false;
    };

    static constexpr int preferredWidth = 80;

    BuilderSideRail();

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

    void setItems (std::vector<Item> topItems, std::vector<Item> bottomItems);
    void setItemLabel (const juce::String& itemId, const juce::String& label);
    void setItemShortcut (const juce::String& itemId, const juce::String& shortcutKey);
    void setItemIcon (const juce::String& itemId, IconKind icon);
    void selectItemById (const juce::String& itemId);
    int getSelectedIndex() const { return selectedIndex_; }
    juce::String getSelectedItemId() const;

    struct TooltipState
    {
        bool active = false;
        juce::String text;
        /** Anchor point (right edge of rail) in direct parent coordinates. */
        juce::Point<float> anchorInParent { 0.0f, 0.0f };
        float alpha = 0.0f;
    };
    TooltipState getTooltipState() const;

    std::function<void (const juce::String& itemId)> onItemSelected;

private:
    struct ItemAnim
    {
        float hover = 0.0f;
        float press = 0.0f;
        float select = 0.0f;
    };

    struct LayoutRow
    {
        int itemIndex = -1;
        juce::Rectangle<float> bounds;
    };

    void timerCallback() override;
    void rebuildLayout();
    int hitTestItemIndex (juce::Point<int> pos) const;
    void drawItem (juce::Graphics& g, int index, const LayoutRow& row) const;
    const LayoutRow* findLayoutRowForIndex (int index) const;

    std::vector<Item> items_;
    std::vector<ItemAnim> anims_;
    std::vector<LayoutRow> layoutRows_;
    int selectedIndex_ = 0;
    int hoverIndex_ = -1;
    int pressedIndex_ = -1;
    int pressStartedOnIndex_ = -1;
    bool needsAnimation_ = false;
    float tooltipAlpha_ = 0.0f;
};
