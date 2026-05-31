#include "BuilderSnnRasterRenderer.h"
#include "BuilderMonitorPlotRender.h"

namespace BuilderSnnRasterRenderer
{
PlotData loadFromJson (const juce::File& jsonFile)
{
    PlotData d;
    if (! jsonFile.existsAsFile())
        return d;
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return d;
    d.valid = true;
    d.plotKind = parsed.getProperty ("plot_kind", "raster").toString();
    d.layerLabel = parsed.getProperty ("layer_label", "").toString();

    if (const auto rasterVar = parsed.getProperty ("raster", juce::var()); rasterVar.isArray())
    {
        for (int i = 0; i < rasterVar.size(); ++i)
        {
            std::vector<float> row;
            const auto rowVar = rasterVar[i];
            if (rowVar.isArray())
                for (int j = 0; j < rowVar.size(); ++j)
                    row.push_back ((float) (double) rowVar[j]);
            if (! row.empty())
                d.raster.push_back (std::move (row));
        }
    }

    if (const auto memVar = parsed.getProperty ("membrane", juce::var()); memVar.isArray())
        for (int i = 0; i < memVar.size(); ++i)
            d.membrane.push_back ((float) (double) memVar[i]);

    if (const auto stVar = parsed.getProperty ("spike_times", juce::var()); stVar.isArray())
        for (int i = 0; i < stVar.size(); ++i)
        {
            const auto pt = stVar[i];
            if (pt.isArray() && pt.size() >= 2)
                d.spikeTimes.emplace_back ((int) pt[0], (int) pt[1]);
        }
    return d;
}

bool render (const PlotData& data, const int widthPx, const int heightPx, juce::Image& outImage)
{
    if (! data.valid || widthPx < 16 || heightPx < 16)
        return false;

    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff0a0c10));

    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    const float margin = 10.0f * scale;
    auto bounds = juce::Rectangle<float> (margin, margin, (float) widthPx - 2.0f * margin, (float) heightPx - 2.0f * margin);
    const float headerH = 22.0f * scale;
    auto header = bounds.removeFromTop (headerH);
    g.setColour (juce::Colour (0xffe8e8ec));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    const juce::String title = data.layerLabel.isNotEmpty() ? data.layerLabel : "SNN Activity";
    g.drawText (title + (data.plotKind == "membrane" ? " — Membrane" : " — Raster"),
                header, juce::Justification::centredLeft, true);

    auto plot = bounds.reduced (4.0f * scale);
    g.setColour (juce::Colour (0xff1a1e28));
    g.fillRect (plot);
    g.setColour (juce::Colour (0xff2a3040));
    g.drawRect (plot, 1.0f);

    if (data.plotKind == "membrane" && ! data.membrane.empty())
    {
        const int n = (int) data.membrane.size();
        juce::Path path;
        float minV = data.membrane[0], maxV = data.membrane[0];
        for (float v : data.membrane)
        {
            minV = juce::jmin (minV, v);
            maxV = juce::jmax (maxV, v);
        }
        const float range = juce::jmax (maxV - minV, 1e-6f);
        for (int i = 0; i < n; ++i)
        {
            const float x = plot.getX() + plot.getWidth() * (float) i / (float) juce::jmax (1, n - 1);
            const float y = plot.getBottom() - plot.getHeight() * (data.membrane[(size_t) i] - minV) / range;
            if (i == 0)
                path.startNewSubPath (x, y);
            else
                path.lineTo (x, y);
        }
        g.setColour (juce::Colour (0xff50ff90));
        g.strokePath (path, juce::PathStrokeType (2.0f * scale));
        g.setColour (juce::Colour (0xff606878));
        g.drawHorizontalLine ((int) plot.getCentreY(), plot.getX(), plot.getRight());
    }
    else if (! data.spikeTimes.empty())
    {
        int maxT = 1, maxN = 1;
        for (const auto& pt : data.spikeTimes)
        {
            maxT = juce::jmax (maxT, pt.first + 1);
            maxN = juce::jmax (maxN, pt.second + 1);
        }
        for (const auto& pt : data.spikeTimes)
        {
            const float x = plot.getX() + plot.getWidth() * (float) pt.first / (float) maxT;
            const float y = plot.getY() + plot.getHeight() * (float) pt.second / (float) juce::jmax (1, maxN);
            g.fillEllipse (x - 1.5f * scale, y - 1.5f * scale, 3.0f * scale, 3.0f * scale);
        }
    }
    else if (! data.raster.empty())
    {
        const int nT = (int) data.raster.size();
        const int nN = (int) data.raster[0].size();
        for (int ti = 0; ti < nT; ++ti)
            for (int ni = 0; ni < nN && ni < (int) data.raster[(size_t) ti].size(); ++ni)
                if (data.raster[(size_t) ti][(size_t) ni] > 0.5f)
                {
                    const float x = plot.getX() + plot.getWidth() * (float) ti / (float) juce::jmax (1, nT);
                    const float y = plot.getY() + plot.getHeight() * (float) ni / (float) juce::jmax (1, nN);
                    g.setColour (juce::Colours::black);
                    g.fillEllipse (x - 1.2f * scale, y - 1.2f * scale, 2.4f * scale, 2.4f * scale);
                }
    }
    return true;
}
} // namespace BuilderSnnRasterRenderer
