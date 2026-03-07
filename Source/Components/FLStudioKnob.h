#pragma once

#include <JuceHeader.h>

//==============================================================================
/**
    A self-contained FL Studio-style knob component.
    All drawing is done on a single 80x80px canvas.
*/
class FLStudioKnob : public juce::Component,
                      public juce::SettableTooltipClient
{
public:
    FLStudioKnob();
    ~FLStudioKnob() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;
    
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    
    // Value management
    void setValue(double newValue, juce::NotificationType notification = juce::sendNotification);
    double getValue() const { return value; }
    
    void setRange(double newMin, double newMax);
    void setDefaultValue(double newDefault);
    double getDefaultValue() const { return defaultValue; }
    
    // Label
    void setLabel(const juce::String& newLabel);
    juce::String getLabel() const { return labelText; }
    
    // Listener
    class Listener
    {
    public:
        virtual ~Listener() = default;
        virtual void knobValueChanged(FLStudioKnob* knob, double newValue) {}
    };
    
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    double value = 0.5;
    double minValue = 0.0;
    double maxValue = 1.0;
    double defaultValue = 0.5;
    
    juce::String labelText;
    
    bool isDragging = false;
    double valueAtMouseDown = 0.0;
    
    juce::ListenerList<Listener> listeners;
    
    float getAngleForValue(double val) const;
    void updateValue(double newValue, bool sendNotification = true);
    void notifyListeners();
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(FLStudioKnob)
};

