#include "BuilderRunToolbar.h"

namespace
{
constexpr int kPadH = 12;
constexpr int kPadV = 9;
constexpr int kGap = 14;
constexpr float kBarCorner = 18.0f;
} // namespace

BuilderRunToolbar::BuilderRunToolbar()
{
    addAndMakeVisible (runButton_);
    addAndMakeVisible (stopButton_);

    runButton_.onRunClicked = [this]
    {
        if (onRunClicked)
            onRunClicked();
    };

    stopButton_.onStopClicked = [this]
    {
        if (onStopClicked)
            onStopClicked();
    };
}

void BuilderRunToolbar::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();

    juce::ColourGradient barGrad (juce::Colour (0xff141418),
                                  bounds.getTopLeft(),
                                  juce::Colour (0xff08080a),
                                  bounds.getBottomRight(),
                                  false);
    g.setGradientFill (barGrad);
    g.fillRoundedRectangle (bounds, kBarCorner);

    g.setColour (juce::Colour (0xff323238).withAlpha (0.9f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), kBarCorner, 1.0f);

    g.setColour (juce::Colours::white.withAlpha (0.04f));
    g.drawHorizontalLine ((int) bounds.getY() + 1, bounds.getX() + 14.0f, bounds.getRight() - 14.0f);
}

void BuilderRunToolbar::resized()
{
    auto area = getLocalBounds().reduced (kPadH, kPadV);
    const int stopSz = BuilderStopButton::preferredSize;
    stopButton_.setBounds (area.removeFromRight (stopSz).withSizeKeepingCentre ((float) stopSz, (float) stopSz));
    area.removeFromRight (kGap);
    runButton_.setBounds (area);
}

void BuilderRunToolbar::setRunning (const bool running)
{
    runButton_.setRunning (running);
    stopButton_.setEnabled (running);
    stopButton_.repaint();
}
