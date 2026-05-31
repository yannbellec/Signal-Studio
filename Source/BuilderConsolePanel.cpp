#include "BuilderConsolePanel.h"

namespace
{
const juce::Colour kBg { 0xff121214 };
const juce::Colour kEditorBg { 0xff0c0c0e };
} // namespace

BuilderConsolePanel::BuilderConsolePanel()
{
    addAndMakeVisible (logEditor_);
    logEditor_.setMultiLine (true);
    logEditor_.setReadOnly (true);
    logEditor_.setScrollbarsShown (true);
    logEditor_.setCaretVisible (false);
    logEditor_.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 11.0f, juce::Font::plain));
    logEditor_.setColour (juce::TextEditor::backgroundColourId, kEditorBg);
    logEditor_.setColour (juce::TextEditor::textColourId, juce::Colour (0xffd8d8dc));
    logEditor_.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);

    addAndMakeVisible (clearButton_);
    clearButton_.onClick = [this] { clearLog(); };
}

void BuilderConsolePanel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
}

void BuilderConsolePanel::resized()
{
    auto area = getLocalBounds().reduced (8);
    clearButton_.setBounds (area.removeFromTop (24).removeFromRight (64));
    area.removeFromTop (4);
    logEditor_.setBounds (area);
}

void BuilderConsolePanel::setLogText (const juce::String& text)
{
    logEditor_.setText (text, false);
    logEditor_.moveCaretToEnd();
}

void BuilderConsolePanel::appendLogText (const juce::String& chunk)
{
    logEditor_.moveCaretToEnd();
    logEditor_.insertTextAtCaret (chunk);
    logEditor_.moveCaretToEnd();
}

void BuilderConsolePanel::clearLog()
{
    logEditor_.clear();
}
