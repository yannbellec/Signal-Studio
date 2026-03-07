#include "RotaryKnobContainer.h"

//==============================================================================
RotaryKnobContainer::RotaryKnobContainer()
{
    addAndMakeVisible(knob);
    knob.setKnobSize(knobSize);
    setSize(containerWidth, containerHeight);
    
    // Container should not intercept mouse clicks - let the knob handle them
    setInterceptsMouseClicks(false, true); // false for clicks, true for children
}

void RotaryKnobContainer::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    
    // Draw panel background with rounded corners
    g.setColour(panelColor);
    g.fillRoundedRectangle(bounds, borderRadius);
    
    // Subtle inset shadow: box-shadow: inset 0 1px 3px rgba(0,0,0,0.9), inset 0 -1px 1px rgba(255,255,255,0.03)
    // Top inset shadow (dark at top)
    juce::ColourGradient topInsetShadow(
        juce::Colours::black.withAlpha(0.9f), bounds.getX() + bounds.getWidth() * 0.5f, bounds.getY() + 1.0f,
        juce::Colours::black.withAlpha(0.0f), bounds.getX() + bounds.getWidth() * 0.5f, bounds.getY() + 4.0f,
        false);
    g.setGradientFill(topInsetShadow);
    g.fillRoundedRectangle(bounds, borderRadius);
    
    // Bottom inset highlight (subtle light at bottom)
    juce::ColourGradient bottomInsetHighlight(
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.03f), bounds.getX() + bounds.getWidth() * 0.5f, bounds.getBottom() - 1.0f,
        juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.0f), bounds.getX() + bounds.getWidth() * 0.5f, bounds.getBottom() - 2.0f,
        false);
    g.setGradientFill(bottomInsetHighlight);
    g.fillRoundedRectangle(bounds, borderRadius);
    
    // Draw label if present
    if (!labelText.isEmpty())
    {
        g.setColour(labelColor);
        
        // Use system monospaced font (closest to Share Tech Mono)
        juce::Font labelFont(juce::Font::getDefaultMonospacedFontName(), 9.0f, juce::Font::plain);
        
        // Label area: bottom 20px of container
        juce::Rectangle<float> labelBounds(
            bounds.getX(),
            bounds.getBottom() - 20.0f,
            bounds.getWidth(),
            20.0f
        );
        
        g.setFont(labelFont);
        g.drawText(labelText, labelBounds, juce::Justification::centred, true);
    }
}

void RotaryKnobContainer::resized()
{
    // Position knob at the top, centered horizontally
    int knobX = (getWidth() - knobSize) / 2;
    int knobY = 0;
    knob.setBounds(knobX, knobY, knobSize, knobSize);
}

void RotaryKnobContainer::setLabel(const juce::String& label)
{
    labelText = label;
    repaint();
}

