// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderNodeInfoPanel.h"
#include "BuilderCardGuide.h"
#include "BuilderMarkdownRenderer.h"
#include "MainComponent.h"

namespace
{
const juce::Colour kBg { 0xff16161a };
const juce::Colour kMuted { 0xff8a8a94 };
const juce::Colour kText { 0xffe8e8ec };
constexpr int kPad = 12;
} // namespace

BuilderNodeInfoPanel::ScrollContent::ScrollContent (BuilderNodeInfoPanel& owner)
    : owner_ (owner)
{
}

void BuilderNodeInfoPanel::ScrollContent::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    const int w = getWidth();
    if (w <= 0 || contentHeight_ <= 0)
        return;

    if (owner_.guideMarkdown_.isNotEmpty())
        BuilderMarkdownRenderer::paint (g, owner_.guideMarkdown_, w, 0);
}

BuilderNodeInfoPanel::BuilderNodeInfoPanel (MainComponent& main)
    : main_ (main),
      scrollContent_ (*this)
{
    addAndMakeVisible (titleLabel_);
    addAndMakeVisible (scroll_);
    scroll_.setViewedComponent (&scrollContent_, false);
    scroll_.setScrollBarsShown (true, false);

    titleLabel_.setText ("Card guide", juce::dontSendNotification);
    titleLabel_.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    titleLabel_.setColour (juce::Label::textColourId, kText);
    titleLabel_.setJustificationType (juce::Justification::centredLeft);
}

void BuilderNodeInfoPanel::paint (juce::Graphics& g)
{
    g.fillAll (kBg);
    g.setColour (kMuted.withAlpha (0.35f));
    g.drawLine (0.0f, 0.0f, 0.0f, (float) getHeight(), 1.0f);
}

void BuilderNodeInfoPanel::resized()
{
    auto bounds = getLocalBounds();
    titleLabel_.setBounds (bounds.removeFromTop (32).reduced (kPad, 6));
    scroll_.setBounds (bounds);
    rebuildContent();
}

void BuilderNodeInfoPanel::showNode (int nodeId)
{
    nodeId_ = nodeId;
    rebuildContent();
    repaint();
}

void BuilderNodeInfoPanel::clearNode()
{
    nodeId_ = -1;
    guideMarkdown_.clear();
    titleLabel_.setText ("Card guide", juce::dontSendNotification);
    scrollContent_.contentHeight_ = 0;
    rebuildContent();
}

void BuilderNodeInfoPanel::rebuildContent()
{
    guideMarkdown_.clear();
    const auto* node = main_.getBuilderGraph().findNode (nodeId_);
    if (node == nullptr)
    {
        titleLabel_.setText ("Card not found", juce::dontSendNotification);
        scrollContent_.contentHeight_ = 80;
    }
    else
    {
        juce::String header = node->title;
        if (header.isEmpty())
            header = node->kind == BuilderGraph::NodeKind::eeg ? "EEG" : "Tool";
        titleLabel_.setText (header, juce::dontSendNotification);
        guideMarkdown_ = BuilderCardGuide::loadGuideMarkdown (*node);

        const int w = juce::jmax (scroll_.getWidth(), preferredWidth - kPad * 2);
        if (guideMarkdown_.isNotEmpty())
            scrollContent_.contentHeight_ = BuilderMarkdownRenderer::layout (guideMarkdown_, w).totalHeight;
        else
            scrollContent_.contentHeight_ = 80;
    }

    scrollContent_.setSize (juce::jmax (scroll_.getWidth(), preferredWidth - kPad * 2),
                            scrollContent_.contentHeight_);
    scroll_.setViewPosition (0, 0);
    scrollContent_.repaint();
}
