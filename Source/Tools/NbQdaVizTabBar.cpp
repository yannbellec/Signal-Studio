#include "NbQdaVizTabBar.h"

namespace
{
const juce::Colour kBarBg       { 0xff1c1c1c };
const juce::Colour kBarBorder   { 0xff111111 };
const juce::Colour kTabActive   { 0xff333333 };
const juce::Colour kTabInactive { 0xff222222 };
const juce::Colour kTabTopHi    { 0xff3d3d3d };
const juce::Colour kTextActive  { 0xffbbbbbb };
const juce::Colour kTextInact   { 0xff666666 };
const juce::Colour kMenuBg      { 0xff282828 };
const juce::Colour kMenuBorder  { 0xff0a0a0a };
} // namespace

//==============================================================================
NbQdaVizTabBar::NbQdaVizTabBar()
{
    setOpaque (false);
    setInterceptsMouseClicks (true, false);
}

void NbQdaVizTabBar::setTabs (const juce::Array<Tab>& tabs)
{
    tabs_ = tabs;
    selectedIndex_ = juce::jlimit (0, juce::jmax (0, tabs_.size() - 1), selectedIndex_);
    repaint();
}

void NbQdaVizTabBar::setSelectedIndex (int index, juce::NotificationType notify)
{
    index = juce::jlimit (0, juce::jmax (0, tabs_.size() - 1), index);
    if (index == selectedIndex_)
        return;
    if (index >= 0 && index < tabs_.size() && ! tabs_[index].enabled)
        return;
    selectedIndex_ = index;
    repaint();
    if (notify != juce::dontSendNotification && onTabSelected)
        onTabSelected (selectedIndex_);
}

juce::Path NbQdaVizTabBar::makeTrapezoidTab (juce::Rectangle<float> b, float rightSkewPx, int tabIndex, bool active)
{
    const float skew = juce::jmin (rightSkewPx, b.getWidth() * 0.28f);
    const float drop = active ? 2.0f : 0.0f;
    b = b.withTrimmedBottom (-drop);

    const float x = b.getX();
    const float y = b.getY();
    const float w = b.getWidth();
    const float h = b.getHeight();

    juce::Path p;
    p.startNewSubPath (x, y);
    p.lineTo (x + w - skew, y);
    p.lineTo (x + w, y + h);
    if (tabIndex <= 0)
        p.lineTo (x, y + h);
    else
        p.lineTo (x + skew, y + h);
    p.closeSubPath();
    return p;
}

void NbQdaVizTabBar::drawPowerIcon (juce::Graphics& g, juce::Rectangle<float> area, bool active)
{
    const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.38f;
    const auto c = area.getCentre();
    const juce::Colour ring = active ? juce::Colour (0xffe8e8e8) : juce::Colour (0xff555555);

    g.setColour (ring);
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, r, r, 0.0f, -2.35f, 2.35f, true);
    g.strokePath (arc, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    g.setColour (active ? juce::Colours::white : juce::Colour (0xff777777));
    g.drawLine (c.x, c.y - r * 0.15f, c.x, c.y - r * 1.05f, 1.4f);
    g.fillEllipse (c.x - 1.2f, c.y - r * 1.1f, 2.4f, 2.4f);
}

void NbQdaVizTabBar::drawMenuButton (juce::Graphics& g, juce::Rectangle<float> area, bool pressed)
{
    g.setColour (pressed ? juce::Colour (0xff1e1e1e) : kMenuBg);
    g.fillEllipse (area);
    g.setColour (kMenuBorder);
    g.drawEllipse (area, 1.0f);
    g.setColour (juce::Colour (0xff888888));
    const float cx = area.getCentreX();
    const float cy = area.getCentreY() + (pressed ? 0.5f : 0.0f);
    juce::Path chev;
    chev.startNewSubPath (cx - 4.0f, cy - 1.5f);
    chev.lineTo (cx, cy + 2.5f);
    chev.lineTo (cx + 4.0f, cy - 1.5f);
    g.strokePath (chev, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Rectangle<float> NbQdaVizTabBar::tabBounds (int index) const
{
    if (index < 0 || index >= tabs_.size())
        return {};

    const float x0 = 6.0f;
    const float tabW = 132.0f;
    const float gap = 4.0f;
    const float y = 3.0f;
    const float h = juce::jmax (12.0f, (float) getHeight() - 4.0f);
    const bool active = (index == selectedIndex_);

    const float x = x0 + (float) index * (tabW + gap) - (float) index * kRightSkew;
    return { x, y, tabW, h + (active ? 2.0f : 0.0f) };
}

int NbQdaVizTabBar::tabIndexAt (juce::Point<float> pos) const
{
    for (int i = 0; i < tabs_.size(); ++i)
    {
        if (makeTrapezoidTab (tabBounds (i), kRightSkew, i, i == selectedIndex_).contains (pos))
            return i;
    }
    return -1;
}

void NbQdaVizTabBar::resized()
{
    repaint();
}

void NbQdaVizTabBar::paintTab (juce::Graphics& g, int i, bool active)
{
    auto tb = tabBounds (i);
    auto path = makeTrapezoidTab (tb, kRightSkew, i, active);

    if (active)
    {
        juce::ColourGradient gloss (kTabTopHi, tb.getX(), tb.getY(),
                                    kTabActive, tb.getX(), tb.getBottom(), false);
        g.setGradientFill (gloss);
        g.fillPath (path);
        g.setColour (juce::Colour (0xff484848));
        g.strokePath (path, juce::PathStrokeType (0.5f));
        g.setColour (kBarBg);
        g.drawHorizontalLine ((int) tb.getBottom(), tb.getX() + 1.0f, tb.getRight() - 2.0f);
    }
    else
    {
        g.setColour (kTabInactive);
        g.fillPath (path);
        g.setColour (juce::Colour (0xff181818));
        g.strokePath (path, juce::PathStrokeType (0.5f));
    }

    const float iconInset = (i > 0) ? 14.0f : 4.0f;
    auto iconArea = tb.withTrimmedLeft (iconInset).removeFromLeft (16.0f).reduced (2.0f, active ? 4.0f : 5.0f);
    drawPowerIcon (g, iconArea, active);

    auto textArea = tb.withTrimmedLeft (iconInset + 18.0f).withTrimmedRight (10.0f);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.setColour (active ? kTextActive : kTextInact);
    g.drawText (tabs_[i].label.toUpperCase(),
                textArea.toNearestInt(),
                juce::Justification::centredLeft, true);
}

void NbQdaVizTabBar::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    for (int i = 0; i < tabs_.size(); ++i)
    {
        if (i == selectedIndex_)
            continue;
        paintTab (g, i, false);
    }

    if (selectedIndex_ >= 0 && selectedIndex_ < tabs_.size())
        paintTab (g, selectedIndex_, true);

    auto menuArea = bounds.removeFromRight ((float) kMenuButtonSize + 10.0f)
                        .withSizeKeepingCentre ((float) kMenuButtonSize, (float) kMenuButtonSize);
    drawMenuButton (g, menuArea, menuPressed_);
}

void NbQdaVizTabBar::mouseDown (const juce::MouseEvent& e)
{
    const auto pos = e.position;
    auto menuArea = getLocalBounds().toFloat().removeFromRight ((float) kMenuButtonSize + 10.0f)
                        .withSizeKeepingCentre ((float) kMenuButtonSize, (float) kMenuButtonSize);
    if (menuArea.contains (pos))
    {
        menuPressed_ = true;
        repaint();
        return;
    }

    const int ix = tabIndexAt (pos);
    if (ix >= 0 && tabs_[ix].enabled)
        setSelectedIndex (ix, juce::sendNotification);
}

void NbQdaVizTabBar::mouseUp (const juce::MouseEvent& e)
{
    if (menuPressed_)
    {
        menuPressed_ = false;
        repaint();
        auto menuArea = getLocalBounds().toFloat().removeFromRight ((float) kMenuButtonSize + 10.0f)
                            .withSizeKeepingCentre ((float) kMenuButtonSize, (float) kMenuButtonSize);
        if (menuArea.contains (e.position) && onMenuClicked)
            onMenuClicked();
    }
}
