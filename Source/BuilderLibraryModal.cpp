// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderLibraryModal.h"
#include "BuilderLibraryModalIcons.h"
#include "BinaryData.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphSvm.h"
#include "BuilderSideRailIcons.h"

namespace
{
class ModalSearchLook final : public juce::LookAndFeel_V4
{
public:
    void fillTextEditorBackground (juce::Graphics&, int, int, juce::TextEditor&) override {}
    void drawTextEditorOutline (juce::Graphics&, int, int, juce::TextEditor&) override {}
};

struct HeaderMetrics
{
    static constexpr int height = 34;
    static constexpr int corner = 6;
    static constexpr int iconBtn = 28;
    static constexpr int btnGap = 6;
    static constexpr int searchIconW = 34;
    static constexpr int importW = 112;
    static constexpr int importIconW = 30;
};

struct HeaderRects
{
    juce::Rectangle<int> searchBox;
    juce::Rectangle<int> importBtn;
    juce::Rectangle<int> layoutBtn;
    juce::Rectangle<int> closeBtn;
};

constexpr int kPad = 20;

HeaderRects computeHeaderRects (juce::Rectangle<int> mainInDialog)
{
    HeaderRects r;
    auto header = mainInDialog.reduced (kPad, kPad);
    header.setHeight (HeaderMetrics::height);

    auto buttons = header;
    r.closeBtn = buttons.removeFromRight (HeaderMetrics::iconBtn);
    buttons.removeFromRight (HeaderMetrics::btnGap);
    r.layoutBtn = buttons.removeFromRight (HeaderMetrics::iconBtn);
    buttons.removeFromRight (HeaderMetrics::btnGap);
    r.importBtn = buttons.removeFromRight (HeaderMetrics::importW);
    buttons.removeFromRight (HeaderMetrics::btnGap);
    r.searchBox = buttons;
    return r;
}

const juce::Colour kBackdrop { 0xcc000000 };
const juce::Colour kDialogBg { 0xff121212 };
const juce::Colour kSidebarBg { 0xff1c1c1c };
const juce::Colour kMainBg { 0xff121212 };
const juce::Colour kControlBg { 0xff2a2a2a };
const juce::Colour kControlHover { 0xff353535 };
const juce::Colour kNavActive { 0xff2c2c2c };
const juce::Colour kAccent { 0xff0080ff };
const juce::Colour kText { 0xffe8e8ec };
const juce::Colour kTextDim { 0xff888894 };
const juce::Colour kBorder { 0xff2e2e32 };
const juce::Colour kBadgeBg { 0xff1a1a1e };
const juce::Colour kCardTop { 0xff6a6a72 };
const juce::Colour kCardBottom { 0xff2a2a30 };

constexpr int kDialogRadius = 14;
constexpr int kSidebarW = 200;
constexpr int kHeaderH = HeaderMetrics::height;
constexpr int kFilterBarH = 34;
constexpr int kNavRowH = 34;
constexpr int kCategoryRowH = 30;
constexpr int kCardLabelHModels = 36;
constexpr int kCardLabelHWorkflows = 48;
constexpr int kCardGap = 14;
constexpr int kMinDialogW = 920;
constexpr int kMinDialogH = 560;

void drawFolderIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
{
    const float s = juce::jmin (area.getWidth(), area.getHeight()) * 0.55f;
    auto r = area.withSizeKeepingCentre (s, s * 0.82f);
    g.setColour (colour);
    g.fillRoundedRectangle (r.removeFromTop (r.getHeight() * 0.28f).expanded (0.0f, 1.0f), 2.0f);
    g.fillRoundedRectangle (r, 2.5f);
}

void drawListIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
{
    const float w = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
    auto r = area.withSizeKeepingCentre (w, w * 0.7f);
    g.setColour (colour);
    for (int i = 0; i < 3; ++i)
    {
        auto line = r.removeFromTop (r.getHeight() / 3.2f).reduced (0.0f, 1.5f);
        g.fillRoundedRectangle (line, 1.0f);
    }
}

void drawChevronDown (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
{
    juce::Path p;
    const auto c = area.getCentre();
    const float w = area.getWidth() * 0.35f;
    p.startNewSubPath (c.x - w, c.y - 2.0f);
    p.lineTo (c.x, c.y + 3.0f);
    p.lineTo (c.x + w, c.y - 2.0f);
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void drawSortIcon (juce::Graphics& g, juce::Rectangle<float> area, juce::Colour colour)
{
    auto r = area.reduced (area.getWidth() * 0.2f, area.getHeight() * 0.25f);
    g.setColour (colour);
    g.drawLine (juce::Line<float> (r.getCentreX(), r.getY(), r.getCentreX(), r.getBottom()), 1.3f);
    g.fillPath ([&]
    {
        juce::Path up;
        up.addTriangle (r.getCentreX(), r.getY(), r.getCentreX() - 4.0f, r.getY() + 5.0f, r.getCentreX() + 4.0f, r.getY() + 5.0f);
        return up;
    }());
    g.fillPath ([&]
    {
        juce::Path down;
        down.addTriangle (r.getCentreX(), r.getBottom(), r.getCentreX() - 4.0f, r.getBottom() - 5.0f, r.getCentreX() + 4.0f, r.getBottom() - 5.0f);
        return down;
    }());
}

void drawPillButton (juce::Graphics& g,
                     juce::Rectangle<int> area,
                     const juce::String& text,
                     bool hovered,
                     bool withChevron)
{
    g.setColour (hovered ? kControlHover : kControlBg);
    g.fillRoundedRectangle (area.toFloat(), 6.0f);
    g.setColour (kBorder.withAlpha (0.5f));
    g.drawRoundedRectangle (area.toFloat(), 6.0f, 1.0f);

    auto textArea = area.reduced (12, 0);
    if (withChevron)
        textArea.removeFromRight (18);
    g.setColour (kText.withAlpha (0.92f));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText (text, textArea, juce::Justification::centredLeft, true);

    if (withChevron)
        drawChevronDown (g, area.removeFromRight (22).toFloat(), kTextDim);
}

struct LibraryGridItem
{
    juce::String title;
    juce::String badge;
    juce::String modelId;
};

juce::File appBundleResourcesDir()
{
    auto exe = juce::File::getSpecialLocation (juce::File::currentApplicationFile);
#if JUCE_MAC || JUCE_IOS
    return exe.getParentDirectory().getParentDirectory().getChildFile ("Resources");
#else
    return exe.getParentDirectory();
#endif
}

juce::Image loadImageFromCandidates (const std::initializer_list<const char*>& relativePaths)
{
    juce::Array<juce::File> candidates;
    const auto cwd = juce::File::getCurrentWorkingDirectory();
    const auto resources = appBundleResourcesDir();
    for (const char* rel : relativePaths)
    {
        candidates.add (cwd.getChildFile (rel));
        candidates.add (resources.getChildFile (rel));
    }

    for (const auto& f : candidates)
    {
        if (! f.existsAsFile())
            continue;
        const auto img = juce::ImageFileFormat::loadFrom (f);
        if (img.isValid())
            return img;
    }
    return {};
}

juce::Image loadSvmLibraryThumbnail()
{
    static juce::Image cached;
    static bool tried = false;
    if (tried)
        return cached;
    tried = true;

    cached = loadImageFromCandidates ({ "Images/figma/Yellow.png" });
    return cached;
}

juce::Image loadEegNetLibraryThumbnailStatic()
{
    static juce::Image cached;
    static bool tried = false;
    if (tried)
        return cached;
    tried = true;

    cached = juce::ImageFileFormat::loadFrom (BinaryData::eegnet_gif, BinaryData::eegnet_gifSize);
    if (cached.isValid())
        return cached;

    cached = loadImageFromCandidates ({ "Images/models/eegnet.gif" });
    return cached;
}

void drawModelLibraryThumbBackground (juce::Graphics& g, juce::Rectangle<int> thumb)
{
    constexpr float corner = 8.0f;
    juce::ColourGradient grad (kCardTop, (float) thumb.getX(), (float) thumb.getY(),
                               kCardBottom, (float) thumb.getX(), (float) thumb.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (thumb.toFloat(), corner);
}

void drawModelLibraryThumbImage (juce::Graphics& g, juce::Rectangle<int> thumb, const juce::Image& img)
{
    if (! img.isValid())
        return;

    constexpr float corner = 8.0f;
    juce::Graphics::ScopedSaveState clipState (g);
    juce::Path rounded;
    rounded.addRoundedRectangle (thumb.toFloat(), corner);
    g.reduceClipRegion (rounded);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (img, thumb.toFloat(), juce::RectanglePlacement::fillDestination);
}

std::vector<LibraryGridItem> defaultModelGridItems()
{
    return {
        { "SVM (Support Vector Machine)", "CLASS", "svm" },
        { "Riemannian Geometry (pyriemann)", "CLASS", "riemann" },
        { "FBCSP (Filter Bank CSP)", "CLASS", "fbcsp" },
        { "xDAWN (P300 / ERP)", "CLASS", "xdawn" },
        { "Riemannian Autoencoder (unsupervised)", "DL", "riemann_ae" },
        { "Spiking Neural Network (SNN)", "DL", "snn" },
        { "Domain Adaptation (Transfer Learning)", "DL", "domain_adapt" },
        { "Generative EEG (GAN / Diffusion)", "DL", "generative" },
        { "EEGNet (Deep Learning)", "DL", "eegnet" },
        { "DeepConvNet (Deep Learning)", "DL", "deepconvnet" },
        { "ShallowConvNet (Deep Learning)", "DL", "shallowconvnet" },
        { "EEG-TCNet (Deep Learning)", "DL", "eeg_tcnet" },
        { "EEG-Conformer (Deep Learning)", "DL", "eeg_conformer" },
        { "TSCeption (Deep Learning)", "DL", "tsception" },
        { "EEG-Transformer (Deep Learning)", "DL", "eeg_transformer" },
        { "GNN (Graph Neural Network)", "DL", "gnn" },
        { "Bandpower Extractor (recommended)", "FEAT", "bandpower_extractor" },
        { "Epochs Vectorizer (short epochs only)", "DATA", "epochs_vectorizer" },
        { "Label Extractor", "TARGET", "label_extractor" },
        { "Standard Scaler", "FEAT", "standard_scaler" },
        { "Train / Test Split", "SPLIT", "train_test_split" },
        { "Model Fit", "TRAIN", "model_fit" },
        { "Model Predict", "INFER", "model_predict" },
    };
}

} // namespace

class BuilderLibraryModal::GridContent : public juce::Component
{
public:
    explicit GridContent (BuilderLibraryModal& owner) : owner_ (owner) {}

    void paint (juce::Graphics& g) override
    {
        owner_.paintGrid (g);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        owner_.paintGridMotorVideoOverlays (g);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        owner_.mouseDown (e.getEventRelativeTo (&owner_));
    }

    void mouseMove (const juce::MouseEvent& e) override
    {
        owner_.mouseMove (e.getEventRelativeTo (&owner_));
    }

    void mouseExit (const juce::MouseEvent& e) override
    {
        owner_.mouseExit (e.getEventRelativeTo (&owner_));
    }

private:
    BuilderLibraryModal& owner_;
};

BuilderLibraryModal::~BuilderLibraryModal()
{
    searchEditor_.setLookAndFeel (nullptr);
}

BuilderLibraryModal::BuilderLibraryModal()
    : gridContent_ (std::make_unique<GridContent> (*this))
{
    setVisible (false);
    setInterceptsMouseClicks (true, true);

    searchEditor_.setMultiLine (false);
    searchEditor_.setReturnKeyStartsNewLine (false);
    searchEditor_.setScrollbarsShown (false);
    searchEditor_.setCaretVisible (true);
    searchEditor_.setPopupMenuEnabled (false);
    searchEditor_.setTextToShowWhenEmpty ("Search...", kTextDim);
    searchEditor_.setBorder (juce::BorderSize<int> (0));
    searchEditor_.setIndents (4, 2);
    searchEditor_.setJustification (juce::Justification::centredLeft);
    searchEditor_.setFont (juce::FontOptions (13.0f));
    searchEditor_.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    searchEditor_.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    searchEditor_.setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
    searchEditor_.setColour (juce::TextEditor::highlightColourId, kAccent.withAlpha (0.28f));
    searchEditor_.setColour (juce::TextEditor::highlightedTextColourId, kText);
    searchEditor_.setColour (juce::TextEditor::textColourId, kText);
    searchEditor_.setColour (juce::CaretComponent::caretColourId, kAccent);
    searchLook_ = std::make_unique<ModalSearchLook>();
    searchEditor_.setLookAndFeel (searchLook_.get());
    searchEditor_.addListener (this);

    addChildComponent (searchEditor_);
    gridViewport_.setViewedComponent (gridContent_.get(), false);
    gridViewport_.setScrollBarsShown (true, false);
    addChildComponent (gridViewport_);

    applyMode (Mode::workflows);
}

bool BuilderLibraryModal::itemPassesFilters (const GridItem& item) const
{
    if (mode_ != Mode::workflows && mode_ != Mode::datasets)
        return true;

    if (selectedNav_ == 1 && ! item.imported)
        return false;

    if (selectedCategory_ >= 0 && selectedCategory_ < (int) categories_.size())
        if (item.categoryId != categories_[(size_t) selectedCategory_].id)
            return false;

    return true;
}

void BuilderLibraryModal::loadWorkflowCatalog()
{
    allItems_ = {
        { "Standard Preprocessing", "Preprocess", "preprocess", false, BuilderLibraryModalIcons::Kind::sliders },
        { "Standard ERP", "ERP", "erp", false, BuilderLibraryModalIcons::Kind::activity },
        { "Time-Frequency", "Time-Freq", "timefreq", false, BuilderLibraryModalIcons::Kind::waves },
        { "Motor Imagery", "BCI", "bci", false, BuilderLibraryModalIcons::Kind::brain },
        { "Resting State", "Resting", "resting", false, BuilderLibraryModalIcons::Kind::moon },
        { "Lab ICA + reject", "Imported", "preprocess", true, BuilderLibraryModalIcons::Kind::sliders },
        { "Custom ERP batch", "Imported", "erp", true, BuilderLibraryModalIcons::Kind::activity },
    };

    const char* workflowIds[] = { "preprocess", "erp", "timefreq", "motor_imagery", "resting", "preprocess", "erp" };
    for (size_t i = 0; i < allItems_.size() && i < std::size (workflowIds); ++i)
        allItems_[i].workflowId = workflowIds[i];

    categories_ = {
        { "preprocess", "Preprocess", BuilderLibraryModalIcons::Kind::sliders },
        { "erp", "ERP", BuilderLibraryModalIcons::Kind::activity },
        { "timefreq", "Time-Frequency", BuilderLibraryModalIcons::Kind::waves },
        { "bci", "BCI", BuilderLibraryModalIcons::Kind::brain },
        { "resting", "Resting State", BuilderLibraryModalIcons::Kind::moon },
    };
}

void BuilderLibraryModal::loadDatasetCatalog()
{
    allItems_ = {
        { "Continuous EEG (64 ch)", "RAW", "raw", false, BuilderLibraryModalIcons::Kind::waves },
        { "OpenNeuro Resting State", "RAW", "raw", false, BuilderLibraryModalIcons::Kind::moon },
        { "Motor Imagery (BCI IV 2a)", "EPOCHED", "epoched", false, BuilderLibraryModalIcons::Kind::brain },
        { "Auditory Oddball ERP", "EPOCHED", "epoched", false, BuilderLibraryModalIcons::Kind::activity },
        { "Sleep staging (HSMM)", "EPOCHED", "epoched", false, BuilderLibraryModalIcons::Kind::moon },
        { "Bandpower features (MI)", "FEATURES", "features", false, BuilderLibraryModalIcons::Kind::sliders },
        { "Epoch tensors (short windows)", "FEATURES", "features", false, BuilderLibraryModalIcons::Kind::sliders },
        { "SMR BCI competition", "BCI", "bci", false, BuilderLibraryModalIcons::Kind::brain },
        { "P300 speller benchmark", "BCI", "bci", false, BuilderLibraryModalIcons::Kind::brain },
        { "Alpha peak resting cohort", "RESTING", "resting", false, BuilderLibraryModalIcons::Kind::moon },
        { "Lab session EDF bundle", "Imported", "raw", true, BuilderLibraryModalIcons::Kind::folderInput },
        { "Custom epochs export", "Imported", "epoched", true, BuilderLibraryModalIcons::Kind::folderInput },
    };

    const char* ids[] = {
        "continuous_64ch", "openneuro_resting", "bci_motor_imagery", "erp_oddball",
        "sleep_hsmm", "bandpower_mi", "epoch_tensors", "bci_smr", "bci_p300",
        "resting_alpha", "import_lab_edf", "import_custom_epochs"
    };
    for (size_t i = 0; i < allItems_.size() && i < std::size (ids); ++i)
        allItems_[i].datasetId = ids[i];

    categories_ = {
        { "raw", "RAW / continuous", BuilderLibraryModalIcons::Kind::waves },
        { "epoched", "Epoched", BuilderLibraryModalIcons::Kind::activity },
        { "features", "Features", BuilderLibraryModalIcons::Kind::sliders },
        { "bci", "BCI benchmarks", BuilderLibraryModalIcons::Kind::brain },
        { "resting", "Resting state", BuilderLibraryModalIcons::Kind::moon },
    };
}

void BuilderLibraryModal::loadModelCatalog()
{
    const auto items = defaultModelGridItems();
    allItems_.clear();
    allItems_.reserve (items.size());
    const auto svmThumb = loadSvmLibraryThumbnail();
    for (const auto& it : items)
    {
        GridItem row { it.title, it.badge, it.modelId == "svm" ? "bci" : juce::String(), false,
                       BuilderLibraryModalIcons::Kind::activity };
        row.modelId = it.modelId;
        if (it.modelId == "svm" && svmThumb.isValid())
            row.thumbIcon = BuilderLibraryModalIcons::Kind::brain;
        allItems_.push_back (std::move (row));
    }
}

void BuilderLibraryModal::applyMode (Mode mode)
{
    mode_ = mode;
    navItems_.clear();
    categories_.clear();

    if (mode == Mode::models)
    {
        title_ = "Model Library";
        headerIcon_ = BuilderSideRail::IconKind::models;
        filterLabel0_ = "File formats";
        filterLabel1_ = "Base models";
        importButtonLabel_ = "Import";
        navItems_ = {
            { "all", "All Models", BuilderLibraryModalIcons::Kind::list },
            { "imported", "Imported", BuilderLibraryModalIcons::Kind::folderInput },
        };
        categories_ = {
            { "bci", "BCI / CLASS", BuilderLibraryModalIcons::Kind::brain },
            { "ben", "BEN", BuilderLibraryModalIcons::Kind::folderInput },
            { "birefnet", "BiRefNet", BuilderLibraryModalIcons::Kind::folderInput },
            { "cogvideo", "CogVideo", BuilderLibraryModalIcons::Kind::folderInput },
            { "evfsam", "EVF-SAM", BuilderLibraryModalIcons::Kind::folderInput },
            { "flashvsr", "FlashVSR", BuilderLibraryModalIcons::Kind::folderInput },
            { "flashvsr11", "FlashVSR-v1.1", BuilderLibraryModalIcons::Kind::folderInput },
        };
        loadModelCatalog();
    }
    else if (mode == Mode::datasets)
    {
        title_ = "Datasets";
        headerIcon_ = BuilderSideRail::IconKind::datasets;
        filterLabel0_ = "Data format";
        filterLabel1_ = "Tags";
        importButtonLabel_ = "Import";
        navItems_ = {
            { "all", "All Datasets", BuilderLibraryModalIcons::Kind::list },
            { "imported", "Imported", BuilderLibraryModalIcons::Kind::folderInput },
        };
        loadDatasetCatalog();
    }
    else
    {
        title_ = "Workflows";
        headerIcon_ = BuilderSideRail::IconKind::workflows;
        filterLabel0_ = "Pipeline type";
        filterLabel1_ = "Tags";
        importButtonLabel_ = "New";
        navItems_ = {
            { "all", "All Workflows", BuilderLibraryModalIcons::Kind::list },
            { "imported", "Imported", BuilderLibraryModalIcons::Kind::folderInput },
        };
        loadWorkflowCatalog();
    }

    selectedNav_ = 0;
    selectedCategory_ = -1;
    rebuildFilteredItems();
}

void BuilderLibraryModal::open (Mode mode)
{
    applyMode (mode);
    searchEditor_.clear();
    open_ = true;
    setVisible (true);
    toFront (true);
    searchEditor_.setVisible (true);
    gridViewport_.setVisible (true);
    resized();
    repaint();

    if (mode == Mode::models && ! eegnetGifAnimator_.hasFrames())
    {
        eegnetGifAnimator_.loadFromData (BinaryData::eegnet_gif, BinaryData::eegnet_gifSize);
        eegnetGifAnimator_.onFrameChanged = [this]() { if (gridContent_) gridContent_->repaint(); };
    }
    if (mode == Mode::models && eegnetGifAnimator_.hasFrames())
        eegnetGifAnimator_.start();
}

void BuilderLibraryModal::closeModal()
{
    if (! open_)
        return;

    eegnetGifAnimator_.stop();
    cardVideoLayers_.clear();
    motorVideoCatalogIndices_.clear();
    open_ = false;
    setVisible (false);
    searchEditor_.setVisible (false);
    gridViewport_.setVisible (false);
    if (onClosed)
        onClosed();
}

bool BuilderLibraryModal::itemEligibleForMotorPreview (const GridItem& item) const
{
    if (mode_ != Mode::workflows && mode_ != Mode::datasets)
        return false;

    return BuilderLibraryWorkflowVideo::itemUsesMotorPreview (item.title, item.workflowId, item.datasetId);
}

bool BuilderLibraryModal::catalogIndexHasMotorVideo (const int catalogIndex) const
{
    return motorVideoCatalogIndices_.count (catalogIndex) > 0;
}

juce::Rectangle<int> BuilderLibraryModal::gridViewportContentArea() const
{
    const auto dialog = dialogBounds();
    const auto main = dialog.withTrimmedLeft (kSidebarW);
    auto gridArea = main.reduced (kPad, kPad);
    gridArea.removeFromTop (kHeaderH + 8);
    gridArea.removeFromTop (kFilterBarH + 12);
    return gridArea;
}

void BuilderLibraryModal::layoutGridCardVideos()
{
    for (auto& layer : cardVideoLayers_)
        if (layer != nullptr)
            gridContent_->removeChildComponent (layer.get());
    cardVideoLayers_.clear();
    motorVideoCatalogIndices_.clear();

    if (! open_ || (mode_ != Mode::workflows && mode_ != Mode::datasets))
        return;

    const auto motorVideo = BuilderLibraryWorkflowVideo::resolveMotorImageryPreviewFile();

    const auto gridArea = gridViewportContentArea();
    const int cols = gridColumns();
    const int cardW = juce::jmax (140, (gridArea.getWidth() - (cols - 1) * kCardGap) / cols);
    const int thumbH = (int) ((float) cardW * gridCardAspect());

    int col = 0;
    int x = 0;
    int y = 0;
    const int labelH = gridCardLabelHeight();

    for (const int idx : filteredIndices_)
    {
        const auto& item = allItems_[(size_t) idx];

        if (itemEligibleForMotorPreview (item) && motorVideo.existsAsFile())
        {
            auto layer = std::make_unique<WorkflowCardVideoLayer>();
            layer->setBounds ({ x, y, cardW, thumbH });
            gridContent_->addAndMakeVisible (*layer);
            layer->onLoaded = [this, idx]
            {
                motorVideoCatalogIndices_.insert (idx);
                gridContent_->repaint();
            };
            layer->loadMotorPreview (motorVideo);
            if (layer->isLoaded())
                motorVideoCatalogIndices_.insert (idx);
            cardVideoLayers_.push_back (std::move (layer));
        }

        ++col;
        if (col >= cols)
        {
            col = 0;
            x = 0;
            y += thumbH + labelH + kCardGap;
        }
        else
            x += cardW + kCardGap;
    }
}

void BuilderLibraryModal::textEditorTextChanged (juce::TextEditor&)
{
    rebuildFilteredItems();
    resized();
    repaint();
}

void BuilderLibraryModal::rebuildFilteredItems()
{
    filteredIndices_.clear();
    const auto q = searchEditor_.getText().trim().toLowerCase();
    for (int i = 0; i < (int) allItems_.size(); ++i)
    {
        const auto& item = allItems_[(size_t) i];
        if (q.isNotEmpty())
        {
            if (! item.title.toLowerCase().contains (q)
                && ! item.badge.toLowerCase().contains (q)
                && ! item.categoryId.toLowerCase().contains (q))
                continue;
        }
        if (! itemPassesFilters (item))
            continue;
        filteredIndices_.push_back (i);
    }
}

int BuilderLibraryModal::gridCardLabelHeight() const
{
    if (mode_ == Mode::workflows || mode_ == Mode::datasets)
        return kCardLabelHWorkflows;
    return kCardLabelHModels;
}

juce::Rectangle<int> BuilderLibraryModal::dialogBounds() const
{
    const int w = juce::jmax (kMinDialogW, (int) (getWidth() * 0.88f));
    const int h = juce::jmax (kMinDialogH, (int) (getHeight() * 0.82f));
    return getLocalBounds().withSizeKeepingCentre (juce::jmin (w, getWidth() - 24), juce::jmin (h, getHeight() - 24));
}

int BuilderLibraryModal::gridColumns() const
{
    const auto dialog = dialogBounds();
    const int mainW = dialog.getWidth() - kSidebarW;
    if (mainW < 520)
        return 2;
    if (mainW < 760)
        return 3;
    return 3;
}

float BuilderLibraryModal::gridCardAspect() const
{
    return 0.92f;
}

void BuilderLibraryModal::resized()
{
    if (! open_)
        return;

    const auto dialog = dialogBounds();
    const auto main = dialog.withTrimmedLeft (kSidebarW);
    const auto headerRects = computeHeaderRects (main);
    searchEditor_.setBounds (headerRects.searchBox.withTrimmedLeft (HeaderMetrics::searchIconW).reduced (2, 3));
    searchEditor_.setVisible (true);

    auto gridArea = main.reduced (kPad, kPad);
    gridArea.removeFromTop (kHeaderH + 8);
    gridArea.removeFromTop (kFilterBarH + 12);
    gridViewport_.setBounds (gridArea);

    const int cols = gridColumns();
    const int cardW = juce::jmax (140, (gridArea.getWidth() - (cols - 1) * kCardGap) / cols);
    const int thumbH = (int) ((float) cardW * gridCardAspect());
    const int labelH = gridCardLabelHeight();
    const int rowH = thumbH + labelH + kCardGap;
    const int rows = (int) filteredIndices_.size() / cols + ((int) filteredIndices_.size() % cols != 0 ? 1 : 0);
    const int contentH = juce::jmax (gridArea.getHeight(), rows * rowH + kCardGap);
    gridContent_->setSize (juce::jmax (gridArea.getWidth(), 1), contentH);
    layoutGridCardVideos();
}

void BuilderLibraryModal::paintGrid (juce::Graphics& g)
{
    const auto dialog = dialogBounds();
    const auto main = dialog.withTrimmedLeft (kSidebarW);
    auto gridArea = main.reduced (kPad, kPad);
    gridArea.removeFromTop (kHeaderH + 8);
    gridArea.removeFromTop (kFilterBarH + 12);

    const int cols = gridColumns();
    const int cardW = juce::jmax (140, (gridArea.getWidth() - (cols - 1) * kCardGap) / cols);
    const int thumbH = (int) ((float) cardW * gridCardAspect());

    int col = 0;
    int x = 0;
    int y = 0;

    const int labelH = gridCardLabelHeight();
    const bool workflowCards = (mode_ == Mode::workflows || mode_ == Mode::datasets);

    for (const int idx : filteredIndices_)
    {
        const auto& item = allItems_[(size_t) idx];
        juce::Rectangle<int> card (x, y, cardW, thumbH + labelH);
        auto thumb = card.removeFromTop (thumbH);

        const bool motorVideoActive = catalogIndexHasMotorVideo (idx);

        drawModelLibraryThumbBackground (g, thumb);

        if (mode_ == Mode::models && item.modelId == "svm")
        {
            const auto svmImg = loadSvmLibraryThumbnail();
            if (svmImg.isValid())
                drawModelLibraryThumbImage (g, thumb, svmImg);
            else
            {
                const float iconSize = juce::jmin ((float) thumb.getWidth(), (float) thumb.getHeight()) * 0.38f;
                BuilderLibraryModalIcons::draw (g, BuilderLibraryModalIcons::Kind::brain,
                                                thumb.withSizeKeepingCentre (iconSize, iconSize).toFloat(),
                                                BuilderGraphSvm::modelWireColour());
            }
        }
        else if (mode_ == Mode::models && item.modelId == "eegnet")
        {
            auto eegImg = eegnetGifAnimator_.hasFrames()
                              ? eegnetGifAnimator_.getCurrentFrame()
                              : loadEegNetLibraryThumbnailStatic();
            if (eegImg.isValid())
                drawModelLibraryThumbImage (g, thumb, eegImg);
            else
            {
                const float iconSize = juce::jmin ((float) thumb.getWidth(), (float) thumb.getHeight()) * 0.38f;
                BuilderLibraryModalIcons::draw (g, BuilderLibraryModalIcons::Kind::activity,
                                                thumb.withSizeKeepingCentre (iconSize, iconSize).toFloat(),
                                                BuilderGraphDl::dataWireColour());
            }
        }
        else if (workflowCards && ! motorVideoActive)
        {
            const float iconSize = juce::jmin ((float) thumb.getWidth(), (float) thumb.getHeight()) * 0.38f;
            auto iconBounds = thumb.withSizeKeepingCentre (iconSize, iconSize).toFloat();
            BuilderLibraryModalIcons::draw (g, item.thumbIcon, iconBounds, kText.withAlpha (0.92f));
        }

        if (! motorVideoActive)
        {
            auto badgeArea = thumb.reduced (8).removeFromBottom (20).removeFromLeft (juce::jmin (thumb.getWidth() - 16, 80));
            g.setColour (kBadgeBg.withAlpha (0.92f));
            g.fillRoundedRectangle (badgeArea.toFloat(), 4.0f);
            g.setColour (kText.withAlpha (0.88f));
            g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            g.drawText (item.badge, badgeArea.reduced (6, 2), juce::Justification::centredLeft, true);
        }

        const bool hovered = (hoverCard_ == idx);
        g.setColour (hovered ? kText : kText.withAlpha (0.9f));
        g.setFont (workflowCards ? juce::FontOptions (13.5f) : juce::FontOptions (11.0f));
        g.drawText (item.title,
                    card.reduced (4, 6),
                    juce::Justification::topLeft,
                    true);

        if (hovered && ! motorVideoActive)
        {
            g.setColour (kAccent.withAlpha (0.35f));
            g.drawRoundedRectangle (thumb.toFloat(), 8.0f, 1.5f);
        }

        ++col;
        if (col >= cols)
        {
            col = 0;
            x = 0;
            y += thumbH + labelH + kCardGap;
        }
        else
            x += cardW + kCardGap;
    }
}

void BuilderLibraryModal::paintGridMotorVideoOverlays (juce::Graphics& g)
{
    const auto dialog = dialogBounds();
    const auto main = dialog.withTrimmedLeft (kSidebarW);
    auto gridArea = main.reduced (kPad, kPad);
    gridArea.removeFromTop (kHeaderH + 8);
    gridArea.removeFromTop (kFilterBarH + 12);

    const int cols = gridColumns();
    const int cardW = juce::jmax (140, (gridArea.getWidth() - (cols - 1) * kCardGap) / cols);
    const int thumbH = (int) ((float) cardW * gridCardAspect());
    const int labelH = gridCardLabelHeight();

    int col = 0;
    int x = 0;
    int y = 0;

    for (const int idx : filteredIndices_)
    {
        const auto& item = allItems_[(size_t) idx];
        juce::Rectangle<int> thumb (x, y, cardW, thumbH);

        if (catalogIndexHasMotorVideo (idx))
        {
            auto badgeArea = thumb.reduced (8).removeFromBottom (20).removeFromLeft (juce::jmin (thumb.getWidth() - 16, 80));
            g.setColour (kBadgeBg.withAlpha (0.92f));
            g.fillRoundedRectangle (badgeArea.toFloat(), 4.0f);
            g.setColour (kText.withAlpha (0.88f));
            g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
            g.drawText (item.badge, badgeArea.reduced (6, 2), juce::Justification::centredLeft, true);

            if (hoverCard_ == idx)
            {
                g.setColour (kAccent.withAlpha (0.35f));
                g.drawRoundedRectangle (thumb.toFloat(), 8.0f, 1.5f);
            }
        }

        ++col;
        if (col >= cols)
        {
            col = 0;
            x = 0;
            y += thumbH + labelH + kCardGap;
        }
        else
            x += cardW + kCardGap;
    }
}

void BuilderLibraryModal::paint (juce::Graphics& g)
{
    if (! open_)
        return;

    g.fillAll (kBackdrop);

    const auto dialog = dialogBounds();
    g.setColour (kDialogBg);
    g.fillRoundedRectangle (dialog.toFloat(), (float) kDialogRadius);
    g.setColour (kBorder.withAlpha (0.55f));
    g.drawRoundedRectangle (dialog.toFloat(), (float) kDialogRadius, 1.0f);

    const auto sidebar = dialog.withWidth (kSidebarW);
    g.setColour (kSidebarBg);
    g.fillRect (sidebar);

    g.setColour (kMainBg);
    g.fillRect (dialog.withTrimmedLeft (kSidebarW));

    // Sidebar header
    auto sideContent = sidebar.reduced (kPad, kPad);
    auto titleRow = sideContent.removeFromTop (28);
    auto iconArea = titleRow.removeFromLeft (22).toFloat();
    BuilderSideRailIcons::draw (g, headerIcon_, iconArea, kText.withAlpha (0.9f));
    g.setColour (kText);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText (title_, titleRow, juce::Justification::centredLeft, true);

    sideContent.removeFromTop (14);

    for (int i = 0; i < (int) navItems_.size(); ++i)
    {
        auto row = sideContent.removeFromTop (kNavRowH);
        const bool active = (i == selectedNav_);
        const bool hover = (i == hoverNav_);
        if (active || hover)
        {
            g.setColour (active ? kNavActive : kNavActive.withAlpha (0.65f));
            g.fillRoundedRectangle (row.toFloat(), 6.0f);
        }

        auto iconR = row.removeFromLeft (28).reduced (6).toFloat();
        BuilderLibraryModalIcons::draw (g,
                                        navItems_[(size_t) i].icon,
                                        iconR,
                                        kText.withAlpha (active ? 0.95f : 0.7f));

        g.setColour (active ? kText : kTextDim);
        g.setFont (juce::FontOptions (12.5f));
        g.drawText (navItems_[(size_t) i].label, row, juce::Justification::centredLeft, true);
    }

    sideContent.removeFromTop (10);
    g.setColour (kTextDim.withAlpha (0.75f));
    g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
    g.drawText ("BY TYPE", sideContent.removeFromTop (18), juce::Justification::centredLeft, true);
    sideContent.removeFromTop (4);

    for (int i = 0; i < (int) categories_.size(); ++i)
    {
        auto row = sideContent.removeFromTop (kCategoryRowH);
        const bool active = (i == selectedCategory_);
        const bool hover = (i == hoverCategory_);
        if (active || hover)
        {
            g.setColour (active ? kNavActive : kNavActive.withAlpha (0.5f));
            g.fillRoundedRectangle (row.toFloat(), 5.0f);
        }
        BuilderLibraryModalIcons::draw (g,
                                        categories_[(size_t) i].icon,
                                        row.removeFromLeft (26).reduced (5).toFloat(),
                                        (active ? kText : kTextDim).withAlpha (active ? 0.95f : 0.75f));
        g.setColour (active ? kText : kTextDim);
        g.setFont (juce::FontOptions (12.0f));
        g.drawText (categories_[(size_t) i].label, row, juce::Justification::centredLeft, true);
    }

    // Main header + filters
    const auto main = dialog.withTrimmedLeft (kSidebarW);
    const auto headerRects = computeHeaderRects (main);

    auto searchBox = headerRects.searchBox;
    g.setColour (kControlBg);
    g.fillRoundedRectangle (searchBox.toFloat(), (float) HeaderMetrics::corner);
    g.setColour (kBorder.withAlpha (0.4f));
    g.drawRoundedRectangle (searchBox.toFloat(), (float) HeaderMetrics::corner, 1.0f);
    BuilderLibraryModalIcons::draw (g,
                                    BuilderLibraryModalIcons::Kind::search,
                                    searchBox.removeFromLeft (HeaderMetrics::searchIconW).toFloat(),
                                    kTextDim);

    auto closeBtn = headerRects.closeBtn;
    g.setColour (hoverClose_ ? kControlHover : kControlBg);
    g.fillRoundedRectangle (closeBtn.toFloat(), (float) HeaderMetrics::corner);
    BuilderLibraryModalIcons::draw (g,
                                    BuilderLibraryModalIcons::Kind::closeX,
                                    closeBtn.reduced (6).toFloat(),
                                    kText.withAlpha (0.9f));

    auto layoutBtn = headerRects.layoutBtn;
    g.setColour (hoverLayout_ ? kControlHover : kControlBg);
    g.fillRoundedRectangle (layoutBtn.toFloat(), (float) HeaderMetrics::corner);
    BuilderLibraryModalIcons::draw (g,
                                    BuilderLibraryModalIcons::Kind::panelLeft,
                                    layoutBtn.reduced (6).toFloat(),
                                    kText.withAlpha (0.88f));

    auto importBtn = headerRects.importBtn;
    g.setColour (hoverImport_ ? kAccent.brighter (0.08f) : kAccent);
    g.fillRoundedRectangle (importBtn.toFloat(), (float) HeaderMetrics::corner);
    const auto importIconKind = (mode_ == Mode::workflows) ? BuilderLibraryModalIcons::Kind::plus
                                                           : BuilderLibraryModalIcons::Kind::folderPlus;
    auto importIconArea = importBtn.removeFromLeft (HeaderMetrics::importIconW);
    BuilderLibraryModalIcons::draw (g,
                                    importIconKind,
                                    importIconArea.reduced (6).toFloat(),
                                    juce::Colours::white);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (13.5f, juce::Font::bold));
    g.drawText (importButtonLabel_, importBtn.reduced (6, 0), juce::Justification::centredLeft, true);

    auto filterBar = main.reduced (kPad, kPad);
    filterBar.removeFromTop (kHeaderH + 8);
    filterBar.setHeight (kFilterBarH);

    auto filters = filterBar.removeFromLeft (filterBar.getWidth() - 120);
    auto f0 = filters.removeFromLeft (juce::jmin (140, filters.getWidth() / 2)).reduced (0, 4);
    filters.removeFromLeft (8);
    auto f1 = filters.removeFromLeft (juce::jmin (140, filters.getWidth())).reduced (0, 4);
    drawPillButton (g, f0, filterLabel0_, hoverFilter0_ != 0, true);
    drawPillButton (g, f1, filterLabel1_, hoverFilter1_ != 0, true);

    auto sortBtn = filterBar.reduced (0, 4);
    drawPillButton (g, sortBtn, "Recent", hoverSort_ != 0, false);
    drawSortIcon (g, sortBtn.removeFromRight (26).toFloat(), kTextDim);
}

bool BuilderLibraryModal::keyPressed (const juce::KeyPress& key)
{
    if (open_ && key == juce::KeyPress::escapeKey)
    {
        closeModal();
        return true;
    }
    return false;
}

void BuilderLibraryModal::mouseMove (const juce::MouseEvent& e)
{
    if (! open_)
        return;

    const auto dialog = dialogBounds();
    if (! dialog.contains (e.getPosition()))
    {
        hoverNav_ = hoverCategory_ = hoverCard_ = -1;
        hoverClose_ = hoverImport_ = hoverLayout_ = 0;
        hoverFilter0_ = hoverFilter1_ = hoverSort_ = 0;
        repaint();
        return;
    }

    const auto sidebar = dialog.withWidth (kSidebarW).reduced (kPad, kPad);
    auto navArea = sidebar.withTrimmedTop (42);
    navArea.setHeight ((int) navItems_.size() * kNavRowH);

    hoverNav_ = -1;
    if (navArea.contains (e.getPosition()))
        hoverNav_ = (e.getPosition().y - navArea.getY()) / kNavRowH;

    auto catArea = sidebar.withTrimmedTop (42 + (int) navItems_.size() * kNavRowH + 32);
    catArea.setHeight ((int) categories_.size() * kCategoryRowH);
    hoverCategory_ = -1;
    if (catArea.contains (e.getPosition()))
        hoverCategory_ = (e.getPosition().y - catArea.getY()) / kCategoryRowH;

    const auto main = dialog.withTrimmedLeft (kSidebarW);
    const auto headerRects = computeHeaderRects (main);

    hoverClose_ = headerRects.closeBtn.contains (e.getPosition()) ? 1 : 0;
    hoverLayout_ = headerRects.layoutBtn.contains (e.getPosition()) ? 1 : 0;
    hoverImport_ = headerRects.importBtn.contains (e.getPosition()) ? 1 : 0;

    auto filterBar = main.reduced (kPad, kPad);
    filterBar.removeFromTop (kHeaderH + 8);
    filterBar.setHeight (kFilterBarH);
    auto filters = filterBar.removeFromLeft (filterBar.getWidth() - 120);
    auto f0 = filters.removeFromLeft (juce::jmin (140, filters.getWidth() / 2)).reduced (0, 4);
    filters.removeFromLeft (8);
    auto f1 = filters.removeFromLeft (juce::jmin (140, filters.getWidth())).reduced (0, 4);
    auto sortBtn = filterBar.reduced (0, 4);
    hoverFilter0_ = f0.contains (e.getPosition()) ? 1 : 0;
    hoverFilter1_ = f1.contains (e.getPosition()) ? 1 : 0;
    hoverSort_ = sortBtn.contains (e.getPosition()) ? 1 : 0;

    hoverCard_ = -1;
    if (gridViewport_.getBounds().contains (e.getPosition()))
    {
        const auto local = e.getPosition() - gridViewport_.getPosition() + gridViewport_.getViewPosition();
        const int cols = gridColumns();
        const auto gridArea = gridViewport_.getBounds();
        const int cardW = juce::jmax (140, (gridArea.getWidth() - (cols - 1) * kCardGap) / cols);
        const int thumbH = (int) ((float) cardW * gridCardAspect());
        const int rowH = thumbH + gridCardLabelHeight() + kCardGap;
        const int col = juce::jmax (0, local.x / (cardW + kCardGap));
        const int row = juce::jmax (0, local.y / rowH);
        const int index = row * cols + col;
        if (index >= 0 && index < (int) filteredIndices_.size())
            hoverCard_ = filteredIndices_[(size_t) index];
    }

    repaint();
}

void BuilderLibraryModal::mouseExit (const juce::MouseEvent&)
{
    hoverNav_ = hoverCategory_ = hoverCard_ = -1;
    hoverClose_ = hoverImport_ = hoverLayout_ = 0;
    hoverFilter0_ = hoverFilter1_ = hoverSort_ = 0;
    repaint();
}

void BuilderLibraryModal::mouseDown (const juce::MouseEvent& e)
{
    if (! open_)
        return;

    if (! dialogBounds().contains (e.getPosition()))
    {
        closeModal();
        return;
    }

    if (hoverClose_ != 0)
    {
        closeModal();
        return;
    }

    if (hoverNav_ >= 0 && hoverNav_ < (int) navItems_.size())
    {
        selectedNav_ = hoverNav_;
        rebuildFilteredItems();
        resized();
        repaint();
        return;
    }

    if (hoverCategory_ >= 0 && hoverCategory_ < (int) categories_.size())
    {
        selectedCategory_ = (selectedCategory_ == hoverCategory_) ? -1 : hoverCategory_;
        rebuildFilteredItems();
        resized();
        repaint();
        return;
    }

    if (hoverCard_ >= 0 && hoverCard_ < (int) allItems_.size() && mode_ == Mode::models)
    {
        const auto& item = allItems_[(size_t) hoverCard_];
        if (item.modelId.isNotEmpty() && onModelPlaced)
        {
            onModelPlaced (item.modelId);
            closeModal();
        }
    }
}
