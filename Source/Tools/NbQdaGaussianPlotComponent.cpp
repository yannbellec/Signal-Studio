#include "NbQdaGaussianPlotComponent.h"
#include "../Utf8Literal.h"
#include "SignalProcessorColours.h"
#include <cmath>
#include <limits>

namespace
{
[[nodiscard]] juce::String u8mu()    { return SignalStudioUtf8::str (u8"\u03bc"); }
[[nodiscard]] juce::String u8pm()    { return SignalStudioUtf8::str (u8"\u00b1"); }
[[nodiscard]] juce::String u8sigma() { return SignalStudioUtf8::str (u8"\u03c3"); }
[[nodiscard]] juce::String u8dot()   { return SignalStudioUtf8::str (u8"\u00b7"); }

constexpr int kMaxPdfPoints = 220;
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
const juce::Colour kLegendBg     { 0xff1a1a1a };
const juce::Colour kLegendBorder { 0xff484848 };

void parseClassArray (const juce::var& arrVar, std::vector<NbQdaGaussianClassStats>& out)
{
    out.clear();
    if (const auto* arr = arrVar.getArray())
    {
        for (const auto& cv : *arr)
        {
            NbQdaGaussianClassStats s;
            s.classId = (int) cv.getProperty ("class_id", 0);
            s.mean = (double) cv.getProperty ("mean", 0.0);
            s.std = (double) cv.getProperty ("std", 1e-6);
            out.push_back (s);
        }
    }
}

void styleToolbarControl (juce::Component& c)
{
    if (auto* box = dynamic_cast<juce::ComboBox*> (&c))
    {
        box->setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff2a2a2a));
        box->setColour (juce::ComboBox::textColourId, juce::Colours::white.withAlpha (0.92f));
        box->setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff444444));
        box->setColour (juce::ComboBox::arrowColourId, SignalProcessorColours::cyan().withAlpha (0.9f));
    }
    else if (auto* tb = dynamic_cast<juce::ToggleButton*> (&c))
    {
        tb->setColour (juce::ToggleButton::textColourId, juce::Colours::white.withAlpha (0.85f));
        tb->setColour (juce::ToggleButton::tickColourId, SignalProcessorColours::cyan());
        tb->setColour (juce::ToggleButton::tickDisabledColourId, juce::Colour (0xff555555));
    }
}

/** Graduations « jolies » type LabPlot / matplotlib. */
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

juce::String formatTick (double v, int maxDecimals)
{
    if (! std::isfinite (v))
        return "?";
    const double av = std::abs (v);
    if (av >= 1000.0) return juce::String (v, 0);
    if (av >= 10.0)   return juce::String (v, 1);
    if (av >= 1.0)    return juce::String (v, 2);
    if (av >= 0.01)   return juce::String (v, 3);
    return juce::String (v, maxDecimals);
}

struct AxisScale
{
    double minX = 0.0, maxX = 1.0, maxY = 1.0;
    double xStep = 0.2;
    double yStep = 0.1;
};

void drawScientificGrid (juce::Graphics& g,
                         juce::Rectangle<float> plotInner,
                         const AxisScale& scale,
                         const std::function<float (double)>& xToPx,
                         const std::function<float (double)>& yToPx)
{
    const int minorDiv = 4;
    const double xMinor = scale.xStep / (double) minorDiv;
    const double yMinor = scale.yStep / (double) minorDiv;

    for (double v = scale.minX; v <= scale.maxX + scale.xStep * 0.001; v += xMinor)
    {
        const float x = xToPx (v);
        if (x < plotInner.getX() || x > plotInner.getRight())
            continue;
        const bool major = std::abs (std::fmod (v - scale.minX + 1e-9, scale.xStep)) < xMinor * 0.5;
        g.setColour (major ? kGridMajor : kGridMinor);
        g.drawVerticalLine ((int) std::round (x), plotInner.getY(), plotInner.getBottom());
    }

    for (double v = 0.0; v <= scale.maxY + scale.yStep * 0.001; v += yMinor)
    {
        const float y = yToPx (v);
        if (y < plotInner.getY() || y > plotInner.getBottom())
            continue;
        const bool major = std::abs (std::fmod (v + 1e-9, scale.yStep)) < yMinor * 0.5;
        g.setColour (major ? kGridMajor : kGridMinor);
        g.drawHorizontalLine ((int) std::round (y), plotInner.getX(), plotInner.getRight());
    }
}

void drawAxisFrameAndLabels (juce::Graphics& g,
                             juce::Rectangle<float> plotFrame,
                             juce::Rectangle<float> plotInner,
                             const AxisScale& scale,
                             const std::function<float (double)>& xToPx,
                             const std::function<float (double)>& yToPx)
{
    g.setColour (kBorderInner);
    g.drawRect (plotInner, 1.0f);

    g.setFont (juce::FontOptions (12.0f));

    const double xStart = std::ceil (scale.minX / scale.xStep) * scale.xStep;
    for (double v = xStart; v <= scale.maxX + scale.xStep * 0.01; v += scale.xStep)
    {
        const float x = xToPx (v);
        if (x < plotInner.getX() - 1.0f || x > plotInner.getRight() + 1.0f)
            continue;
        g.setColour (kAxisText);
        g.drawText (formatTick (v, 4),
                    (int) std::round (x - 32.0f), (int) std::round (plotInner.getBottom() + 5.0f),
                    64, 14, juce::Justification::centred, true);
        g.setColour (kGridMajor);
        g.drawLine (x, plotInner.getBottom(), x, plotInner.getBottom() + 4.0f, 1.0f);
    }

    for (double v = 0.0; v <= scale.maxY + scale.yStep * 0.01; v += scale.yStep)
    {
        const float y = yToPx (v);
        if (y < plotInner.getY() - 1.0f || y > plotInner.getBottom() + 1.0f)
            continue;
        g.setColour (kAxisText);
        g.drawText (formatTick (v, 4),
                    (int) plotFrame.getX() + 2,
                    (int) std::round (y - 7.0f),
                    (int) (kMarginLeft - 12.0f), 14,
                    juce::Justification::centredRight, true);
        g.setColour (kGridMajor);
        g.drawLine (plotInner.getX() - 4.0f, y, plotInner.getX(), y, 1.0f);
    }
}

double computeOverlapCoefficient (const NbQdaGaussianClassStats& a, const NbQdaGaussianClassStats& b)
{
    const double s1 = juce::jmax (a.std, 1e-9);
    const double s2 = juce::jmax (b.std, 1e-9);
    const double lo = juce::jmin (a.mean - 5.0 * s1, b.mean - 5.0 * s2);
    const double hi = juce::jmax (a.mean + 5.0 * s1, b.mean + 5.0 * s2);
    if (hi <= lo)
        return 0.0;
    const int n = 2000;
    double integral = 0.0;
    double prevX = lo;
    double prevH = 0.0;
    for (int i = 0; i <= n; ++i)
    {
        const double x = lo + (hi - lo) * (double) i / (double) n;
        const double p1 = NbQdaGaussianPlotComponent::gaussianPdf (x, a.mean, s1);
        const double p2 = NbQdaGaussianPlotComponent::gaussianPdf (x, b.mean, s2);
        const double h = juce::jmin (p1, p2);
        if (i > 0)
            integral += 0.5 * (prevH + h) * (x - prevX);
        prevX = x;
        prevH = h;
    }
    return juce::jlimit (0.0, 1.0, integral);
}

void drawSigmaBand (juce::Graphics& g,
                    juce::Rectangle<float> plotInner,
                    const NbQdaGaussianClassStats& c,
                    juce::Colour col,
                    double minX,
                    double maxX,
                    double maxY,
                    const std::function<float (double)>& xToPx,
                    const std::function<float (double)>& yToPx)
{
    const double xLo = juce::jmax (minX, c.mean - c.std);
    const double xHi = juce::jmin (maxX, c.mean + c.std);
    if (xHi <= xLo)
        return;

    juce::Path band;
    const int steps = 48;
    band.startNewSubPath (xToPx (xLo), plotInner.getBottom());
    for (int i = 0; i <= steps; ++i)
    {
        const double x = xLo + (xHi - xLo) * (double) i / (double) steps;
        band.lineTo (xToPx (x), yToPx (NbQdaGaussianPlotComponent::gaussianPdf (x, c.mean, c.std)));
    }
    band.lineTo (xToPx (xHi), plotInner.getBottom());
    band.closeSubPath();
    g.setColour (col.withAlpha (0.28f));
    g.fillPath (band);

    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.setColour (juce::Colours::white.withAlpha (0.75f));
    const float lx = xToPx (c.mean);
    const float ly = yToPx (NbQdaGaussianPlotComponent::gaussianPdf (c.mean, c.mean, c.std)) - 14.0f;
    g.drawText (u8pm() + u8sigma(), (int) (lx - 12), (int) ly, 28, 12, juce::Justification::centred, true);
}

void drawFloatingOverlay (juce::Graphics& g,
                          juce::Rectangle<float> box,
                          const NbQdaGaussianFeatureViz& feat,
                          double overlap01,
                          bool showEmpirical)
{
    g.setColour (juce::Colour (0xcc141414));
    g.fillRoundedRectangle (box, 4.0f);
    g.setColour (juce::Colour (0xff5a5a5a));
    g.drawRoundedRectangle (box, 4.0f, 1.0f);

    auto area = box.reduced (8.0f);
    g.setFont (juce::FontOptions (12.0f));
    for (int k = 0; k < (int) feat.model.size(); ++k)
    {
        const auto& m = feat.model[(size_t) k];
        const auto col = NbQdaGaussianPlotComponent::colourForClass (k);
        auto row = area.removeFromTop (14.0f);
        g.setColour (col);
        g.fillRect (row.getX(), row.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setColour (kTitleText);
        const juce::String letter = (k == 0 ? "A" : k == 1 ? "B" : juce::String (m.classId + 1));
        juce::String line = u8mu() + " " + letter + ": " + juce::String (m.mean, 2)
                           + " " + u8pm() + " " + juce::String (m.std, 2);
        g.drawText (line, row.withTrimmedLeft (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
        if (showEmpirical && k < (int) feat.empirical.size())
        {
            const auto& e = feat.empirical[(size_t) k];
            auto erow = area.removeFromTop (12.0f);
            g.setColour (kAxisText);
            juce::String el = "emp " + letter + ": " + juce::String (e.mean, 2)
                              + " " + u8pm() + " " + juce::String (e.std, 2);
            g.drawText (el, erow.withTrimmedLeft (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
        }
    }

    area.removeFromTop (4.0f);
    auto overlapBox = area.removeFromTop (juce::jmin (area.getHeight(), 26.0f));
    g.setColour (juce::Colour (0xff0e0e0e));
    g.fillRoundedRectangle (overlapBox, 2.0f);
    g.setColour (juce::Colour (0xff3a3a3a));
    g.drawRoundedRectangle (overlapBox, 2.0f, 1.0f);
    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (kTitleText);
    g.drawText ("OVERLAP: " + juce::String (overlap01 * 100.0, 1) + "%",
                overlapBox.toNearestInt(), juce::Justification::centred, true);
}
} // namespace

//==============================================================================
NbQdaGaussianPlotComponent::NbQdaGaussianPlotComponent()
{
    setOpaque (true);
    featureCombo_.addListener (this);
    addAndMakeVisible (featureCombo_);
    styleToolbarControl (featureCombo_);
    showEmpiricalToggle_.setToggleState (true, juce::dontSendNotification);
    showEmpiricalToggle_.addListener (this);
    addAndMakeVisible (showEmpiricalToggle_);
    styleToolbarControl (showEmpiricalToggle_);
    emptyLabel_.setText (SignalStudioUtf8::str (u8"Train or Classify to display sklearn Gaussian curves (\u03bc \u00b1 \u03c3)."),
                         juce::dontSendNotification);
    emptyLabel_.setJustificationType (juce::Justification::centred);
    emptyLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
    emptyLabel_.setOpaque (true);
    emptyLabel_.setColour (juce::Label::backgroundColourId, kBgPlot);
    addAndMakeVisible (emptyLabel_);
}

void NbQdaGaussianPlotComponent::setGaussianData (const std::vector<NbQdaGaussianFeatureViz>& features,
                                                  const juce::String& modelKey)
{
    features_ = features;
    modelKey_ = modelKey;
    featureIndex_ = 0;
    refreshFeatureList();
    emptyLabel_.setVisible (features_.empty());
    repaint();
}

bool NbQdaGaussianPlotComponent::setFromJson (const juce::String& json)
{
    if (json.isEmpty())
    {
        clear();
        return false;
    }

    const juce::var root = juce::JSON::parse (json);
    if (! root.isObject())
    {
        clear();
        return false;
    }

    std::vector<NbQdaGaussianFeatureViz> parsed;
    juce::String key = root.getProperty ("model_key", juce::var()).toString();

    if (const auto* featArr = root.getProperty ("features", juce::var()).getArray())
    {
        for (const auto& fv : *featArr)
        {
            NbQdaGaussianFeatureViz feat;
                    feat.name = fv.getProperty ("name", juce::var()).toString();
                    parseClassArray (fv.getProperty ("model", juce::var()), feat.model);
                    parseClassArray (fv.getProperty ("empirical", juce::var()), feat.empirical);
                    feat.overlapPrimary = (double) fv.getProperty ("overlap", juce::var (0.0));
                    if (feat.overlapPrimary <= 0.0)
                        feat.overlapPrimary = (double) fv.getProperty ("overlap_pct", juce::var (0.0)) / 100.0;
                    feat.overlapMax = (double) fv.getProperty ("overlap_max", juce::var (feat.overlapPrimary));
                    if (! feat.model.empty())
                        parsed.push_back (std::move (feat));
        }
    }

    if (parsed.empty())
    {
        clear();
        return false;
    }

    setGaussianData (parsed, key);
    return true;
}

void NbQdaGaussianPlotComponent::clear()
{
    features_.clear();
    modelKey_.clear();
    featureIndex_ = 0;
    featureCombo_.clear();
    emptyLabel_.setVisible (true);
    repaint();
}

void NbQdaGaussianPlotComponent::refreshFeatureList()
{
    featureCombo_.clear();
    for (int i = 0; i < (int) features_.size(); ++i)
    {
        const auto& name = features_[(size_t) i].name;
        featureCombo_.addItem (name.isNotEmpty() ? name : ("Feature " + juce::String (i + 1)), i + 1);
    }
    if (features_.empty())
        return;
    featureIndex_ = juce::jlimit (0, (int) features_.size() - 1, featureIndex_);
    featureCombo_.setSelectedId (featureIndex_ + 1, juce::dontSendNotification);
}

void NbQdaGaussianPlotComponent::comboBoxChanged (juce::ComboBox*)
{
    featureIndex_ = juce::jmax (0, featureCombo_.getSelectedId() - 1);
    repaint();
}

void NbQdaGaussianPlotComponent::buttonClicked (juce::Button*)
{
    showEmpirical_ = showEmpiricalToggle_.getToggleState();
    repaint();
}

void NbQdaGaussianPlotComponent::resized()
{
    auto top = getLocalBounds().reduced (4);
    auto toolbar = top.removeFromTop (24);
    featureCombo_.setBounds (toolbar.removeFromLeft (juce::jmax (140, toolbar.getWidth() * 2 / 3)));
    toolbar.removeFromLeft (8);
    showEmpiricalToggle_.setBounds (toolbar.removeFromLeft (110));
    top.removeFromTop (4);
    emptyLabel_.setBounds (top);
}

juce::Colour NbQdaGaussianPlotComponent::colourForClass (int index)
{
    static const juce::Colour cols[] = {
        juce::Colour (0xff2a75ad),
        juce::Colour (0xffda3e3e),
        juce::Colour (0xff3eb489),
        juce::Colour (0xffe6a23c),
        juce::Colour (0xff9b59b6),
        juce::Colour (0xff48dbfb),
        juce::Colour (0xfff39c12),
        juce::Colour (0xff95a5a6),
    };
    return cols[(size_t) (index % (int) std::size (cols))];
}

double NbQdaGaussianPlotComponent::gaussianPdf (double x, double mean, double stdDev)
{
    const double s = juce::jmax (stdDev, 1e-9);
    const double z = (x - mean) / s;
    return std::exp (-0.5 * z * z) / (s * std::sqrt (juce::MathConstants<double>::twoPi));
}

void NbQdaGaussianPlotComponent::paint (juce::Graphics& g)
{
    const auto full = getLocalBounds().toFloat();
    g.fillAll (kBgComponent);

    auto chartFrame = full.withTrimmedTop (26.0f).reduced (4.0f);
    if (chartFrame.getWidth() < 80.0f || chartFrame.getHeight() < 60.0f)
        return;

    g.setColour (kBgFrame);
    g.fillRoundedRectangle (chartFrame, 4.0f);
    g.setColour (kBorderOuter);
    g.drawRoundedRectangle (chartFrame, 4.0f, 1.0f);

    if (features_.empty() || featureIndex_ < 0 || featureIndex_ >= (int) features_.size())
        return;

    const auto& feat = features_[(size_t) featureIndex_];
    if (feat.model.empty())
        return;

    emptyLabel_.setVisible (false);

    auto plot = chartFrame.reduced (4.0f);

    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.setColour (kTitleText.withAlpha (0.9f));
    g.drawText ("GAUSSIAN CLASSIFIER ANALYSIS",
                plot.removeFromTop (14.0f).toNearestInt(),
                juce::Justification::centred, true);

    const juce::Rectangle<float> plotInner (
        plot.getX() + kMarginLeft,
        plot.getY() + kMarginTop,
        juce::jmax (40.0f, plot.getWidth() - kMarginLeft - kMarginRight),
        juce::jmax (40.0f, plot.getHeight() - kMarginTop - kMarginBottom));

    g.setColour (kBgPlot);
    g.fillRect (plot);
    g.setColour (kBorderInner);
    g.drawRect (plot, 1.0f);

    double minX = std::numeric_limits<double>::infinity();
    double maxX = -std::numeric_limits<double>::infinity();
    double maxY = 0.0;

    auto consider = [&] (const NbQdaGaussianClassStats& c) {
        minX = juce::jmin (minX, c.mean - 4.0 * c.std);
        maxX = juce::jmax (maxX, c.mean + 4.0 * c.std);
    };
    for (const auto& c : feat.model) consider (c);
    if (showEmpirical_)
        for (const auto& c : feat.empirical) consider (c);

    if (! std::isfinite (minX) || minX >= maxX)
    {
        minX = -1.0;
        maxX = 1.0;
    }

    const int nSample = kMaxPdfPoints;
    for (int i = 0; i <= nSample; ++i)
    {
        const double x = minX + (maxX - minX) * (double) i / (double) nSample;
        for (const auto& c : feat.model)
            maxY = juce::jmax (maxY, gaussianPdf (x, c.mean, c.std));
        if (showEmpirical_)
            for (const auto& c : feat.empirical)
                maxY = juce::jmax (maxY, gaussianPdf (x, c.mean, c.std));
    }
    if (maxY <= 0.0 || ! std::isfinite (maxY))
        maxY = 1.0;
    maxY *= 1.08;

    AxisScale scale;
    scale.minX = minX;
    scale.maxX = maxX;
    scale.maxY = maxY;
    scale.xStep = niceStep (maxX - minX, 5);
    scale.yStep = niceStep (maxY, 4);

    const auto xToPx = [&] (double x) -> float {
        return plotInner.getX()
             + (float) ((x - minX) / (maxX - minX)) * plotInner.getWidth();
    };
    const auto yToPx = [&] (double y) -> float {
        return plotInner.getBottom()
             - (float) (y / maxY) * plotInner.getHeight();
    };

    drawScientificGrid (g, plotInner, scale, xToPx, yToPx);

    double overlap01 = feat.overlapPrimary;
    if (overlap01 <= 0.0 && feat.model.size() >= 2)
        overlap01 = computeOverlapCoefficient (feat.model[0], feat.model[1]);
    if (feat.overlapMax > overlap01)
        overlap01 = feat.overlapMax;

    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (plotInner.toNearestInt());

        for (int k = 0; k < (int) feat.model.size(); ++k)
            drawSigmaBand (g, plotInner, feat.model[(size_t) k], colourForClass (k),
                           minX, maxX, maxY, xToPx, yToPx);

        auto strokeCurve = [&] (const NbQdaGaussianClassStats& c, juce::Colour col, bool dashed) {
            juce::Path curve;
            for (int i = 0; i <= nSample; ++i)
            {
                const double x = minX + (maxX - minX) * (double) i / (double) nSample;
                const float px = xToPx (x);
                const float py = yToPx (gaussianPdf (x, c.mean, c.std));
                if (i == 0) curve.startNewSubPath (px, py);
                else curve.lineTo (px, py);
            }
            g.setColour (col);
            const juce::PathStrokeType stroke (dashed ? 1.3f : 2.4f,
                                               juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded);
            if (dashed)
            {
                const float dash[] = { 5.0f, 4.0f };
                juce::Path dashedPath;
                stroke.createDashedStroke (dashedPath, curve, dash, 2);
                g.strokePath (dashedPath, stroke);
            }
            else
            {
                g.strokePath (curve, stroke);
            }
        };

        for (int k = 0; k < (int) feat.model.size(); ++k)
        {
            const auto& c = feat.model[(size_t) k];
            const auto col = colourForClass (k);
            const float mx = xToPx (c.mean);
            g.setColour (col.withAlpha (0.55f));
            juce::Path muLine;
            muLine.startNewSubPath (mx, plotInner.getY());
            muLine.lineTo (mx, plotInner.getBottom());
            const float dashMu[] = { 4.0f, 3.0f };
            juce::Path dashedMu;
            juce::PathStrokeType muStroke (1.2f);
            muStroke.createDashedStroke (dashedMu, muLine, dashMu, 2);
            g.strokePath (dashedMu, muStroke);
            strokeCurve (c, col, false);
            const char classLetter = (char) ('A' + juce::jmin (k, 25));
            const juce::String cls = juce::String ("Class ") + juce::String::charToString (classLetter);
            g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
            g.setColour (col.brighter (0.15f));
            const float peakY = yToPx (gaussianPdf (c.mean, c.mean, c.std));
            const float labelX = mx + (k == 0 ? -42.0f : 8.0f);
            g.drawText (cls, (int) labelX, (int) (peakY - 10.0f), 56, 14, juce::Justification::centred, true);
        }

        if (showEmpirical_)
        {
            for (int k = 0; k < (int) feat.empirical.size(); ++k)
                strokeCurve (feat.empirical[(size_t) k], colourForClass (k).withAlpha (0.75f), true);
        }
    }

    drawAxisFrameAndLabels (g, plot, plotInner, scale, xToPx, yToPx);

    g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
    g.setColour (kAxisText);
    {
        juce::String sub = feat.name.toUpperCase();
        if (modelKey_.isNotEmpty())
            sub << "  " << u8dot() << "  " << modelKey_.toUpperCase();
        g.drawText (sub, plot.withTrimmedTop (2.0f).removeFromTop (14.0f).toNearestInt(),
                    juce::Justification::centredLeft, true);
    }

    g.setFont (juce::FontOptions (12.0f));
    g.setColour (kAxisText);
    g.drawText ("Feature Value",
                juce::Rectangle<int> ((int) plotInner.getX(), (int) plot.getBottom() - 16,
                                      (int) plotInner.getWidth(), 14),
                juce::Justification::centred, true);

    {
        const float rotX = plot.getX() + kMarginLeft * 0.42f;
        const float rotY = plotInner.getCentreY();
        g.saveState();
        g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, rotX, rotY));
        g.drawText (SignalStudioUtf8::str (u8"Probability Density"),
                    (int) (rotX - 70.0f), (int) (rotY - 8.0f), 140, 16,
                    juce::Justification::centred, true);
        g.restoreState();
    }

    const float boxH = 40.0f + (float) feat.model.size() * (showEmpirical_ ? 28.0f : 16.0f);
    auto plotForOverlay = plotInner;
    auto overlay = plotForOverlay.removeFromRight (178.0f).removeFromTop (boxH).reduced (6.0f, 8.0f);
    drawFloatingOverlay (g, overlay, feat, overlap01, showEmpirical_);
}
