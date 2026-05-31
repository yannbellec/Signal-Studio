#include "BuilderDlEvalRenderer.h"
#include "BuilderConfusionMatrixMonitorData.h"
#include "BuilderConfusionMatrixRenderer.h"
#include "BuilderMonitorPlotRender.h"

bool BuilderDlEvalRenderer::renderEvalPanel (const juce::File& evalJson,
                                            const int widthPx,
                                            const int heightPx,
                                            juce::Image& outImage)
{
    return renderEvalPanel (evalJson, widthPx, heightPx, outImage, RenderOptions{});
}

bool BuilderDlEvalRenderer::renderEvalPanel (const juce::File& evalJson,
                                            const int widthPx,
                                            const int heightPx,
                                            juce::Image& outImage,
                                            const RenderOptions& opts)
{
    if (! evalJson.existsAsFile() || widthPx < 16 || heightPx < 16)
        return false;

    const auto parsed = juce::JSON::parse (evalJson);
    if (! parsed.isObject())
        return false;

    const float acc = (float) (double) parsed.getProperty ("accuracy", 0.0);
    const float kappa = (float) (double) parsed.getProperty ("kappa", 0.0);
    const float macroF1 = (float) (double) parsed.getProperty ("macro_f1", 0.0);

    BuilderConfusionMatrixMonitorData cmData;
    const auto cmVar = parsed.getProperty ("confusion_matrix", juce::var());
    if (cmVar.isArray() && cmVar.size() > 0)
    {
        cmData.valid = true;
        cmData.accuracy = (double) acc;
        cmData.normalize = opts.showPercent;
        const auto normVar = parsed.getProperty ("confusion_matrix_normalized", juce::var());
        for (int r = 0; r < cmVar.size(); ++r)
        {
            const auto row = cmVar[r];
            if (! row.isArray())
                continue;
            std::vector<int> counts;
            std::vector<double> rowNorm;
            int rowSum = 0;
            for (int c = 0; c < row.size(); ++c)
            {
                const int v = (int) row[c];
                counts.push_back (v);
                rowSum += v;
            }
            if (normVar.isArray() && r < normVar.size() && normVar[r].isArray())
            {
                for (int c = 0; c < normVar[r].size(); ++c)
                    rowNorm.push_back ((double) normVar[r][c]);
            }
            else
            {
                for (int c = 0; c < row.size(); ++c)
                    rowNorm.push_back (rowSum > 0 ? (double) counts[(size_t) c] / (double) rowSum : 0.0);
            }
            cmData.matrixCounts.push_back (std::move (counts));
            cmData.matrixRowNormalized.push_back (std::move (rowNorm));
            cmData.classLabels.push_back (r);
        }
    }

    if (cmData.valid)
    {
        BuilderConfusionMatrixRenderer::RenderOptions cmOpts;
        cmOpts.showPercentInCells = opts.showPercent;
        cmOpts.overlayAccuracy = opts.showAccuracy;
        cmOpts.overlayF1 = opts.showF1;
        cmOpts.overlayKappa = opts.showKappa;
        cmOpts.accuracyValue = acc;
        cmOpts.f1Value = macroF1;
        cmOpts.kappaValue = kappa;
        return BuilderConfusionMatrixRenderer::renderConfusionHeatmap (cmData, cmOpts, widthPx, heightPx, outImage);
    }

    outImage = juce::Image (juce::Image::ARGB, widthPx, heightPx, true);
    juce::Graphics g (outImage);
    g.fillAll (juce::Colour (0xff141418));
    const float scale = BuilderMonitorPlotRender::layoutScaleForWidth (widthPx);
    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (17.0f * scale, juce::Font::bold));
    int y = (int) (12.0f * scale);
    if (opts.showAccuracy)
    {
        g.drawText ("Accuracy: " + juce::String (acc * 100.0f, 1) + "%",
                    (int) (10.0f * scale), y, widthPx - 20, (int) (18.0f * scale),
                    juce::Justification::centredLeft);
        y += (int) (20.0f * scale);
    }
    if (opts.showF1)
    {
        g.setFont (juce::FontOptions (14.0f * scale));
        g.drawText ("F1: " + juce::String (macroF1 * 100.0f, 1) + "%",
                    (int) (10.0f * scale), y, widthPx - 20, (int) (16.0f * scale),
                    juce::Justification::centredLeft);
        y += (int) (18.0f * scale);
    }
    if (opts.showKappa)
    {
        g.drawText ("Kappa: " + juce::String (kappa, 3),
                    (int) (10.0f * scale), y, widthPx - 20, (int) (16.0f * scale),
                    juce::Justification::centredLeft);
    }
    return true;
}
