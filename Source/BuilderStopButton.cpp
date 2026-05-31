#include "BuilderStopButton.h"

namespace
{
const juce::Colour kRedTop { 0xfff4bcbc };
const juce::Colour kRedBottom { 0xffe89090 };
const juce::Colour kRedDisabledTop { 0xff3a3234 };
const juce::Colour kRedDisabledBottom { 0xff2a2628 };
const juce::Colour kBorder { 0xffd07070 };
const juce::Colour kBorderDisabled { 0xff4a4448 };
} // namespace

BuilderStopButton::BuilderStopButton()
{
    setInterceptsMouseClicks (true, false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void BuilderStopButton::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const float scale = pressed_ && isEnabled() ? 0.96f : 1.0f;
    bounds = bounds.withSizeKeepingCentre (bounds.getWidth() * scale, bounds.getHeight() * scale);
    const float corner = 11.0f;

    const bool active = isEnabled();
    juce::Colour top = active ? (hovered_ ? kRedTop.brighter (0.05f) : kRedTop) : kRedDisabledTop;
    juce::Colour bottom = active ? (hovered_ ? kRedBottom.brighter (0.03f) : kRedBottom) : kRedDisabledBottom;

    g.setGradientFill (juce::ColourGradient (top, bounds.getTopLeft(), bottom, bounds.getBottomLeft(), false));
    g.fillRoundedRectangle (bounds, corner);

    if (active)
    {
        g.setColour (juce::Colours::white.withAlpha (0.2f));
        g.drawHorizontalLine ((int) bounds.getY() + 1, bounds.getX() + corner, bounds.getRight() - corner);
    }

    g.setColour (active ? kBorder.withAlpha (0.75f) : kBorderDisabled);
    g.drawRoundedRectangle (bounds.reduced (0.5f), corner, 1.0f);

    const float inset = bounds.getWidth() * 0.3f;
    const float x0 = bounds.getX() + inset;
    const float y0 = bounds.getY() + inset;
    const float x1 = bounds.getRight() - inset;
    const float y1 = bounds.getBottom() - inset;
    const float stroke = active ? 2.4f : 2.0f;

    g.setColour (active ? juce::Colour (0xff5c2828) : juce::Colour (0xff5a5a60));
    g.drawLine (x0, y0, x1, y1, stroke);
    g.drawLine (x1, y0, x0, y1, stroke);
}

void BuilderStopButton::mouseEnter (const juce::MouseEvent&)
{
    hovered_ = true;
    repaint();
}

void BuilderStopButton::mouseExit (const juce::MouseEvent&)
{
    hovered_ = false;
    pressed_ = false;
    repaint();
}

void BuilderStopButton::mouseDown (const juce::MouseEvent&)
{
    pressed_ = true;
    repaint();
}

void BuilderStopButton::mouseUp (const juce::MouseEvent& e)
{
    const bool wasPressed = pressed_;
    pressed_ = false;
    repaint();

    if (! isEnabled() || ! wasPressed || ! getLocalBounds().contains (e.getPosition()))
        return;

    if (onStopClicked)
        onStopClicked();
}
