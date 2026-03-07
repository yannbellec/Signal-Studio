#include "SignalProcessorWindow.h"
#include "SignalProcessorLayout.h"

//==============================================================================

SignalProcessorWindow::MainTabContent::MainTabContent()
{
    // Make sure components are visible
    addAndMakeVisible(testContainer);
    addAndMakeVisible(testLevelMeter);
    addAndMakeVisible(testPlaceholder);
    addAndMakeVisible(testCircularTrack);
    addAndMakeVisible(skipLinkButton);

    // Initialisation du bouton Skip Link
    skipLinkButton.setButtonText("Skip to main content");
    skipLinkButton.setAccessible(true);
    skipLinkButton.setTooltip("Press Enter to skip to the main content area.");
    skipLinkButton.onClick = [this]() {
        // Since findNextFocusableComponent is not a standard JUCE API and caused issues,
        // we'll simply grab focus on the skipLinkButton itself for now.
        // A more advanced implementation for skipping to main content would involve iterating
        // through focusable components in the main area.
        skipLinkButton.grabKeyboardFocus();
    };

    // Make it visible only when focused by tab navigation
    skipLinkButton.setWantsKeyboardFocus(true);
    // Removed: setRepaintsOnMouseHover does not exist in juce::TextButton
    skipLinkButton.setColour(juce::TextButton::buttonColourId, juce::Colours::transparentBlack);
    skipLinkButton.setColour(juce::TextButton::textColourOffId, juce::Colours::transparentBlack);
}

void SignalProcessorWindow::MainTabContent::resized()
{
    auto area = getLocalBounds();

    // Layout for the "Skip to main content" button
    // It's usually off-screen and becomes visible on focus
    skipLinkButton.setBounds(area.removeFromTop(SignalProcessorLayout::getStandardHeight(SignalProcessorLayout::Small)).withX(0).withWidth(getWidth()));

    // Center the CircularTrack
    int circularTrackSize = SignalProcessorLayout::snapToGrid(400.0f);
    testCircularTrack.setBounds(area.getCentreX() - circularTrackSize / 2,
                                  area.getCentreY() - circularTrackSize / 2,
                                  circularTrackSize,
                                  circularTrackSize);

    // Position the GlassmorphismContainer to the left of the CircularTrack
    int containerWidth = SignalProcessorLayout::snapToGrid(200.0f);
    int containerHeight = SignalProcessorLayout::snapToGrid(150.0f);
    testContainer.setBounds(testCircularTrack.getX() - containerWidth - SignalProcessorLayout::gridUnit * 4,
                            testCircularTrack.getY(),
                            containerWidth,
                            containerHeight);

    // Position the VerticalLevelMeter to the right of the CircularTrack
    int meterWidth = SignalProcessorLayout::gridUnit * 2;
    int meterHeight = testCircularTrack.getHeight();
    testLevelMeter.setBounds(testCircularTrack.getRight() + SignalProcessorLayout::gridUnit * 4,
                             testCircularTrack.getY(),
                             meterWidth,
                             meterHeight);

    // Position the SkeletonPlaceholder over the entire tab content
    testPlaceholder.setBounds(getLocalBounds());
}
