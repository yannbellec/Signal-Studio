#include "NbQdaConfusionMatrixPlotComponent.h"
#include "NbQdaGaussianPlotComponent.h"
#include "../Utf8Literal.h"
#include "SignalProcessorColours.h"
#include <cmath>

namespace
{
const juce::Colour kBgComponent  { 0xff1a1a1a };
const juce::Colour kBgFrame      { 0xff262626 };
const juce::Colour kBgPlot       { 0xff1e1e1e };
const juce::Colour kBorderOuter  { 0xff0d0d0d };
const juce::Colour kBorderInner  { 0xff3a3a3a };
const juce::Colour kAxisText     { 0xffb0b0b0 };
const juce::Colour kTitleText    { 0xffe8e8e8 };
const juce::Colour kOffDiagTint  { 0xffc94a4a };

juce::String classLetter (int index)
{
    if (index == 0) return "A";
    if (index == 1) return "B";
    return juce::String (index + 1);
}

void parseConfusionFromVar (const juce::var& cv, NbQdaConfusionMatrixViz& out)
{
    out = {};
    if (! cv.isObject())
        return;
    out.ok = (bool) cv.getProperty ("ok", false);
    out.error = cv.getProperty ("error", juce::var()).toString();
    out.modelKey = cv.getProperty ("model_key", juce::var()).toString();
    out.evaluation = cv.getProperty ("evaluation", juce::var()).toString();
    out.evaluationDescription = cv.getProperty ("evaluation_description", juce::var()).toString();
    out.nEvalEpochs = (int) cv.getProperty ("n_eval_epochs", 0);
    out.accuracy = (double) cv.getProperty ("accuracy", 0.0);
    out.macroF1 = (double) cv.getProperty ("macro_f1", 0.0);

    if (const auto* labels = cv.getProperty ("class_labels", juce::var()).getArray())
        for (const auto& v : *labels)
            out.classLabels.push_back ((int) v);

    if (const auto* mat = cv.getProperty ("matrix_counts", juce::var()).getArray())
        for (const auto& rowVar : *mat)
        {
            std::vector<int> row;
            if (const auto* rowArr = rowVar.getArray())
                for (const auto& cell : *rowArr)
                    row.push_back ((int) cell);
            if (! row.empty())
                out.matrixCounts.push_back (std::move (row));
        }

    if (const auto* matN = cv.getProperty ("matrix_row_normalized", juce::var()).getArray())
        for (const auto& rowVar : *matN)
        {
            std::vector<double> row;
            if (const auto* rowArr = rowVar.getArray())
                for (const auto& cell : *rowArr)
                    row.push_back ((double) cell);
            if (! row.empty())
                out.matrixRowNormalized.push_back (std::move (row));
        }

    if (const auto* pcArr = cv.getProperty ("per_class", juce::var()).getArray())
        for (const auto& pv : *pcArr)
        {
            NbQdaConfusionClassMetrics m;
            m.classId = (int) pv.getProperty ("class_id", 0);
            m.tp = (int) pv.getProperty ("tp", 0);
            m.fp = (int) pv.getProperty ("fp", 0);
            m.fn = (int) pv.getProperty ("fn", 0);
            m.tn = (int) pv.getProperty ("tn", 0);
            m.support = (int) pv.getProperty ("support", 0);
            m.precision = (double) pv.getProperty ("precision", 0.0);
            m.recall = (double) pv.getProperty ("recall", 0.0);
            m.f1 = (double) pv.getProperty ("f1", 0.0);
            m.tpRate = (double) pv.getProperty ("tp_rate", m.recall);
            m.fpRate = (double) pv.getProperty ("fp_rate", 0.0);
            m.fnRate = (double) pv.getProperty ("fn_rate", 0.0);
            out.perClass.push_back (m);
        }
}

juce::Colour cellColour (int row, int col, double norm01)
{
    const float t = juce::jlimit (0.0f, 1.0f, (float) norm01);
    if (row == col)
    {
        const auto base = NbQdaGaussianPlotComponent::colourForClass (row);
        return base.withAlpha (0.18f + 0.72f * t);
    }
    return kOffDiagTint.withAlpha (0.12f + 0.65f * t);
}
} // namespace

//==============================================================================
NbQdaConfusionMatrixPlotComponent::NbQdaConfusionMatrixPlotComponent()
{
    setOpaque (true);
    emptyLabel_.setText (SignalStudioUtf8::str (u8"Train or Classify to display sklearn confusion matrix."),
                         juce::dontSendNotification);
    emptyLabel_.setJustificationType (juce::Justification::centred);
    emptyLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
    emptyLabel_.setOpaque (true);
    emptyLabel_.setColour (juce::Label::backgroundColourId, kBgPlot);
    addAndMakeVisible (emptyLabel_);
}

void NbQdaConfusionMatrixPlotComponent::setConfusionData (const NbQdaConfusionMatrixViz& data)
{
    data_ = data;
    emptyLabel_.setVisible (! data_.ok || data_.matrixCounts.empty());
    repaint();
}

bool NbQdaConfusionMatrixPlotComponent::setFromJson (const juce::String& json)
{
    if (json.isEmpty())
    {
        clear();
        return false;
    }
    NbQdaConfusionMatrixViz parsed;
    parseConfusionFromVar (juce::JSON::parse (json), parsed);
    if (! parsed.ok)
    {
        clear();
        return false;
    }
    setConfusionData (parsed);
    return true;
}

void NbQdaConfusionMatrixPlotComponent::clear()
{
    data_ = {};
    emptyLabel_.setVisible (true);
    repaint();
}

void NbQdaConfusionMatrixPlotComponent::resized()
{
    emptyLabel_.setBounds (getLocalBounds().reduced (8));
}

void NbQdaConfusionMatrixPlotComponent::paint (juce::Graphics& g)
{
    g.fillAll (kBgComponent);

    if (! data_.ok || data_.matrixCounts.empty())
        return;

    const int n = (int) data_.matrixCounts.size();
    if (n == 0)
        return;

    auto full = getLocalBounds().toFloat().reduced (4.0f);
    auto chartFrame = full.reduced (4.0f);

    g.setColour (kBorderOuter);
    g.drawRect (chartFrame, 1.0f);
    g.setColour (kBgFrame);
    g.fillRect (chartFrame.reduced (1.0f));

    auto plot = chartFrame.reduced (1.0f);
    g.setColour (kTitleText);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("CONFUSION MATRIX (VALIDATION)",
                plot.removeFromTop (14.0f).toNearestInt(),
                juce::Justification::centred, true);

    g.setFont (juce::FontOptions (11.0f));
    g.setColour (kAxisText);
    juce::String sub = data_.evaluationDescription;
    if (data_.modelKey.isNotEmpty())
        sub << "  " << SignalStudioUtf8::str (u8"\u00b7") << "  " << data_.modelKey.toUpperCase();
    g.drawText (sub, plot.removeFromTop (13.0f).toNearestInt(), juce::Justification::centred, true);

    auto body = plot.reduced (6.0f, 4.0f);
    auto metricsPanel = body.removeFromRight (juce::jmax (148.0f, body.getWidth() * 0.34f));
    body.removeFromRight (6.0f);

    const float labelColW = 36.0f;
    const float labelRowH = 18.0f;
    auto heatArea = body;
    heatArea.removeFromLeft (labelColW);
    heatArea.removeFromBottom (labelRowH);

    const float cellW = heatArea.getWidth() / (float) n;
    const float cellH = heatArea.getHeight() / (float) n;

    g.setColour (kBgPlot);
    g.fillRect (heatArea);

    int maxCount = 1;
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            if (i < (int) data_.matrixCounts.size() && j < (int) data_.matrixCounts[(size_t) i].size())
                maxCount = juce::jmax (maxCount, data_.matrixCounts[(size_t) i][(size_t) j]);

    for (int i = 0; i < n; ++i)
    {
        const float rowY = heatArea.getY() + (float) i * cellH;
        g.setColour (NbQdaGaussianPlotComponent::colourForClass (i));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText ("T " + classLetter (i),
                    (int) (heatArea.getX() - labelColW), (int) rowY,
                    (int) labelColW - 2, (int) cellH,
                    juce::Justification::centredRight, true);

        for (int j = 0; j < n; ++j)
        {
            const float colX = heatArea.getX() + (float) j * cellW;
            const int count = (j < (int) data_.matrixCounts[(size_t) i].size())
                                  ? data_.matrixCounts[(size_t) i][(size_t) j]
                                  : 0;
            double norm = 0.0;
            if (i < (int) data_.matrixRowNormalized.size()
                && j < (int) data_.matrixRowNormalized[(size_t) i].size())
                norm = data_.matrixRowNormalized[(size_t) i][(size_t) j];
            else if (maxCount > 0)
                norm = (double) count / (double) maxCount;

            juce::Rectangle<float> cell (colX, rowY, cellW, cellH);
            g.setColour (cellColour (i, j, norm));
            g.fillRect (cell.reduced (1.0f));
            g.setColour (kBorderInner.withAlpha (0.7f));
            g.drawRect (cell, 0.5f);

            g.setColour (count > 0 ? kTitleText : kAxisText.withAlpha (0.5f));
            g.setFont (juce::FontOptions (12.0f, i == j ? juce::Font::bold : juce::Font::plain));
            juce::String txt = juce::String (count);
            if (norm > 0.0 && (i != j || count > 0))
                txt << "\n" << juce::String (norm * 100.0, 0) << "%";
            g.drawText (txt, cell.reduced (2.0f).toNearestInt(), juce::Justification::centred, false);
        }
    }

    g.setColour (kAxisText);
    g.setFont (juce::FontOptions (11.0f));
    for (int j = 0; j < n; ++j)
    {
        const float colX = heatArea.getX() + (float) j * cellW;
        g.drawText ("P " + classLetter (j),
                    (int) colX, (int) heatArea.getBottom() + 2,
                    (int) cellW, (int) labelRowH - 2,
                    juce::Justification::centred, true);
    }

    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("True", (int) (chartFrame.getX() + 4), (int) heatArea.getY() - 2,
                (int) labelColW, 12, juce::Justification::centredLeft, true);
    g.drawText ("Predicted",
                (int) heatArea.getX(), (int) chartFrame.getBottom() - 14,
                (int) heatArea.getWidth(), 12, juce::Justification::centred, true);

    g.setColour (juce::Colour (0xcc141414));
    g.fillRoundedRectangle (metricsPanel, 4.0f);
    g.setColour (juce::Colour (0xff5a5a5a));
    g.drawRoundedRectangle (metricsPanel, 4.0f, 1.0f);

    auto mp = metricsPanel.reduced (8.0f);
    g.setColour (kTitleText);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.drawText ("Accuracy: " + juce::String (data_.accuracy * 100.0, 1) + "%",
                mp.removeFromTop (14.0f).toNearestInt(), juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (11.0f));
    g.setColour (kAxisText);
    g.drawText ("Macro-F1: " + juce::String (data_.macroF1, 2) + "  |  n=" + juce::String (data_.nEvalEpochs),
                mp.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
    mp.removeFromTop (6.0f);

    for (size_t k = 0; k < data_.perClass.size(); ++k)
    {
        const auto& m = data_.perClass[k];
        auto block = mp.removeFromTop (juce::jmin (mp.getHeight(), 58.0f));
        g.setColour (NbQdaGaussianPlotComponent::colourForClass ((int) k));
        g.fillRect (block.getX(), block.getY() + 2.0f, 8.0f, 8.0f);
        g.setColour (kTitleText);
        g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText ("Class " + classLetter ((int) k),
                    block.withTrimmedLeft (12.0f).removeFromTop (12.0f).toNearestInt(),
                    juce::Justification::centredLeft, true);
        g.setFont (juce::FontOptions (11.0f));
        g.setColour (kAxisText);
        const juce::String metrics =
            "TP " + juce::String (m.tp) + "  FP " + juce::String (m.fp) + "  FN " + juce::String (m.fn) + "\n"
            + "TP% " + juce::String (m.tpRate * 100.0, 0) + "  FP% " + juce::String (m.fpRate * 100.0, 0)
            + "  FN% " + juce::String (m.fnRate * 100.0, 0) + "\n"
            + "Prec " + juce::String (m.precision, 2) + "  Rec " + juce::String (m.recall, 2)
            + "  F1 " + juce::String (m.f1, 2);
        g.drawText (metrics, block.withTrimmedLeft (12.0f).withTrimmedTop (12.0f).toNearestInt(),
                    juce::Justification::topLeft, false);
        mp.removeFromTop (4.0f);
    }
}
