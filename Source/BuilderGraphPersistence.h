#pragma once

#include "BuilderGraph.h"
#include <JuceHeader.h>

/** Save/load BUILDER canvas graphs as `.sbuilder` JSON (`signal-studio.builder-graph`). */
namespace BuilderGraphPersistence
{
inline constexpr const char* kFormatId = "signal-studio.builder-graph";
inline constexpr int kFormatVersion = 1;

struct DocumentMeta
{
    juce::String name;
    juce::String description;
    int recordingIndex = 0;
};

juce::var graphToVar (const BuilderGraph& graph, const DocumentMeta& meta = {});
bool graphFromVar (BuilderGraph& graph, const juce::var& root, juce::String& errorOut, DocumentMeta* metaOut = nullptr);

bool saveToFile (const BuilderGraph& graph, const juce::File& file, juce::String& errorOut, const DocumentMeta& meta = {});
bool loadFromFile (BuilderGraph& graph, const juce::File& file, juce::String& errorOut, DocumentMeta* metaOut = nullptr);
} // namespace BuilderGraphPersistence
