#include "BuilderRunButton.h"

namespace
{
const juce::Colour kBlueTop { 0xffb8d4fa };
const juce::Colour kBlueBottom { 0xff7eb0e8 };
const juce::Colour kBlueRunningTop { 0xff9ec8f4 };
const juce::Colour kBlueRunningBottom { 0xff6a9ed4 };
const juce::Colour kBorder { 0xff5a8cc8 };
const juce::Colour kText { 0xff1e3a5c };
} // namespace

BuilderRunButton::BuilderRunButton()
{
    setInterceptsMouseClicks (true, false);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void BuilderRunButton::setRunning (const bool running)
{
    if (running_ == running)
        return;
    running_ = running;
    if (running_)
    {
        successFlash_ = 0.0f;
        startTimerHz (60);
    }
    else
    {
        successFlash_ = 1.0f;
        startTimerHz (60);
    }
    repaint();
}

void BuilderRunButton::timerCallback()
{
    const float hoverTarget = hovered_ ? 1.0f : 0.0f;
    const float pressTarget = pressed_ ? 1.0f : 0.0f;
    bool animating = false;

    if (std::abs (hoverAnim_ - hoverTarget) > 0.02f)
    {
        hoverAnim_ += (hoverTarget - hoverAnim_) * 0.22f;
        animating = true;
    }
    else
        hoverAnim_ = hoverTarget;

    if (std::abs (pressAnim_ - pressTarget) > 0.02f)
    {
        pressAnim_ += (pressTarget - pressAnim_) * 0.35f;
        animating = true;
    }
    else
        pressAnim_ = pressTarget;

    if (running_)
    {
        runPulse_ += 0.08f;
        spinnerAngle_ += 0.14f;
        animating = true;
    }
    else if (successFlash_ > 0.02f)
    {
        successFlash_ *= 0.88f;
        animating = true;
    }
    else
        successFlash_ = 0.0f;

    repaint();
    if (! animating && ! running_)
        stopTimer();
}

void BuilderRunButton::resized() {}

void BuilderRunButton::mouseEnter (const juce::MouseEvent&)
{
    hovered_ = true;
    startTimerHz (60);
}

void BuilderRunButton::mouseExit (const juce::MouseEvent&)
{
    hovered_ = false;
    pressed_ = false;
    startTimerHz (60);
}

void BuilderRunButton::mouseDown (const juce::MouseEvent&)
{
    pressed_ = true;
    startTimerHz (60);
}

void BuilderRunButton::mouseUp (const juce::MouseEvent& e)
{
    const bool wasPressed = pressed_;
    pressed_ = false;
    if (wasPressed && getLocalBounds().contains (e.getPosition()) && ! running_)
    {
        if (onRunClicked)
            onRunClicked();
    }
    startTimerHz (60);
}

void BuilderRunButton::drawSpinner (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour) const
{
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.3f;
    const auto c = area.getCentre();
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, r, r, 0.0f, spinnerAngle_, spinnerAngle_ + juce::MathConstants<float>::twoPi * 0.7f, true);
    g.setColour (colour.withAlpha (0.9f));
    g.strokePath (arc, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void BuilderRunButton::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    const float scale = 1.0f - pressAnim_ * 0.025f;
    bounds = bounds.withSizeKeepingCentre (bounds.getWidth() * scale, bounds.getHeight() * scale);
    const float corner = 11.0f;

    juce::Colour top = running_ ? kBlueRunningTop : kBlueTop;
    juce::Colour bottom = running_ ? kBlueRunningBottom : kBlueBottom;
    if (hovered_ && ! running_)
    {
        top = top.brighter (0.06f);
        bottom = bottom.brighter (0.04f);
    }

    juce::ColourGradient grad (top, bounds.getTopLeft(), bottom, bounds.getBottomLeft(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (bounds, corner);

    g.setColour (juce::Colours::white.withAlpha (0.22f + hoverAnim_ * 0.08f));
    g.drawHorizontalLine ((int) bounds.getY() + 1, bounds.getX() + corner, bounds.getRight() - corner);

    g.setColour (kBorder.withAlpha (0.55f + hoverAnim_ * 0.2f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), corner, 1.0f);

    auto textArea = bounds.reduced (6.0f, 4.0f);
    if (running_)
    {
        auto spinnerArea = textArea.removeFromLeft (textArea.getHeight());
        drawSpinner (g, spinnerArea, kText);
        textArea.removeFromLeft (4.0f);
    }

    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.setColour (kText);
    const juce::String label = running_ ? "Running" : "Run";
    g.drawText (label, textArea, juce::Justification::centred, true);
}
