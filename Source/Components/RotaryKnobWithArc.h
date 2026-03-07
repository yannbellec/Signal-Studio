#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    A rotary knob component with a colored arc overlay showing the value range.
    The arc is drawn from the minimum position to the current value.
*/
class RotaryKnobWithArc : public juce::Component,
                          public juce::SettableTooltipClient
{
public:
    RotaryKnobWithArc();
    ~RotaryKnobWithArc() override = default;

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
    void setArcColor(juce::Colour color); // Set the accent color for the arc (blue, red, orange, or green)
    void setArcThickness(float thickness); // Set the arc stroke thickness (default 4px)
    
    // Callbacks
    std::function<void(double)> onValueChange;

private:
    double value = 0.5;
    double minValue = 0.0;
    double maxValue = 1.0;
    double defaultValue = 0.5;
    
    int knobSize = 80;
    juce::Colour arcColor = juce::Colour(0xFF4DA3FF); // Default blue accent
    float arcThickness = 4.0f;
    
    bool isDragging = false;
    juce::Point<int> lastMousePos;
    double valueAtMouseDown = 0.0;
    
    // Helper methods
    float getAngleForValue(double val) const;
    void updateValue(double newValue, bool sendNotification = true);
    
    // Drawing methods
    void drawKnobBase(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawTickMarks(juce::Graphics& g, juce::Rectangle<float> bounds, float currentAngle);
    void drawColoredArc(juce::Graphics& g, juce::Rectangle<float> bounds, float currentAngle);
    void drawValueIndicator(juce::Graphics& g, juce::Rectangle<float> bounds, float angle);
    void drawCenterDot(juce::Graphics& g, juce::Rectangle<float> bounds);
    void drawDropShadowGlow(juce::Graphics& g, juce::Rectangle<float> bounds);
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(RotaryKnobWithArc)
};

