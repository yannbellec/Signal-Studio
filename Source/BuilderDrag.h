#pragma once

#include "Tools/Recording.h"
#include <JuceHeader.h>

namespace BuilderDrag
{
inline constexpr const char* kEegPrefix = "builder-eeg|";
inline constexpr const char* kDatasetPrefix = "builder-dataset|";
inline constexpr const char* kToolPrefix = "builder-tool|";
inline constexpr const char* kCardPrefix = "builder-card|";
inline constexpr const char* kLibraryFolderPrefix = "builder-lib-folder|";
inline constexpr const char* kLibraryToolPrefix = "builder-lib-tool|";

juce::String makeEegPayload (int recordingIndex, const juce::String& title);
juce::String makeDatasetPayload (int folderId, const juce::String& title);
juce::String makeToolPayload (const juce::String& builtinId,
                              const juce::String& title,
                              const juce::String& sbuilderPath);
juce::String makeCardPayload (const juce::String& cardId, const juce::String& title);
juce::String makeLibraryFolderPayload (const juce::String& categoryPath, const juce::String& title);
juce::String makeLibraryToolPayload (const juce::String& filePath, const juce::String& title);

bool parseEegPayload (const juce::String& text, int& recordingIndex, juce::String& title);
bool parseDatasetPayload (const juce::String& text, int& folderId, juce::String& title);
bool parseToolPayload (const juce::String& text,
                       juce::String& builtinId,
                       juce::String& title,
                       juce::String& sbuilderPath);
bool parseCardPayload (const juce::String& text, juce::String& cardId, juce::String& title);
bool parseLibraryFolderPayload (const juce::String& text,
                                juce::String& categoryPath,
                                juce::String& title);
bool parseLibraryToolPayload (const juce::String& text,
                              juce::String& filePath,
                              juce::String& title);

bool loadToolDefaultsFromSbuilder (const juce::File& file,
                                   juce::String& builtinId,
                                   juce::String& displayName,
                                   Recording::ToolInstance& defaults);
} // namespace BuilderDrag
