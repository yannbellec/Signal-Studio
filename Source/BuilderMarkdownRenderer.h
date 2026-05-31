#pragma once

#include <JuceHeader.h>
#include <vector>

/** Lightweight GitHub-flavored markdown layout for BUILDER card guides. */
namespace BuilderMarkdownRenderer
{
struct LayoutResult
{
    int totalHeight = 0;
};

LayoutResult layout (const juce::String& markdown, int widthPx);
void paint (juce::Graphics& g, const juce::String& markdown, int widthPx, int yOrigin);
} // namespace BuilderMarkdownRenderer
