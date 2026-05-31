#pragma once

#include "BuilderToolLibrary.h"
#include <JuceHeader.h>
#include <map>
#include <vector>

/** Cards panel: BUILDER tool library (.sbuilder files on disk). See Builder/BUILDER_UI_LOCALE.md */
class BuilderNodesPanel : public juce::Component,
                          public juce::FileDragAndDropTarget,
                          public juce::DragAndDropTarget,
                          private juce::TextEditor::Listener
{
public:
    BuilderNodesPanel();

    void paint (juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;

    std::function<void (const BuilderToolLibrary::ToolFile&)> onToolSelected;
    std::function<void()> onNewUserCardRequested;

    void reloadUserCards();

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragMove (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    bool isInterestedInDragSource (const SourceDetails& dragSourceDetails) override;
    void itemDragEnter (const SourceDetails& dragSourceDetails) override;
    void itemDragMove (const SourceDetails& dragSourceDetails) override;
    void itemDragExit (const SourceDetails& dragSourceDetails) override;
    void itemDropped (const SourceDetails& dragSourceDetails) override;

private:
    struct DisplayRow
    {
        enum class Kind { category, tool, userCard, emptyHint } kind = Kind::category;
        juce::String title;
        /** Full category path for folder rows (expand/collapse key). */
        juce::String categoryPath;
        juce::String cardId;
        int depth = 0;
        int toolLibraryIndex = -1;
        bool isLibraryFolder = false;
    };

    enum class MenuAction
    {
        newSubfolder = 1,
        renameFolder,
        deleteFolder,
        deleteFolderRecursive,
        revealFolder,
        renameTool,
        deleteTool,
        revealTool,
        newRootFolder,
        newUserCard = 100
    };

    void textEditorTextChanged (juce::TextEditor&) override;
    void textEditorEscapeKeyPressed (juce::TextEditor&) override;
    void rebuildDisplayRows();
    void appendUserCardRows (bool flatSearch, const juce::String& searchQuery);
    void rebuildFlatSearchRows (const std::vector<int>& indices);
    void rebuildTreeRows (const std::vector<int>& indices);
    void rebuildRowLayout();
    int hitTestRowIndex (int y) const;
    juce::String categoryPathForRow (int rowIndex) const;
    juce::String categoryPathAtDropY (int dropY) const;
    void drawSearchRow (juce::Graphics& g, juce::Rectangle<int> area);
    void drawFilterRow (juce::Graphics& g, juce::Rectangle<int> area);
    void drawTreeRow (juce::Graphics& g, const DisplayRow& row, juce::Rectangle<int> bounds, bool hover) const;
    void refreshLibrary();
    void showCategoryContextMenu (const juce::String& categoryPath);
    void showToolContextMenu (int toolLibraryIndex);
    void showPanelContextMenu();
    void handleMenuAction (MenuAction action, const juce::String& categoryPath, int toolLibraryIndex);
    void promptNewFolder (const juce::String& parentCategoryPath);
    void promptRenameFolder (const juce::String& categoryPath);
    void confirmDeleteFolder (const juce::String& categoryPath, bool recursive);
    void promptRenameTool (int toolLibraryIndex);
    void confirmDeleteTool (int toolLibraryIndex);
    void importExternalFiles (const juce::StringArray& files, const juce::String& destCategoryPath);
    void moveLibraryPayloadToCategory (const juce::String& payload, const juce::String& destCategoryPath);
    void startLibraryDragIfNeeded (const juce::MouseEvent& e);
    void startCanvasToolDragIfNeeded (const juce::MouseEvent& e);
    static int chevronToggleRightX (const DisplayRow& row);
    juce::Point<int> eventPointInListContent (const juce::MouseEvent& e) const;
    bool isVirtualCategoryPath (const juce::String& categoryPath) const;

    BuilderToolLibrary library_;
    juce::TextEditor searchEditor_;
    juce::Viewport listViewport_;
    struct ListContent : public juce::Component
    {
        explicit ListContent (BuilderNodesPanel& owner);
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override;
        void mouseMove (const juce::MouseEvent& e) override;
        void mouseExit (const juce::MouseEvent& e) override;

        BuilderNodesPanel& owner_;
    };
    ListContent listContent_;

    std::vector<DisplayRow> rows_;
    std::vector<juce::Rectangle<int>> rowBounds_;
    std::map<juce::String, bool> categoryExpanded_;
    int filterIndex_ = 0;
    bool searchActive_ = false;
    int hoverRow_ = -1;
    int dropHoverRow_ = -1;
    juce::String dropTargetCategoryPath_;
    bool fileDragHover_ = false;
    juce::String pendingDragCategoryPath_;
    int pendingDragToolIndex_ = -1;
    juce::String pendingDragCardId_;
    juce::String pendingDragCardTitle_;
    bool libraryDragStarted_ = false;
    bool canvasDragStarted_ = false;
    juce::Rectangle<int> searchFieldBounds_;
    juce::Rectangle<int> sortButtonBounds_;
    juce::Rectangle<int> newCardButtonBounds_;
    juce::Rectangle<int> newFolderButtonBounds_;
    juce::Rectangle<int> filterAllBounds_;
    juce::Rectangle<int> filterBlueprintsBounds_;
    juce::Rectangle<int> thirdPartyToggleBounds_;
    static constexpr int headerH_ = 36;
    static constexpr int searchH_ = 40;
    static constexpr int filterH_ = 32;
    static constexpr int rowH_ = 28;
    static constexpr int folderIndentPx_ = 14;
    static constexpr const char* kUserCardsCategoryKey = "__user_cards__";
};
