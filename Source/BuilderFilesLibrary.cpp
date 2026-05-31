#include "BuilderFilesLibrary.h"

namespace
{
bool nameContainsInsensitive (const juce::String& haystack, const juce::String& needle)
{
    return haystack.toLowerCase().contains (needle.trim().toLowerCase());
}
} // namespace

juce::File BuilderFilesLibrary::getDefaultRootDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("BuilderFiles");
}

void BuilderFilesLibrary::ensureDefaultLibraryOnDisk()
{
    const auto root = getDefaultRootDirectory();
    root.createDirectory();
    root.getChildFile ("loaded").createDirectory();

    const auto readme = root.getChildFile ("README.txt");
    if (! readme.existsAsFile())
    {
        readme.replaceWithText (
            "Signal Studio - BUILDER Files library\n"
            "The loaded folder lists EEG recordings currently open in the app.\n"
            "On-disk files here are optional; the list syncs when you open the panel.\n",
            false, false, "\n");
    }
}

void BuilderFilesLibrary::setProvider (Provider provider)
{
    provider_ = std::move (provider);
}

void BuilderFilesLibrary::refresh()
{
    ensureDefaultLibraryOnDisk();
    files_.clear();
    if (provider_)
        files_ = provider_();

    std::sort (files_.begin(), files_.end(),
               [] (const LoadedFile& a, const LoadedFile& b)
               {
                   return a.displayName.compareIgnoreCase (b.displayName) < 0;
               });
}

std::vector<int> BuilderFilesLibrary::getFilteredFileIndices (const juce::String& searchQuery) const
{
    std::vector<int> out;
    out.reserve (files_.size());
    const juce::String q = searchQuery.trim();

    for (int i = 0; i < (int) files_.size(); ++i)
    {
        const auto& f = files_[(size_t) i];
        if (q.isNotEmpty()
            && ! nameContainsInsensitive (f.displayName, q)
            && ! nameContainsInsensitive (f.category, q)
            && ! nameContainsInsensitive (f.sourceFile.getFullPathName(), q))
            continue;
        out.push_back (i);
    }
    return out;
}
