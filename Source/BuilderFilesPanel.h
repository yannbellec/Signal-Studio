#pragma once

#include "BuilderFilesLibrary.h"
#include <JuceHeader.h>
#include <vector>

class MainComponent;

/** Files panel: loaded EEG recordings with virtual folder tree. See Builder/BUILDER_UI_LOCALE.md */
class BuilderFilesPanel : public juce::Component,
                          public juce::FileDragAndDropTarget,
                          private juce::TextEditor::Listener
{
public:
    explicit BuilderFilesPanel (MainComponent& main);

    void paint (juce::Graphics& g) override;
    void resized() override;
    void visibilityChanged() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;
    void mouseUp (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;

    void refreshFromMain();

    std::function<void (const BuilderFilesLibrary::LoadedFile&)> onFileSelected;

    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

private:
    struct DisplayRow
    {
        enum class Kind { emptyHint, folder, file } kind = Kind::emptyHint;
        juce::String title;
        int folderId = -1;
        int fileLibraryIndex = -1;
        int recordingIndex = -1;
        int depth = 0;
    };

    void textEditorTextChanged (juce::TextEditor&) override;
    void rebuildDisplayRows();
    void rebuildRowLayout();
    int hitTestRowIndex (int y) const;
    void drawSearchRow (juce::Graphics& g, juce::Rectangle<int> area);
    void drawTreeRow (juce::Graphics& g, const DisplayRow& row, juce::Rectangle<int> bounds, bool hover) const;
    juce::String folderPathLabelForRecording (int recordingIndex) const;
    void appendFolderTree (int folderId, int depth);
    static bool pathInterestedInFileDrag (const juce::StringArray& files);
    static int chevronToggleRightX (const DisplayRow& row);
    void startFolderDragIfNeeded (const juce::MouseEvent& e);
    void startFileDragIfNeeded (const juce::MouseEvent& e);
    juce::Point<int> eventPointInListContent (const juce::MouseEvent& e) const;

    MainComponent& main_;
    BuilderFilesLibrary library_;
    juce::TextEditor searchEditor_;
    juce::Viewport listViewport_;
    struct ListContent : public juce::Component
    {
        explicit ListContent (BuilderFilesPanel& owner);
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override;
        void mouseMove (const juce::MouseEvent& e) override;
        void mouseExit (const juce::MouseEvent& e) override;

        BuilderFilesPanel& owner_;
    };
    ListContent listContent_;

    std::vector<DisplayRow> rows_;
    std::vector<juce::Rectangle<int>> rowBounds_;
    int hoverRow_ = -1;
    bool dragHover_ = false;
    int pendingDragFolderId_ = -1;
    int pendingDragFileRecIdx_ = -1;
    bool folderDragStarted_ = false;
    bool fileDragStarted_ = false;
    juce::Rectangle<int> searchFieldBounds_;
    juce::Rectangle<int> sortButtonBounds_;
    static constexpr int headerH_ = 36;
    static constexpr int searchH_ = 40;
    static constexpr int rowH_ = 28;
};
