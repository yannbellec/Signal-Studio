#include "BuilderSideRail.h"
#include "BuilderSideRailIcons.h"

namespace
{
const juce::Colour kChrome { 0xff16161a };
const juce::Colour kIconIdle = juce::Colours::white.withAlpha (0.58f);
const juce::Colour kIconHot = juce::Colours::white.withAlpha (0.88f);
constexpr int kItemH = 44;
constexpr int kItemGap = 10;
constexpr int kLogoH = 36;
constexpr int kPadTop = 8;
constexpr int kPadSide = 4;

std::vector<BuilderSideRail::Item> defaultTopItems()
{
    return {
        { "logo", {}, {}, BuilderSideRail::IconKind::logo },
        { "files", "Files", {}, BuilderSideRail::IconKind::files },
        { "carte", "Cards", {}, BuilderSideRail::IconKind::carte },
        { "models", "Model Library", "m", BuilderSideRail::IconKind::models },
        { "workflows", "Workflows", {}, BuilderSideRail::IconKind::workflows },
        { "datasets", "Datasets", "d", BuilderSideRail::IconKind::datasets },
        { "nodesmap", "Nodes Map", {}, BuilderSideRail::IconKind::nodesMap },
        { "favorite", "Favorites", {}, BuilderSideRail::IconKind::favorite },
        { "templates", "Templates", {}, BuilderSideRail::IconKind::templates },
    };
}

std::vector<BuilderSideRail::Item> defaultBottomItems()
{
    return {
        { "help", "Help", {}, BuilderSideRail::IconKind::help, true },
        { "console", "Console", {}, BuilderSideRail::IconKind::console, true },
        { "shortcuts", "Shortcuts", {}, BuilderSideRail::IconKind::shortcuts, true },
        { "settings", "Settings", {}, BuilderSideRail::IconKind::settings, true },
    };
}
} // namespace

BuilderSideRail::BuilderSideRail()
{
    auto top = defaultTopItems();
    auto bottom = defaultBottomItems();
    setItems (std::move (top), std::move (bottom));
    selectedIndex_ = 1;
    if (! anims_.empty())
        anims_[1].select = 1.0f;
}

void BuilderSideRail::setItems (std::vector<Item> topItems, std::vector<Item> bottomItems)
{
    items_.clear();
    items_.reserve (topItems.size() + bottomItems.size());
    for (auto& it : topItems)
        items_.push_back (std::move (it));
    for (auto& it : bottomItems)
    {
        it.bottomSection = true;
        items_.push_back (std::move (it));
    }
    anims_.assign (items_.size(), ItemAnim {});
    if (selectedIndex_ >= (int) items_.size())
        selectedIndex_ = juce::jmax (0, (int) items_.size() - 1);
    for (size_t i = 0; i < anims_.size(); ++i)
        anims_[i].select = (i == (size_t) selectedIndex_) ? 1.0f : 0.0f;
    rebuildLayout();
    repaint();
}

void BuilderSideRail::setItemLabel (const juce::String& itemId, const juce::String& label)
{
    for (auto& it : items_)
        if (it.id == itemId)
            it.label = label;
    repaint();
}

void BuilderSideRail::setItemShortcut (const juce::String& itemId, const juce::String& shortcutKey)
{
    for (auto& it : items_)
        if (it.id == itemId)
            it.shortcut = shortcutKey;
    repaint();
}

void BuilderSideRail::setItemIcon (const juce::String& itemId, IconKind icon)
{
    for (auto& it : items_)
        if (it.id == itemId)
            it.icon = icon;
    repaint();
}

void BuilderSideRail::selectItemById (const juce::String& itemId)
{
    for (int i = 0; i < (int) items_.size(); ++i)
    {
        if (items_[(size_t) i].id != itemId)
            continue;
        selectedIndex_ = i;
        for (size_t j = 0; j < anims_.size(); ++j)
            anims_[j].select = (j == (size_t) i) ? 1.0f : 0.0f;
        repaint();
        return;
    }
}

juce::String BuilderSideRail::getSelectedItemId() const
{
    if (selectedIndex_ >= 0 && selectedIndex_ < (int) items_.size())
        return items_[(size_t) selectedIndex_].id;
    return {};
}

BuilderSideRail::TooltipState BuilderSideRail::getTooltipState() const
{
    TooltipState state;
    if (hoverIndex_ < 0 || hoverIndex_ >= (int) items_.size() || tooltipAlpha_ < 0.02f)
        return state;

    const auto& item = items_[(size_t) hoverIndex_];
    if (item.label.isEmpty())
        return state;

    const auto* row = findLayoutRowForIndex (hoverIndex_);
    if (row == nullptr || getParentComponent() == nullptr)
        return state;

    state.active = true;
    state.alpha = tooltipAlpha_;
    state.text = item.label;
    if (item.shortcut.isNotEmpty())
        state.text += " (" + item.shortcut + ")";

    const juce::Point<float> railAnchor ((float) getWidth(), row->bounds.getCentreY());
    state.anchorInParent = getParentComponent()->getLocalPoint (this, railAnchor.toInt()).toFloat();
    return state;
}

const BuilderSideRail::LayoutRow* BuilderSideRail::findLayoutRowForIndex (int index) const
{
    for (const auto& row : layoutRows_)
        if (row.itemIndex == index)
            return &row;
    return nullptr;
}

void BuilderSideRail::rebuildLayout()
{
    layoutRows_.clear();
    layoutRows_.reserve (items_.size());
    auto area = getLocalBounds().toFloat().reduced ((float) kPadSide, 0.0f);
    float y = (float) kPadTop;

    int bottomStart = (int) items_.size();
    for (int i = 0; i < (int) items_.size(); ++i)
        if (items_[(size_t) i].bottomSection)
        {
            bottomStart = i;
            break;
        }

    for (int i = 0; i < bottomStart; ++i)
    {
        const int h = (items_[(size_t) i].icon == IconKind::logo) ? kLogoH : kItemH;
        layoutRows_.push_back ({ i, { area.getX(), y, area.getWidth(), (float) h } });
        y += (float) h + (float) kItemGap;
    }

    float bottomY = area.getBottom();
    for (int i = (int) items_.size() - 1; i >= bottomStart; --i)
    {
        layoutRows_.push_back ({ i, { area.getX(), bottomY - (float) kItemH, area.getWidth(), (float) kItemH } });
        bottomY -= (float) kItemH + (float) kItemGap;
    }
}

void BuilderSideRail::resized()
{
    rebuildLayout();
}

int BuilderSideRail::hitTestItemIndex (juce::Point<int> pos) const
{
    for (const auto& row : layoutRows_)
        if (row.bounds.contains (pos.toFloat()) && items_[(size_t) row.itemIndex].icon != IconKind::logo)
            return row.itemIndex;
    return -1;
}

void BuilderSideRail::drawItem (juce::Graphics& g, int index, const LayoutRow& row) const
{
    if (index < 0 || index >= (int) items_.size())
        return;

    const auto& item = items_[(size_t) index];
    const auto& anim = anims_[(size_t) index];
    const bool isLogo = (item.icon == IconKind::logo);

    const float pressScale = 1.0f - 0.07f * anim.press;
    auto bounds = row.bounds;
    const auto centre = bounds.getCentre();
    bounds = bounds.withSize (bounds.getWidth() * pressScale, bounds.getHeight() * pressScale);
    bounds.setCentre (centre);

    const float hoverBg = anim.hover * 0.07f + anim.select * 0.10f;
    if (hoverBg > 0.001f && ! isLogo)
    {
        g.setColour (juce::Colours::white.withAlpha (hoverBg));
        g.fillRoundedRectangle (bounds.reduced (2.0f, 1.0f), 5.0f);
    }

    if (anim.select > 0.02f && ! isLogo)
    {
        g.setColour (juce::Colour (0xff2a2d36).withAlpha (anim.select * 0.95f));
        g.fillRoundedRectangle (bounds.reduced (2.0f, 1.0f), 5.0f);
        auto indicator = bounds.removeFromLeft (3.0f).withSizeKeepingCentre (3.0f, bounds.getHeight() * 0.55f);
        g.setColour (juce::Colours::white.withAlpha (0.35f * anim.select));
        g.fillRoundedRectangle (indicator, 1.5f);
    }

    const float iconMix = juce::jlimit (0.0f, 1.0f, anim.hover * 0.5f + anim.select * 0.5f);
    const auto iconColour = kIconIdle.interpolatedWith (kIconHot, iconMix);
    auto iconArea = bounds.reduced (isLogo ? 6.0f : 9.0f, isLogo ? 4.0f : 6.0f);
    BuilderSideRailIcons::draw (g, item.icon, iconArea, iconColour);
}

void BuilderSideRail::paint (juce::Graphics& g)
{
    g.fillAll (kChrome);
    g.setColour (juce::Colours::white.withAlpha (0.05f));
    g.drawVerticalLine (getWidth() - 1, 0.0f, (float) getHeight());

    for (const auto& row : layoutRows_)
        drawItem (g, row.itemIndex, row);
}

void BuilderSideRail::mouseMove (const juce::MouseEvent& e)
{
    const int hit = hitTestItemIndex (e.getPosition());
    if (hit != hoverIndex_)
    {
        hoverIndex_ = hit;
        needsAnimation_ = true;
        startTimerHz (60);
        if (auto* p = getParentComponent())
            p->repaint();
    }
}

void BuilderSideRail::mouseExit (const juce::MouseEvent&)
{
    hoverIndex_ = -1;
    needsAnimation_ = true;
    startTimerHz (60);
    if (auto* p = getParentComponent())
        p->repaint();
}

void BuilderSideRail::mouseDown (const juce::MouseEvent& e)
{
    pressStartedOnIndex_ = hitTestItemIndex (e.getPosition());
    pressedIndex_ = pressStartedOnIndex_;
    if (pressedIndex_ >= 0)
    {
        anims_[(size_t) pressedIndex_].press = 1.0f;
        needsAnimation_ = true;
        startTimerHz (60);
    }
}

void BuilderSideRail::mouseUp (const juce::MouseEvent& e)
{
    const int hit = hitTestItemIndex (e.getPosition());
    if (hit >= 0 && hit == pressStartedOnIndex_)
    {
        selectedIndex_ = hit;
        if (onItemSelected)
            onItemSelected (items_[(size_t) hit].id);
    }
    pressedIndex_ = -1;
    pressStartedOnIndex_ = -1;
    needsAnimation_ = true;
    startTimerHz (60);
}

void BuilderSideRail::timerCallback()
{
    bool still = false;
    const float hoverStep = 0.20f;
    const float selectStep = 0.18f;
    const float pressDecay = 0.72f;
    const float tooltipStep = 0.22f;

    const float tooltipTarget = (hoverIndex_ >= 0
                                 && hoverIndex_ < (int) items_.size()
                                 && items_[(size_t) hoverIndex_].label.isNotEmpty())
                                    ? 1.0f
                                    : 0.0f;
    if (std::abs (tooltipAlpha_ - tooltipTarget) > 0.01f)
    {
        tooltipAlpha_ += (tooltipTarget - tooltipAlpha_) * tooltipStep;
        still = true;
    }
    else
    {
        tooltipAlpha_ = tooltipTarget;
    }

    for (size_t i = 0; i < anims_.size(); ++i)
    {
        auto& a = anims_[i];
        const float hoverTarget = ((int) i == hoverIndex_) ? 1.0f : 0.0f;
        const float selectTarget = ((int) i == selectedIndex_) ? 1.0f : 0.0f;

        if (std::abs (a.hover - hoverTarget) > 0.01f)
        {
            a.hover += (hoverTarget - a.hover) * hoverStep;
            still = true;
        }
        else
            a.hover = hoverTarget;

        if (std::abs (a.select - selectTarget) > 0.01f)
        {
            a.select += (selectTarget - a.select) * selectStep;
            still = true;
        }
        else
            a.select = selectTarget;

        if ((int) i == pressedIndex_)
        {
            a.press = juce::jmin (1.0f, a.press + 0.28f);
            still = true;
        }
        else if (a.press > 0.02f)
        {
            a.press *= pressDecay;
            still = true;
        }
        else
            a.press = 0.0f;
    }

    repaint();
    if (auto* p = getParentComponent())
        p->repaint();

    if (! still && ! needsAnimation_)
        stopTimer();
    needsAnimation_ = still;
}
