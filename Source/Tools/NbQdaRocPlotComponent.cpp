#include "NbQdaRocPlotComponent.h"
#include "NbQdaGaussianPlotComponent.h"
#include "../Utf8Literal.h"
#include "SignalProcessorColours.h"
#include <cmath>

namespace
{
constexpr float kMarginLeft   = 54.0f;
constexpr float kMarginRight  = 10.0f;
constexpr float kMarginTop    = 18.0f;
constexpr float kMarginBottom = 36.0f;

const juce::Colour kBgComponent  { 0xff1a1a1a };
const juce::Colour kBgFrame      { 0xff262626 };
const juce::Colour kBgPlot       { 0xff1e1e1e };
const juce::Colour kBorderOuter  { 0xff0d0d0d };
const juce::Colour kBorderInner  { 0xff3a3a3a };
const juce::Colour kGridMajor    { 0xff404040 };
const juce::Colour kGridMinor    { 0xff2c2c2c };
const juce::Colour kAxisText     { 0xffb0b0b0 };
const juce::Colour kTitleText    { 0xffe8e8e8 };
const juce::Colour kChanceLine   { 0xff666666 };

double niceStep01 (double range, int targetTicks)
{
    return juce::jmax (0.05, range / (double) juce::jmax (2, targetTicks));
}

juce::String format01 (double v)
{
    return juce::String (v, 2);
}

juce::String classLetter (int index)
{
    if (index == 0) return "A";
    if (index == 1) return "B";
    return juce::String (index + 1);
}

struct AxisScale01
{
    double step = 0.2;
};

void drawGrid01 (juce::Graphics& g, juce::Rectangle<float> plotInner, const AxisScale01& scale,
                 const std::function<float (double)>& vToPx,
                 bool vertical)
{
    const int minorDiv = 4;
    const double minor = scale.step / (double) minorDiv;
    for (double v = 0.0; v <= 1.0 + 1e-6; v += minor)
    {
        const float p = vToPx (v);
        const bool major = std::abs (std::fmod (v + 1e-9, scale.step)) < minor * 0.5;
        g.setColour (major ? kGridMajor : kGridMinor);
        if (vertical)
            g.drawVerticalLine ((int) std::round (p), plotInner.getY(), plotInner.getBottom());
        else
            g.drawHorizontalLine ((int) std::round (p), plotInner.getX(), plotInner.getRight());
    }
}

void parseRocFromVar (const juce::var& rv, NbQdaRocCurveViz& out)
{
    out = {};
    if (! rv.isObject())
        return;
    out.ok = (bool) rv.getProperty ("ok", false);
    out.error = rv.getProperty ("error", juce::var()).toString();
    out.modelKey = rv.getProperty ("model_key", juce::var()).toString();
    out.evaluation = rv.getProperty ("evaluation", juce::var()).toString();
    out.evaluationDescription = rv.getProperty ("evaluation_description", juce::var()).toString();
    out.nEvalEpochs = (int) rv.getProperty ("n_eval_epochs", 0);

    const auto macroVar = rv.getProperty ("macro_auc_ovr", juce::var());
    if (! macroVar.isVoid() && ! macroVar.isString())
    {
        out.macroAucOvr = (double) macroVar;
        out.hasMacroAuc = std::isfinite (out.macroAucOvr);
    }
    const auto wVar = rv.getProperty ("weighted_auc_ovr", juce::var());
    if (! wVar.isVoid() && ! wVar.isString())
    {
        out.weightedAucOvr = (double) wVar;
        out.hasWeightedAuc = std::isfinite (out.weightedAucOvr);
    }

    if (const auto* labels = rv.getProperty ("class_labels", juce::var()).getArray())
        for (const auto& v : *labels)
            out.classLabels.push_back ((int) v);

    if (const auto* curves = rv.getProperty ("curves_ovr", juce::var()).getArray())
        for (const auto& cv : *curves)
        {
            NbQdaRocCurveOvr curve;
            curve.classId = (int) cv.getProperty ("class_id", 0);
            const auto aucVar = cv.getProperty ("auc", juce::var());
            if (! aucVar.isVoid() && ! aucVar.isString())
            {
                curve.auc = (double) aucVar;
                curve.hasAuc = std::isfinite (curve.auc);
            }
            curve.aucNote = cv.getProperty ("auc_note", juce::var()).toString();
            if (const auto* pts = cv.getProperty ("curve", juce::var()).getArray())
                for (const auto& pt : *pts)
                    if (pt.isObject())
                        curve.curve.emplace_back ((double) pt.getProperty ("fpr", 0.0),
                                                  (double) pt.getProperty ("tpr", 0.0));
            out.curvesOvr.push_back (std::move (curve));
        }
}
} // namespace

//==============================================================================
NbQdaRocPlotComponent::NbQdaRocPlotComponent()
{
    setOpaque (true);
    emptyLabel_.setText (SignalStudioUtf8::str (u8"Train or Classify to display sklearn ROC curves (OvR) and AUC."),
                         juce::dontSendNotification);
    emptyLabel_.setJustificationType (juce::Justification::centred);
    emptyLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
    emptyLabel_.setOpaque (true);
    emptyLabel_.setColour (juce::Label::backgroundColourId, kBgPlot);
    addAndMakeVisible (emptyLabel_);
}

void NbQdaRocPlotComponent::setRocData (const NbQdaRocCurveViz& data)
{
    data_ = data;
    bool hasCurve = false;
    for (const auto& c : data_.curvesOvr)
        if (c.curve.size() >= 2) { hasCurve = true; break; }
    emptyLabel_.setVisible (! data_.ok || ! hasCurve);
    repaint();
}

bool NbQdaRocPlotComponent::setFromJson (const juce::String& json)
{
    if (json.isEmpty()) { clear(); return false; }
    NbQdaRocCurveViz parsed;
    parseRocFromVar (juce::JSON::parse (json), parsed);
    if (! parsed.ok) { clear(); return false; }
    setRocData (parsed);
    return true;
}

void NbQdaRocPlotComponent::clear()
{
    data_ = {};
    emptyLabel_.setVisible (true);
    repaint();
}

void NbQdaRocPlotComponent::resized()
{
    emptyLabel_.setBounds (getLocalBounds().reduced (8));
}

void NbQdaRocPlotComponent::paint (juce::Graphics& g)
{
    g.fillAll (kBgComponent);

    bool hasCurve = false;
    for (const auto& c : data_.curvesOvr)
        if (c.curve.size() >= 2) { hasCurve = true; break; }
    if (! data_.ok || ! hasCurve)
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
    g.drawText ("ROC CURVES + AUC (OvR)",
                plot.removeFromTop (14.0f).toNearestInt(),
                juce::Justification::centred, true);

    g.setFont (juce::FontOptions (11.0f));
    g.setColour (kAxisText);
    juce::String sub = data_.evaluationDescription;
    if (data_.modelKey.isNotEmpty())
        sub << "  " << SignalStudioUtf8::str (u8"\u00b7") << "  " << data_.modelKey.toUpperCase();
    g.drawText (sub, plot.removeFromTop (13.0f).toNearestInt(), juce::Justification::centred, true);

    auto plotInner = plot;
    plotInner.removeFromLeft (kMarginLeft);
    plotInner.removeFromRight (kMarginRight);
    plotInner.removeFromTop (kMarginTop);
    plotInner.removeFromBottom (kMarginBottom);

    g.setColour (kBgPlot);
    g.fillRect (plotInner);

    const double minV = 0.0, maxV = 1.0;
    AxisScale01 scale;
    scale.step = 0.2;

    const auto xToPx = [&] (double x) -> float {
        return plotInner.getX() + (float) ((x - minV) / (maxV - minV)) * plotInner.getWidth();
    };
    const auto yToPx = [&] (double y) -> float {
        return plotInner.getBottom() - (float) ((y - minV) / (maxV - minV)) * plotInner.getHeight();
    };

    drawGrid01 (g, plotInner, scale, xToPx, true);
    drawGrid01 (g, plotInner, scale, yToPx, false);

    g.setColour (kBorderInner);
    g.drawRect (plotInner, 1.0f);

    g.setColour (kChanceLine);
    juce::Path chance;
    chance.startNewSubPath (xToPx (0.0), yToPx (0.0));
    chance.lineTo (xToPx (1.0), yToPx (1.0));
    const float dash[] = { 5.0f, 4.0f };
    juce::Path dashed;
    juce::PathStrokeType (1.2f).createDashedStroke (dashed, chance, dash, 2);
    g.strokePath (dashed, juce::PathStrokeType (1.2f));

    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (plotInner.toNearestInt());

        for (size_t k = 0; k < data_.curvesOvr.size(); ++k)
        {
            const auto& c = data_.curvesOvr[k];
            if (c.curve.size() < 2)
                continue;
            int colourIdx = (int) k;
            for (size_t j = 0; j < data_.classLabels.size(); ++j)
                if (data_.classLabels[j] == c.classId) { colourIdx = (int) j; break; }

            juce::Path path;
            path.startNewSubPath (xToPx (c.curve[0].x), yToPx (c.curve[0].y));
            for (size_t i = 1; i < c.curve.size(); ++i)
                path.lineTo (xToPx (c.curve[i].x), yToPx (c.curve[i].y));

            g.setColour (NbQdaGaussianPlotComponent::colourForClass (colourIdx).withAlpha (0.92f));
            g.strokePath (path, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                                        juce::PathStrokeType::rounded));
        }
    }

    g.setFont (juce::FontOptions (12.0f));
    g.setColour (kAxisText);
    for (double v = 0.0; v <= 1.01; v += scale.step)
    {
        const float x = xToPx (v);
        g.drawText (format01 (v), (int) (x - 24), (int) (plotInner.getBottom() + 5), 48, 14,
                    juce::Justification::centred, true);
        const float y = yToPx (v);
        g.drawText (format01 (v), (int) (plot.getX() + 2), (int) (y - 7),
                    (int) (kMarginLeft - 12), 14, juce::Justification::centredRight, true);
    }

    g.drawText ("False Positive Rate (FPR)",
                juce::Rectangle<int> ((int) plotInner.getX(), (int) plot.getBottom() - 16,
                                      (int) plotInner.getWidth(), 14),
                juce::Justification::centred, true);

    const float rotX = plot.getX() + kMarginLeft * 0.42f;
    const float rotY = plotInner.getCentreY();
    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, rotX, rotY));
    g.drawText ("True Positive Rate (TPR)",
                (int) (rotX - 70.0f), (int) (rotY - 8.0f), 140, 16,
                juce::Justification::centred, true);
    g.restoreState();

    auto legend = plotInner.removeFromRight (168.0f).removeFromTop (28.0f + 16.0f * (float) data_.curvesOvr.size())
                       .reduced (6.0f, 8.0f);
    g.setColour (juce::Colour (0xcc141414));
    g.fillRoundedRectangle (legend, 4.0f);
    g.setColour (juce::Colour (0xff5a5a5a));
    g.drawRoundedRectangle (legend, 4.0f, 1.0f);

    auto leg = legend.reduced (8.0f);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (kTitleText);
    if (data_.hasMacroAuc)
        g.drawText ("Macro AUC (OvR): " + juce::String (data_.macroAucOvr, 3),
                    leg.removeFromTop (13.0f).toNearestInt(), juce::Justification::centredLeft, true);
    if (data_.hasWeightedAuc)
        g.drawText ("Weighted AUC: " + juce::String (data_.weightedAucOvr, 3),
                    leg.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
    leg.removeFromTop (4.0f);

    for (size_t k = 0; k < data_.curvesOvr.size(); ++k)
    {
        const auto& c = data_.curvesOvr[k];
        auto row = leg.removeFromTop (14.0f);
        int colourIdx = (int) k;
        for (size_t j = 0; j < data_.classLabels.size(); ++j)
            if (data_.classLabels[j] == c.classId) { colourIdx = (int) j; break; }
        g.setColour (NbQdaGaussianPlotComponent::colourForClass (colourIdx));
        g.drawLine (row.getX(), row.getCentreY(), row.getX() + 16.0f, row.getCentreY(), 2.0f);
        g.setColour (kTitleText);
        g.setFont (juce::FontOptions (11.0f));
        juce::String line = "Class " + classLetter (colourIdx);
        if (c.hasAuc)
            line << "  AUC=" << juce::String (c.auc, 3);
        else
            line << "  n/a";
        g.drawText (line, row.withTrimmedLeft (20.0f).toNearestInt(), juce::Justification::centredLeft, true);
    }
}
