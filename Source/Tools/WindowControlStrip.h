#pragma once

#include <JuceHeader.h>

/** Bande de boutons fenêtre (réduire, agrandir, fermer) à intégrer dans une barre existante (File, View, etc.).
 *  Utiliser quand la fenêtre a déjà une barre horizontale : on place ce strip dans la même barre au lieu
 *  d'utiliser la barre de titre DocumentWindow. */
class WindowControlStrip : public juce::Component
{
public:
    WindowControlStrip() = default;

    void paint (juce::Graphics& g) override
    {
        const juce::Colour bgBase (0xff0f0f11);
        const juce::Colour bgHover (0xff2a2a2e);
        const juce::Colour iconColour (juce::Colours::white.withAlpha (0.9f));
        const juce::Colour closeHover (juce::Colour (0xffdd5544));

        for (int i = 0; i < numButtons; ++i)
        {
            auto r = juce::Rectangle<int> (i * buttonSize, 0, buttonSize, getHeight()).reduced (1);
            bool isHover = (hoverButton == i);
            g.setColour (isHover ? (i == 2 ? closeHover : bgHover) : bgBase);
            g.fillRoundedRectangle (r.toFloat(), 4.0f);

            auto iconArea = r.reduced (12).toFloat();
            g.setColour (i == 2 && isHover ? juce::Colours::white : iconColour);

            if (i == 0) // Minimise
            {
                float cy = iconArea.getCentreY();
                g.drawLine (iconArea.getX(), cy, iconArea.getRight(), cy, 1.5f);
            }
            else if (i == 1) // Maximise
            {
                auto sq = iconArea.reduced (2);
                g.drawRoundedRectangle (sq, 2.0f, 1.2f);
            }
            else if (i == 2) // Fermer
            {
                float t = 2.0f;
                g.drawLine (iconArea.getX(), iconArea.getY(), iconArea.getRight(), iconArea.getBottom(), t);
                g.drawLine (iconArea.getRight(), iconArea.getY(), iconArea.getX(), iconArea.getBottom(), t);
            }
        }
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        int idx = getButtonIndexAt (e.x, e.y);
        if (idx != hoverButton) { hoverButton = idx; repaint(); }
    }

    void mouseExit (const juce::MouseEvent&) override
    {
        if (hoverButton != -1) { hoverButton = -1; repaint(); }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        int idx = getButtonIndexAt (e.x, e.y);
        auto* dw = findParentComponentOfClass<juce::DocumentWindow>();
        if (dw == nullptr || idx < 0) return;
        if (idx == 0) dw->minimiseButtonPressed();
        else if (idx == 1) dw->maximiseButtonPressed();
        else if (idx == 2) dw->closeButtonPressed();
    }

    static constexpr int numButtons = 3;
    static constexpr int buttonSize = 40;
    static int getPreferredWidth() { return numButtons * buttonSize; }

private:
    int getButtonIndexAt (int x, int y) const
    {
        if (y < 0 || y >= getHeight()) return -1;
        int ix = 0;
        for (int i = 0; i < numButtons; ++i)
        {
            if (x >= ix && x < ix + buttonSize) return i;
            ix += buttonSize;
        }
        return -1;
    }

    int hoverButton = -1;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WindowControlStrip)
};
