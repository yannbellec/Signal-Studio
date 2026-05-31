#pragma once

#include <JuceHeader.h>
#include <functional>

/** Barre d'onglets trapézoïdale (style rack sombre) pour les vues NB/QDA. */
class NbQdaVizTabBar : public juce::Component
{
public:
    struct Tab
    {
        juce::String label;
        bool enabled = true;
    };

    NbQdaVizTabBar();

    void setTabs (const juce::Array<Tab>& tabs);
    void setSelectedIndex (int index, juce::NotificationType notify = juce::dontSendNotification);
    int getSelectedIndex() const { return selectedIndex_; }

    std::function<void(int)> onTabSelected;
    std::function<void()> onMenuClicked;

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;

private:
    static juce::Path makeTrapezoidTab (juce::Rectangle<float> bounds, float rightSkewPx, int tabIndex, bool active);
    static void drawPowerIcon (juce::Graphics& g, juce::Rectangle<float> area, bool active);
    static void drawMenuButton (juce::Graphics& g, juce::Rectangle<float> area, bool pressed);

    int tabIndexAt (juce::Point<float> pos) const;
    juce::Rectangle<float> tabBounds (int index) const;
    void paintTab (juce::Graphics& g, int index, bool active);

    juce::Array<Tab> tabs_;
    int selectedIndex_ = 0;
    bool menuPressed_ = false;

    static constexpr int kBarHeight = 30;
    static constexpr int kMenuButtonSize = 22;
    static constexpr float kRightSkew = 11.0f;
};
