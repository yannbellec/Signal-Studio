#include "FLStudioKnob.h"

//==============================================================================
FLStudioKnob::FLStudioKnob()
{
    setSize(80, 100); // 80px knob + 20px for label
    setOpaque(false); // Transparent background
    setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
}

void FLStudioKnob::paint(juce::Graphics& g)
{
    // Fill background for debugging (can be removed later)
    g.fillAll(juce::Colours::transparentBlack);
    
    auto bounds = getLocalBounds().toFloat();
    
    // Canvas area: 80x80px at the top
    juce::Rectangle<float> canvasBounds(0, 0, 80, 80);
    auto center = canvasBounds.getCentre();
    float radius = 40.0f; // Half of 80px
    
    // 1. Draw dark track arc from 225° to 315° (clockwise, gap at bottom)
    // 225° = -135° in radians, 315° = -45° in radians
    float trackStartAngle = -juce::MathConstants<float>::pi * 0.75f; // -135° (225°)
    float trackEndAngle = -juce::MathConstants<float>::pi * 0.25f; // -45° (315°)
    float arcRadius = 28.0f + 5.0f; // r=28px knob + stroke width
    
    juce::Path trackPath;
    trackPath.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.0f, 
                           trackStartAngle, trackEndAngle, true);
    g.setColour(juce::Colour(0xFF1A1A1A)); // #1a1a1a
    juce::PathStrokeType trackStroke(5.0f, juce::PathStrokeType::curved, 
                                     juce::PathStrokeType::rounded);
    g.strokePath(trackPath, trackStroke);
    
    // 2. Draw value arc from 225° to current angle
    float currentAngle = getAngleForValue(value);
    if (currentAngle < trackStartAngle)
        currentAngle = trackStartAngle;
    if (currentAngle > trackEndAngle)
        currentAngle = trackEndAngle;
    
    juce::Path valuePath;
    valuePath.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.0f,
                           trackStartAngle, currentAngle, true);
    g.setColour(juce::Colour(0xFF1E8FFF)); // #1e8fff
    g.strokePath(valuePath, trackStroke);
    
    // 3. Draw knob body as filled circle r=28px with radial-gradient
    float knobRadius = 28.0f;
    // Radial gradient: circle at 38% 32%, #585858 0%, #2a2a2a 40%, #0d0d0d 100%
    float gradientCenterX = canvasBounds.getX() + canvasBounds.getWidth() * 0.38f;  // 38% from left
    float gradientCenterY = canvasBounds.getY() + canvasBounds.getHeight() * 0.32f; // 32% from top
    float fullRadius = knobRadius * 2.0f;
    
    juce::Colour color0 = juce::Colour(0xFF585858); // #585858 at 0%
    juce::Colour color40 = juce::Colour(0xFF2A2A2A); // #2a2a2a at 40%
    juce::Colour color100 = juce::Colour(0xFF0D0D0D); // #0d0d0d at 100%
    
    // Create multi-stop radial gradient by layering concentric gradients
    // First: #585858 to #2a2a2a (0% to 40% of radius) - smaller, punchier hotspot
    float radius40 = fullRadius * 0.40f;
    juce::ColourGradient knobGradient1(color0, gradientCenterX, gradientCenterY,
                                      color40, gradientCenterX + radius40, gradientCenterY, true);
    g.setGradientFill(knobGradient1);
    g.fillEllipse(center.x - knobRadius, center.y - knobRadius, 
                 knobRadius * 2, knobRadius * 2);
    
    // Second: #2a2a2a to #0d0d0d (40% to 100% of radius)
    juce::ColourGradient knobGradient2(color40, gradientCenterX, gradientCenterY,
                                       color100, gradientCenterX + fullRadius, gradientCenterY, true);
    g.setGradientFill(knobGradient2);
    g.fillEllipse(center.x - knobRadius, center.y - knobRadius, 
                 knobRadius * 2, knobRadius * 2);
    
    // 4. Draw 11 tick marks as 1px lines, length 4px, at r=36px
    // Distributed evenly from 225° to 315° (clockwise, same range as track arc)
    float tickRadius = 36.0f;
    float tickLength = 4.0f;
    int numTicks = 11;
    
    // Tick marks use the same angular range as the track: 225° to 315° (clockwise)
    // 225° = -135° = -3π/4, 315° = -45° = -π/4
    float tickStartAngle = -juce::MathConstants<float>::pi * 0.75f; // -135° (225°)
    float tickEndAngle = -juce::MathConstants<float>::pi * 0.25f; // -45° (315°)
    float tickAngleRange = tickEndAngle - tickStartAngle; // 90° = π/2
    
    g.setColour(juce::Colour::fromFloatRGBA(1.0f, 1.0f, 1.0f, 0.15f)); // rgba(255,255,255,0.15)
    
    for (int i = 0; i < numTicks; ++i)
    {
        // Distribute ticks evenly from startAngle to endAngle (clockwise)
        float tickAngle = tickStartAngle + (tickAngleRange / (numTicks - 1)) * i;
        float tickStartX = center.x + std::cos(tickAngle) * tickRadius;
        float tickStartY = center.y + std::sin(tickAngle) * tickRadius;
        float tickEndX = center.x + std::cos(tickAngle) * (tickRadius + tickLength);
        float tickEndY = center.y + std::sin(tickAngle) * (tickRadius + tickLength);
        
        g.drawLine(tickStartX, tickStartY, tickEndX, tickEndY, 1.0f);
    }
    
    // 5. Draw indicator: 2px white line from center to center + direction * 16px
    //    with filled circle r=3px at center in #bbb
    float indicatorLength = 16.0f;
    float indicatorEndX = center.x + std::cos(currentAngle) * indicatorLength;
    float indicatorEndY = center.y + std::sin(currentAngle) * indicatorLength;
    
    // Draw center circle first (r=3px in #bbb)
    float centerCircleRadius = 3.0f;
    g.setColour(juce::Colour(0xFFBBBBBB)); // #bbb
    g.fillEllipse(center.x - centerCircleRadius, center.y - centerCircleRadius,
                 centerCircleRadius * 2, centerCircleRadius * 2);
    
    // Draw indicator line (2px white)
    g.setColour(juce::Colours::white);
    g.drawLine(center.x, center.y, indicatorEndX, indicatorEndY, 2.0f);
    
    // 6. Draw label below in Share Tech Mono 10px #888
    if (!labelText.isEmpty())
    {
        juce::Rectangle<float> labelBounds(0, 80, 80, 20);
        g.setColour(juce::Colour(0xFF888888)); // #888
        juce::Font labelFont(juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain);
        g.setFont(labelFont);
        g.drawText(labelText, labelBounds, juce::Justification::centred, true);
    }
}

void FLStudioKnob::resized()
{
    repaint();
}

void FLStudioKnob::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isLeftButtonDown())
    {
        isDragging = true;
        valueAtMouseDown = value;
    }
}

void FLStudioKnob::mouseDrag(const juce::MouseEvent& e)
{
    if (isDragging && e.mods.isLeftButtonDown())
    {
        // Handle drag with movementY only
        int deltaY = e.getDistanceFromDragStartY();
        
        double sensitivity = 0.005;
        double range = maxValue - minValue;
        double deltaValue = -deltaY * sensitivity * range; // Negative because up increases value
        
        double newValue = juce::jlimit(minValue, maxValue, valueAtMouseDown + deltaValue);
        updateValue(newValue, true);
    }
}

void FLStudioKnob::mouseUp(const juce::MouseEvent& e)
{
    isDragging = false;
}

void FLStudioKnob::setValue(double newValue, juce::NotificationType notification)
{
    newValue = juce::jlimit(minValue, maxValue, newValue);
    if (value != newValue)
    {
        value = newValue;
        repaint();
        
        if (notification == juce::sendNotification)
            notifyListeners();
    }
}

void FLStudioKnob::setRange(double newMin, double newMax)
{
    minValue = newMin;
    maxValue = newMax;
    value = juce::jlimit(minValue, maxValue, value);
    repaint();
}

void FLStudioKnob::setDefaultValue(double newDefault)
{
    defaultValue = juce::jlimit(minValue, maxValue, newDefault);
}

void FLStudioKnob::setLabel(const juce::String& newLabel)
{
    labelText = newLabel;
    repaint();
}

void FLStudioKnob::addListener(Listener* listener)
{
    listeners.add(listener);
}

void FLStudioKnob::removeListener(Listener* listener)
{
    listeners.remove(listener);
}

float FLStudioKnob::getAngleForValue(double val) const
{
    // Map value to angle: 225° (-135°) to 315° (-45°)
    double normalized = (val - minValue) / (maxValue - minValue);
    float startAngle = -juce::MathConstants<float>::pi * 0.75f; // -135° (225°)
    float endAngle = -juce::MathConstants<float>::pi * 0.25f; // -45° (315°)
    float angleRange = endAngle - startAngle;
    
    return startAngle + (float)(normalized * angleRange);
}

void FLStudioKnob::updateValue(double newValue, bool sendNotification)
{
    newValue = juce::jlimit(minValue, maxValue, newValue);
    if (value != newValue)
    {
        value = newValue;
        repaint();
        
        if (sendNotification)
            notifyListeners();
    }
}

void FLStudioKnob::notifyListeners()
{
    listeners.call([this](Listener& l) { l.knobValueChanged(this, value); });
}

