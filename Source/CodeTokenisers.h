#pragma once

#include <juce_gui_extra/juce_gui_extra.h>

/** Couleurs proches du thème Dark+ de Visual Studio Code (syntaxe). */
juce::CodeEditorComponent::ColourScheme makeVsCodeDarkPlusColourScheme();

class PythonCodeTokeniser : public juce::CodeTokeniser
{
public:
    int readNextToken (juce::CodeDocument::Iterator& source) override;
    juce::CodeEditorComponent::ColourScheme getDefaultColourScheme() override;
};

class JsonCodeTokeniser : public juce::CodeTokeniser
{
public:
    int readNextToken (juce::CodeDocument::Iterator& source) override;
    juce::CodeEditorComponent::ColourScheme getDefaultColourScheme() override;
};
