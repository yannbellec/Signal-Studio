#include "NbQdaFeatureImportancePlotComponent.h"
#include "NbQdaGaussianPlotComponent.h"
#include "../Utf8Literal.h"
#include "SignalProcessorColours.h"
#include <cmath>

namespace
{
constexpr int kMaxDisplayBars = 40;
constexpr float kMarginLeft   = 118.0f;
constexpr float kMarginRight  = 148.0f;
constexpr float kMarginTop    = 18.0f;
constexpr float kMarginBottom = 32.0f;

const juce::Colour kBgComponent  { 0xff1a1a1a };
const juce::Colour kBgFrame      { 0xff262626 };
const juce::Colour kBgPlot       { 0xff1e1e1e };
const juce::Colour kBorderOuter  { 0xff0d0d0d };
const juce::Colour kBorderInner  { 0xff3a3a3a };
const juce::Colour kGridMajor    { 0xff404040 };
const juce::Colour kGridMinor    { 0xff2c2c2c };
const juce::Colour kAxisText     { 0xffb0b0b0 };
const juce::Colour kTitleText    { 0xffe8e8e8 };

double niceStep (double range, int targetTicks)
{
    if (range <= 0.0 || ! std::isfinite (range))
        return 1.0;
    const double rough = range / (double) juce::jmax (2, targetTicks);
    const double mag = std::pow (10.0, std::floor (std::log10 (rough)));
    const double norm = rough / mag;
    double step = mag;
    if (norm < 1.5)      step = mag;
    else if (norm < 3.5) step = 2.0 * mag;
    else if (norm < 7.5) step = 5.0 * mag;
    else                 step = 10.0 * mag;
    return juce::jmax (step, 1e-12);
}

void parseFeatureImportanceFromVar (const juce::var& fv, NbQdaFeatureImportanceViz& out)
{
    out = {};
    if (! fv.isObject())
        return;
    out.ok = (bool) fv.getProperty ("ok", false);
    out.error = fv.getProperty ("error", juce::var()).toString();
    out.modelKey = fv.getProperty ("model_key", juce::var()).toString();
    out.evaluationDescription = fv.getProperty ("evaluation_description", juce::var()).toString();
    out.formula = fv.getProperty ("formula", juce::var()).toString();
    out.sklearnReference = fv.getProperty ("sklearn_reference", juce::var()).toString();
    out.ratioMax = (double) fv.getProperty ("ratio_max", 0.0);

    if (const auto* featArr = fv.getProperty ("features", juce::var()).getArray())
        for (const auto& row : *featArr)
        {
            NbQdaFeatureImportanceRow r;
            r.index = (int) row.getProperty ("index", 0);
            r.rank = (int) row.getProperty ("rank", 0);
            r.name = row.getProperty ("name", juce::var()).toString();
            r.varianceRatio = (double) row.getProperty ("variance_ratio", 0.0);
            r.meanDiffSquared = (double) row.getProperty ("mean_diff_squared", 0.0);
            r.meanVariance = (double) row.getProperty ("mean_variance", 0.0);
            r.fClassif = (double) row.getProperty ("f_classif", 0.0);
            out.features.push_back (std::move (r));
        }
}
} // namespace

//==============================================================================
NbQdaFeatureImportancePlotComponent::NbQdaFeatureImportancePlotComponent()
{
    setOpaque (true);
    emptyLabel_.setText (SignalStudioUtf8::str (u8"Train or Classify to display feature variance-ratio importance."),
                         juce::dontSendNotification);
    emptyLabel_.setJustificationType (juce::Justification::centred);
    emptyLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
    emptyLabel_.setOpaque (true);
    emptyLabel_.setColour (juce::Label::backgroundColourId, kBgPlot);
    addAndMakeVisible (emptyLabel_);
}

void NbQdaFeatureImportancePlotComponent::setFeatureImportanceData (const NbQdaFeatureImportanceViz& data)
{
    data_ = data;
    emptyLabel_.setVisible (! data_.ok || data_.features.empty());
    repaint();
}

bool NbQdaFeatureImportancePlotComponent::setFromJson (const juce::String& json)
{
    if (json.isEmpty()) { clear(); return false; }
    NbQdaFeatureImportanceViz parsed;
    parseFeatureImportanceFromVar (juce::JSON::parse (json), parsed);
    if (! parsed.ok) { clear(); return false; }
    setFeatureImportanceData (parsed);
    return true;
}

void NbQdaFeatureImportancePlotComponent::clear()
{
    data_ = {};
    emptyLabel_.setVisible (true);
    repaint();
}

void NbQdaFeatureImportancePlotComponent::resized()
{
    emptyLabel_.setBounds (getLocalBounds().reduced (8));
}

void NbQdaFeatureImportancePlotComponent::paint (juce::Graphics& g)
{
    g.fillAll (kBgComponent);
    if (! data_.ok || data_.features.empty())
        return;

    const int nShow = juce::jmin ((int) data_.features.size(), kMaxDisplayBars);
    if (nShow <= 0)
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
    g.drawText ("FEATURE IMPORTANCE (VARIANCE RATIO)",
                plot.removeFromTop (14.0f).toNearestInt(),
                juce::Justification::centred, true);

    g.setFont (juce::FontOptions (11.0f));
    g.setColour (kAxisText);
    juce::String sub = data_.evaluationDescription.isNotEmpty()
                           ? data_.evaluationDescription
                           : SignalStudioUtf8::str (u8"(\u0394\u03bc)\u00b2 / mean(\u03c3\u00b2)");
    if (data_.modelKey.isNotEmpty())
        sub << "  " << SignalStudioUtf8::str (u8"\u00b7") << "  " << data_.modelKey.toUpperCase();
    if ((int) data_.features.size() > nShow)
        sub << "  (top " << juce::String (nShow) << "/" << data_.features.size() << ")";
    g.drawText (sub, plot.removeFromTop (13.0f).toNearestInt(), juce::Justification::centred, true);

    auto plotInner = plot;
    plotInner.removeFromLeft (kMarginLeft);
    plotInner.removeFromRight (kMarginRight);
    plotInner.removeFromTop (kMarginTop);
    plotInner.removeFromBottom (kMarginBottom);

    g.setColour (kBgPlot);
    g.fillRect (plotInner);

    double maxRatio = data_.ratioMax;
    for (int i = 0; i < nShow; ++i)
        maxRatio = juce::jmax (maxRatio, data_.features[(size_t) i].varianceRatio);
    if (maxRatio <= 0.0)
        maxRatio = 1.0;
    maxRatio *= 1.08;

    const double xStep = niceStep (maxRatio, 5);
    const auto xToPx = [&] (double x) -> float {
        return plotInner.getX() + (float) (x / maxRatio) * plotInner.getWidth();
    };

    for (double v = 0.0; v <= maxRatio + xStep * 0.01; v += xStep * 0.25)
    {
        const float x = xToPx (v);
        if (x < plotInner.getX() || x > plotInner.getRight())
            continue;
        const bool major = std::abs (std::fmod (v + 1e-9, xStep)) < xStep * 0.26;
        g.setColour (major ? kGridMajor : kGridMinor);
        g.drawVerticalLine ((int) std::round (x), plotInner.getY(), plotInner.getBottom());
    }

    g.setColour (kBorderInner);
    g.drawRect (plotInner, 1.0f);

    const float rowH = plotInner.getHeight() / (float) nShow;

    for (int i = 0; i < nShow; ++i)
    {
        const auto& feat = data_.features[(size_t) i];
        const float rowY = plotInner.getY() + (float) i * rowH;
        juce::Rectangle<float> row (plotInner.getX(), rowY, plotInner.getWidth(), rowH);

        g.setColour (kAxisText);
        g.setFont (juce::FontOptions (11.0f));
        juce::String label = feat.name;
        if (label.length() > 14)
            label = label.substring (0, 13) + "…";
        g.drawText (label,
                    (int) (plot.getX() + 4), (int) rowY,
                    (int) (kMarginLeft - 10), (int) rowH,
                    juce::Justification::centredRight, true);

        const float barW = row.getWidth() * (float) (feat.varianceRatio / maxRatio);
        juce::Rectangle<float> bar (row.getX(), rowY + rowH * 0.18f, barW, rowH * 0.64f);
        g.setColour (NbQdaGaussianPlotComponent::colourForClass (i).withAlpha (0.88f));
        g.fillRoundedRectangle (bar, 2.0f);

        g.setColour (kTitleText);
        g.setFont (juce::FontOptions (11.0f));
        g.drawText (juce::String (feat.varianceRatio, 2),
                    bar.withRight (row.getRight()).withWidth (juce::jmax (barW, 28.0f)).toNearestInt(),
                    juce::Justification::centredLeft, true);
    }

    g.setFont (juce::FontOptions (12.0f));
    g.setColour (kAxisText);
    for (double v = 0.0; v <= maxRatio + xStep * 0.01; v += xStep)
    {
        const float x = xToPx (v);
        g.drawText (juce::String (v, 2),
                    (int) (x - 24), (int) (plotInner.getBottom() + 5), 48, 14,
                    juce::Justification::centred, true);
    }
    g.drawText ("Variance ratio (signal / noise)",
                juce::Rectangle<int> ((int) plotInner.getX(), (int) plot.getBottom() - 16,
                                      (int) plotInner.getWidth(), 14),
                juce::Justification::centred, true);

    auto legend = plotInner.removeFromRight (kMarginRight - 8.0f).removeFromTop (juce::jmin (plotInner.getHeight(), 110.0f));
    g.setColour (juce::Colour (0xcc141414));
    g.fillRoundedRectangle (legend, 4.0f);
    g.setColour (juce::Colour (0xff5a5a5a));
    g.drawRoundedRectangle (legend, 4.0f, 1.0f);

    auto leg = legend.reduced (8.0f);
    g.setColour (kTitleText);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("Top feature", leg.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
    if (! data_.features.empty())
    {
        const auto& top = data_.features.front();
        g.setFont (juce::FontOptions (11.0f));
        g.setColour (NbQdaGaussianPlotComponent::colourForClass (0));
        g.drawText (top.name, leg.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
        g.setColour (kAxisText);
        g.drawText ("ratio=" + juce::String (top.varianceRatio, 2)
                        + "  F=" + juce::String (top.fClassif, 2),
                    leg.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
    }
    leg.removeFromTop (4.0f);
    g.setFont (juce::FontOptions (10.0f));
    g.drawText ("sklearn f_classif", leg.removeFromTop (10.0f).toNearestInt(), juce::Justification::centredLeft, true);
    g.drawFittedText (data_.sklearnReference, leg.toNearestInt(), juce::Justification::topLeft, 3);
}
