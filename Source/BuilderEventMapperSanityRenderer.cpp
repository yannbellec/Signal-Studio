#include "BuilderEventMapperSanityRenderer.h"
#include "BuilderMonitorPlotRender.h"

namespace BuilderEventMapperSanityRenderer
{
namespace
{
void drawPanel (juce::Graphics& g,
                juce::Rectangle<float> area,
                const juce::String& title,
                const std::vector<EventMapper::LabelCount>& counts,
                juce::Colour barColour,
                const float ls)
{
    const float pad = 4.0f * ls;
    const float corner = 4.0f * ls;
    const float stroke = 0.8f * ls;

    g.setColour (juce::Colour (0xff252528));
    g.fillRoundedRectangle (area, corner);
    g.setColour (juce::Colour (0xff3a3a42));
    g.drawRoundedRectangle (area, corner, stroke);

    auto inner = area.reduced (pad, 3.0f * ls);
    g.setFont (juce::FontOptions (12.0f * ls, juce::Font::bold));
    g.setColour (juce::Colour (0xffa8a8b4));
    g.drawText (title, inner.removeFromTop (11.0f * ls), juce::Justification::centredLeft, true);

    if (counts.empty())
    {
        g.setFont (juce::FontOptions (12.0f * ls));
        g.setColour (juce::Colour (0xff6a6a74));
        g.drawText ("(no events)", inner, juce::Justification::centred, true);
        return;
    }

    int maxCount = 1;
    for (const auto& c : counts)
        maxCount = juce::jmax (maxCount, c.count);

    const float labelH = 12.0f * ls;
    auto chart = inner;
    chart.removeFromBottom (labelH);
    const float barGap = 3.0f * ls;
    const int n = (int) counts.size();
    const float slotW = (chart.getWidth() - barGap * (float) (n - 1)) / (float) n;

    for (int i = 0; i < n; ++i)
    {
        const auto& entry = counts[(size_t) i];
        const float x = chart.getX() + (float) i * (slotW + barGap);
        const float barH = chart.getHeight() * ((float) entry.count / (float) maxCount);
        const float y = chart.getBottom() - barH;
        juce::Rectangle<float> bar (x, y, juce::jmax (4.0f * ls, slotW), barH);
        g.setColour (barColour.withAlpha (0.92f));
        g.fillRoundedRectangle (bar, 2.0f * ls);

        juce::String lab = entry.label;
        if (lab.length() > 8)
            lab = lab.substring (0, 7) + "…";
        g.setFont (juce::FontOptions (11.0f * ls));
        g.setColour (juce::Colour (0xffc8c8d0));
        g.drawText (lab + "\n" + juce::String (entry.count),
                    juce::Rectangle<float> (x - 2.0f * ls,
                                            chart.getBottom(),
                                            slotW + 4.0f * ls,
                                            labelH + 10.0f * ls),
                    juce::Justification::centredTop,
                    true);
    }
}
} // namespace

void paintSanityChart (juce::Graphics& g,
                       juce::Rectangle<float> bounds,
                       const std::vector<EventMapper::LabelCount>& before,
                       const std::vector<EventMapper::LabelCount>& after)
{
    if (bounds.isEmpty())
        return;

    const float ls = BuilderMonitorPlotRender::layoutScaleForBounds (bounds);
    auto inner = bounds.reduced (2.0f * ls);
    g.setColour (juce::Colour (0xff1a1a1e));
    g.fillRect (inner);

    const float gap = 6.0f * ls;
    const float halfH = (inner.getHeight() - gap) * 0.5f;
    drawPanel (g,
               inner.withHeight (halfH),
               "Before",
               before,
               juce::Colour (0xff5a7a9a),
               ls);
    drawPanel (g,
               inner.withY (inner.getY() + gap + halfH).withHeight (halfH),
               "After",
               after,
               juce::Colour (0xff4a9a6a),
               ls);
}

juce::Image renderSanityChart (const std::vector<EventMapper::LabelCount>& before,
                                 const std::vector<EventMapper::LabelCount>& after,
                                 const int widthPx,
                                 const int heightPx)
{
    const int w = juce::jmax (32, widthPx);
    const int h = juce::jmax (48, heightPx);
    juce::Image img (juce::Image::ARGB, w, h, true);
    juce::Graphics g (img);
    paintSanityChart (g, { 0.0f, 0.0f, (float) w, (float) h }, before, after);
    return img;
}

} // namespace BuilderEventMapperSanityRenderer
