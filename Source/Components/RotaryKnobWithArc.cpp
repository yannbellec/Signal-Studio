#include "RotaryKnobWithArc.h"
#include <cmath>

//==============================================================================
RotaryKnobWithArc::RotaryKnobWithArc()
{
    setInterceptsMouseClicks(true, false);
    setWantsKeyboardFocus(false);
}

void RotaryKnobWithArc::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Calculate angles
    float minAngle = getAngleForValue(minValue);
    float currentAngle = getAngleForValue(value);
    
    // Draw drop-shadow glow effect (FL Studio style) - behind everything
    drawDropShadowGlow(g, bounds);
    
    // Draw knob base
    drawKnobBase(g, bounds);
    
    // Draw tick marks around the knob
    drawTickMarks(g, bounds, currentAngle);
    
    // Draw colored arc from min position to current value
    drawColoredArc(g, bounds, currentAngle);
    
    // Draw value indicator line
    drawValueIndicator(g, bounds, currentAngle);
    
    // Draw center dot
    drawCenterDot(g, bounds);
}

void RotaryKnobWithArc::resized()
{
    repaint();
}

void RotaryKnobWithArc::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isLeftButtonDown())
    {
        isDragging = true;
        lastMousePos = e.getPosition();
        valueAtMouseDown = value;
        repaint();
    }
}

void RotaryKnobWithArc::mouseDrag(const juce::MouseEvent& e)
{
    if (isDragging && e.mods.isLeftButtonDown())
    {
        auto currentPos = e.getPosition();
        int deltaY = lastMousePos.y - currentPos.y;
        
        // Update last position immediately to prevent accumulation
        lastMousePos = currentPos;
        
        // Use a smoother calculation: accumulate delta from initial position
        // This prevents jitter and makes the control more predictable
        int totalDeltaY = e.getPosition().y - e.getMouseDownPosition().y;
        
        // Sensitivity: adjust based on knob size for consistent feel
        double sensitivity = 0.008; // Optimized sensitivity
        double range = maxValue - minValue;
        
        // Calculate new value based on total movement from mouse down
        double deltaValue = -totalDeltaY * sensitivity * range; // Negative because up should increase value
        double newValue = juce::jlimit(minValue, maxValue, valueAtMouseDown + deltaValue);
        
        updateValue(newValue, true);
    }
}

void RotaryKnobWithArc::mouseUp(const juce::MouseEvent&)
{
    isDragging = false;
    repaint();
}

void RotaryKnobWithArc::mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails& wheel)
{
    double range = maxValue - minValue;
    double deltaValue = wheel.deltaY * range * 0.1;
    double newValue = juce::jlimit(minValue, maxValue, value + deltaValue);
    updateValue(newValue);
}

void RotaryKnobWithArc::setValue(double newValue)
{
    updateValue(juce::jlimit(minValue, maxValue, newValue), false);
}

void RotaryKnobWithArc::setRange(double min, double max)
{
    minValue = min;
    maxValue = max;
    updateValue(juce::jlimit(minValue, maxValue, value), false);
}

void RotaryKnobWithArc::setDefaultValue(double defaultValue)
{
    this->defaultValue = juce::jlimit(minValue, maxValue, defaultValue);
}

void RotaryKnobWithArc::setKnobSize(int size)
{
    knobSize = size;
    setSize(knobSize, knobSize);
    repaint();
}

void RotaryKnobWithArc::setArcColor(juce::Colour color)
{
    arcColor = color;
    repaint();
}

void RotaryKnobWithArc::setArcThickness(float thickness)
{
    arcThickness = thickness;
    repaint();
}

float RotaryKnobWithArc::getAngleForValue(double val) const
{
    // Map value to angle starting from 0.75 * Math.PI (135° or 7h position)
    // Value range: minValue to maxValue maps to startAngle to (startAngle - 270°)
    double normalized = (val - minValue) / (maxValue - minValue);
    // Start at 0.75 * Math.PI (135°), sweep 270° clockwise to -135° (or 225° in positive rotation)
    // For clockwise sweep: startAngle - (normalized * 270°)
    float startAngle = juce::MathConstants<float>::pi * 0.75f; // 135° (7h)
    float angleRange = juce::MathConstants<float>::pi * 1.5f; // 270° total range
    float angleRad = startAngle - (float)(normalized * angleRange); // Clockwise from 7h
    return angleRad;
}

void RotaryKnobWithArc::updateValue(double newValue, bool sendNotification)
{
    if (value != newValue)
    {
        value = newValue;
        repaint();
        
        if (sendNotification && onValueChange)
            onValueChange(value);
    }
}

void RotaryKnobWithArc::drawKnobBase(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Outer circle color: #2a2a2a
    juce::Colour outerColor = juce::Colour(0xFF2A2A2A);
    // Inner circle color: #1e1e1e (slightly darker)
    juce::Colour innerColor = juce::Colour(0xFF1E1E1E);
    
    // Draw outer circle (#2a2a2a) - Level 1
    g.setColour(outerColor);
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2);
    
    // Add radial gradient: radial-gradient(circle at 36% 30%, #4e4e4e 0%, #252525 35%, #111111 100%)
    // Gradient center at 36% width, 30% height (from top-left)
    float gradientCenterX = bounds.getX() + bounds.getWidth() * 0.36f;  // 36% from left
    float gradientCenterY = bounds.getY() + bounds.getHeight() * 0.30f; // 30% from top
    float fullRadius = radius * 2.0f; // Full diameter for 100%
    
    juce::Colour color0 = juce::Colour(0xFF4E4E4E); // #4e4e4e at 0%
    juce::Colour color35 = juce::Colour(0xFF252525); // #252525 at 35%
    juce::Colour color100 = juce::Colour(0xFF111111); // #111111 at 100%
    
    // Create multi-stop radial gradient by layering concentric gradients
    // First: #4e4e4e to #252525 (0% to 35% of radius)
    float radius35 = fullRadius * 0.35f;
    juce::ColourGradient radialGradient1(
        color0, gradientCenterX, gradientCenterY,
        color35, gradientCenterX + radius35, gradientCenterY, true);
    g.setGradientFill(radialGradient1);
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2);
    
    // Second: #252525 to #111111 (35% to 100% of radius)
    juce::ColourGradient radialGradient2(
        color35, gradientCenterX, gradientCenterY,
        color100, gradientCenterX + fullRadius, gradientCenterY, true);
    g.setGradientFill(radialGradient2);
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2);
    
    // Simulate box-shadow: inset 0 -3px 6px #000 (dark shadow at bottom)
    // This creates the effect of light coming from top, shadow at bottom
    juce::ColourGradient bottomInsetShadow(
        juce::Colours::black.withAlpha(0.6f), center.x, center.y + radius * 0.4f, // Dark at bottom
        juce::Colours::black.withAlpha(0.0f), center.x, center.y - radius * 0.2f, // Fade upward
        false);
    g.setGradientFill(bottomInsetShadow);
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2);
    
    // Simulate box-shadow: inset 0 3px 4px #555 (lighter shadow at top)
    // This creates a subtle highlight at the top edge
    juce::ColourGradient topInsetShadow(
        juce::Colour(0xFF555555).withAlpha(0.4f), center.x, center.y - radius * 0.3f, // Lighter at top
        juce::Colour(0xFF555555).withAlpha(0.0f), center.x, center.y + radius * 0.1f, // Fade downward
        false);
    g.setGradientFill(topInsetShadow);
    g.fillEllipse(center.x - radius, center.y - radius, radius * 2, radius * 2);
    
    // Draw inner circle (#1e1e1e) - Level 2 (slightly smaller for depth effect)
    float innerRadius = radius * 0.85f; // Slightly smaller to create depth
    g.setColour(innerColor);
    g.fillEllipse(center.x - innerRadius, center.y - innerRadius, innerRadius * 2, innerRadius * 2);
    
    // Add subtle inset shadows to inner circle for more depth
    juce::ColourGradient innerBottomShadow(
        juce::Colours::black.withAlpha(0.5f), center.x, center.y + innerRadius * 0.4f,
        juce::Colours::black.withAlpha(0.0f), center.x, center.y - innerRadius * 0.2f,
        false);
    g.setGradientFill(innerBottomShadow);
    g.fillEllipse(center.x - innerRadius, center.y - innerRadius, innerRadius * 2, innerRadius * 2);
    
    juce::ColourGradient innerTopShadow(
        juce::Colour(0xFF444444).withAlpha(0.3f), center.x, center.y - innerRadius * 0.3f,
        juce::Colour(0xFF444444).withAlpha(0.0f), center.x, center.y + innerRadius * 0.1f,
        false);
    g.setGradientFill(innerTopShadow);
    g.fillEllipse(center.x - innerRadius, center.y - innerRadius, innerRadius * 2, innerRadius * 2);
    
    // Draw subtle border between outer and inner circles for definition
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawEllipse(center.x - innerRadius, center.y - innerRadius, innerRadius * 2, innerRadius * 2, 1.0f);
}

void RotaryKnobWithArc::drawTickMarks(juce::Graphics& g, juce::Rectangle<float> bounds, float currentAngle)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Tick mark properties: 11 radial lines of 3px length at r=42px, very discreet
    float tickLength = 3.0f; // 3px length
    float tickWidth = 1.0f;
    float tickRadius = 42.0f; // Position ticks at r=42px from center
    juce::Colour tickColor = juce::Colour(0xFF333333).withAlpha(0.25f); // #333 with 25% opacity for normal ticks
    juce::Colour activeTickColor = juce::Colour(0xFF555555).withAlpha(0.45f); // #555 with 45% opacity for active ticks
    
    // Number of tick marks
    int numTicks = 11;
    
    // Angle range: starting from 0.75 * Math.PI (135° or 7h), sweeping 270° clockwise
    float startAngle = juce::MathConstants<float>::pi * 0.75f; // 135° (7h position)
    float endAngle = startAngle - juce::MathConstants<float>::pi * 1.5f; // -135° (or 225° in positive rotation)
    float angleRange = juce::MathConstants<float>::pi * 1.5f; // 270° total range
    
    for (int i = 0; i < numTicks; ++i)
    {
        // Calculate angle for this tick (distributed evenly from startAngle to endAngle, clockwise)
        float tickAngle = startAngle - (angleRange / (numTicks - 1)) * i;
        
        // Calculate start position on circle (where tick begins)
        float tickStartX = center.x + std::cos(tickAngle) * tickRadius;
        float tickStartY = center.y + std::sin(tickAngle) * tickRadius;
        
        // Calculate end position (tick extends outward by 4px)
        float tickEndX = center.x + std::cos(tickAngle) * (tickRadius + tickLength);
        float tickEndY = center.y + std::sin(tickAngle) * (tickRadius + tickLength);
        
        // Determine if this tick is in the active zone (3 ticks around current value)
        float angleDiff = std::abs(tickAngle - currentAngle);
        // Handle wrap-around (if angle difference > 180°, use the shorter path)
        if (angleDiff > juce::MathConstants<float>::pi)
            angleDiff = juce::MathConstants<float>::twoPi - angleDiff;
        
        // Consider tick active if within range of 3 ticks (approximately 1.5 tick spacing on each side)
        float tickSpacing = angleRange / (numTicks - 1);
        bool isActive = angleDiff < tickSpacing * 1.5f; // 3 ticks active zone (1.5 spacing on each side)
        
        // Set color: #555 for active ticks (3 ticks), #333 for others
        g.setColour(isActive ? activeTickColor : tickColor);
        
        // Draw tick mark as a radial line (4px long)
        g.drawLine(tickStartX, tickStartY, tickEndX, tickEndY, tickWidth);
    }
}

void RotaryKnobWithArc::drawColoredArc(juce::Graphics& g, juce::Rectangle<float> bounds, float currentAngle)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Arc radius: slightly larger than the knob base
    float arcRadius = radius - 8.0f;
    
    // Start angle: 0.75 * Math.PI (135° or 7h position)
    float startAngle = juce::MathConstants<float>::pi * 0.75f;
    // End angle for full range: startAngle - 270° (clockwise sweep)
    float fullRangeEndAngle = startAngle - juce::MathConstants<float>::pi * 1.5f; // -135° or 225° in positive rotation
    
    // Draw inactive track arc (full range from min to max) - behind the active arc
    juce::Path inactiveTrackPath;
    inactiveTrackPath.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.0f, startAngle, fullRangeEndAngle, true);
    
    // Draw inactive track in #1a3a55 with 5px thickness and rounded caps
    juce::Colour inactiveTrackColor = juce::Colour(0xFF1A3A55); // #1a3a55
    g.setColour(inactiveTrackColor);
    g.strokePath(inactiveTrackPath, juce::PathStrokeType(5.0f, 
                                                         juce::PathStrokeType::JointStyle::curved,
                                                         juce::PathStrokeType::EndCapStyle::rounded));
    
    // Draw active arc (from startAngle to current value) - on top of inactive track
    float activeEndAngle = currentAngle;
    
    // Since we're drawing clockwise from startAngle (7h), activeEndAngle should be <= startAngle
    // getAngleForValue already returns angles in the range [startAngle, startAngle - 270°]
    // So activeEndAngle will always be <= startAngle, which is correct for clockwise drawing
    
    // Create active arc path (clockwise from startAngle to activeEndAngle)
    juce::Path activeArcPath;
    activeArcPath.addCentredArc(center.x, center.y, arcRadius, arcRadius, 0.0f, startAngle, activeEndAngle, true);
    
    // Draw active arc with accent color, 5px thickness and rounded caps
    g.setColour(arcColor);
    g.strokePath(activeArcPath, juce::PathStrokeType(5.0f, 
                                                     juce::PathStrokeType::JointStyle::curved,
                                                     juce::PathStrokeType::EndCapStyle::rounded));
}

void RotaryKnobWithArc::drawValueIndicator(juce::Graphics& g, juce::Rectangle<float> bounds, float angle)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // Draw circle at center (4px diameter = 2px radius) in #cccccc
    float circleRadius = 2.0f; // 4px diameter
    g.setColour(juce::Colour(0xFFCCCCCC)); // #cccccc
    g.fillEllipse(center.x - circleRadius, center.y - circleRadius, 
                 circleRadius * 2, circleRadius * 2);
    
    // Draw line from center to centerX + cos(angle) * radius * 0.38, width 2px #ffffff
    float endX = center.x + std::cos(angle) * radius * 0.38f;
    float endY = center.y + std::sin(angle) * radius * 0.38f;
    
    g.setColour(juce::Colour(0xFFFFFFFF)); // #ffffff
    g.drawLine(center.x, center.y, endX, endY, 2.0f);
}

void RotaryKnobWithArc::drawCenterDot(juce::Graphics& g, juce::Rectangle<float> bounds)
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

void RotaryKnobWithArc::drawDropShadowGlow(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
    
    // FL Studio style drop-shadow: filter: drop-shadow(0 0 6px rgba(30,144,255,0.5))
    // This creates a blue glow around the knob
    float blurRadius = 6.0f; // 6px blur
    juce::Colour glowColor = juce::Colour::fromFloatRGBA(0.118f, 0.565f, 1.0f, 0.5f); // rgba(30,144,255,0.5) - DodgerBlue with 50% opacity
    
    // Draw multiple concentric circles with decreasing opacity to simulate blur
    // This approximates the drop-shadow effect
    int numLayers = 8; // Number of layers for smooth blur effect
    for (int i = numLayers; i > 0; --i)
    {
        float layerRadius = radius + (blurRadius * (float)i / (float)numLayers);
        float layerAlpha = (0.5f * (float)i / (float)numLayers); // Fade out from center
        
        juce::Colour layerColor = glowColor.withAlpha(layerAlpha);
        g.setColour(layerColor);
        g.drawEllipse(center.x - layerRadius, center.y - layerRadius, 
                     layerRadius * 2, layerRadius * 2, 2.0f);
    }
    
    // Additional soft fill for stronger glow effect
    juce::ColourGradient glowGradient(
        glowColor.withAlpha(0.3f), center.x, center.y,
        glowColor.withAlpha(0.0f), center.x + radius + blurRadius, center.y, true);
    g.setGradientFill(glowGradient);
    g.fillEllipse(center.x - radius - blurRadius, center.y - radius - blurRadius,
                 (radius + blurRadius) * 2, (radius + blurRadius) * 2);
}

