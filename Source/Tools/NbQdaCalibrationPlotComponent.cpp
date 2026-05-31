#include "NbQdaCalibrationPlotComponent.h"
#include "NbQdaGaussianPlotComponent.h"
#include "../Utf8Literal.h"
#include "SignalProcessorColours.h"
#include <cmath>

namespace
{
constexpr float kMarginLeft   = 54.0f;
constexpr float kMarginRight  = 168.0f;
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
const juce::Colour kPerfectLine  { 0xff888888 };
const juce::Colour kCalibratedLine { 0xff5ec9ff };

juce::String classLetter (int index)
{
    if (index == 0) return "A";
    if (index == 1) return "B";
    return juce::String (index + 1);
}

void parseCalibrationFromVar (const juce::var& cv, NbQdaCalibrationViz& out)
{
    out = {};
    if (! cv.isObject())
        return;
    out.ok = (bool) cv.getProperty ("ok", false);
    out.error = cv.getProperty ("error", juce::var()).toString();
    out.modelKey = cv.getProperty ("model_key", juce::var()).toString();
    out.evaluationDescription = cv.getProperty ("evaluation_description", juce::var()).toString();
    out.nBins = (int) cv.getProperty ("n_bins", 10);
    out.nEvalEpochs = (int) cv.getProperty ("n_eval_epochs", 0);
    out.note = cv.getProperty ("note", juce::var()).toString();
    out.calibratedError = cv.getProperty ("calibrated_error", juce::var()).toString();
    out.recommendCalibratedClassifierCv =
        (bool) cv.getProperty ("recommend_calibrated_classifier_cv", false);

    auto setOpt = [] (const juce::var& v, double& d, bool& has) {
        if (! v.isVoid() && ! v.isString()) { d = (double) v; has = true; }
    };
    setOpt (cv.getProperty ("mean_ece_uncalibrated", juce::var()), out.meanEceUncalibrated,
            out.hasMeanEceUncalibrated);
    setOpt (cv.getProperty ("mean_ece_calibrated", juce::var()), out.meanEceCalibrated, out.hasMeanEceCalibrated);
    setOpt (cv.getProperty ("mean_brier_uncalibrated", juce::var()), out.meanBrierUncalibrated,
            out.hasMeanBrierUncalibrated);
    setOpt (cv.getProperty ("mean_brier_calibrated", juce::var()), out.meanBrierCalibrated,
            out.hasMeanBrierCalibrated);

    if (const auto* curves = cv.getProperty ("curves_ovr", juce::var()).getArray())
        for (const auto& row : *curves)
        {
            NbQdaCalibrationClassCurve c;
            c.classId = (int) row.getProperty ("class_id", 0);
            c.classIndex = (int) row.getProperty ("class_index", c.classId);
            if (const auto unc = row.getProperty ("uncalibrated", juce::var()); unc.isObject())
            {
                if (const auto* pts = unc.getProperty ("points", juce::var()).getArray())
                    for (const auto& pv : *pts)
                    {
                        NbQdaCalibrationBinPoint p;
                        p.meanPredicted = (double) pv.getProperty ("mean_predicted", 0.0);
                        p.fractionPositive = (double) pv.getProperty ("fraction_positive", 0.0);
                        c.uncalibratedPoints.push_back (p);
                    }
                const auto b = unc.getProperty ("brier_score", juce::var());
                if (! b.isVoid() && ! b.isString())
                {
                    c.brierUncalibrated = (double) b;
                    c.hasUncalibratedMetrics = true;
                }
                const auto e = unc.getProperty ("ece", juce::var());
                if (! e.isVoid() && ! e.isString())
                {
                    c.eceUncalibrated = (double) e;
                    c.hasUncalibratedMetrics = true;
                }
            }
            if (const auto cal = row.getProperty ("calibrated", juce::var()); cal.isObject())
            {
                if (const auto* pts = cal.getProperty ("points", juce::var()).getArray())
                    for (const auto& pv : *pts)
                    {
                        NbQdaCalibrationBinPoint p;
                        p.meanPredicted = (double) pv.getProperty ("mean_predicted", 0.0);
                        p.fractionPositive = (double) pv.getProperty ("fraction_positive", 0.0);
                        c.calibratedPoints.push_back (p);
                    }
                c.hasCalibratedCurve = ! c.calibratedPoints.empty();
                const auto b = cal.getProperty ("brier_score", juce::var());
                if (! b.isVoid() && ! b.isString())
                {
                    c.brierCalibrated = (double) b;
                    c.hasCalibratedMetrics = true;
                }
            }
            out.curvesOvr.push_back (std::move (c));
        }
}

void strokeReliabilityCurve (juce::Graphics& g,
                             const std::vector<NbQdaCalibrationBinPoint>& pts,
                             juce::Colour col,
                             float strokeW,
                             bool dashed,
                             const std::function<float (double)>& xToPx,
                             const std::function<float (double)>& yToPx)
{
    if (pts.size() < 2)
        return;
    juce::Path path;
    path.startNewSubPath (xToPx (pts[0].meanPredicted), yToPx (pts[0].fractionPositive));
    for (size_t i = 1; i < pts.size(); ++i)
        path.lineTo (xToPx (pts[i].meanPredicted), yToPx (pts[i].fractionPositive));
    g.setColour (col);
    if (dashed)
    {
        const float dash[] = { 5.0f, 4.0f };
        juce::Path dashedPath;
        juce::PathStrokeType (strokeW).createDashedStroke (dashedPath, path, dash, 2);
        g.strokePath (dashedPath, juce::PathStrokeType (strokeW));
    }
    else
    {
        g.strokePath (path, juce::PathStrokeType (strokeW, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }
    for (const auto& p : pts)
    {
        const float px = xToPx (p.meanPredicted);
        const float py = yToPx (p.fractionPositive);
        g.fillEllipse (px - 3.0f, py - 3.0f, 6.0f, 6.0f);
    }
}
} // namespace

//==============================================================================
NbQdaCalibrationPlotComponent::NbQdaCalibrationPlotComponent()
{
    setOpaque (true);
    emptyLabel_.setText (SignalStudioUtf8::str (u8"Train or Classify to display reliability / calibration diagram."),
                         juce::dontSendNotification);
    emptyLabel_.setJustificationType (juce::Justification::centred);
    emptyLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
    emptyLabel_.setOpaque (true);
    emptyLabel_.setColour (juce::Label::backgroundColourId, kBgPlot);
    addAndMakeVisible (emptyLabel_);
}

void NbQdaCalibrationPlotComponent::setCalibrationData (const NbQdaCalibrationViz& data)
{
    data_ = data;
    bool hasPts = false;
    for (const auto& c : data_.curvesOvr)
        if (c.uncalibratedPoints.size() >= 2) { hasPts = true; break; }
    emptyLabel_.setVisible (! data_.ok || ! hasPts);
    repaint();
}

bool NbQdaCalibrationPlotComponent::setFromJson (const juce::String& json)
{
    if (json.isEmpty()) { clear(); return false; }
    NbQdaCalibrationViz parsed;
    parseCalibrationFromVar (juce::JSON::parse (json), parsed);
    if (! parsed.ok) { clear(); return false; }
    setCalibrationData (parsed);
    return true;
}

void NbQdaCalibrationPlotComponent::clear()
{
    data_ = {};
    emptyLabel_.setVisible (true);
    repaint();
}

void NbQdaCalibrationPlotComponent::resized()
{
    emptyLabel_.setBounds (getLocalBounds().reduced (8));
}

void NbQdaCalibrationPlotComponent::paint (juce::Graphics& g)
{
    g.fillAll (kBgComponent);

    bool hasPts = false;
    for (const auto& c : data_.curvesOvr)
        if (c.uncalibratedPoints.size() >= 2) { hasPts = true; break; }
    if (! data_.ok || ! hasPts)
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
    g.drawText ("MODEL CALIBRATION (RELIABILITY)",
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
    const auto xToPx = [&] (double x) -> float {
        return plotInner.getX() + (float) ((x - minV) / (maxV - minV)) * plotInner.getWidth();
    };
    const auto yToPx = [&] (double y) -> float {
        return plotInner.getBottom() - (float) ((y - minV) / (maxV - minV)) * plotInner.getHeight();
    };

    for (int i = 0; i <= 4; ++i)
    {
        const double v = i * 0.25;
        g.setColour (i % 4 == 0 ? kGridMajor : kGridMinor);
        const float x = xToPx (v);
        const float y = yToPx (v);
        g.drawVerticalLine ((int) std::round (x), plotInner.getY(), plotInner.getBottom());
        g.drawHorizontalLine ((int) std::round (y), plotInner.getX(), plotInner.getRight());
    }

    g.setColour (kBorderInner);
    g.drawRect (plotInner, 1.0f);

    g.setColour (kPerfectLine);
    juce::Path perfect;
    perfect.startNewSubPath (xToPx (0.0), yToPx (0.0));
    perfect.lineTo (xToPx (1.0), yToPx (1.0));
    const float dash[] = { 4.0f, 4.0f };
    juce::Path dashedPerfect;
    juce::PathStrokeType (1.2f).createDashedStroke (dashedPerfect, perfect, dash, 2);
    g.strokePath (dashedPerfect, juce::PathStrokeType (1.2f));

    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (plotInner.toNearestInt());

        for (size_t k = 0; k < data_.curvesOvr.size(); ++k)
        {
            const auto& curve = data_.curvesOvr[k];
            int colourIdx = (int) k;
            strokeReliabilityCurve (g, curve.uncalibratedPoints,
                                    NbQdaGaussianPlotComponent::colourForClass (colourIdx).withAlpha (0.92f),
                                    2.2f, false, xToPx, yToPx);
            if (curve.hasCalibratedCurve)
                strokeReliabilityCurve (g, curve.calibratedPoints, kCalibratedLine.withAlpha (0.9f),
                                        1.8f, true, xToPx, yToPx);
        }
    }

    g.setFont (juce::FontOptions (12.0f));
    g.setColour (kAxisText);
    for (int i = 0; i <= 4; ++i)
    {
        const double v = i * 0.25;
        g.drawText (juce::String (v, 2),
                    (int) (xToPx (v) - 20), (int) (plotInner.getBottom() + 5), 40, 14,
                    juce::Justification::centred, true);
        g.drawText (juce::String (v, 2),
                    (int) (plot.getX() + 2), (int) (yToPx (v) - 7),
                    (int) (kMarginLeft - 10), 14, juce::Justification::centredRight, true);
    }
    g.drawText ("Mean predicted probability",
                juce::Rectangle<int> ((int) plotInner.getX(), (int) plot.getBottom() - 16,
                                      (int) plotInner.getWidth(), 14),
                juce::Justification::centred, true);

    const float rotX = plot.getX() + kMarginLeft * 0.42f;
    const float rotY = plotInner.getCentreY();
    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, rotX, rotY));
    g.drawText ("Fraction of positives (observed)",
                (int) (rotX - 70.0f), (int) (rotY - 8.0f), 140, 16,
                juce::Justification::centred, true);
    g.restoreState();

    auto legend = plotInner.removeFromRight (kMarginRight - 10.0f)
                       .removeFromTop (juce::jmin (plotInner.getHeight(), 130.0f));
    g.setColour (juce::Colour (0xcc141414));
    g.fillRoundedRectangle (legend, 4.0f);
    g.setColour (juce::Colour (0xff5a5a5a));
    g.drawRoundedRectangle (legend, 4.0f, 1.0f);

    auto leg = legend.reduced (8.0f);
    g.setColour (kTitleText);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    if (data_.recommendCalibratedClassifierCv)
        g.drawText ("Consider CalibratedClassifierCV",
                    leg.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (11.0f));
    g.setColour (kAxisText);
    if (data_.hasMeanEceUncalibrated)
        g.drawText ("ECE (uncal): " + juce::String (data_.meanEceUncalibrated, 3),
                    leg.removeFromTop (11.0f).toNearestInt(), juce::Justification::centredLeft, true);
    if (data_.hasMeanEceCalibrated)
        g.drawText ("ECE (cal): " + juce::String (data_.meanEceCalibrated, 3),
                    leg.removeFromTop (11.0f).toNearestInt(), juce::Justification::centredLeft, true);
    leg.removeFromTop (4.0f);

    for (size_t k = 0; k < data_.curvesOvr.size(); ++k)
    {
        const auto& c = data_.curvesOvr[k];
        auto row = leg.removeFromTop (12.0f);
        g.setColour (NbQdaGaussianPlotComponent::colourForClass ((int) k));
        g.drawLine (row.getX(), row.getCentreY(), row.getX() + 16.0f, row.getCentreY(), 2.0f);
        g.setColour (kTitleText);
        juce::String t = "Class " + classLetter ((int) k);
        if (c.hasUncalibratedMetrics)
            t << "  Brier=" << juce::String (c.brierUncalibrated, 3);
        g.drawText (t, row.withTrimmedLeft (20.0f).toNearestInt(), juce::Justification::centredLeft, true);
    }
    leg.removeFromTop (4.0f);
    g.setColour (kCalibratedLine);
    juce::Path p;
    p.startNewSubPath (leg.getX(), leg.getCentreY());
    p.lineTo (leg.getX() + 16.0f, leg.getCentreY());
    juce::Path dp;
    juce::PathStrokeType (1.8f).createDashedStroke (dp, p, dash, 2);
    g.strokePath (dp, juce::PathStrokeType (1.8f));
    g.setColour (kTitleText);
    g.drawText ("CalibratedClassifierCV", leg.removeFromTop (12.0f).withTrimmedLeft (20.0f).toNearestInt(),
                juce::Justification::centredLeft, true);
}
