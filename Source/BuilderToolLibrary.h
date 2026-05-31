#pragma once

#include <JuceHeader.h>
#include <vector>

/** User BUILDER tools directory: one .sbuilder file per tool. */
class BuilderToolLibrary
{
public:
    struct ToolFile
    {
        juce::File file;
        juce::String displayName;
        /** Relative folder under library root (e.g. "Audio", "Blueprints"). */
        juce::String category;
        juce::String builtinId;
        juce::String filterType;
        bool isBlueprint = false;
    };

    static juce::File getDefaultRootDirectory();
    static void ensureDefaultLibraryOnDisk();

    void setRootDirectory (const juce::File& root);
    juce::File getRootDirectory() const { return rootDirectory_; }

    void refresh();
    const std::vector<ToolFile>& getAllTools() const { return tools_; }

    /** Folder paths under the library root (includes empty dirs), e.g. "filters/Spatial Filters", "Traitement Spatial". */
    const std::vector<juce::String>& getCategoryFolderPaths() const { return categoryFolderPaths_; }

    /** filterIndex: 0 = All, 1 = Blueprints only. */
    std::vector<int> getFilteredToolIndices (int filterIndex, const juce::String& searchQuery) const;

    static bool isBuilderToolFile (const juce::File& file);

    /** Relative category path -> directory under library root. Empty path = root. */
    juce::File fileForCategoryPath (const juce::String& categoryPath) const;

    static juce::String sanitizeFolderSegment (juce::String name);

    /** Creates a subfolder under parentCategoryPath (empty = library root). */
    bool createCategoryFolder (const juce::String& parentCategoryPath,
                               const juce::String& folderName,
                               juce::String& errorOut);

    bool renameCategoryFolder (const juce::String& categoryPath,
                               const juce::String& newFolderName,
                               juce::String& errorOut);

    /** Moves folder categoryPath into destParentCategoryPath (empty = root). */
    bool moveCategoryFolder (const juce::String& categoryPath,
                             const juce::String& destParentCategoryPath,
                             juce::String& errorOut);

    bool deleteCategoryFolder (const juce::String& categoryPath,
                               bool recursive,
                               juce::String& errorOut);

    bool moveToolFile (const juce::File& sourceFile,
                       const juce::String& destCategoryPath,
                       juce::String& errorOut);

    bool deleteToolFile (const juce::File& file, juce::String& errorOut);

    /** Copies an external .sbuilder into destCategoryPath. */
    bool importToolFile (const juce::File& sourceFile,
                         const juce::String& destCategoryPath,
                         juce::String& errorOut);

    bool renameToolDisplayName (const juce::File& file,
                                const juce::String& newDisplayName,
                                juce::String& errorOut);

    void revealInFinder (const juce::File& file) const;

private:
    void scanDirectory (const juce::File& dir, const juce::String& categoryPrefix);
    void collectCategoryFoldersFromDisk (const juce::File& dir, const juce::String& prefix);

    juce::File rootDirectory_;
    std::vector<ToolFile> tools_;
    std::vector<juce::String> categoryFolderPaths_;
};
