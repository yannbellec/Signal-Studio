#pragma once

#include "BuilderLibraryModalIcons.h"
#include "BuilderLibraryWorkflowVideo.h"
#include "BuilderSideRail.h"
#include "GifAnimator.h"
#include <JuceHeader.h>
#include <functional>
#include <memory>
#include <unordered_set>
#include <vector>

/** Large centered library modal (Model Library layout) for BUILDER rail actions. */
class BuilderLibraryModal : public juce::Component,
                            private juce::TextEditor::Listener
{
public:
    enum class Mode
    {
        workflows,
        models,
        datasets
    };

    std::function<void()> onClosed;
    /** models mode: place a card on the BUILDER canvas (modelId e.g. "svm"). */
    std::function<void (const juce::String& modelId)> onModelPlaced;

    BuilderLibraryModal();
    ~BuilderLibraryModal() override;
    void open (Mode mode);
    void closeModal();
    bool isModalOpen() const noexcept { return open_; }
    Mode getOpenMode() const noexcept { return mode_; }

    void paint (juce::Graphics& g) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent& e) override;
    void mouseMove (const juce::MouseEvent& e) override;
    void mouseExit (const juce::MouseEvent& e) override;
    bool keyPressed (const juce::KeyPress& key) override;

    void paintGrid (juce::Graphics& g);
    void paintGridMotorVideoOverlays (juce::Graphics& g);

private:
    class GridContent;
    struct GridItem
    {
        juce::String title;
        juce::String badge;
        juce::String categoryId;
        bool imported = false;
        BuilderLibraryModalIcons::Kind thumbIcon = BuilderLibraryModalIcons::Kind::activity;
        /** models mode catalog id (e.g. "svm") for canvas placement. */
        juce::String modelId;
        /** datasets mode catalog id (e.g. "bci_motor_imagery"). */
        juce::String datasetId;
        /** workflows mode catalog id (e.g. "motor_imagery"). */
        juce::String workflowId;
    };

    struct NavItem
    {
        juce::String id;
        juce::String label;
        BuilderLibraryModalIcons::Kind icon = BuilderLibraryModalIcons::Kind::list;
    };

    struct CategoryItem
    {
        juce::String id;
        juce::String label;
        BuilderLibraryModalIcons::Kind icon = BuilderLibraryModalIcons::Kind::sliders;
    };

    void textEditorTextChanged (juce::TextEditor&) override;
    void applyMode (Mode mode);
    void loadWorkflowCatalog();
    void loadModelCatalog();
    void loadDatasetCatalog();
    void rebuildFilteredItems();
    void layoutGridCardVideos();
    juce::Rectangle<int> dialogBounds() const;
    juce::Rectangle<int> gridViewportContentArea() const;
    int gridColumns() const;
    float gridCardAspect() const;
    int gridCardLabelHeight() const;
    bool itemPassesFilters (const GridItem& item) const;
    bool itemEligibleForMotorPreview (const GridItem& item) const;
    bool catalogIndexHasMotorVideo (int catalogIndex) const;

    bool open_ = false;
    Mode mode_ = Mode::workflows;
    juce::String title_;
    juce::String filterLabel0_;
    juce::String filterLabel1_;
    juce::String importButtonLabel_;
    BuilderSideRail::IconKind headerIcon_ = BuilderSideRail::IconKind::workflows;
    std::vector<NavItem> navItems_;
    std::vector<CategoryItem> categories_;
    std::vector<GridItem> allItems_;
    std::vector<int> filteredIndices_;

    int selectedNav_ = 0;
    int selectedCategory_ = -1;
    int hoverNav_ = -1;
    int hoverCategory_ = -1;
    int hoverCard_ = -1;
    int hoverClose_ = 0;
    int hoverImport_ = 0;
    int hoverLayout_ = 0;
    int hoverFilter0_ = 0;
    int hoverFilter1_ = 0;
    int hoverSort_ = 0;

    juce::TextEditor searchEditor_;
    juce::Viewport gridViewport_;
    std::unique_ptr<GridContent> gridContent_;
    std::vector<std::unique_ptr<WorkflowCardVideoLayer>> cardVideoLayers_;
    std::unordered_set<int> motorVideoCatalogIndices_;
    std::unique_ptr<juce::LookAndFeel> searchLook_;
    GifAnimator eegnetGifAnimator_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BuilderLibraryModal)
};
