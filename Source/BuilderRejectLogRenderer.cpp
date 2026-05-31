#include "BuilderRejectLogRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <unordered_set>

namespace BuilderRejectLogRenderer
{
namespace
{
juce::Colour colourForCell (int label, bool epochDropped)
{
    if (epochDropped)
    {
        if (label <= 0)
            return juce::Colour (0xff3a1820);
        if (label == 2)
            return juce::Colour (0xff5a2838);
        return juce::Colour (0xffb03038);
    }
    switch (label)
    {
        case 1:  return juce::Colour (0xffd84850);
        case 2:  return juce::Colour (0xff48b8e0);
        default: return juce::Colour (0xff1c1c26);
    }
}

int labelAt (const BuilderRejectLogData& log, int ep, int ch)
{
    if (ep < 0 || ch < 0 || ep >= log.nEpochs || ch >= log.nChannels)
        return 0;
    const size_t idx = (size_t) ep * (size_t) log.nChannels + (size_t) ch;
    if (idx >= log.labels.size())
        return 0;
    return juce::jlimit (0, 2, log.labels[idx]);
}
} // namespace

bool renderRejectLogMatrix (const BuilderRejectLogData& log,
                            const RenderOptions& options,
                            const int widthPx,
                            const int heightPx,
                            juce::Image& outImage)
{
    if (! log.valid || log.nEpochs < 1 || log.nChannels < 1)
        return false;

    std::unordered_set<int> dropped;
    for (int ep : log.badEpochs)
        dropped.insert (ep);

    const int imgW = juce::jmax (160, widthPx);
    const int imgH = juce::jmax (96, heightPx);
    const float ls = BuilderMonitorPlotRender::layoutScaleForWidth (imgW);
    const int marginL = (int) std::lround (28.0f * ls);
    const int marginR = (int) std::lround (8.0f * ls);
    const int marginT = (int) std::lround (12.0f * ls);
    const int marginB = options.showChannelNames && log.nChannels <= 32
                           ? (int) std::lround (36.0f * ls)
                           : (int) std::lround (22.0f * ls);
    const int plotW = imgW - marginL - marginR;
    const int plotH = imgH - marginT - marginB;
    if (plotW < 8 || plotH < 8)
        return false;

    outImage = juce::Image (juce::Image::ARGB, imgW, imgH, true);
    juce::Image::BitmapData bmp (outImage, juce::Image::BitmapData::writeOnly);

    for (int py = 0; py < plotH; ++py)
    {
        const int ep = juce::jlimit (0, log.nEpochs - 1, (log.nEpochs - 1) - py * log.nEpochs / plotH);
        const bool epDrop = dropped.count (ep) > 0;

        for (int px = 0; px < plotW; ++px)
        {
            const int ch = juce::jlimit (0, log.nChannels - 1, px * log.nChannels / plotW);
            const auto col = colourForCell (labelAt (log, ep, ch), epDrop);
            bmp.setPixelColour (marginL + px, marginT + py, col);
        }
    }

    juce::Graphics g (outImage);
    const auto plotArea = juce::Rectangle<float> ((float) marginL, (float) marginT, (float) plotW, (float) plotH);

    g.setFont (juce::FontOptions (11.0f * ls, juce::Font::plain));
    g.setColour (juce::Colour (0xffa8a8b0));

    g.drawText ("Epoch",
                2, (int) plotArea.getY() + 2, marginL - 6, 10, juce::Justification::centredRight);
    g.drawText (juce::String (log.nEpochs),
                2, (int) plotArea.getBottom() - 12, marginL - 6, 10, juce::Justification::centredRight);
    g.drawText ("1", 2, (int) plotArea.getY() + (int) plotArea.getHeight() / 2 - 5, marginL - 6, 10,
                juce::Justification::centredRight);

    g.drawText ("Ch",
                (int) plotArea.getX(), (int) plotArea.getBottom() + 2, 20, 10,
                juce::Justification::centredLeft);
    g.drawText (juce::String (log.nChannels),
                (int) plotArea.getRight() - 24, (int) plotArea.getBottom() + 2, 28, 10,
                juce::Justification::centredRight);

    if (options.showChannelNames && ! log.chNames.isEmpty())
    {
        const int step = log.nChannels > 24 ? juce::jmax (1, log.nChannels / 12) : 1;
        for (int ch = 0; ch < log.nChannels; ch += step)
        {
            const float fx = plotArea.getX() + (float) ch / (float) juce::jmax (1, log.nChannels - 1) * plotArea.getWidth();
            juce::String nm = ch < log.chNames.size() ? log.chNames[ch] : juce::String (ch + 1);
            if (nm.length() > 6)
                nm = nm.substring (0, 5) + ".";
            g.drawText (nm, (int) fx - 14, (int) plotArea.getBottom() + 4, 28, 10, juce::Justification::centred);
        }
    }

    juce::String cap = "Reject log (" + juce::String (log.nEpochs) + " x " + juce::String (log.nChannels) + ")";
    if (! log.badEpochs.empty())
        cap += ", " + juce::String (log.badEpochs.size()) + " dropped";
    g.drawText (cap, (int) plotArea.getX(), 2, plotW, 10, juce::Justification::centredRight);

    const int legY = (int) plotArea.getY() + 2;
    const int legX = (int) plotArea.getX() + 2;
    g.setColour (juce::Colour (0xff1c1c26));
    g.fillRect (legX, legY, 8, 8);
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText ("ok", legX + 10, legY - 1, 22, 10, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xffd84850));
    g.fillRect (legX + 34, legY, 8, 8);
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText ("bad", legX + 44, legY - 1, 26, 10, juce::Justification::centredLeft);
    g.setColour (juce::Colour (0xff48b8e0));
    g.fillRect (legX + 72, legY, 8, 8);
    g.setColour (juce::Colour (0xffa8a8b0));
    g.drawText ("interp", legX + 82, legY - 1, 36, 10, juce::Justification::centredLeft);

    return true;
}
} // namespace BuilderRejectLogRenderer
