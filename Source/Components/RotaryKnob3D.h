#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    A 3D rotary knob component with metallic FL Studio-style appearance.
    Uses radial and conic gradients to simulate a shiny metallic surface with specular highlight.
*/
class RotaryKnob3D : public juce::Component,
                      public juce::SettableTooltipClient
{
public:
    RotaryKnob3D();
    ~RotaryKnob3D() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override;
    
    // Value management
    void setValue(double newValue);
    double getValue() const { return value; }
    
    void setRange(double minValue, double maxValue);
    void setDefaultValue(double defaultValue);
    
    // Appearance
    void setKnobSize(int size);
    void setMetallicColor(juce::Colour baseColor);
    
    // Callbacks
    std::function<void(double)> onValueChange;

private:
    double value = 0.5;
    double minValue = 0.0;
    double maxValue = 1.0;
    double defaultValue = 0.5;
    
    int knobSize = 60;
    juce::Colour metallicBaseColor = juce::Colour(0xFF4A4A4A);
    
    bool isDragging = false;
    juce::Point<int> lastMousePos;
    
    double valueAtMouseDown = 0.0;
    
    // Helper methods
    double getValueForPosition(juce::Point<float> pos) const;
    float getAngleForValue(double val) const;
    void updateValue(double newValue, bool sendNotification = true);
    
    // Drawing methods
    void drawMetallicKnob(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawSpecularHighlight(juce::Graphics& g, juce::Rectangle<float> bounds, float angle);
    void drawValueIndicator(juce::Graphics& g, juce::Rectangle<float> bounds, float angle);
    void drawCenterDot(juce::Graphics& g, juce::Rectangle<float> bounds);
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RotaryKnob3D)
};

