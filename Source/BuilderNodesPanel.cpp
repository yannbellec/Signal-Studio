// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderNodesPanel.h"
#include "BuilderDrag.h"
#include "BuilderSideRailIcons.h"
#include "CardRegistry.h"
#include "CardSettings.h"
#include <algorithm>
#include <functional>
#include <map>
#include <set>

namespace
{
const juce::Colour kBg { 0xff16161a };
const juce::Colour kSearchBg { 0xff232328 };
const juce::Colour kBorder { 0xff2a2a30 };
const juce::Colour kText { 0xffe8e8ec };
const juce::Colour kTextDim { 0xff8a8a94 };
const juce::Colour kPillBg { 0xff3a3a42 };
constexpr int kSearchIconPad = 30;
constexpr int kHorizontalMargin = 10;

bool isFiltersTreeFolderPath (const juce::String& path)
{
    return path.equalsIgnoreCase ("filters") || path.startsWithIgnoreCase ("filters/");
}

bool isViewersTreeFolderPath (const juce::String& path)
{
    return path.equalsIgnoreCase ("viewers") || path.startsWithIgnoreCase ("viewers/");
}

bool isEventsTreeFolderPath (const juce::String& path)
{
    return path.equalsIgnoreCase ("events") || path.startsWithIgnoreCase ("events/");
}

bool isRejectTreeFolderPath (const juce::String& path)
{
    return path.equalsIgnoreCase ("reject") || path.startsWithIgnoreCase ("reject/");
}

bool isSpatialTreatmentTreeFolderPath (const juce::String& path)
{
    return path.equalsIgnoreCase ("Traitement Spatial") || path.startsWithIgnoreCase ("Traitement Spatial/");
}

bool isNumberedLibraryTreeFolderPath (const juce::String& path)
{
    if (path.isEmpty())
        return true;
    const juce::String top = path.upToFirstOccurrenceOf ("/", false, false);
    if (top.startsWithIgnoreCase ("01_") || top.startsWithIgnoreCase ("02_")
        || top.startsWithIgnoreCase ("03_") || top.startsWithIgnoreCase ("04_")
        || top.startsWithIgnoreCase ("05_") || top.startsWithIgnoreCase ("06_")
        || top.startsWithIgnoreCase ("07_"))
        return true;
    return path.equalsIgnoreCase ("Blueprints") || path.startsWithIgnoreCase ("Blueprints/");
}

bool isBuilderLibraryTreeFolderPath (const juce::String& path)
{
    if (isNumberedLibraryTreeFolderPath (path))
        return true;
    return isFiltersTreeFolderPath (path) || isSpatialTreatmentTreeFolderPath (path)
           || isEventsTreeFolderPath (path) || isViewersTreeFolderPath (path)
           || isRejectTreeFolderPath (path);
}

/** Strip leading "01_", "2_", etc. and show spaces instead of underscores. */
juce::String displayFolderSegmentName (juce::String segment)
{
    segment = segment.trim();
    if (segment.isEmpty())
        return segment;

    int i = 0;
    while (i < segment.length() && juce::CharacterFunctions::isDigit (segment[i]))
        ++i;
    if (i > 0 && i < segment.length() && segment[i] == '_')
        segment = segment.substring (i + 1);

    segment = segment.replaceCharacter ('_', ' ');
    while (segment.contains ("  "))
        segment = segment.replace ("  ", " ");
    return segment.trim();
}

bool isUserCardManifest (const CardManifest& manifest)
{
    return manifest.id.startsWithIgnoreCase ("user.")
           || manifest.category.startsWithIgnoreCase ("user");
}

std::vector<const CardManifest*> filteredUserCardManifests (const juce::String& searchQuery)
{
    std::vector<const CardManifest*> cards;
    if (! CardSettings::thirdPartyCardsEnabled())
        return cards;

    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();

    const auto query = searchQuery.trim();
    for (const auto& manifest : reg.all())
    {
        if (! isUserCardManifest (manifest))
            continue;
        if (query.isNotEmpty()
            && ! manifest.displayName.containsIgnoreCase (query)
            && ! manifest.id.containsIgnoreCase (query)
            && ! manifest.category.containsIgnoreCase (query))
            continue;
        cards.push_back (&manifest);
    }

    std::sort (cards.begin(), cards.end(),
               [] (const CardManifest* a, const CardManifest* b)
               {
                   return a->displayName.compareIgnoreCase (b->displayName) < 0;
               });
    return cards;
}
} // namespace

BuilderNodesPanel::ListContent::ListContent (BuilderNodesPanel& owner)
    : owner_ (owner)
{
}

void BuilderNodesPanel::ListContent::paint (juce::Graphics& g)
{
    owner_.rebuildRowLayout();
    for (size_t i = 0; i < owner_.rows_.size() && i < owner_.rowBounds_.size(); ++i)
        owner_.drawTreeRow (g, owner_.rows_[i], owner_.rowBounds_[i], (int) i == owner_.hoverRow_);
}

void BuilderNodesPanel::ListContent::mouseDown (const juce::MouseEvent& e)
{
    owner_.mouseDown (e.getEventRelativeTo (&owner_));
}

void BuilderNodesPanel::ListContent::mouseDrag (const juce::MouseEvent& e)
{
    owner_.mouseDrag (e.getEventRelativeTo (&owner_));
}

void BuilderNodesPanel::ListContent::mouseUp (const juce::MouseEvent& e)
{
    owner_.mouseUp (e.getEventRelativeTo (&owner_));
}

void BuilderNodesPanel::ListContent::mouseMove (const juce::MouseEvent& e)
{
    owner_.mouseMove (e.getEventRelativeTo (&owner_));
}

void BuilderNodesPanel::ListContent::mouseExit (const juce::MouseEvent& e)
{
    owner_.mouseExit (e.getEventRelativeTo (&owner_));
}

BuilderNodesPanel::BuilderNodesPanel()
    : listContent_ (*this)
{
    library_.setRootDirectory (BuilderToolLibrary::getDefaultRootDirectory());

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

void BuilderNodesPanel::visibilityChanged()
{
    if (isShowing())
    {
        BuilderToolLibrary::ensureDefaultLibraryOnDisk();
        library_.refresh();
        rebuildDisplayRows();
        repaint();
    }
}

void BuilderNodesPanel::textEditorTextChanged (juce::TextEditor&)
{
    rebuildDisplayRows();
    repaint();
}

void BuilderNodesPanel::textEditorEscapeKeyPressed (juce::TextEditor& editor)
{
    if (&editor == &searchEditor_)
    {
        searchEditor_.clear();
        rebuildDisplayRows();
        repaint();
    }
}

void BuilderNodesPanel::rebuildFlatSearchRows (const std::vector<int>& indices)
{
    std::vector<int> sorted = indices;
    std::sort (sorted.begin(), sorted.end(),
               [this] (int a, int b)
               {
                   return library_.getAllTools()[(size_t) a].displayName.compareIgnoreCase (
                              library_.getAllTools()[(size_t) b].displayName)
                          < 0;
               });

    for (const int ti : sorted)
    {
        const auto& tool = library_.getAllTools()[(size_t) ti];
        DisplayRow leaf;
        leaf.kind = DisplayRow::Kind::tool;
        leaf.title = tool.displayName;
        leaf.categoryPath = tool.category;
        leaf.toolLibraryIndex = ti;
        rows_.push_back (leaf);
    }
}

void BuilderNodesPanel::rebuildTreeRows (const std::vector<int>& indices)
{
    std::map<juce::String, std::vector<int>> toolsByCategory;
    std::set<juce::String> folderPaths;
    for (const int ti : indices)
    {
        const auto& tool = library_.getAllTools()[(size_t) ti];
        juce::String cat = tool.category.isEmpty() ? "General" : tool.category;
        toolsByCategory[cat].push_back (ti);
        folderPaths.insert (cat);
        juce::String parent = cat;
        while (parent.contains ("/"))
        {
            parent = parent.upToLastOccurrenceOf ("/", false, false);
            folderPaths.insert (parent);
        }
    }
    for (const auto& path : library_.getCategoryFolderPaths())
    {
        folderPaths.insert (path);
        juce::String parent = path;
        while (parent.contains ("/"))
        {
            parent = parent.upToLastOccurrenceOf ("/", false, false);
            folderPaths.insert (parent);
        }
    }

    std::map<juce::String, std::vector<juce::String>> childrenByParent;
    for (const auto& path : folderPaths)
    {
        if (path.isEmpty())
            continue;
        const int slash = path.lastIndexOfChar ('/');
        const juce::String parent = slash >= 0 ? path.substring (0, slash) : juce::String();
        childrenByParent[parent].push_back (path);
    }

    auto folderSort = [] (const juce::String& a, const juce::String& b)
    {
        const juce::String nameA = a.fromLastOccurrenceOf ("/", false, false);
        const juce::String nameB = b.fromLastOccurrenceOf ("/", false, false);
        if (nameA.equalsIgnoreCase ("filters"))
            return true;
        if (nameB.equalsIgnoreCase ("filters"))
            return false;
        if (nameA.equalsIgnoreCase ("Traitement Spatial"))
            return true;
        if (nameB.equalsIgnoreCase ("Traitement Spatial"))
            return false;
        if (nameA.equalsIgnoreCase ("events"))
            return true;
        if (nameB.equalsIgnoreCase ("events"))
            return false;
        if (nameA.equalsIgnoreCase ("reject"))
            return true;
        if (nameB.equalsIgnoreCase ("reject"))
            return false;
        if (nameA.equalsIgnoreCase ("viewers"))
            return true;
        if (nameB.equalsIgnoreCase ("viewers"))
            return false;
        if (a.startsWithIgnoreCase ("viewers/") && b.startsWithIgnoreCase ("viewers/"))
        {
            if (nameA.equalsIgnoreCase ("events"))
                return true;
            if (nameB.equalsIgnoreCase ("events"))
                return false;
            if (nameA.equalsIgnoreCase ("plots"))
                return true;
            if (nameB.equalsIgnoreCase ("plots"))
                return false;
        }
        return nameA.compareIgnoreCase (nameB) < 0;
    };
    for (auto& kv : childrenByParent)
        std::sort (kv.second.begin(), kv.second.end(), folderSort);

    std::function<void (const juce::String&, int)> visitFolder;
    visitFolder = [&] (const juce::String& parentPath, int depth)
    {
        auto itChildren = childrenByParent.find (parentPath);
        if (itChildren == childrenByParent.end())
            return;

        for (const auto& folderPath : itChildren->second)
        {
            const juce::String rawTitle = folderPath.fromLastOccurrenceOf ("/", false, false);
            juce::String title = rawTitle.isEmpty() ? folderPath : rawTitle;
            title = displayFolderSegmentName (title);

            if (! categoryExpanded_.count (folderPath))
                categoryExpanded_[folderPath] = false;

            DisplayRow header;
            header.kind = DisplayRow::Kind::category;
            header.title = title;
            header.categoryPath = folderPath;
            header.isLibraryFolder = true;
            header.depth = depth;
            rows_.push_back (header);

            if (! categoryExpanded_[folderPath])
                continue;

            auto itTools = toolsByCategory.find (folderPath);
            if (itTools != toolsByCategory.end())
            {
                for (const int ti : itTools->second)
                {
                    const auto& tool = library_.getAllTools()[(size_t) ti];
                    DisplayRow leaf;
                    leaf.kind = DisplayRow::Kind::tool;
                    leaf.title = tool.displayName;
                    leaf.toolLibraryIndex = ti;
                    leaf.depth = depth + 1;
                    rows_.push_back (leaf);
                }
            }

            visitFolder (folderPath, depth + 1);
        }
    };

    visitFolder ({}, 0);

    // Tools without a folder path (category empty or "General" at root).
    if (auto it = toolsByCategory.find ("General"); it != toolsByCategory.end())
    {
        for (const int ti : it->second)
        {
            const auto& tool = library_.getAllTools()[(size_t) ti];
            DisplayRow leaf;
            leaf.kind = DisplayRow::Kind::tool;
            leaf.title = tool.displayName;
            leaf.toolLibraryIndex = ti;
            rows_.push_back (leaf);
        }
    }
}

void BuilderNodesPanel::appendUserCardRows (bool flatSearch, const juce::String& searchQuery)
{
    const auto cards = filteredUserCardManifests (searchQuery);
    if (! CardSettings::thirdPartyCardsEnabled())
        return;

    if (! categoryExpanded_.count (kUserCardsCategoryKey))
        categoryExpanded_[kUserCardsCategoryKey] = true;

    if (! flatSearch)
    {
        DisplayRow header;
        header.kind = DisplayRow::Kind::category;
        header.title = "User Cards";
        header.categoryPath = kUserCardsCategoryKey;
        header.depth = 0;
        rows_.push_back (header);

        if (! categoryExpanded_[kUserCardsCategoryKey])
            return;
    }

        if (cards.empty())
    {
        if (! flatSearch)
        {
            DisplayRow hint;
            hint.kind = DisplayRow::Kind::emptyHint;
            hint.title = searchQuery.isNotEmpty() ? "No matching user cards" : "No user cards in registry";
            hint.depth = 1;
            rows_.push_back (hint);
        }
        return;
    }

    for (const auto* manifest : cards)
    {
        DisplayRow leaf;
        leaf.kind = DisplayRow::Kind::userCard;
        leaf.title = manifest->displayName.isNotEmpty() ? manifest->displayName : manifest->id;
        leaf.cardId = manifest->id;
        leaf.categoryPath = manifest->category;
        leaf.depth = flatSearch ? 0 : 1;
        rows_.push_back (leaf);
    }
}

void BuilderNodesPanel::rebuildDisplayRows()
{
    rows_.clear();
    const auto searchQuery = searchEditor_.getText().trim();
    searchActive_ = searchQuery.isNotEmpty();
    const auto indices = library_.getFilteredToolIndices (filterIndex_, searchQuery);

    if (searchActive_)
    {
        appendUserCardRows (true, searchQuery);
        if (! indices.empty())
            rebuildFlatSearchRows (indices);
    }
    else
    {
        appendUserCardRows (false, {});
        if (! indices.empty())
            rebuildTreeRows (indices);
    }

    if (rows_.empty())
    {
        DisplayRow hint;
        hint.kind = DisplayRow::Kind::emptyHint;
        if (library_.getAllTools().empty())
            hint.title = "No tools - add .sbuilder files";
        else if (searchActive_)
            hint.title = "No results";
        else
            hint.title = "No tools in this filter";
        rows_.push_back (hint);
    }

    listContent_.setSize (juce::jmax (getWidth(), 1), juce::jmax ((int) rows_.size() * rowH_, rowH_));
    listViewport_.setViewPosition (0, 0);
}

void BuilderNodesPanel::rebuildRowLayout()
{
    rowBounds_.clear();
    int y = 0;
    for (size_t i = 0; i < rows_.size(); ++i)
    {
        rowBounds_.push_back ({ 0, y, listContent_.getWidth(), rowH_ });
        y += rowH_;
    }
}

void BuilderNodesPanel::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop (headerH_);

    auto searchRow = area.removeFromTop (searchH_).reduced (kHorizontalMargin, 6);
    sortButtonBounds_ = searchRow.removeFromRight (28);
    newCardButtonBounds_ = searchRow.removeFromRight (28);
    newFolderButtonBounds_ = searchRow.removeFromRight (28);
    searchFieldBounds_ = searchRow.reduced (0, 2);
    searchEditor_.setBounds (searchFieldBounds_.withTrimmedLeft (kSearchIconPad));
    searchEditor_.toFront (false);

    auto filterRow = area.removeFromTop (filterH_).reduced (kHorizontalMargin, 0);
    thirdPartyToggleBounds_ = filterRow.removeFromRight (88).reduced (0, 4);
    filterAllBounds_ = filterRow.removeFromLeft (36).reduced (0, 4);
    filterBlueprintsBounds_ = filterRow.removeFromLeft (88).reduced (0, 4);

    listViewport_.setBounds (area);

    rebuildDisplayRows();
}

void BuilderNodesPanel::drawSearchRow (juce::Graphics& g, juce::Rectangle<int> area)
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

    if (! newCardButtonBounds_.isEmpty())
    {
        g.setColour (kTextDim);
        const auto r = newCardButtonBounds_.toFloat().reduced (6.0f, 8.0f);
        g.drawRoundedRectangle (r, 2.0f, 1.2f);
        const float cx = (float) newCardButtonBounds_.getCentreX();
        const float cy = (float) newCardButtonBounds_.getCentreY();
        g.drawLine (cx - 3.5f, cy, cx + 3.5f, cy, 1.4f);
        g.drawLine (cx, cy - 3.5f, cx, cy + 3.5f, 1.4f);
    }

    if (! newFolderButtonBounds_.isEmpty())
    {
        g.setColour (kTextDim);
        const float cx = (float) newFolderButtonBounds_.getCentreX();
        const float cy = (float) newFolderButtonBounds_.getCentreY();
        g.drawLine (cx - 5.0f, cy, cx + 5.0f, cy, 1.4f);
        g.drawLine (cx, cy - 5.0f, cx, cy + 5.0f, 1.4f);
    }
}

void BuilderNodesPanel::drawFilterRow (juce::Graphics& g, juce::Rectangle<int> area)
{
    juce::ignoreUnused (area);
    g.setFont (juce::FontOptions (12.0f));

    auto drawChip = [&] (juce::Rectangle<int> r, const juce::String& text, bool selected)
    {
        if (selected)
        {
            g.setColour (kPillBg);
            g.fillRoundedRectangle (r.toFloat(), 5.0f);
        }
        g.setColour (selected ? kText : kTextDim);
        g.drawText (text, r, juce::Justification::centred, false);
    };
    drawChip (filterAllBounds_, "All", filterIndex_ == 0);
    drawChip (filterBlueprintsBounds_, "Blueprints", filterIndex_ == 1);
    if (! thirdPartyToggleBounds_.isEmpty())
    {
        const bool on = CardSettings::thirdPartyCardsEnabled();
        drawChip (thirdPartyToggleBounds_, on ? "3rd party ON" : "3rd party OFF", on);
    }
}

void BuilderNodesPanel::drawTreeRow (juce::Graphics& g,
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

    if (hover || (row.isLibraryFolder && row.categoryPath == dropTargetCategoryPath_))
    {
        g.setColour (juce::Colours::white.withAlpha (hover ? 0.05f : 0.08f));
        g.fillRect (bounds);
    }

    if (row.isLibraryFolder && row.categoryPath == dropTargetCategoryPath_)
    {
        g.setColour (juce::Colours::white.withAlpha (0.18f));
        g.drawRect (bounds.reduced (2, 1), 1.0f);
    }

    const int x = bounds.getX() + 8 + row.depth * folderIndentPx_;
    const int yMid = bounds.getCentreY();
    g.setFont (juce::FontOptions (12.0f));

    if (row.kind == DisplayRow::Kind::category)
    {
        const juce::String expandKey = row.categoryPath.isNotEmpty() ? row.categoryPath : row.title;
        bool expanded = false;
        if (auto it = categoryExpanded_.find (expandKey); it != categoryExpanded_.end())
            expanded = it->second;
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
    BuilderSideRailIcons::draw (g, BuilderSideRail::IconKind::carte, iconArea, kTextDim);

    auto textArea = bounds.withTrimmedLeft (x + 36).withTrimmedRight (8);
    if (searchActive_ && row.categoryPath.isNotEmpty())
    {
        const int catW = juce::jmin (textArea.getWidth() / 2, 140);
        auto catArea = textArea.removeFromRight (catW);
        g.setColour (kTextDim);
        g.setFont (juce::FontOptions (10.5f));
        g.drawText (row.categoryPath.fromLastOccurrenceOf ("/", false, false),
                    catArea,
                    juce::Justification::centredRight,
                    true);
        g.setFont (juce::FontOptions (12.0f));
    }

    g.setColour (kText.withAlpha (0.92f));
    g.drawText (row.title, textArea, juce::Justification::centredLeft, true);
}

void BuilderNodesPanel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kBorder.withAlpha (0.55f));
    g.drawVerticalLine (0, 0.0f, (float) getHeight());

    auto bounds = getLocalBounds();
    auto header = bounds.removeFromTop (headerH_);
    g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.setColour (kText);
    g.drawText ("Cards", header.reduced (12, 0), juce::Justification::centredLeft, true);

    drawSearchRow (g, bounds.removeFromTop (searchH_).reduced (kHorizontalMargin, 6));
    drawFilterRow (g, bounds.removeFromTop (filterH_).reduced (kHorizontalMargin, 0));

    g.setColour (kBorder.withAlpha (0.35f));
    g.fillRect (10, headerH_ + searchH_ + filterH_, getWidth() - 20, 1);

    if (fileDragHover_)
    {
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (listViewport_.getBounds());
        g.setColour (kTextDim);
        g.setFont (juce::FontOptions (11.5f));
        g.drawText ("Drop .sbuilder files onto a folder", listViewport_.getBounds(), juce::Justification::centred, true);
    }
}

int BuilderNodesPanel::hitTestRowIndex (int y) const
{
    const juce::Point<int> local = listViewport_.getLocalPoint (this, juce::Point<int> (0, y));
    const int ly = listViewport_.getLocalPoint (&listContent_, local).y;
    for (size_t i = 0; i < rowBounds_.size(); ++i)
        if (rowBounds_[i].contains (0, ly))
            return (int) i;
    return -1;
}

void BuilderNodesPanel::mouseDown (const juce::MouseEvent& e)
{
    const juce::Point<int> p = e.getPosition();
    const bool popupGesture = e.mods.isPopupMenu() || e.mods.isRightButtonDown();

    if (searchFieldBounds_.contains (p) && ! popupGesture)
    {
        searchEditor_.grabKeyboardFocus();
        return;
    }

    if (! searchFieldBounds_.contains (p) && searchEditor_.hasKeyboardFocus (true))
        searchEditor_.giveAwayKeyboardFocus();

    if (newCardButtonBounds_.contains (p) && ! popupGesture)
    {
        if (onNewUserCardRequested)
            onNewUserCardRequested();
        return;
    }

    if (newFolderButtonBounds_.contains (p) && ! popupGesture)
    {
        promptNewFolder ({});
        return;
    }

    if (filterAllBounds_.contains (p) && ! popupGesture)
    {
        filterIndex_ = 0;
        rebuildDisplayRows();
        repaint();
        return;
    }
    if (filterBlueprintsBounds_.contains (p) && ! popupGesture)
    {
        filterIndex_ = 1;
        rebuildDisplayRows();
        repaint();
        return;
    }
    if (thirdPartyToggleBounds_.contains (p) && ! popupGesture)
    {
        CardSettings::setThirdPartyCardsEnabled (! CardSettings::thirdPartyCardsEnabled());
        if (CardSettings::thirdPartyCardsEnabled())
            categoryExpanded_[kUserCardsCategoryKey] = true;
        rebuildDisplayRows();
        repaint();
        return;
    }

    pendingDragCategoryPath_.clear();
    pendingDragToolIndex_ = -1;
    libraryDragStarted_ = false;
    canvasDragStarted_ = false;

    const int row = hitTestRowIndex (p.y);
    if (row < 0 || row >= (int) rows_.size())
    {
        if (popupGesture)
            showPanelContextMenu();
        return;
    }

    const auto& hit = rows_[(size_t) row];

    if (popupGesture)
    {
        if (hit.kind == DisplayRow::Kind::category && hit.isLibraryFolder)
            showCategoryContextMenu (hit.categoryPath);
        else if (hit.kind == DisplayRow::Kind::tool)
            showToolContextMenu (hit.toolLibraryIndex);
        else if (hit.kind == DisplayRow::Kind::category && ! hit.isLibraryFolder)
            showPanelContextMenu();
        else
            showPanelContextMenu();
        return;
    }

    if (searchActive_ && hit.kind == DisplayRow::Kind::category)
        return;

    if (hit.kind == DisplayRow::Kind::category)
    {
        if (hit.isLibraryFolder)
        {
            const int localX = eventPointInListContent (e).x;
            if (localX < chevronToggleRightX (hit))
            {
                categoryExpanded_[hit.categoryPath] = ! categoryExpanded_[hit.categoryPath];
                rebuildDisplayRows();
                repaint();
                return;
            }
            pendingDragCategoryPath_ = hit.categoryPath;
            return;
        }

        const juce::String expandKey = hit.categoryPath.isNotEmpty() ? hit.categoryPath : hit.title;
        categoryExpanded_[expandKey] = ! categoryExpanded_[expandKey];
        rebuildDisplayRows();
        repaint();
        return;
    }

    if (hit.kind == DisplayRow::Kind::tool)
    {
        pendingDragToolIndex_ = hit.toolLibraryIndex;
        return;
    }

    if (hit.kind == DisplayRow::Kind::userCard)
    {
        pendingDragToolIndex_ = -2;
        pendingDragCardId_ = hit.cardId;
        pendingDragCardTitle_ = hit.title;
        return;
    }
}

void BuilderNodesPanel::mouseDrag (const juce::MouseEvent& e)
{
    startLibraryDragIfNeeded (e);
    startCanvasToolDragIfNeeded (e);
}

void BuilderNodesPanel::mouseUp (const juce::MouseEvent& e)
{
    juce::ignoreUnused (e);
    pendingDragCategoryPath_.clear();
    pendingDragToolIndex_ = -1;
    pendingDragCardId_.clear();
    pendingDragCardTitle_.clear();
    libraryDragStarted_ = false;
    canvasDragStarted_ = false;
}

void BuilderNodesPanel::mouseMove (const juce::MouseEvent& e)
{
    const int row = hitTestRowIndex (e.y);
    if (row != hoverRow_)
    {
        hoverRow_ = row;
        listContent_.repaint();
    }
}

void BuilderNodesPanel::mouseExit (const juce::MouseEvent&)
{
    hoverRow_ = -1;
    listContent_.repaint();
}

bool BuilderNodesPanel::isVirtualCategoryPath (const juce::String& categoryPath) const
{
    return categoryPath == kUserCardsCategoryKey;
}

void BuilderNodesPanel::refreshLibrary()
{
    BuilderToolLibrary::ensureDefaultLibraryOnDisk();
    library_.refresh();
    rebuildDisplayRows();
    repaint();
}

void BuilderNodesPanel::reloadUserCards()
{
    categoryExpanded_[kUserCardsCategoryKey] = true;
    refreshLibrary();
}

int BuilderNodesPanel::chevronToggleRightX (const DisplayRow& row)
{
    const int indent = juce::jlimit (0, 120, row.depth * folderIndentPx_);
    return 8 + indent + 14;
}

juce::Point<int> BuilderNodesPanel::eventPointInListContent (const juce::MouseEvent& e) const
{
    return listContent_.getLocalPoint (this, e.getPosition());
}

juce::String BuilderNodesPanel::categoryPathForRow (int rowIndex) const
{
    if (rowIndex < 0 || rowIndex >= (int) rows_.size())
        return {};
    const auto& row = rows_[(size_t) rowIndex];
    if (row.kind == DisplayRow::Kind::category && row.isLibraryFolder)
        return row.categoryPath;
    return {};
}

juce::String BuilderNodesPanel::categoryPathAtDropY (int dropY) const
{
    const int row = hitTestRowIndex (dropY);
    if (row < 0)
        return {};
    const auto& hit = rows_[(size_t) row];
    if (hit.kind == DisplayRow::Kind::category && hit.isLibraryFolder)
        return hit.categoryPath;
    if (hit.kind == DisplayRow::Kind::tool && hit.toolLibraryIndex >= 0)
    {
        const auto& tool = library_.getAllTools()[(size_t) hit.toolLibraryIndex];
        return tool.category;
    }
    return {};
}

void BuilderNodesPanel::startLibraryDragIfNeeded (const juce::MouseEvent& e)
{
    if (libraryDragStarted_ || canvasDragStarted_)
        return;
    if (e.getDistanceFromDragStart() <= 6)
        return;

    auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this);
    if (container == nullptr)
        return;

    if (pendingDragCategoryPath_.isNotEmpty() && ! isVirtualCategoryPath (pendingDragCategoryPath_))
    {
        juce::String title = pendingDragCategoryPath_.fromLastOccurrenceOf ("/", false, false);
        if (title.isEmpty())
            title = pendingDragCategoryPath_;
        title = displayFolderSegmentName (title);
        libraryDragStarted_ = true;
        container->startDragging (BuilderDrag::makeLibraryFolderPayload (pendingDragCategoryPath_, title),
                                  this,
                                  juce::ScaledImage(),
                                  true,
                                  nullptr,
                                  nullptr);
        return;
    }

    if (pendingDragToolIndex_ >= 0)
    {
        const auto& tool = library_.getAllTools()[(size_t) pendingDragToolIndex_];
        juce::String builtinId = tool.displayName.toUpperCase();
        juce::String displayName = tool.displayName;
        Recording::ToolInstance tmp;
        if (tool.file.existsAsFile())
            BuilderDrag::loadToolDefaultsFromSbuilder (tool.file, builtinId, displayName, tmp);

        libraryDragStarted_ = true;
        container->startDragging (BuilderDrag::makeToolPayload (builtinId,
                                                                displayName,
                                                                tool.file.getFullPathName()),
                                  this,
                                  juce::ScaledImage(),
                                  true,
                                  nullptr,
                                  nullptr);
    }
}

void BuilderNodesPanel::startCanvasToolDragIfNeeded (const juce::MouseEvent& e)
{
    juce::ignoreUnused (e);
    if (libraryDragStarted_ || canvasDragStarted_)
        return;
    if (e.getDistanceFromDragStart() <= 6)
        return;

    auto* container = juce::DragAndDropContainer::findParentDragContainerFor (this);
    if (container == nullptr)
        return;

    if (pendingDragToolIndex_ == -2 && pendingDragCardId_.isNotEmpty())
    {
        canvasDragStarted_ = true;
        container->startDragging (BuilderDrag::makeCardPayload (pendingDragCardId_, pendingDragCardTitle_),
                                  this,
                                  juce::ScaledImage(),
                                  true,
                                  nullptr,
                                  nullptr);
    }
}

void BuilderNodesPanel::promptNewFolder (const juce::String& parentCategoryPath)
{
    auto* aw = new juce::AlertWindow ("New folder", "Folder name:", juce::AlertWindow::QuestionIcon);
    aw->addTextEditor ("name", "New folder", "Name");
    aw->addButton ("Create", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true,
                          juce::ModalCallbackFunction::create ([this, parentCategoryPath, aw] (int result)
                          {
                              if (result == 1)
                              {
                                  juce::String err;
                                  if (! library_.createCategoryFolder (parentCategoryPath,
                                                                       aw->getTextEditorContents ("name"),
                                                                       err))
                                  {
                                      juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                                              "New folder",
                                                                              err);
                                  }
                                  else
                                  {
                                      const auto segment = BuilderToolLibrary::sanitizeFolderSegment (
                                          aw->getTextEditorContents ("name"));
                                      juce::String path = parentCategoryPath;
                                      if (path.isNotEmpty())
                                          path << "/";
                                      path << segment;
                                      categoryExpanded_[path] = true;
                                      if (parentCategoryPath.isNotEmpty())
                                          categoryExpanded_[parentCategoryPath] = true;
                                      refreshLibrary();
                                  }
                              }
                              delete aw;
                          }),
                          true);
}

void BuilderNodesPanel::promptRenameFolder (const juce::String& categoryPath)
{
    if (isVirtualCategoryPath (categoryPath))
        return;

    juce::String current = categoryPath.fromLastOccurrenceOf ("/", false, false);
    if (current.isEmpty())
        current = categoryPath;

    auto* aw = new juce::AlertWindow ("Rename folder", "New name:", juce::AlertWindow::QuestionIcon);
    aw->addTextEditor ("name", current, "Name");
    aw->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true,
                          juce::ModalCallbackFunction::create ([this, categoryPath, aw] (int result)
                          {
                              if (result == 1)
                              {
                                  juce::String err;
                                  if (! library_.renameCategoryFolder (categoryPath,
                                                                       aw->getTextEditorContents ("name"),
                                                                       err))
                                  {
                                      juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                                              "Rename folder",
                                                                              err);
                                  }
                                  else
                                      refreshLibrary();
                              }
                              delete aw;
                          }),
                          true);
}

void BuilderNodesPanel::confirmDeleteFolder (const juce::String& categoryPath, const bool recursive)
{
    if (isVirtualCategoryPath (categoryPath))
        return;

    const juce::String title = recursive ? "Delete folder and contents" : "Delete folder";
    const juce::String message = recursive
                                     ? "Delete this folder and everything inside it?"
                                     : "Delete this folder?\nIt must be empty (no subfolders or .sbuilder files).";

    auto* aw = new juce::AlertWindow (title, message, juce::AlertWindow::WarningIcon);
    aw->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true,
                          juce::ModalCallbackFunction::create ([this, categoryPath, recursive, aw] (int result)
                          {
                              if (result == 1)
                              {
                                  juce::String err;
                                  if (! library_.deleteCategoryFolder (categoryPath, recursive, err))
                                  {
                                      juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                                              "Delete folder",
                                                                              err);
                                  }
                                  else
                                      refreshLibrary();
                              }
                              delete aw;
                          }),
                          true);
}

void BuilderNodesPanel::promptRenameTool (const int toolLibraryIndex)
{
    if (toolLibraryIndex < 0 || toolLibraryIndex >= (int) library_.getAllTools().size())
        return;

    const auto& tool = library_.getAllTools()[(size_t) toolLibraryIndex];
    auto* aw = new juce::AlertWindow ("Rename card", "Display name:", juce::AlertWindow::QuestionIcon);
    aw->addTextEditor ("name", tool.displayName, "Name");
    aw->addButton ("Rename", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true,
                          juce::ModalCallbackFunction::create ([this, tool, aw] (int result)
                          {
                              if (result == 1)
                              {
                                  juce::String err;
                                  if (! library_.renameToolDisplayName (tool.file,
                                                                        aw->getTextEditorContents ("name"),
                                                                        err))
                                  {
                                      juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                                              "Rename card",
                                                                              err);
                                  }
                                  else
                                      refreshLibrary();
                              }
                              delete aw;
                          }),
                          true);
}

void BuilderNodesPanel::confirmDeleteTool (const int toolLibraryIndex)
{
    if (toolLibraryIndex < 0 || toolLibraryIndex >= (int) library_.getAllTools().size())
        return;

    const auto& tool = library_.getAllTools()[(size_t) toolLibraryIndex];
    auto* aw = new juce::AlertWindow ("Delete card",
                                      "Delete \"" + tool.displayName + "\"?\nThe .sbuilder file will be removed from the library.",
                                      juce::AlertWindow::WarningIcon);
    aw->addButton ("Delete", 1, juce::KeyPress (juce::KeyPress::returnKey));
    aw->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    aw->enterModalState (true,
                          juce::ModalCallbackFunction::create ([this, tool, aw] (int result)
                          {
                              if (result == 1)
                              {
                                  juce::String err;
                                  if (! library_.deleteToolFile (tool.file, err))
                                  {
                                      juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon,
                                                                              "Delete card",
                                                                              err);
                                  }
                                  else
                                      refreshLibrary();
                              }
                              delete aw;
                          }),
                          true);
}

void BuilderNodesPanel::showCategoryContextMenu (const juce::String& categoryPath)
{
    if (isVirtualCategoryPath (categoryPath))
        return;

    juce::PopupMenu menu;
    menu.addItem ((int) MenuAction::newSubfolder, "New subfolder");
    menu.addSeparator();
    menu.addItem ((int) MenuAction::renameFolder, "Rename...");
    menu.addItem ((int) MenuAction::revealFolder, "Reveal in Finder");
    menu.addSeparator();
    menu.addItem ((int) MenuAction::deleteFolder, "Delete folder (empty only)");
    menu.addItem ((int) MenuAction::deleteFolderRecursive, "Delete folder and contents...");
    menu.showMenuAsync (juce::PopupMenu::Options(),
                        [this, categoryPath] (int result)
                        {
                            if (result > 0)
                                handleMenuAction ((MenuAction) result, categoryPath, -1);
                        });
}

void BuilderNodesPanel::showToolContextMenu (const int toolLibraryIndex)
{
    if (toolLibraryIndex < 0)
        return;

    juce::PopupMenu menu;
    menu.addItem ((int) MenuAction::renameTool, "Rename...");
    menu.addItem ((int) MenuAction::revealTool, "Reveal in Finder");
    menu.addSeparator();
    menu.addItem ((int) MenuAction::deleteTool, "Delete...");
    menu.showMenuAsync (juce::PopupMenu::Options(),
                        [this, toolLibraryIndex] (int result)
                        {
                            if (result > 0)
                                handleMenuAction ((MenuAction) result, {}, toolLibraryIndex);
                        });
}

void BuilderNodesPanel::showPanelContextMenu()
{
    juce::PopupMenu menu;
    menu.addItem ((int) MenuAction::newUserCard, "New card…");
    menu.addSeparator();
    menu.addItem ((int) MenuAction::newRootFolder, "New folder at root");
    menu.showMenuAsync (juce::PopupMenu::Options(),
                        [this] (int result)
                        {
                            if (result > 0)
                                handleMenuAction ((MenuAction) result, {}, -1);
                        });
}

void BuilderNodesPanel::handleMenuAction (const MenuAction action,
                                          const juce::String& categoryPath,
                                          const int toolLibraryIndex)
{
    switch (action)
    {
        case MenuAction::newSubfolder:
            promptNewFolder (categoryPath);
            break;
        case MenuAction::newRootFolder:
            promptNewFolder ({});
            break;
        case MenuAction::newUserCard:
            if (onNewUserCardRequested)
                onNewUserCardRequested();
            break;
        case MenuAction::renameFolder:
            promptRenameFolder (categoryPath);
            break;
        case MenuAction::deleteFolder:
            confirmDeleteFolder (categoryPath, false);
            break;
        case MenuAction::deleteFolderRecursive:
            confirmDeleteFolder (categoryPath, true);
            break;
        case MenuAction::revealFolder:
            library_.revealInFinder (library_.fileForCategoryPath (categoryPath));
            break;
        case MenuAction::renameTool:
            promptRenameTool (toolLibraryIndex);
            break;
        case MenuAction::deleteTool:
            confirmDeleteTool (toolLibraryIndex);
            break;
        case MenuAction::revealTool:
            if (toolLibraryIndex >= 0 && toolLibraryIndex < (int) library_.getAllTools().size())
                library_.revealInFinder (library_.getAllTools()[(size_t) toolLibraryIndex].file);
            break;
        default:
            break;
    }
}

void BuilderNodesPanel::importExternalFiles (const juce::StringArray& files,
                                             const juce::String& destCategoryPath)
{
    juce::String lastError;
    int imported = 0;
    for (const auto& path : files)
    {
        const juce::File f (path);
        if (! BuilderToolLibrary::isBuilderToolFile (f))
            continue;
        juce::String err;
        if (library_.importToolFile (f, destCategoryPath, err))
            ++imported;
        else
            lastError = err;
    }

    if (imported > 0)
    {
        if (destCategoryPath.isNotEmpty())
            categoryExpanded_[destCategoryPath] = true;
        refreshLibrary();
    }
    else if (lastError.isNotEmpty())
    {
        juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Import cards", lastError);
    }
}

void BuilderNodesPanel::moveLibraryPayloadToCategory (const juce::String& payload,
                                                      const juce::String& destCategoryPath)
{
    juce::String err;
    juce::String folderPath, folderTitle, toolPath, toolTitle;
    juce::String builtinId, toolTitleLegacy, sbuilderPath;
    if (BuilderDrag::parseLibraryFolderPayload (payload, folderPath, folderTitle))
    {
        if (folderPath == destCategoryPath)
            return;
        if (! library_.moveCategoryFolder (folderPath, destCategoryPath, err))
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Move folder", err);
        else
            refreshLibrary();
        return;
    }

    if (BuilderDrag::parseLibraryToolPayload (payload, toolPath, toolTitle))
    {
        const juce::File source (toolPath);
        if (! library_.moveToolFile (source, destCategoryPath, err))
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Move card", err);
        else
            refreshLibrary();
        return;
    }

    if (BuilderDrag::parseToolPayload (payload, builtinId, toolTitleLegacy, sbuilderPath))
    {
        const juce::File source (sbuilderPath);
        if (! library_.moveToolFile (source, destCategoryPath, err))
            juce::AlertWindow::showMessageBoxAsync (juce::AlertWindow::WarningIcon, "Move card", err);
        else
            refreshLibrary();
    }
}

bool BuilderNodesPanel::isInterestedInFileDrag (const juce::StringArray& files)
{
    for (const auto& path : files)
        if (BuilderToolLibrary::isBuilderToolFile (juce::File (path)))
            return true;
    return false;
}

void BuilderNodesPanel::fileDragEnter (const juce::StringArray&, int, int)
{
    fileDragHover_ = true;
    repaint();
}

void BuilderNodesPanel::fileDragMove (const juce::StringArray&, int x, int y)
{
    dropTargetCategoryPath_ = categoryPathAtDropY (y);
    dropHoverRow_ = hitTestRowIndex (y);
    listContent_.repaint();
    juce::ignoreUnused (x);
}

void BuilderNodesPanel::fileDragExit (const juce::StringArray&)
{
    fileDragHover_ = false;
    dropTargetCategoryPath_.clear();
    dropHoverRow_ = -1;
    listContent_.repaint();
}

void BuilderNodesPanel::filesDropped (const juce::StringArray& files, int x, int y)
{
    juce::ignoreUnused (x);
    fileDragHover_ = false;
    dropTargetCategoryPath_.clear();
    dropHoverRow_ = -1;
    importExternalFiles (files, categoryPathAtDropY (y));
    repaint();
}

bool BuilderNodesPanel::isInterestedInDragSource (const SourceDetails& details)
{
    const auto text = details.description.toString();
    return text.startsWith (BuilderDrag::kLibraryFolderPrefix)
        || text.startsWith (BuilderDrag::kLibraryToolPrefix)
        || text.startsWith (BuilderDrag::kToolPrefix);
}

void BuilderNodesPanel::itemDragEnter (const SourceDetails&)
{
    dropHoverRow_ = -1;
}

void BuilderNodesPanel::itemDragMove (const SourceDetails& details)
{
    dropTargetCategoryPath_ = categoryPathAtDropY (details.localPosition.y);
    dropHoverRow_ = hitTestRowIndex (details.localPosition.y);
    listContent_.repaint();
}

void BuilderNodesPanel::itemDragExit (const SourceDetails&)
{
    dropTargetCategoryPath_.clear();
    dropHoverRow_ = -1;
    listContent_.repaint();
}

void BuilderNodesPanel::itemDropped (const SourceDetails& details)
{
    const int row = hitTestRowIndex (details.localPosition.y);
    juce::String dest;
    if (row >= 0 && row < (int) rows_.size())
    {
        const auto& hit = rows_[(size_t) row];
        if (hit.kind == DisplayRow::Kind::category && hit.isLibraryFolder)
            dest = hit.categoryPath;
        else if (hit.kind == DisplayRow::Kind::tool && hit.toolLibraryIndex >= 0)
            dest = library_.getAllTools()[(size_t) hit.toolLibraryIndex].category;
    }

    dropTargetCategoryPath_.clear();
    dropHoverRow_ = -1;
    listContent_.repaint();

    if (row < 0)
        return;

    moveLibraryPayloadToCategory (details.description.toString(), dest);
}
