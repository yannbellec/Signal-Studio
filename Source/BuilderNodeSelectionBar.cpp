#include "BuilderNodeSelectionBar.h"
#include "BuilderCanvas.h"

namespace
{
constexpr int kPadX = 8;
constexpr int kPadY = 6;
constexpr int kBtn = 34;
constexpr int kColorBtnW = 44;
constexpr int kDividerSpace = 10;
constexpr float kIconSize = 17.0f;

juce::Rectangle<float> centredIcon (juce::Rectangle<float> btn)
{
    const float s = kIconSize;
    return { btn.getCentreX() - s * 0.5f, btn.getCentreY() - s * 0.5f, s, s };
}

void strokeIcon (juce::Graphics& g, const juce::Path& path, juce::Rectangle<float> area, float strokeW = 1.5f)
{
    auto t = juce::Rectangle<float> (0.0f, 0.0f, 16.0f, 16.0f);
    auto x = area.withSizeKeepingCentre (area.getWidth() * 0.92f, area.getHeight() * 0.92f);
    juce::Path p = path;
    p.applyTransform (juce::AffineTransform::scale (x.getWidth() / t.getWidth(), x.getHeight() / t.getHeight())
                          .translated (x.getX(), x.getY()));
    g.strokePath (p, juce::PathStrokeType (strokeW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void fillIcon (juce::Graphics& g, const juce::Path& path, juce::Rectangle<float> area)
{
    auto t = juce::Rectangle<float> (0.0f, 0.0f, 16.0f, 16.0f);
    auto x = area.withSizeKeepingCentre (area.getWidth() * 0.92f, area.getHeight() * 0.92f);
    juce::Path p = path;
    p.applyTransform (juce::AffineTransform::scale (x.getWidth() / t.getWidth(), x.getHeight() / t.getHeight())
                          .translated (x.getX(), x.getY()));
    g.fillPath (p);
}

juce::Path trashPath()
{
    juce::Path p;
    p.addRoundedRectangle (4.5f, 5.5f, 7.0f, 8.5f, 1.0f);
    p.addRectangle (3.5f, 4.0f, 9.0f, 1.8f);
    p.startNewSubPath (6.2f, 3.0f);
    p.lineTo (9.8f, 3.0f);
    p.startNewSubPath (6.8f, 7.5f);
    p.lineTo (6.8f, 11.0f);
    p.startNewSubPath (9.2f, 7.5f);
    p.lineTo (9.2f, 11.0f);
    return p;
}

juce::Path infoPath()
{
    juce::Path p;
    p.addEllipse (2.0f, 2.0f, 12.0f, 12.0f);
    p.startNewSubPath (8.0f, 7.2f);
    p.lineTo (8.0f, 11.5f);
    p.startNewSubPath (8.0f, 4.8f);
    p.lineTo (8.05f, 5.0f);
    return p;
}

juce::Path expandPath()
{
    juce::Path p;
    p.startNewSubPath (8.0f, 2.5f);
    p.lineTo (8.0f, 5.0f);
    p.startNewSubPath (8.0f, 11.0f);
    p.lineTo (8.0f, 13.5f);
    p.startNewSubPath (2.5f, 8.0f);
    p.lineTo (5.0f, 8.0f);
    p.startNewSubPath (11.0f, 8.0f);
    p.lineTo (13.5f, 8.0f);
    p.startNewSubPath (4.2f, 4.2f);
    p.lineTo (5.9f, 5.9f);
    p.startNewSubPath (10.1f, 4.2f);
    p.lineTo (11.8f, 5.9f);
    p.startNewSubPath (4.2f, 11.8f);
    p.lineTo (5.9f, 10.1f);
    p.startNewSubPath (10.1f, 11.8f);
    p.lineTo (11.8f, 10.1f);
    return p;
}

juce::Path slidersPath()
{
    juce::Path p;
    p.startNewSubPath (3.0f, 5.5f);
    p.lineTo (13.0f, 5.5f);
    p.addEllipse (6.0f, 4.0f, 2.2f, 2.2f);
    p.startNewSubPath (3.0f, 10.5f);
    p.lineTo (13.0f, 10.5f);
    p.addEllipse (9.0f, 9.0f, 2.2f, 2.2f);
    return p;
}

juce::Path bookPath()
{
    juce::Path p;
    p.startNewSubPath (4.0f, 3.5f);
    p.lineTo (4.0f, 12.5f);
    p.quadraticTo (8.0f, 10.5f, 12.0f, 12.5f);
    p.lineTo (12.0f, 3.5f);
    p.quadraticTo (8.0f, 5.5f, 4.0f, 3.5f);
    p.closeSubPath();
    p.startNewSubPath (8.0f, 5.0f);
    p.lineTo (8.0f, 11.0f);
    return p;
}

juce::Path eyeOutlinePath()
{
    juce::Path p;
    p.startNewSubPath (4.0f, 8.0f);
    p.quadraticTo (8.0f, 3.8f, 12.0f, 8.0f);
    p.quadraticTo (8.0f, 12.2f, 4.0f, 8.0f);
    p.closeSubPath();
    return p;
}

void drawEyeIcon (juce::Graphics& g, juce::Rectangle<float> btn, juce::Colour iconCol, bool slashed)
{
    const float s = juce::jmin (btn.getWidth(), btn.getHeight()) * 0.86f;
    const auto icon = btn.withSizeKeepingCentre (s, s);
    g.setColour (iconCol);
    strokeIcon (g, eyeOutlinePath(), icon, 1.65f);

    const float pr = icon.getWidth() * 0.16f;
    g.fillEllipse (icon.getCentreX() - pr, icon.getCentreY() - pr, pr * 2.0f, pr * 2.0f);

    if (slashed)
    {
        const float inset = icon.getWidth() * 0.1f;
        g.drawLine (icon.getX() + inset, icon.getY() + inset,
                    icon.getRight() - inset, icon.getBottom() - inset, 2.0f);
    }
}

void drawToolbarIcon (juce::Graphics& g,
                      BuilderNodeSelectionBar::Button kind,
                      juce::Rectangle<float> btn,
                      juce::Colour iconCol,
                      juce::Colour accentFill,
                      bool bypassSlashed = false)
{
    const auto icon = centredIcon (btn);
    g.setColour (iconCol);

    switch (kind)
    {
        case BuilderNodeSelectionBar::Button::deleteNode:
            strokeIcon (g, trashPath(), icon);
            break;
        case BuilderNodeSelectionBar::Button::info:
            strokeIcon (g, infoPath(), icon);
            break;
        case BuilderNodeSelectionBar::Button::color:
        {
            const float discD = juce::jmin (btn.getHeight() * 0.52f, 15.0f);
            const float discX = btn.getX() + (btn.getWidth() - discD) * 0.32f;
            const float discY = btn.getCentreY() - discD * 0.5f;
            g.setColour (accentFill);
            g.fillEllipse (discX, discY, discD, discD);

            const float chevX = btn.getX() + btn.getWidth() * 0.78f;
            const float chevY = btn.getCentreY();
            g.setColour (iconCol);
            juce::Path chev;
            chev.startNewSubPath (chevX - 3.0f, chevY - 3.0f);
            chev.lineTo (chevX + 0.5f, chevY);
            chev.lineTo (chevX - 3.0f, chevY + 3.0f);
            g.strokePath (chev, juce::PathStrokeType (1.45f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            break;
        }
        case BuilderNodeSelectionBar::Button::expand:
            strokeIcon (g, expandPath(), icon, 1.25f);
            break;
        case BuilderNodeSelectionBar::Button::settings:
            strokeIcon (g, slidersPath(), icon);
            break;
        case BuilderNodeSelectionBar::Button::book:
            strokeIcon (g, bookPath(), icon);
            break;
        case BuilderNodeSelectionBar::Button::bypass:
            drawEyeIcon (g, btn, iconCol, bypassSlashed);
            break;
        default:
            break;
    }
}

class ColourGridPopup : public juce::Component
{
public:
    explicit ColourGridPopup (std::function<void (int)> onChosen)
        : onChosen_ (std::move (onChosen))
    {
        constexpr int cols = 4;
        const int n = BuilderGraph::nodeColourPresetCount();
        const int rows = (n + cols - 1) / cols;
        const int cell = 32;
        const int pad = 8;
        setSize (pad * 2 + cols * cell, pad * 2 + rows * cell);
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colour (0xff242428));
        g.setColour (juce::Colour (0xff5a5a62));
        g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 8.0f, 1.0f);

        constexpr int cols = 4;
        const int cell = 32;
        const int pad = 8;
        const int n = BuilderGraph::nodeColourPresetCount();

        for (int i = 0; i < n; ++i)
        {
            const int col = i % cols;
            const int row = i / cols;
            juce::Rectangle<int> r (pad + col * cell + 4, pad + row * cell + 4, cell - 8, cell - 8);

            const auto& preset = BuilderGraph::nodeColourPreset (i);
            if (preset.accentArgb == 0)
            {
                g.setColour (juce::Colour (0xff454850));
                g.fillEllipse (r.toFloat());
                g.setColour (juce::Colours::white.withAlpha (0.55f));
                const auto cross = r.toFloat().reduced (r.getWidth() * 0.28f);
                g.drawLine (cross.getX(), cross.getY(), cross.getRight(), cross.getBottom(), 1.35f);
                g.drawLine (cross.getRight(), cross.getY(), cross.getX(), cross.getBottom(), 1.35f);
            }
            else
            {
                g.setColour (juce::Colour (preset.accentArgb));
                g.fillEllipse (r.toFloat());
                g.setColour (juce::Colour (preset.cardBgArgb));
                g.fillEllipse (r.reduced (5).toFloat());
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        constexpr int cols = 4;
        const int cell = 32;
        const int pad = 8;
        const int col = (e.x - pad) / cell;
        const int row = (e.y - pad) / cell;
        if (col < 0 || col >= cols || row < 0)
            return;
        const int idx = row * cols + col;
        if (idx < 0 || idx >= BuilderGraph::nodeColourPresetCount())
            return;
        if (onChosen_)
            onChosen_ (idx);
        if (auto* box = findParentComponentOfClass<juce::CallOutBox>())
            box->dismiss();
    }

private:
    std::function<void (int)> onChosen_;
};
} // namespace

int BuilderNodeSelectionBar::preferredWidth()
{
    return kPadX * 2 + kBtn + kDividerSpace + kBtn + kDividerSpace + kColorBtnW + kDividerSpace + kBtn * 3
           + kDividerSpace + kBtn;
}

bool BuilderNodeSelectionBar::isButtonEnabled (Button b)
{
    switch (b)
    {
        case Button::expand:
        case Button::settings:
        case Button::book:
            return false;
        default:
            return true;
    }
}

juce::Rectangle<int> BuilderNodeSelectionBar::barBoundsForNode (const BuilderGraph::Node& node, int cardHeight)
{
    const int w = preferredWidth();
    const int h = preferredHeight;
    constexpr int gap = 26;
    int x = node.position.x + (BuilderGraph::cardWidth - w) / 2;
    int y = node.position.y - gap - h;
    x = juce::jlimit (0, BuilderCanvas::canvasWidth_ - w, x);
    y = juce::jmax (0, y);
    juce::ignoreUnused (cardHeight);
    return { x, y, w, h };
}

BuilderNodeSelectionBar::BuilderNodeSelectionBar (Host host)
    : host_ (std::move (host))
{
    setInterceptsMouseClicks (true, false);
    setAlwaysOnTop (true);
}

void BuilderNodeSelectionBar::hideBar()
{
    nodeId_ = -1;
    setVisible (false);
}

void BuilderNodeSelectionBar::syncToNode (int nodeId, const BuilderGraph::Node& node, int cardHeight)
{
    nodeId_ = nodeId;
    setBounds (barBoundsForNode (node, cardHeight));
    rebuildLayout();
    setVisible (true);
    toFront (false);
    repaint();
}

void BuilderNodeSelectionBar::rebuildLayout()
{
    layout_.clear();
    float x = (float) kPadX;
    const float y = (float) kPadY;
    const float h = (float) getHeight() - (float) kPadY * 2.0f;

    auto addBtn = [&] (Button b, float w)
    {
        layout_.push_back ({ b, { x, y, w, h }, false, isButtonEnabled (b) });
        x += w;
    };
    auto addDivider = [&]
    {
        layout_.push_back ({ Button::deleteNode, { x, y, (float) kDividerSpace, h }, true, false });
        x += (float) kDividerSpace;
    };

    addBtn (Button::deleteNode, (float) kBtn);
    addDivider();
    addBtn (Button::info, (float) kBtn);
    addDivider();
    addBtn (Button::color, (float) kColorBtnW);
    addDivider();
    addBtn (Button::expand, (float) kBtn);
    addBtn (Button::settings, (float) kBtn);
    addBtn (Button::book, (float) kBtn);
    addDivider();
    addBtn (Button::bypass, (float) kBtn);
}

int BuilderNodeSelectionBar::hitTestButton (juce::Point<float> p) const
{
    for (int i = 0; i < (int) layout_.size(); ++i)
    {
        const auto& row = layout_[(size_t) i];
        if (! row.isDivider && row.enabled && row.bounds.contains (p))
            return i;
    }
    return -1;
}

void BuilderNodeSelectionBar::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff1e1e22).withAlpha (0.96f));
    g.fillRoundedRectangle (bounds, 9.0f);
    g.setColour (juce::Colour (0xff5a5a62).withAlpha (0.9f));
    g.drawRoundedRectangle (bounds.reduced (0.5f), 9.0f, 1.15f);

    const float divTop = bounds.getY() + 8.0f;
    const float divBot = bounds.getBottom() - 8.0f;
    for (const auto& row : layout_)
    {
        if (! row.isDivider)
            continue;
        const float cx = row.bounds.getCentreX();
        g.setColour (juce::Colour (0xff6a6a72).withAlpha (0.55f));
        g.drawLine (cx, divTop, cx, divBot, 1.0f);
    }

    const juce::Colour iconIdle (0xffb8b8c0);
    const juce::Colour iconHot (0xfff2f2f6);
    const juce::Colour iconDisabled (0xff5e5e66);

    juce::Colour accent = juce::Colour (0xff454850);
    bool bypassActive = false;
    if (auto* node = host_.graph().findNode (nodeId_))
    {
        accent = BuilderGraph::accentColourForNode (*node);
        bypassActive = node->bypassed;
    }

    for (int i = 0; i < (int) layout_.size(); ++i)
    {
        const auto& row = layout_[(size_t) i];
        if (row.isDivider)
            continue;

        const bool hot = row.enabled && (i == hoverButton_ || i == pressedButton_);
        const bool bypassBtnOn = row.button == Button::bypass && bypassActive;

        if (hot || bypassBtnOn)
        {
            g.setColour (bypassBtnOn ? juce::Colour (0xff6a4048).withAlpha (0.55f)
                                     : juce::Colours::white.withAlpha (0.10f));
            g.fillRoundedRectangle (row.bounds.reduced (1.0f), 5.0f);
        }

        juce::Colour iconCol = row.enabled ? (hot ? iconHot : iconIdle) : iconDisabled;
        const bool bypassSlashed = row.button == Button::bypass && bypassActive;
        drawToolbarIcon (g, row.button, row.bounds, iconCol, accent, bypassSlashed);
    }
}

void BuilderNodeSelectionBar::mouseMove (const juce::MouseEvent& e)
{
    const int hit = hitTestButton (e.position);
    if (hit != hoverButton_)
    {
        hoverButton_ = hit;
        repaint();
    }
}

void BuilderNodeSelectionBar::mouseExit (const juce::MouseEvent&)
{
    hoverButton_ = pressedButton_ = -1;
    repaint();
}

void BuilderNodeSelectionBar::mouseDown (const juce::MouseEvent& e)
{
    pressedButton_ = hitTestButton (e.position);
    repaint();
}

void BuilderNodeSelectionBar::showColourPickerAt (juce::Rectangle<int> anchorScreen)
{
    auto popup = std::make_unique<ColourGridPopup> ([this] (int presetIndex)
                                                    {
                                                        host_.pushUndo();
                                                        if (auto* n = host_.graph().findNode (nodeId_))
                                                            BuilderGraph::applyNodeColourPreset (*n, presetIndex);
                                                        host_.repaintCanvas();
                                                        host_.syncSelectionBar();
                                                        if (host_.refreshNodeInspector)
                                                            host_.refreshNodeInspector (nodeId_);
                                                    });
    juce::CallOutBox::launchAsynchronously (std::move (popup), anchorScreen, nullptr);
}

void BuilderNodeSelectionBar::performAction (Button btn)
{
    if (! isButtonEnabled (btn))
        return;

    auto& graph = host_.graph();
    auto* node = graph.findNode (nodeId_);
    if (node == nullptr)
        return;

    switch (btn)
    {
        case Button::deleteNode:
            host_.pushUndo();
            graph.removeNode (nodeId_);
            host_.selectedNodeId() = -1;
            hideBar();
            if (host_.closeNodeInspector)
                host_.closeNodeInspector();
            host_.updateStatus ("BUILDER - node deleted");
            host_.repaintCanvas();
            break;

        case Button::info:
            if (host_.openNodeInspector)
                host_.openNodeInspector (nodeId_);
            break;

        case Button::color:
        {
            auto screen = localAreaToGlobal (getLocalBounds());
            for (const auto& row : layout_)
            {
                if (row.button == Button::color)
                {
                    screen = localAreaToGlobal (row.bounds.toNearestInt());
                    break;
                }
            }
            showColourPickerAt (screen);
            break;
        }

        case Button::bypass:
            host_.pushUndo();
            graph.toggleNodeBypass (nodeId_);
            if (host_.rerunPipeline)
                host_.rerunPipeline();
            host_.repaintCanvas();
            host_.syncSelectionBar();
            if (host_.refreshNodeInspector)
                host_.refreshNodeInspector (nodeId_);
            host_.updateStatus (node->bypassed ? "BUILDER - bypass on" : "BUILDER - bypass off");
            break;

        default:
            break;
    }
}

void BuilderNodeSelectionBar::mouseUp (const juce::MouseEvent& e)
{
    const int hit = hitTestButton (e.position);
    if (hit >= 0 && hit == pressedButton_)
        performAction (layout_[(size_t) hit].button);
    pressedButton_ = -1;
    repaint();
}
