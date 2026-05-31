#include "BuilderFilesPanel.h"
#include "BuilderDrag.h"
#include "BuilderSideRailIcons.h"
#include "MainComponent.h"
#include "MainComponentFileImport.h"
#include "Tools/Recording.h"

namespace
{
const juce::Colour kBg { 0xff16161a };
const juce::Colour kSearchBg { 0xff232328 };
const juce::Colour kBorder { 0xff2a2a30 };
const juce::Colour kText { 0xffe8e8ec };
const juce::Colour kTextDim { 0xff8a8a94 };
constexpr int kSearchIconPad = 30;
constexpr int kHorizontalMargin = 10;
} // namespace

BuilderFilesPanel::ListContent::ListContent (BuilderFilesPanel& owner)
    : owner_ (owner)
{
}

void BuilderFilesPanel::ListContent::paint (juce::Graphics& g)
{
    owner_.rebuildRowLayout();
    for (size_t i = 0; i < owner_.rows_.size() && i < owner_.rowBounds_.size(); ++i)
        owner_.drawTreeRow (g, owner_.rows_[i], owner_.rowBounds_[i], (int) i == owner_.hoverRow_);
}

void BuilderFilesPanel::ListContent::mouseDown (const juce::MouseEvent& e)
{
    owner_.mouseDown (e.getEventRelativeTo (&owner_));
}

void BuilderFilesPanel::ListContent::mouseDrag (const juce::MouseEvent& e)
{
    owner_.mouseDrag (e.getEventRelativeTo (&owner_));
}

void BuilderFilesPanel::ListContent::mouseUp (const juce::MouseEvent& e)
{
    owner_.mouseUp (e.getEventRelativeTo (&owner_));
}

void BuilderFilesPanel::ListContent::mouseMove (const juce::MouseEvent& e)
{
    owner_.mouseMove (e.getEventRelativeTo (&owner_));
}

void BuilderFilesPanel::ListContent::mouseExit (const juce::MouseEvent& e)
{
    owner_.mouseExit (e.getEventRelativeTo (&owner_));
}

BuilderFilesPanel::BuilderFilesPanel (MainComponent& main)
    : main_ (main),
      listContent_ (*this)
{
    library_.setProvider ([this]
    {
        std::vector<BuilderFilesLibrary::LoadedFile> out;
        for (int i = 0; i < main_.getRecordingCount(); ++i)
        {
            const auto& rec = *main_.getRecording(i);
            BuilderFilesLibrary::LoadedFile entry;
            entry.displayName = rec.fileName.isNotEmpty() ? rec.fileName : ("Recording " + juce::String (i + 1));
            entry.recordingIndex = i;
            entry.category = "loaded";
            if (rec.sourceFilePath.isNotEmpty())
                entry.sourceFile = juce::File (rec.sourceFilePath);
            out.push_back (std::move (entry));
        }
        return out;
    });

    searchEditor_.setMultiLine (false);
    searchEditor_.setReturnKeyStartsNewLine (false);
    searchEditor_.setScrollbarsShown (false);
    searchEditor_.setCaretVisible (true);
    searchEditor_.setPopupMenuEnabled (false);
    searchEditor_.setMouseClickGrabsKeyboardFocus (true);
    searchEditor_.setTextToShowWhenEmpty ("Search...", kTextDim);
    searchEditor_.setBorder (juce::BorderSize<int> (0));
    searchEditor_.setJustification (juce::Justification::centredLeft);
    searchEditor_.setFont (juce::FontOptions (12.0f));
    searchEditor_.setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    searchEditor_.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    searchEditor_.setColour (juce::TextEditor::textColourId, kText);
    searchEditor_.setColour (juce::CaretComponent::caretColourId, kText);
    searchEditor_.addListener (this);

    addAndMakeVisible (searchEditor_);
    listViewport_.setViewedComponent (&listContent_, false);
    listViewport_.setScrollBarsShown (true, false);
    addAndMakeVisible (listViewport_);

    rebuildDisplayRows();
}

void BuilderFilesPanel::refreshFromMain()
{
    library_.refresh();
    rebuildDisplayRows();
    repaint();
}

void BuilderFilesPanel::visibilityChanged()
{
    if (isShowing())
        refreshFromMain();
}

void BuilderFilesPanel::textEditorTextChanged (juce::TextEditor&)
{
    rebuildDisplayRows();
    repaint();
}

juce::String BuilderFilesPanel::folderPathLabelForRecording (int recordingIndex) const
{
    if (recordingIndex < 0 || recordingIndex >= main_.getRecordingCount())
        return {};

    const Recording* rec = main_.getRecording (recordingIndex);
    if (rec == nullptr)
        return {};

    juce::StringArray parts;
    int folderId = rec->sidebarFolderIndex;
    while (folderId >= 0 && folderId < (int) main_.sidebarFolderNames_.size())
    {
        const juce::String name = main_.sidebarFolderNames_[(size_t) folderId].trim();
        if (name.isNotEmpty())
            parts.insert (0, name);
        folderId = folderId < (int) main_.sidebarFolderParent_.size()
                       ? main_.sidebarFolderParent_[(size_t) folderId]
                       : -1;
    }

    juce::String label = rec->fileName;
    if (parts.size() > 0)
        label = parts.joinIntoString ("/") + "/" + label;
    return label;
}

void BuilderFilesPanel::appendFolderTree (int folderId, int depth)
{
    if (folderId < 0 || folderId >= (int) main_.sidebarFolderNames_.size())
        return;

    const juce::String folderName = main_.sidebarFolderNames_[(size_t) folderId].trim();
    if (folderName.isEmpty())
        return;

    DisplayRow header;
    header.kind = DisplayRow::Kind::folder;
    header.title = folderName;
    header.folderId = folderId;
    header.depth = depth;
    rows_.push_back (header);

    const bool expanded = folderId < (int) main_.sidebarFolderExpanded_.size()
                              ? main_.sidebarFolderExpanded_[(size_t) folderId]
                              : true;
    if (! expanded)
        return;

    for (int ri = 0; ri < main_.getRecordingCount(); ++ri)
    {
        const Recording* rec = main_.getRecording (ri);
        if (rec == nullptr || rec->sidebarFolderIndex != folderId)
            continue;

        DisplayRow leaf;
        leaf.kind = DisplayRow::Kind::file;
        leaf.title = rec->fileName.isNotEmpty() ? rec->fileName : ("Recording " + juce::String (ri + 1));
        leaf.recordingIndex = ri;
        leaf.depth = depth + 1;
        for (size_t fi = 0; fi < library_.getAllFiles().size(); ++fi)
        {
            if (library_.getAllFiles()[fi].recordingIndex == ri)
            {
                leaf.fileLibraryIndex = (int) fi;
                break;
            }
        }
        rows_.push_back (leaf);
    }

    for (int child = 0; child < (int) main_.sidebarFolderNames_.size(); ++child)
    {
        const int p = child < (int) main_.sidebarFolderParent_.size()
                          ? main_.sidebarFolderParent_[(size_t) child]
                          : -1;
        if (p == folderId)
            appendFolderTree (child, depth + 1);
    }
}

void BuilderFilesPanel::rebuildDisplayRows()
{
    rows_.clear();
    library_.refresh();

    const juce::String query = searchEditor_.getText().trim();
    if (query.isNotEmpty())
    {
        const auto indices = library_.getFilteredFileIndices (query);
        if (indices.empty())
        {
            DisplayRow hint;
            hint.kind = DisplayRow::Kind::emptyHint;
            hint.title = library_.getAllFiles().empty() ? "No EEG loaded" : "No results";
            rows_.push_back (hint);
        }
        else
        {
            for (const int fi : indices)
            {
                const auto& file = library_.getAllFiles()[(size_t) fi];
                DisplayRow leaf;
                leaf.kind = DisplayRow::Kind::file;
                leaf.title = folderPathLabelForRecording (file.recordingIndex);
                leaf.fileLibraryIndex = fi;
                leaf.recordingIndex = file.recordingIndex;
                rows_.push_back (leaf);
            }
        }

        listContent_.setSize (juce::jmax (getWidth(), 1), juce::jmax ((int) rows_.size() * rowH_, rowH_));
        return;
    }

    for (int fi = 0; fi < (int) main_.sidebarFolderNames_.size(); ++fi)
    {
        const int p = fi < (int) main_.sidebarFolderParent_.size()
                          ? main_.sidebarFolderParent_[(size_t) fi]
                          : -1;
        if (p < 0)
            appendFolderTree (fi, 0);
    }

    for (int ri = 0; ri < main_.getRecordingCount(); ++ri)
    {
        const Recording* rec = main_.getRecording (ri);
        if (rec == nullptr)
            continue;

        const int fi = rec->sidebarFolderIndex;
        const bool invalidFolder = fi >= 0 && (fi >= (int) main_.sidebarFolderNames_.size()
                                                  || main_.sidebarFolderNames_[(size_t) fi].trim().isEmpty());
        if (fi < 0 || invalidFolder)
        {
            DisplayRow leaf;
            leaf.kind = DisplayRow::Kind::file;
            leaf.title = rec->fileName.isNotEmpty() ? rec->fileName : ("Recording " + juce::String (ri + 1));
            leaf.recordingIndex = ri;
            for (size_t libIdx = 0; libIdx < library_.getAllFiles().size(); ++libIdx)
            {
                if (library_.getAllFiles()[libIdx].recordingIndex == ri)
                {
                    leaf.fileLibraryIndex = (int) libIdx;
                    break;
                }
            }
            rows_.push_back (leaf);
        }
    }

    if (rows_.empty())
    {
        DisplayRow hint;
        hint.kind = DisplayRow::Kind::emptyHint;
        hint.title = "No EEG loaded";
        rows_.push_back (hint);
    }

    listContent_.setSize (juce::jmax (getWidth(), 1), juce::jmax ((int) rows_.size() * rowH_, rowH_));
}

void BuilderFilesPanel::rebuildRowLayout()
{
    rowBounds_.clear();
    int y = 0;
    for (size_t i = 0; i < rows_.size(); ++i)
    {
        rowBounds_.push_back ({ 0, y, listContent_.getWidth(), rowH_ });
        y += rowH_;
    }
}

void BuilderFilesPanel::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (headerH_);

    auto searchRow = area.removeFromTop (searchH_).reduced (kHorizontalMargin, 6);
    sortButtonBounds_ = searchRow.removeFromRight (28);
    searchFieldBounds_ = searchRow.reduced (0, 2);
    searchEditor_.setBounds (searchFieldBounds_.withTrimmedLeft (kSearchIconPad));

    listViewport_.setBounds (area);
    rebuildDisplayRows();
}

void BuilderFilesPanel::drawSearchRow (juce::Graphics& g, juce::Rectangle<int> area)
{
    auto field = searchFieldBounds_.isEmpty() ? area.withTrimmedRight (32) : searchFieldBounds_;
    g.setColour (kSearchBg);
    g.fillRoundedRectangle (field.toFloat(), 6.0f);
    g.setColour (kBorder.withAlpha (0.6f));
    g.drawRoundedRectangle (field.toFloat().reduced (0.5f), 6.0f, 0.8f);

    const auto iconArea = juce::Rectangle<float> ((float) field.getX() + 9.0f,
                                                  (float) field.getCentreY() - 6.0f, 12.0f, 12.0f);
    g.setColour (kTextDim);
    g.drawEllipse (iconArea.getX(), iconArea.getY(), iconArea.getWidth(), iconArea.getHeight(), 1.2f);
    g.drawLine (iconArea.getRight() - 1.0f, iconArea.getBottom() - 1.0f,
                iconArea.getRight() + 3.0f, iconArea.getBottom() + 3.0f, 1.2f);

    if (! sortButtonBounds_.isEmpty())
    {
        g.setColour (kTextDim);
        const float cx = (float) sortButtonBounds_.getCentreX();
        const float cy = (float) sortButtonBounds_.getCentreY();
        g.drawLine (cx - 4.0f, cy - 5.0f, cx + 4.0f, cy - 5.0f, 1.3f);
        g.drawLine (cx - 6.0f, cy, cx + 6.0f, cy, 1.3f);
        g.drawLine (cx - 4.0f, cy + 5.0f, cx + 4.0f, cy + 5.0f, 1.3f);
    }
}

void BuilderFilesPanel::drawTreeRow (juce::Graphics& g,
                                     const DisplayRow& row,
                                     juce::Rectangle<int> bounds,
                                     bool hover) const
{
    if (row.kind == DisplayRow::Kind::emptyHint)
    {
        g.setFont (juce::FontOptions (11.5f));
        g.setColour (kTextDim);
        g.drawText (row.title, bounds.reduced (12, 0), juce::Justification::centredLeft, true);
        return;
    }

    if (hover)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRect (bounds);
    }

    const int indent = juce::jlimit (0, 120, row.depth * 14);
    const int x = bounds.getX() + 8 + indent;
    const int yMid = bounds.getCentreY();
    g.setFont (juce::FontOptions (12.0f));

    if (row.kind == DisplayRow::Kind::folder)
    {
        const bool expanded = row.folderId >= 0 && row.folderId < (int) main_.sidebarFolderExpanded_.size()
                                  ? main_.sidebarFolderExpanded_[(size_t) row.folderId]
                                  : true;
        g.setColour (kTextDim);
        const float chevronX = (float) x;
        const float chevronY = (float) yMid;
        juce::Path chev;
        if (expanded)
        {
            chev.startNewSubPath (chevronX, chevronY - 2.5f);
            chev.lineTo (chevronX + 5.0f, chevronY + 2.5f);
            chev.lineTo (chevronX + 10.0f, chevronY - 2.5f);
        }
        else
        {
            chev.startNewSubPath (chevronX, chevronY - 3.0f);
            chev.lineTo (chevronX + 5.0f, chevronY);
            chev.lineTo (chevronX, chevronY + 3.0f);
        }
        g.strokePath (chev, juce::PathStrokeType (1.3f));

        auto folder = juce::Rectangle<float> ((float) x + 16.0f, (float) yMid - 6.0f, 14.0f, 11.0f);
        g.drawRoundedRectangle (folder, 2.0f, 1.1f);
        g.drawRoundedRectangle (folder.withHeight (folder.getHeight() * 0.45f)
                                          .withWidth (folder.getWidth() * 0.55f)
                                          .translated (0.0f, -folder.getHeight() * 0.35f),
                               1.5f, 1.1f);

        g.setColour (kText.withAlpha (0.92f));
        g.drawText (row.title, bounds.withTrimmedLeft (x + 36).withTrimmedRight (8),
                    juce::Justification::centredLeft, true);
        return;
    }

    auto iconArea = juce::Rectangle<float> ((float) x + 14.0f, (float) yMid - 8.0f, 16.0f, 16.0f);
    BuilderSideRailIcons::draw (g, BuilderSideRail::IconKind::files, iconArea, kTextDim);
    g.setColour (kText.withAlpha (0.92f));
    g.drawText (row.title, bounds.withTrimmedLeft (x + 36).withTrimmedRight (8),
                juce::Justification::centredLeft, true);
}

void BuilderFilesPanel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kBorder.withAlpha (0.55f));
    g.drawVerticalLine (0, 0.0f, (float) getHeight());

    auto bounds = getLocalBounds();
    auto header = bounds.removeFromTop (headerH_);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.setColour (kText);
    g.drawText ("Files", header.reduced (12, 0), juce::Justification::centredLeft, true);

    drawSearchRow (g, bounds.removeFromTop (searchH_).reduced (kHorizontalMargin, 6));

    g.setColour (kBorder.withAlpha (0.35f));
    g.fillRect (10, headerH_ + searchH_, getWidth() - 20, 1);

    if (dragHover_)
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (listViewport_.getBounds());
        g.setColour (kTextDim);
        g.setFont (juce::FontOptions (11.5f));
        g.drawText ("Drop EEG files or folders", listViewport_.getBounds(), juce::Justification::centred, true);
    }
}

int BuilderFilesPanel::hitTestRowIndex (int y) const
{
    const juce::Point<int> local = listViewport_.getLocalPoint (this, juce::Point<int> (0, y));
    const int ly = listViewport_.getLocalPoint (&listContent_, local).y;
    for (size_t i = 0; i < rowBounds_.size(); ++i)
        if (rowBounds_[i].contains (0, ly))
            return (int) i;
    return -1;
}

int BuilderFilesPanel::chevronToggleRightX (const DisplayRow& row)
{
    const int indent = juce::jlimit (0, 120, row.depth * 14);
    return 8 + indent + 14;
}

juce::Point<int> BuilderFilesPanel::eventPointInListContent (const juce::MouseEvent& e) const
{
    return listContent_.getLocalPoint (this, e.getPosition());
}

void BuilderFilesPanel::startFolderDragIfNeeded (const juce::MouseEvent& e)
{
    if (pendingDragFolderId_ < 0 || folderDragStarted_)
        return;
    if (e.getDistanceFromDragStart() <= 6)
        return;

    auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this);
    if (container == nullptr)
        return;

    juce::String title;
    for (const auto& row : rows_)
    {
        if (row.kind == DisplayRow::Kind::folder && row.folderId == pendingDragFolderId_)
        {
            title = row.title;
            break;
        }
    }
    if (title.isEmpty() && pendingDragFolderId_ < (int) main_.sidebarFolderNames_.size())
        title = main_.sidebarFolderNames_[(size_t) pendingDragFolderId_];

    folderDragStarted_ = true;
    container->startDragging (BuilderDrag::makeDatasetPayload (pendingDragFolderId_, title),
                              this,
                              juce::ScaledImage(),
                              true,
                              nullptr,
                              nullptr);
}

void BuilderFilesPanel::startFileDragIfNeeded (const juce::MouseEvent& e)
{
    if (pendingDragFileRecIdx_ < 0 || fileDragStarted_)
        return;
    if (e.getDistanceFromDragStart() <= 6)
        return;

    auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this);
    if (container == nullptr)
        return;

    juce::String title;
    for (const auto& row : rows_)
    {
        if (row.kind == DisplayRow::Kind::file && row.recordingIndex == pendingDragFileRecIdx_)
        {
            title = row.title;
            break;
        }
    }
    if (title.isEmpty() && pendingDragFileRecIdx_ < main_.getRecordingCount())
    {
        const Recording* rec = main_.getRecording (pendingDragFileRecIdx_);
        if (rec != nullptr)
            title = rec->fileName;
    }

    fileDragStarted_ = true;
    container->startDragging (BuilderDrag::makeEegPayload (pendingDragFileRecIdx_, title),
                              this,
                              juce::ScaledImage(),
                              true,
                              nullptr,
                              nullptr);
}

void BuilderFilesPanel::mouseDown (const juce::MouseEvent& e)
{
    const juce::Point<int> p = e.getPosition();

    if (! searchFieldBounds_.contains (p) && searchEditor_.hasKeyboardFocus (true))
        searchEditor_.giveAwayKeyboardFocus();

    pendingDragFolderId_ = -1;
    pendingDragFileRecIdx_ = -1;
    folderDragStarted_ = false;
    fileDragStarted_ = false;

    const int row = hitTestRowIndex (p.y);
    if (row < 0 || row >= (int) rows_.size())
        return;

    const auto& hit = rows_[(size_t) row];

    if (hit.kind == DisplayRow::Kind::folder)
    {
        const int folderId = hit.folderId;
        if (folderId < 0)
            return;

        const int localX = eventPointInListContent (e).x;
        if (localX < chevronToggleRightX (hit))
        {
            if (folderId < (int) main_.sidebarFolderExpanded_.size())
            {
                main_.sidebarFolderExpanded_[(size_t) folderId] = ! main_.sidebarFolderExpanded_[(size_t) folderId];
                rebuildDisplayRows();
                repaint();
            }
            return;
        }

        pendingDragFolderId_ = folderId;
        return;
    }

    if (hit.kind == DisplayRow::Kind::file)
    {
        pendingDragFileRecIdx_ = hit.recordingIndex;
    }
}

void BuilderFilesPanel::mouseDrag (const juce::MouseEvent& e)
{
    startFolderDragIfNeeded (e);
    startFileDragIfNeeded (e);
}

void BuilderFilesPanel::mouseUp (const juce::MouseEvent&)
{
    if (pendingDragFileRecIdx_ >= 0 && ! fileDragStarted_)
    {
        main_.selectRecording (pendingDragFileRecIdx_);
        if (onFileSelected)
        {
            for (const auto& file : library_.getAllFiles())
            {
                if (file.recordingIndex == pendingDragFileRecIdx_)
                {
                    onFileSelected (file);
                    break;
                }
            }
        }
    }

    pendingDragFolderId_ = -1;
    pendingDragFileRecIdx_ = -1;
    folderDragStarted_ = false;
    fileDragStarted_ = false;
}

void BuilderFilesPanel::mouseMove (const juce::MouseEvent& e)
{
    const int row = hitTestRowIndex (e.y);
    if (row != hoverRow_)
    {
        hoverRow_ = row;
        listContent_.repaint();
    }
}

void BuilderFilesPanel::mouseExit (const juce::MouseEvent&)
{
    hoverRow_ = -1;
    listContent_.repaint();
}

bool BuilderFilesPanel::pathInterestedInFileDrag (const juce::StringArray& files)
{
    return isInterestedInEegFileDrag (files);
}

bool BuilderFilesPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    return pathInterestedInFileDrag (files);
}

void BuilderFilesPanel::fileDragEnter (const juce::StringArray&, int, int)
{
    dragHover_ = true;
    repaint();
}

void BuilderFilesPanel::fileDragExit (const juce::StringArray&)
{
    dragHover_ = false;
    repaint();
}

void BuilderFilesPanel::filesDropped (const juce::StringArray& files, int, int)
{
    dragHover_ = false;
    main_.importDroppedPaths (files);
    refreshFromMain();
    repaint();
}
