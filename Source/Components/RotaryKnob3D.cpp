#include "RotaryKnob3D.h"
#include <cmath>

//==============================================================================
RotaryKnob3D::RotaryKnob3D()
{
    setInterceptsMouseClicks(true, false);
    setWantsKeyboardFocus(false);
}

void RotaryKnob3D::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Calculate angle based on value
    float angle = getAngleForValue(value);
    
    // Draw metallic knob
    drawMetallicKnob(g, bounds);
    
    // Draw specular highlight (rotates with knob)
    drawSpecularHighlight(g, bounds, angle);
    
    // Draw value indicator line
    drawValueIndicator(g, bounds, angle);
    
    // Draw center dot
    drawCenterDot(g, bounds);
}

void RotaryKnob3D::resized()
{
    repaint();
}

void RotaryKnob3D::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isLeftButtonDown())
    {
        isDragging = true;
        lastMousePos = e.getPosition();
        valueAtMouseDown = value;
        repaint();
    }
}

void RotaryKnob3D::mouseDrag(const juce::MouseEvent& e)
{
    if (isDragging && e.mods.isLeftButtonDown())
    {
        auto currentPos = e.getPosition();
        int deltaY = lastMousePos.y - currentPos.y;
        
        // Improved sensitivity: use linear scaling with reduced base sensitivity
        // This prevents jitter and makes control smoother
        double sensitivity = 0.003; // Reduced from 0.01 for smoother control
        double range = maxValue - minValue;
        double deltaValue = -deltaY * sensitivity * range; // Negative because up should increase value
        
        double newValue = juce::jlimit(minValue, maxValue, valueAtMouseDown + deltaValue);
        updateValue(newValue, true); // Update in real time with notification
        
        lastMousePos = currentPos;
    }
}

void RotaryKnob3D::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;
    repaint();
}

void RotaryKnob3D::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    double range = maxValue - minValue;
    double deltaValue = wheel.deltaY * range * 0.1;
    double newValue = juce::jlimit(minValue, maxValue, value + deltaValue);
    updateValue(newValue);
}

void RotaryKnob3D::setValue(double newValue)
{
    updateValue(juce::jlimit(minValue, maxValue, newValue), false);
}

void RotaryKnob3D::setRange(double min, double max)
{
    minValue = min;
    maxValue = max;
    updateValue(juce::jlimit(minValue, maxValue, value), false);
}

void RotaryKnob3D::setDefaultValue(double defaultValue)
{
    this->defaultValue = juce::jlimit(minValue, maxValue, defaultValue);
}

void RotaryKnob3D::setKnobSize(int size)
{
    knobSize = size;
    setSize(knobSize, knobSize);
    repaint();
}

void RotaryKnob3D::setMetallicColor(juce::Colour baseColor)
{
    metallicBaseColor = baseColor;
    repaint();
}

double RotaryKnob3D::getValueForPosition(juce::Point<float> pos) const
{
    auto bounds = getLocalBounds().toFloat();
    auto center = bounds.getCentre();
    
    float dx = pos.x - center.x;
    float dy = pos.y - center.y;
    float angle = std::atan2(dy, dx);
    
    // Normalize angle to 0-1 range (from -PI/2 to 3*PI/2, which is 270 degrees)
    float normalizedAngle = (angle + juce::MathConstants<float>::pi * 0.5f) / (juce::MathConstants<float>::pi * 2.0f);
    if (normalizedAngle < 0.0f) normalizedAngle += 1.0f;
    
    // Map to value range
    return minValue + normalizedAngle * (maxValue - minValue);
}

float RotaryKnob3D::getAngleForValue(double val) const
{
    // Map value to angle (-135° to +135° range, which is 270 degrees total)
    // -135° = minValue, 0° = middle, +135° = maxValue
    double normalized = (val - minValue) / (maxValue - minValue);
    // Convert to angle: -135° to +135° (in radians: -3π/4 to +3π/4)
    float angleRad = (float)(normalized * juce::MathConstants<float>::pi * 1.5f - juce::MathConstants<float>::pi * 0.75f);
    return angleRad;
}

void RotaryKnob3D::updateValue(double newValue, bool sendNotification)
{
    if (value != newValue)
    {
        value = newValue;
        repaint();
        
        if (sendNotification && onValueChange)
            onValueChange(value);
    }
}

void RotaryKnob3D::drawMetallicKnob(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Dark brushed-metal base color
    juce::Colour darkMetal = juce::Colour(0xFF2A2A2A); // Very dark gray for brushed metal
    juce::Colour darkerMetal = darkMetal.darker(0.4f);
    juce::Colour lighterMetal = darkMetal.brighter(0.15f);
    
    // Draw outer shadow (rack-mount depth effect - dark bottom)
    juce::ColourGradient outerShadowGradient(
        juce::Colours::black.withAlpha(0.5f), center.x, center.y + radius * 0.7f, // Dark at bottom
        juce::Colours::black.withAlpha(0.0f), center.x, center.y - radius * 0.7f, // Transparent at top
        false);
    g.setGradientFill(outerShadowGradient);
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2);
    
    // Draw main dark brushed-metal body with radial gradient
    juce::ColourGradient radialGradient(
        lighterMetal, center.x, center.y - radius * 0.3f, // Lighter at top
        darkerMetal, center.x, center.y + radius * 0.3f,  // Darker at bottom
        false);
    g.setGradientFill(radialGradient);
    g.fillEllipse(center.x - radius + 1, center.y - radius + 1, (radius - 1) * 2, (radius - 1) * 2);
    
    // Draw inset shadow (dark bottom) - creates recessed effect
    juce::ColourGradient insetDarkGradient(
        juce::Colours::black.withAlpha(0.4f), center.x, center.y + radius * 0.5f, // Dark at bottom
        juce::Colours::black.withAlpha(0.0f), center.x, center.y - radius * 0.3f, // Fade to transparent
        false);
    g.setGradientFill(insetDarkGradient);
    g.fillEllipse(center.x - radius + 3, center.y - radius + 3, (radius - 3) * 2, (radius - 3) * 2);
    
    // Draw inset highlight (light top) - creates recessed depth
    juce::ColourGradient insetLightGradient(
        juce::Colours::white.withAlpha(0.15f), center.x, center.y - radius * 0.5f, // Light at top
        juce::Colours::white.withAlpha(0.0f), center.x, center.y + radius * 0.2f,  // Fade to transparent
        false);
    g.setGradientFill(insetLightGradient);
    g.fillEllipse(center.x - radius + 3, center.y - radius + 3, (radius - 3) * 2, (radius - 3) * 2);
    
    // Draw brushed metal texture effect (subtle horizontal lines)
    g.setColour(juce::Colours::white.withAlpha(0.03f));
    for (int i = 0; i < 8; ++i)
    {
        float y = center.y - radius + (radius * 2.0f / 8.0f) * i;
        g.drawHorizontalLine((int)y, center.x - radius + 3, center.x + radius - 3);
    }
    
    // Draw inner bevel (raised center area)
    juce::ColourGradient innerGradient(
        lighterMetal.brighter(0.2f), center.x, center.y - radius * 0.4f, // Bright at top
        darkerMetal, center.x, center.y + radius * 0.4f,  // Dark at bottom
        false);
    g.setGradientFill(innerGradient);
    g.fillEllipse(center.x - radius * 0.65f, center.y - radius * 0.65f, radius * 1.3f, radius * 1.3f);
    
    // Draw outer rim highlight (top edge)
    g.setColour(juce::Colours::white.withAlpha(0.25f));
    g.drawEllipse(center.x - radius + 1, center.y - radius + 1, (radius - 1) * 2, (radius - 1) * 2, 1.5f);
    
    // Draw outer rim shadow (bottom edge) - rack-mount depth
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    juce::Path bottomArc;
    bottomArc.addCentredArc(center.x, center.y, radius - 1, radius - 1, 0.0f,
                            juce::MathConstants<float>::pi * 0.3f, juce::MathConstants<float>::pi * 0.7f, true);
    g.strokePath(bottomArc, juce::PathStrokeType(2.0f));
}

void RotaryKnob3D::drawSpecularHighlight(juce::Graphics& g, juce::Rectangle<float> bounds, float angle)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Calculate highlight position (top-left area, rotated with knob)
    float highlightRadius = radius * 0.35f;
    float highlightAngle = angle - juce::MathConstants<float>::pi * 0.25f; // Offset for top-left
    float highlightX = center.x + std::cos(highlightAngle) * highlightRadius;
    float highlightY = center.y + std::sin(highlightAngle) * highlightRadius;
    
    // Draw specular highlight dot (bright white spot)
    float highlightSize = radius * 0.15f;
    juce::ColourGradient highlightGradient(juce::Colours::white.withAlpha(0.9f), highlightX, highlightY,
                                          juce::Colours::white.withAlpha(0.0f), highlightX + highlightSize, highlightY, true);
    g.setGradientFill(highlightGradient);
    g.fillEllipse(highlightX - highlightSize, highlightY - highlightSize, highlightSize * 2, highlightSize * 2);
    
    // Draw secondary highlight (softer)
    float secondarySize = radius * 0.25f;
    juce::ColourGradient secondaryGradient(juce::Colours::white.withAlpha(0.4f), highlightX, highlightY,
                                          juce::Colours::white.withAlpha(0.0f), highlightX + secondarySize, highlightY, true);
    g.setGradientFill(secondaryGradient);
    g.fillEllipse(highlightX - secondarySize, highlightY - secondarySize, secondarySize * 2, secondarySize * 2);
}

void RotaryKnob3D::drawValueIndicator(juce::Graphics& g, juce::Rectangle<float> bounds, float angle)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Draw indicator line from center to edge
    float indicatorLength = radius * 0.7f;
    float endX = center.x + std::cos(angle) * indicatorLength;
    float endY = center.y + std::sin(angle) * indicatorLength;
    
    // Draw line with gradient (brighter at center, darker at edge)
    juce::ColourGradient lineGradient(juce::Colours::white, center.x, center.y,
                                     juce::Colour(0xFF888888), endX, endY, false);
    g.setGradientFill(lineGradient);
    g.drawLine(center.x, center.y, endX, endY, 2.5f);
    
    // Draw indicator dot at end
    g.setColour(juce::Colour(0xFFCCCCCC));
    g.fillEllipse(endX - 3, endY - 3, 6, 6);
    g.setColour(juce::Colours::black.withAlpha(0.3f));
    g.drawEllipse(endX - 3, endY - 3, 6, 6, 0.5f);
}

void RotaryKnob3D::drawCenterDot(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto center = bounds.getCentre();
    float dotRadius = 4.0f;
    
    // Draw center dot with gradient
    juce::ColourGradient dotGradient(juce::Colours::white.withAlpha(0.6f), center.x, center.y,
                                     juce::Colour(0xFF666666), center.x + dotRadius, center.y, true);
    g.setGradientFill(dotGradient);
    g.fillEllipse(center.x - dotRadius, center.y - dotRadius, dotRadius * 2, dotRadius * 2);
    
    // Draw center dot border
    g.setColour(juce::Colours::black.withAlpha(0.5f));
    g.drawEllipse(center.x - dotRadius, center.y - dotRadius, dotRadius * 2, dotRadius * 2, 1.0f);
}

