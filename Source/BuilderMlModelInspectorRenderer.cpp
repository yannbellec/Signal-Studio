#include "BuilderMlModelInspectorRenderer.h"
#include "BuilderMonitorPlotRender.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace
{
GraphStructurePayload graphFromInspectorJson (const juce::var& parsed)
{
    GraphStructurePayload g;
    if (! parsed.isObject())
        return g;
    g.valid = (bool) parsed.getProperty ("valid", false);
    g.title = parsed.getProperty ("title", "GNN").toString();
    g.layoutName = parsed.getProperty ("layout", "").toString();
    g.showLabels = (bool) parsed.getProperty ("show_labels", true);
    g.edgeThreshold = (float) (double) parsed.getProperty ("edge_threshold", 0.0);
    if (auto* pos = parsed.getProperty ("screen_pos", juce::var()).getArray())
    {
        for (const auto& row : *pos)
            if (auto* a = row.getArray(); a != nullptr && a->size() >= 2)
                g.screenPos.push_back ({ (float) (*a)[0], (float) (*a)[1] });
    }
    if (auto* edges = parsed.getProperty ("edges", juce::var()).getArray())
    {
        for (const auto& e : *edges)
            if (auto* a = e.getArray(); a != nullptr && a->size() >= 2)
                g.edges.push_back ({ (int) (*a)[0], (int) (*a)[1] });
    }
    if (auto* w = parsed.getProperty ("edge_weights", juce::var()).getArray())
        for (const auto& v : *w)
            g.edgeWeights.push_back ((float) (double) v);
    if (auto* act = parsed.getProperty ("activation", juce::var()).getArray())
        for (const auto& v : *act)
            g.nodeActivation.push_back ((float) (double) v);
    if (auto* names = parsed.getProperty ("ch_names", juce::var()).getArray())
        for (const auto& n : *names)
            g.chNames.push_back (n.toString());
    return g;
}

struct MatrixStats
{
    float vmin = 0.0f;
    float vmax = 0.0f;
    float maxAbs = 0.0f;
    bool signedData = false;
};

MatrixStats computeMatrixStats (const std::vector<std::vector<float>>& matrix)
{
    MatrixStats s;
    if (matrix.empty() || matrix[0].empty())
        return s;

    s.vmin = matrix[0][0];
    s.vmax = matrix[0][0];
    for (const auto& row : matrix)
    {
        for (float v : row)
        {
            s.vmin = juce::jmin (s.vmin, v);
            s.vmax = juce::jmax (s.vmax, v);
            s.maxAbs = juce::jmax (s.maxAbs, std::abs (v));
        }
    }
    s.signedData = s.vmin < -1.0e-6f;
    if (s.maxAbs < 1.0e-9f)
        s.maxAbs = 1.0e-9f;
    return s;
}

/** Red–White–Blue diverging map; t in [0,1], 0.5 = zero. */
juce::Colour divergingRedWhiteBlue (const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (u < 0.5f)
        return juce::Colour (0xff2166ac).interpolatedWith (juce::Colour (0xfff7f7f7), u * 2.0f);
    return juce::Colour (0xfff7f7f7).interpolatedWith (juce::Colour (0xffb2182b), (u - 0.5f) * 2.0f);
}

juce::Colour sequentialViridis (const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    const float r = juce::jlimit (0.0f, 1.0f, 0.15f + 0.75f * u);
    const float g = juce::jlimit (0.0f, 1.0f, 0.05f + 0.85f * std::sin (u * juce::MathConstants<float>::pi * 0.5f));
    const float b = juce::jlimit (0.0f, 1.0f, 0.25f + 0.55f * (1.0f - u));
    return juce::Colour::fromFloatRGBA (r, g, b, 1.0f);
}

juce::Colour colourForValue (const float value, const MatrixStats& stats)
{
    if (stats.signedData)
    {
        const float norm = juce::jlimit (-1.0f, 1.0f, value / stats.maxAbs);
        const float t = 0.5f + 0.5f * norm;
        return divergingRedWhiteBlue (t);
    }

    const float span = juce::jmax (1.0e-9f, stats.vmax - stats.vmin);
    const float t = (value - stats.vmin) / span;
    return sequentialViridis (t);
}

float poolRegionMaxAbs (const std::vector<std::vector<float>>& matrix,
                        const int rowStart,
                        const int rowEnd,
                        const int colStart,
                        const int colEnd)
{
    float best = 0.0f;
    bool have = false;
    for (int r = rowStart; r < rowEnd; ++r)
    {
        if (r < 0 || r >= (int) matrix.size())
            continue;
        const int cols = (int) matrix[(size_t) r].size();
        for (int c = colStart; c < colEnd; ++c)
        {
            if (c < 0 || c >= cols)
                continue;
            const float v = matrix[(size_t) r][(size_t) c];
            if (! have || std::abs (v) >= std::abs (best))
            {
                best = v;
                have = true;
            }
        }
    }
    return have ? best : 0.0f;
}

float poolRegionMean (const std::vector<std::vector<float>>& matrix,
                      const int rowStart,
                      const int rowEnd,
                      const int colStart,
                      const int colEnd)
{
    double sum = 0.0;
    int count = 0;
    for (int r = rowStart; r < rowEnd; ++r)
    {
        if (r < 0 || r >= (int) matrix.size())
            continue;
        const int cols = (int) matrix[(size_t) r].size();
        for (int c = colStart; c < colEnd; ++c)
        {
            if (c < 0 || c >= cols)
                continue;
            sum += (double) matrix[(size_t) r][(size_t) c];
            ++count;
        }
    }
    return count > 0 ? (float) (sum / (double) count) : 0.0f;
}

std::vector<std::vector<float>> downsampleMatrix (const std::vector<std::vector<float>>& matrix,
                                                   const int targetRows,
                                                   const int targetCols,
                                                   const bool useMaxAbsPool)
{
    const int srcRows = (int) matrix.size();
    const int srcCols = srcRows > 0 ? (int) matrix[0].size() : 0;
    if (srcRows <= 0 || srcCols <= 0 || targetRows <= 0 || targetCols <= 0)
        return {};

    std::vector<std::vector<float>> out ((size_t) targetRows, std::vector<float> ((size_t) targetCols, 0.0f));

    for (int br = 0; br < targetRows; ++br)
    {
        const int r0 = (int) ((int64_t) br * srcRows / targetRows);
        const int r1 = (int) ((int64_t) (br + 1) * srcRows / targetRows);
        for (int bc = 0; bc < targetCols; ++bc)
        {
            const int c0 = (int) ((int64_t) bc * srcCols / targetCols);
            const int c1 = (int) ((int64_t) (bc + 1) * srcCols / targetCols);
            out[(size_t) br][(size_t) bc] = useMaxAbsPool
                                                 ? poolRegionMaxAbs (matrix, r0, r1, c0, c1)
                                                 : poolRegionMean (matrix, r0, r1, c0, c1);
        }
    }
    return out;
}

void drawColorLegend (juce::Graphics& g,
                      juce::Rectangle<float> area,
                      const MatrixStats& stats,
                      const float scale)
{
    if (area.getWidth() < 24.0f || area.getHeight() < 48.0f)
        return;

    auto bar = area.removeFromRight (juce::jmax (8.0f, 10.0f * scale)).reduced (0.0f, 2.0f * scale);
    const int steps = juce::jmax (2, (int) bar.getHeight());
    for (int i = 0; i < steps; ++i)
    {
        const float y0 = bar.getY() + (float) i * bar.getHeight() / (float) steps;
        const float y1 = bar.getY() + (float) (i + 1) * bar.getHeight() / (float) steps;
        juce::Colour c;
        if (stats.signedData)
        {
            const float t = 1.0f - (float) i / (float) juce::jmax (1, steps - 1);
            c = divergingRedWhiteBlue (t);
        }
        else
        {
            const float t = 1.0f - (float) i / (float) juce::jmax (1, steps - 1);
            c = sequentialViridis (t);
        }
        g.setColour (c);
        g.fillRect (bar.getX(), y0, bar.getWidth(), y1 - y0 + 0.5f);
    }

    g.setColour (juce::Colour (0xff8a8a94));
    g.setFont (juce::FontOptions (9.0f * scale));
    if (stats.signedData)
    {
        g.drawText ("+", bar.translated (bar.getWidth() + 2.0f, 0.0f), juce::Justification::topLeft, false);
        g.drawText ("0", bar.withX (bar.getX() + bar.getWidth() + 2.0f), juce::Justification::centredLeft, false);
        g.drawText ("-", bar.translated (bar.getWidth() + 2.0f, 0.0f), juce::Justification::bottomLeft, false);
    }
    else
    {
        g.drawText (juce::String (stats.vmax, 2), bar.translated (bar.getWidth() + 2.0f, 0.0f),
                    juce::Justification::topLeft, false);
        g.drawText (juce::String (stats.vmin, 2), bar.translated (bar.getWidth() + 2.0f, 0.0f),
                    juce::Justification::bottomLeft, false);
    }
}

void drawMatrixHeatmap (juce::Graphics& g,
                        juce::Rectangle<float> heat,
                        const std::vector<std::vector<float>>& matrix,
                        const MatrixStats& stats,
                        const float scale)
{
    if (matrix.empty() || matrix[0].empty())
        return;

    const int n = (int) matrix.size();
    const int m = (int) matrix[0].size();
    const int targetCols = juce::jmax (1, (int) std::floor (heat.getWidth()));
    const int targetRows = juce::jmax (1, (int) std::floor (heat.getHeight()));

    const bool needsPool = (m > targetCols || n > targetRows);
    const bool useMaxAbsPool = stats.signedData;

    const auto& drawMat = needsPool
                              ? downsampleMatrix (matrix, targetRows, targetCols, useMaxAbsPool)
                              : matrix;
    const int dn = (int) drawMat.size();
    const int dm = dn > 0 ? (int) drawMat[0].size() : 0;
    if (dn <= 0 || dm <= 0)
        return;

    const float cw = heat.getWidth() / (float) juce::jmax (1, dm);
    const float ch = heat.getHeight() / (float) juce::jmax (1, dn);

    for (int r = 0; r < dn; ++r)
    {
        for (int c = 0; c < dm && c < (int) drawMat[(size_t) r].size(); ++c)
        {
            const float v = drawMat[(size_t) r][(size_t) c];
            g.setColour (colourForValue (v, stats));
            g.fillRect (heat.getX() + (float) c * cw,
                        heat.getY() + (float) r * ch,
                        cw + 0.5f,
                        ch + 0.5f);
        }
    }
}

bool is1dWeightVector (const std::vector<std::vector<float>>& matrix)
{
    return matrix.size() == 1 && matrix[0].size() > 1;
}

void drawWeightBarChart (juce::Graphics& g,
                         juce::Rectangle<float> area,
                         const std::vector<float>& weights,
                         const float scale)
{
    const int n = (int) weights.size();
    if (n <= 0 || area.getWidth() < 16.0f || area.getHeight() < 16.0f)
        return;

    float maxAbs = 0.0f;
    for (float w : weights)
        maxAbs = juce::jmax (maxAbs, std::abs (w));
    if (maxAbs < 1.0e-9f)
        maxAbs = 1.0e-9f;

    const float marginL = 46.0f * scale;
    const float marginB = 24.0f * scale;
    const float marginT = 6.0f * scale;
    const float marginR = 10.0f * scale;
    auto plot = area.withTrimmedLeft (marginL)
                    .withTrimmedBottom (marginB)
                    .withTrimmedTop (marginT)
                    .withTrimmedRight (marginR);
    if (plot.getWidth() < 8.0f || plot.getHeight() < 8.0f)
        return;

    const float zeroY = plot.getCentreY();
    const float halfH = plot.getHeight() * 0.5f;

    g.setColour (juce::Colour (0xff3a3e48));
    g.drawRect (plot, 1.0f);

    g.setColour (juce::Colour (0xff686874));
    g.drawHorizontalLine ((int) std::floor (zeroY), plot.getX(), plot.getRight());

    const float slotW = plot.getWidth() / (float) n;
    const float barW = juce::jmax (1.0f, slotW * 0.82f);

    for (int i = 0; i < n; ++i)
    {
        const float w = weights[(size_t) i];
        if (w == 0.0f)
            continue;

        const float x0 = plot.getX() + (float) i * slotW + (slotW - barW) * 0.5f;
        const float barH = juce::jmax (1.0f, (std::abs (w) / maxAbs) * halfH);

        if (w > 0.0f)
        {
            g.setColour (juce::Colour (0xffd73027));
            g.fillRect (x0, zeroY - barH, barW, barH);
        }
        else
        {
            g.setColour (juce::Colour (0xff4575b4));
            g.fillRect (x0, zeroY, barW, barH);
        }
    }

    g.setColour (juce::Colour (0xff8a8a94));
    g.setFont (juce::FontOptions (9.0f * scale));
    const float labelW = marginL - 6.0f * scale;
    g.drawText (juce::String (maxAbs, 3),
                juce::Rectangle<float> (area.getX(), plot.getY() - 2.0f * scale, labelW, 14.0f * scale),
                juce::Justification::centredRight, false);
    g.drawText ("0",
                juce::Rectangle<float> (area.getX(), zeroY - 7.0f * scale, labelW, 14.0f * scale),
                juce::Justification::centredRight, false);
    g.drawText (juce::String (-maxAbs, 3),
                juce::Rectangle<float> (area.getX(), plot.getBottom() - 14.0f * scale, labelW, 14.0f * scale),
                juce::Justification::centredRight, false);

    g.setFont (juce::FontOptions (10.0f * scale));
    g.drawText ("Weight",
                juce::Rectangle<float> (area.getX(), plot.getCentreY() - 24.0f * scale, marginL - 4.0f * scale, 48.0f * scale),
                juce::Justification::centred, false);

    g.setFont (juce::FontOptions (9.0f * scale));
    g.drawText ("Feature index",
                juce::Rectangle<float> (plot.getX(), plot.getBottom() + 2.0f * scale, plot.getWidth(), marginB - 6.0f * scale),
                juce::Justification::centred, false);
    g.drawText ("0", plot.withHeight (14.0f * scale).translated (0.0f, 2.0f * scale),
                juce::Justification::topLeft, false);
    g.drawText (juce::String (n - 1),
                plot.withHeight (14.0f * scale).translated (0.0f, 2.0f * scale),
                juce::Justification::topRight, false);

    g.setColour (juce::Colour (0xff6a6a74));
    g.setFont (juce::FontOptions (10.0f * scale));
    g.drawText (juce::String (n) + " features",
                juce::Rectangle<float> (plot.getRight() - 120.0f * scale, plot.getY() - 14.0f * scale,
                                        120.0f * scale, 14.0f * scale),
                juce::Justification::centredRight,
                true);
}
} // namespace

MlModelInspectorData BuilderMlModelInspectorRenderer::loadFromJson (const juce::File& jsonFile)
{
    MlModelInspectorData d;
    if (! jsonFile.existsAsFile())
    {
        d.error = "Inspector JSON missing.";
        return d;
    }
    const auto parsed = juce::JSON::parse (jsonFile);
    if (! parsed.isObject())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", false);
    d.mode = parsed.getProperty ("mode", "").toString();
    d.title = parsed.getProperty ("title", "Model Inspector").toString();
    d.depthMax = (int) parsed.getProperty ("depth_max", 1);
    d.featureMax = (int) parsed.getProperty ("feature_max", 1);
    d.featureGatEnabled = (bool) parsed.getProperty ("feature_gat_enabled", false);

    if (d.mode.equalsIgnoreCase ("gnn"))
        d.graph = graphFromInspectorJson (parsed);
    else if (auto* matVar = parsed.getProperty ("matrix", juce::var()).getArray())
    {
        for (const auto& rowVar : *matVar)
        {
            std::vector<float> row;
            if (auto* rowArr = rowVar.getArray())
                for (const auto& v : *rowArr)
                    row.push_back ((float) (double) v);
            if (! row.empty())
                d.matrix.push_back (std::move (row));
        }
    }
    return d;
}

bool BuilderMlModelInspectorRenderer::render (const MlModelInspectorData& data,
                                             const int plotW,
                                             const int plotH,
                                             juce::Image& out,
                                             const double pulsePhase01,
                                             const bool animatePulse)
{
    if (! data.valid || plotW < 8 || plotH < 8)
        return false;

    if (data.mode.equalsIgnoreCase ("gnn"))
        return BuilderGraphStructureRenderer::render (
            data.graph, plotW, plotH, out, pulsePhase01, animatePulse,
            "Universal Model Inspector (GNN XAI)");

    if (data.matrix.empty())
        return false;

    out = juce::Image (juce::Image::ARGB, plotW, plotH, true);
    juce::Graphics g (out);
    g.fillAll (juce::Colour (0xff101218));
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (plotW);

    auto bounds = juce::Rectangle<float> (8.0f * scale, 8.0f * scale,
                                          (float) plotW - 16.0f * scale, (float) plotH - 16.0f * scale);
    const float headerH = 28.0f * scale;
    auto titleArea = bounds.removeFromTop (headerH);
    g.setColour (juce::Colour (0xffe8e8ec));
    g.setFont (juce::FontOptions (18.0f * scale, juce::Font::bold));
    g.drawText ("Universal Model Inspector", titleArea.removeFromTop (headerH * 0.55f),
                juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (14.0f * scale));
    g.setColour (juce::Colour (0xffb0b0bc));
    g.drawText (data.title, titleArea, juce::Justification::centredLeft, true);

    auto plotArea = bounds.reduced (2.0f * scale);

    if (is1dWeightVector (data.matrix))
    {
        drawWeightBarChart (g, plotArea, data.matrix[0], scale);
        return true;
    }

    const MatrixStats stats = computeMatrixStats (data.matrix);
    auto heat = plotArea;
    const float legendW = 22.0f * scale;
    auto legendArea = heat.removeFromRight (legendW);
    drawColorLegend (g, legendArea, stats, scale);

    drawMatrixHeatmap (g, heat, data.matrix, stats, scale);

    g.setColour (juce::Colour (0xff3a3e48));
    g.drawRect (heat, 1.0f);
    return true;
}
