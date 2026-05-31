#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>

/** BUILDER Files library: on-disk folder plus in-memory "loaded" EEG entries. */
class BuilderFilesLibrary
{
public:
    struct LoadedFile
    {
        juce::String displayName;
        juce::File sourceFile;
        int recordingIndex = -1;
        juce::String category = "loaded";
    };

    static juce::File getDefaultRootDirectory();
    static void ensureDefaultLibraryOnDisk();

    using Provider = std::function<std::vector<LoadedFile>()>;

    void setProvider (Provider provider);
    void refresh();

    const std::vector<LoadedFile>& getAllFiles() const { return files_; }
    std::vector<int> getFilteredFileIndices (const juce::String& searchQuery) const;

private:
    Provider provider_;
    std::vector<LoadedFile> files_;
};
