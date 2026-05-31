#include "BuilderEventMapperEditor.h"
#include "BuilderGraphEventMapper.h"
#include "Tools/EventMapper.h"

namespace
{
constexpr int kPad = 14;
constexpr int kRowH = 30;
constexpr int kTableHeaderH = 22;
constexpr int kRadioGroupId = 9101;
} // namespace

BuilderEventMapperEditor::BuilderEventMapperEditor (BuilderGraph::Node& node, std::function<void()> onApplied)
    : node_ (node),
      onApplied_ (std::move (onApplied))
{
    addAndMakeVisible (titleLabel_);
    addAndMakeVisible (subtitleLabel_);
    addAndMakeVisible (tableHeaderCodes_);
    addAndMakeVisible (tableHeaderTarget_);
    addAndMakeVisible (emptyHintLabel_);
    addAndMakeVisible (unmappedLabel_);
    addAndMakeVisible (unmappedKeepRadio_);
    addAndMakeVisible (unmappedDropRadio_);
    addAndMakeVisible (advancedToggle_);
    addAndMakeVisible (brainVisionTrimToggle_);
    addAndMakeVisible (scroll_);
    addAndMakeVisible (addRowButton_);
    addAndMakeVisible (okButton_);
    addAndMakeVisible (cancelButton_);

    scroll_.setViewedComponent (&scrollContent_, false);
    scroll_.setScrollBarsShown (true, false);

    titleLabel_.setText ("Event Mapper", juce::dontSendNotification);
    titleLabel_.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    titleLabel_.setColour (juce::Label::textColourId, juce::Colour (0xfff0f0f4));

    subtitleLabel_.setText (
        "Map multiple original trigger codes to standardized class names. "
        "Useful when pooling datasets where each file uses different event codes.",
        juce::dontSendNotification);
    subtitleLabel_.setFont (juce::FontOptions (12.0f));
    subtitleLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffb0b8c4));
    subtitleLabel_.setJustificationType (juce::Justification::topLeft);

    tableHeaderCodes_.setText ("Original Code(s)", juce::dontSendNotification);
    tableHeaderTarget_.setText ("Target Class", juce::dontSendNotification);
    for (auto* hdr : { &tableHeaderCodes_, &tableHeaderTarget_ })
    {
        hdr->setFont (juce::FontOptions (11.5f, juce::Font::bold));
        hdr->setColour (juce::Label::textColourId, juce::Colour (0xff94a3b8));
        hdr->setJustificationType (juce::Justification::centredLeft);
    }

    emptyHintLabel_.setText ("No rules yet. Click \"Add row\" to map trigger codes.", juce::dontSendNotification);
    emptyHintLabel_.setFont (juce::FontOptions (11.5f, juce::Font::italic));
    emptyHintLabel_.setColour (juce::Label::textColourId, juce::Colour (0xff6b7280));
    emptyHintLabel_.setJustificationType (juce::Justification::centred);

    unmappedLabel_.setText ("Unmapped events:", juce::dontSendNotification);
    unmappedLabel_.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    unmappedLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffd1d5db));

    unmappedKeepRadio_.setButtonText ("Keep in timeline");
    unmappedDropRadio_.setButtonText ("Drop / delete");
    for (auto* radio : { &unmappedKeepRadio_, &unmappedDropRadio_ })
    {
        radio->setRadioGroupId (kRadioGroupId);
        radio->setColour (juce::ToggleButton::textColourId, juce::Colour (0xffe5e7eb));
        radio->setColour (juce::ToggleButton::tickColourId, juce::Colour (0xff22d3ee));
    }
    const bool keep = BuilderGraphEventMapper::keepUnmappedMarkers (node_);
    unmappedKeepRadio_.setToggleState (keep, juce::dontSendNotification);
    unmappedDropRadio_.setToggleState (! keep, juce::dontSendNotification);

    advancedToggle_.setButtonText ("Advanced options");
    advancedToggle_.setClickingTogglesState (true);
    advancedToggle_.setColour (juce::ToggleButton::textColourId, juce::Colour (0xff9ca3af));
    advancedToggle_.onClick = [this] { refreshAdvancedVisibility(); };

    const bool bvOn = BuilderGraphEventMapper::brainVisionTrim (node_);
    advancedToggle_.setToggleState (bvOn, juce::dontSendNotification);

    brainVisionTrimToggle_.setButtonText ("BrainVision suffix match");
    brainVisionTrimToggle_.setTooltip (
        "When enabled, also matches the numeric suffix after the last space in a marker "
        "(BrainVision Recorder style). Leave off for most EDF/BCI files.");
    brainVisionTrimToggle_.setToggleState (bvOn, juce::dontSendNotification);
    brainVisionTrimToggle_.setColour (juce::ToggleButton::textColourId, juce::Colour (0xffcbd5e1));
    brainVisionTrimToggle_.setVisible (bvOn);

    addRowButton_.setButtonText ("Add row");
    addRowButton_.onClick = [this] { addRow(); };

    okButton_.setButtonText ("Apply");
    okButton_.onClick = [this]
    {
        applyToNode();
        if (onApplied_)
            onApplied_();
        if (auto* dw = findParentComponentOfClass<juce::DialogWindow>())
            dw->exitModalState (1);
    };

    cancelButton_.setButtonText ("Cancel");
    cancelButton_.onClick = [this]
    {
        if (auto* dw = findParentComponentOfClass<juce::DialogWindow>())
            dw->exitModalState (0);
    };

    rebuildRowsFromNode();
    setSize (580, 500);
}

void BuilderEventMapperEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1e1e22));

    auto headerArea = getLocalBounds().reduced (kPad);
    headerArea.removeFromTop (24 + 8 + 40);
    headerArea.removeFromTop (kTableHeaderH + 4);
    const int scrollTop = scroll_.getY();
    if (scrollTop > headerArea.getY())
    {
        g.setColour (juce::Colour (0xff2a2a32));
        g.drawHorizontalLine (scrollTop - 1, (float) kPad, (float) getWidth() - (float) kPad);
    }
}

void BuilderEventMapperEditor::refreshAdvancedVisibility()
{
    brainVisionTrimToggle_.setVisible (advancedToggle_.getToggleState());
    resized();
}

void BuilderEventMapperEditor::resized()
{
    auto b = getLocalBounds().reduced (kPad);
    titleLabel_.setBounds (b.removeFromTop (24));
    b.removeFromTop (6);
    subtitleLabel_.setBounds (b.removeFromTop (40));
    b.removeFromTop (10);

    auto headerStrip = b.removeFromTop (kTableHeaderH);
    const int contentW = juce::jmax (520, getWidth() - kPad * 2);
    const int codesW = (contentW - 40) * 3 / 5;
    tableHeaderCodes_.setBounds (headerStrip.getX(), headerStrip.getY(), codesW - 4, kTableHeaderH);
    tableHeaderTarget_.setBounds (headerStrip.getX() + codesW, headerStrip.getY(),
                                  headerStrip.getWidth() - codesW, kTableHeaderH);
    b.removeFromTop (4);

    auto buttons = b.removeFromBottom (32);
    cancelButton_.setBounds (buttons.removeFromRight (90));
    buttons.removeFromRight (8);
    okButton_.setBounds (buttons.removeFromRight (90));
    addRowButton_.setBounds (buttons.removeFromLeft (100));

    b.removeFromBottom (10);
    if (brainVisionTrimToggle_.isVisible())
    {
        brainVisionTrimToggle_.setBounds (b.removeFromBottom (26).withTrimmedLeft (12));
        b.removeFromBottom (4);
    }
    advancedToggle_.setBounds (b.removeFromBottom (24));
    b.removeFromBottom (10);

    auto unmappedRow = b.removeFromBottom (28);
    unmappedLabel_.setBounds (unmappedRow.removeFromLeft (130));
    unmappedKeepRadio_.setBounds (unmappedRow.removeFromLeft (150));
    unmappedDropRadio_.setBounds (unmappedRow.removeFromLeft (130));
    b.removeFromBottom (10);

    scroll_.setBounds (b);
    emptyHintLabel_.setBounds (scroll_.getBounds().reduced (8));

    const int removeColW = 40;
    const int tableW = juce::jmax (scroll_.getWidth(), 500);
    const int codesColW = (tableW - removeColW) * 3 / 5;
    const int contentH = juce::jmax (kRowH + 8, (int) rows_.size() * (kRowH + 6) + 8);
    scrollContent_.setSize (tableW, contentH);

    int y = 4;
    for (size_t i = 0; i < rows_.size(); ++i)
    {
        auto& row = rows_[i];
        row.codesEditor->setBounds (0, y, codesColW - 4, kRowH);
        row.labelEditor->setBounds (codesColW, y, tableW - codesColW - removeColW, kRowH);
        row.removeButton->setBounds (tableW - removeColW + 2, y + 2, removeColW - 4, kRowH - 4);
        y += kRowH + 6;
    }

    emptyHintLabel_.setVisible (rows_.empty());
}

void BuilderEventMapperEditor::rebuildRowsFromNode()
{
    rows_.clear();
    scrollContent_.removeAllChildren();

    const auto rules = EventMapper::parseRulesJson (BuilderGraphEventMapper::rulesJson (node_));
    for (const auto& rule : rules)
    {
        addRow();
        rows_.back().codesEditor->setText (rule.codesCsv, false);
        rows_.back().labelEditor->setText (rule.label, false);
    }

    resized();
    repaint();
}

void BuilderEventMapperEditor::addRow()
{
    RowWidgets row;
    row.codesEditor = std::make_unique<juce::TextEditor>();
    row.labelEditor = std::make_unique<juce::TextEditor>();
    row.removeButton = std::make_unique<juce::TextButton> ("Remove");

    row.codesEditor->setTextToShowWhenEmpty ("e.g. 1, 2, 886", juce::Colour (0xff6b7280));
    row.labelEditor->setTextToShowWhenEmpty ("e.g. Left_Hand", juce::Colour (0xff6b7280));
    row.codesEditor->setMultiLine (false);
    row.labelEditor->setMultiLine (false);
    row.codesEditor->setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain));
    row.labelEditor->setFont (juce::FontOptions (12.0f));

    row.removeButton->onClick = [this, btn = row.removeButton.get()]
    {
        for (int i = 0; i < (int) rows_.size(); ++i)
            if (rows_[(size_t) i].removeButton.get() == btn)
            {
                removeRow (i);
                break;
            }
    };

    scrollContent_.addAndMakeVisible (row.codesEditor.get());
    scrollContent_.addAndMakeVisible (row.labelEditor.get());
    scrollContent_.addAndMakeVisible (row.removeButton.get());

    rows_.push_back (std::move (row));
    emptyHintLabel_.setVisible (false);
    resized();
}

void BuilderEventMapperEditor::removeRow (const int index)
{
    if (index < 0 || index >= (int) rows_.size())
        return;

    std::vector<std::pair<juce::String, juce::String>> saved;
    saved.reserve (rows_.size());
    for (const auto& row : rows_)
        saved.push_back ({ row.codesEditor->getText(), row.labelEditor->getText() });
    saved.erase (saved.begin() + index);

    rows_.clear();
    scrollContent_.removeAllChildren();
    for (const auto& kv : saved)
    {
        addRow();
        rows_.back().codesEditor->setText (kv.first, false);
        rows_.back().labelEditor->setText (kv.second, false);
    }
    if (rows_.empty())
        emptyHintLabel_.setVisible (true);
    resized();
}

void BuilderEventMapperEditor::applyToNode()
{
    std::vector<EventMapper::Rule> rules;
    rules.reserve (rows_.size());
    for (const auto& row : rows_)
    {
        EventMapper::Rule r;
        r.codesCsv = row.codesEditor->getText().trim();
        r.label = row.labelEditor->getText().trim();
        if (r.codesCsv.isNotEmpty() && r.label.isNotEmpty())
            rules.push_back (std::move (r));
    }
    BuilderGraphEventMapper::rulesJson (node_) = EventMapper::rulesToJson (rules);
    BuilderGraphEventMapper::setKeepUnmappedMarkers (node_, unmappedKeepRadio_.getToggleState());
    BuilderGraphEventMapper::setBrainVisionTrim (node_, brainVisionTrimToggle_.getToggleState());
}

void BuilderEventMapperEditor::showDialog (BuilderGraph::Node& node, std::function<void()> onApplied)
{
    auto* editor = new BuilderEventMapperEditor (node, std::move (onApplied));
    juce::DialogWindow::LaunchOptions opts;
    opts.dialogTitle = "Event Mapper - Rules";
    opts.dialogBackgroundColour = juce::Colour (0xff1e1e22);
    opts.content.setOwned (editor);
    opts.componentToCentreAround = nullptr;
    opts.useNativeTitleBar = true;
    opts.resizable = true;
    opts.launchAsync();
}
