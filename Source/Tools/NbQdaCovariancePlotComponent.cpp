#include "NbQdaCovariancePlotComponent.h"
#include "NbQdaGaussianPlotComponent.h"
#include "../Utf8Literal.h"
#include "SignalProcessorColours.h"
#include <cmath>
#include <limits>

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

const juce::Colour kGnbBoundary  { 0xff5ec9ff };
const juce::Colour kQdaBoundary  { 0xffffb347 };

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
    double minX = 0.0, maxX = 1.0, minY = 0.0, maxY = 1.0;
    double xStep = 0.2;
    double yStep = 0.2;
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

    for (double v = scale.minY; v <= scale.maxY + scale.yStep * 0.001; v += yMinor)
    {
        const float y = yToPx (v);
        if (y < plotInner.getY() || y > plotInner.getBottom())
            continue;
        const bool major = std::abs (std::fmod (v - scale.minY + 1e-9, scale.yStep)) < yMinor * 0.5;
        g.setColour (major ? kGridMajor : kGridMinor);
        g.drawHorizontalLine ((int) std::round (y), plotInner.getX(), plotInner.getRight());
    }
}

void drawAxisFrameAndLabels (juce::Graphics& g,
                             juce::Rectangle<float> plotFrame,
                             juce::Rectangle<float> plotInner,
                             const AxisScale& scale,
                             const std::function<float (double)>& xToPx,
                             const std::function<float (double)>& yToPx,
                             const juce::String& xLabel,
                             const juce::String& yLabel)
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

    const double yStart = std::ceil (scale.minY / scale.yStep) * scale.yStep;
    for (double v = yStart; v <= scale.maxY + scale.yStep * 0.01; v += scale.yStep)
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

    g.setColour (kAxisText);
    g.drawText (xLabel,
                juce::Rectangle<int> ((int) plotInner.getX(), (int) plotFrame.getBottom() - 16,
                                      (int) plotInner.getWidth(), 14),
                juce::Justification::centred, true);

    const float rotX = plotFrame.getX() + kMarginLeft * 0.42f;
    const float rotY = plotInner.getCentreY();
    g.saveState();
    g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, rotX, rotY));
    g.drawText (yLabel,
                (int) (rotX - 70.0f), (int) (rotY - 8.0f), 140, 16,
                juce::Justification::centred, true);
    g.restoreState();
}

void strokePolyline (juce::Graphics& g,
                     const NbQdaScatterPolyline& pl,
                     const std::function<float (double)>& xToPx,
                     const std::function<float (double)>& yToPx,
                     float strokeW,
                     bool dashed,
                     bool closeLoop)
{
    if (pl.pts.size() < 2)
        return;
    juce::Path path;
    path.startNewSubPath (xToPx (pl.pts[0].x), yToPx (pl.pts[0].y));
    for (size_t i = 1; i < pl.pts.size(); ++i)
        path.lineTo (xToPx (pl.pts[i].x), yToPx (pl.pts[i].y));
    if (closeLoop)
        path.closeSubPath();
    juce::Path strokePath = path;
    const juce::PathStrokeType stroke (strokeW,
                                       juce::PathStrokeType::curved,
                                       juce::PathStrokeType::rounded);
    if (dashed)
    {
        const float dash[] = { 6.0f, 4.0f };
        stroke.createDashedStroke (strokePath, path, dash, 2);
        g.strokePath (strokePath, stroke);
    }
    else
    {
        g.strokePath (path, stroke);
    }
}

void parseScatterFromVar (const juce::var& sv, NbQdaCovarianceScatterViz& out)
{
    out = {};
    if (! sv.isObject())
        return;
    out.ok = (bool) sv.getProperty ("ok", false);
    out.error = sv.getProperty ("error", juce::var()).toString();
    out.modelKey = sv.getProperty ("model_key", juce::var()).toString();
    out.evaluationDescription = sv.getProperty ("evaluation_description", juce::var()).toString();
    out.featureX = sv.getProperty ("feature_x", juce::var()).toString();
    out.featureY = sv.getProperty ("feature_y", juce::var()).toString();

    const auto limits = sv.getProperty ("plot_limits", juce::var());
    if (limits.isObject())
    {
        out.xMin = (double) limits.getProperty ("x_min", 0.0);
        out.xMax = (double) limits.getProperty ("x_max", 1.0);
        out.yMin = (double) limits.getProperty ("y_min", 0.0);
        out.yMax = (double) limits.getProperty ("y_max", 1.0);
    }

    auto parseXY = [] (const juce::var& arrVar, NbQdaScatterPolyline& pl) {
        pl.pts.clear();
        if (const auto* arr = arrVar.getArray())
            for (const auto& pt : *arr)
                if (const auto* xy = pt.getArray(); xy != nullptr && xy->size() >= 2)
                    pl.pts.emplace_back ((double) (*xy)[0], (double) (*xy)[1]);
    };

    if (const auto* ptArr = sv.getProperty ("points", juce::var()).getArray())
        for (const auto& pv : *ptArr)
        {
            NbQdaScatterPoint p;
            p.x = (double) pv.getProperty ("x", 0.0);
            p.y = (double) pv.getProperty ("y", 0.0);
            p.classId = (int) pv.getProperty ("class_id", 0);
            p.predicted = (int) pv.getProperty ("predicted", p.classId);
            out.points.push_back (p);
        }

    if (const auto* clsArr = sv.getProperty ("classes", juce::var()).getArray())
        for (const auto& cv : *clsArr)
        {
            NbQdaScatterClassViz c;
            c.classId = (int) cv.getProperty ("class_id", 0);
            if (const auto* meanArr = cv.getProperty ("mean", juce::var()).getArray();
                meanArr != nullptr && meanArr->size() >= 2)
            {
                c.meanX = (double) (*meanArr)[0];
                c.meanY = (double) (*meanArr)[1];
            }
            parseXY (cv.getProperty ("ellipse_1sigma", juce::var()), c.ellipse1Sigma);
            parseXY (cv.getProperty ("ellipse_2sigma", juce::var()), c.ellipse2Sigma);
            out.classes.push_back (std::move (c));
        }

    const auto boundaries = sv.getProperty ("boundaries", juce::var());
    if (boundaries.isObject())
    {
        const auto gnb = boundaries.getProperty ("gnb", juce::var());
        if (gnb.isObject())
        {
            out.gnbBoundaryLabel = gnb.getProperty ("label", juce::var()).toString();
            if (const auto* plArr = gnb.getProperty ("polylines", juce::var()).getArray())
                for (const auto& plVar : *plArr)
                {
                    NbQdaScatterPolyline pl;
                    parseXY (plVar, pl);
                    if (pl.pts.size() >= 2)
                        out.gnbBoundaries.push_back (std::move (pl));
                }
        }
        const auto qda = boundaries.getProperty ("qda", juce::var());
        if (qda.isObject())
        {
            out.qdaBoundaryLabel = qda.getProperty ("label", juce::var()).toString();
            out.qdaBoundaryError = qda.getProperty ("error", juce::var()).toString();
            if (const auto* plArr = qda.getProperty ("polylines", juce::var()).getArray())
                for (const auto& plVar : *plArr)
                {
                    NbQdaScatterPolyline pl;
                    parseXY (plVar, pl);
                    if (pl.pts.size() >= 2)
                        out.qdaBoundaries.push_back (std::move (pl));
                }
        }
    }
}
} // namespace

//==============================================================================
NbQdaCovariancePlotComponent::NbQdaCovariancePlotComponent()
{
    setOpaque (true);
    showBoundariesToggle_.setToggleState (true, juce::dontSendNotification);
    show2SigmaToggle_.setToggleState (true, juce::dontSendNotification);
    showBoundariesToggle_.addListener (this);
    show2SigmaToggle_.addListener (this);
    addAndMakeVisible (showBoundariesToggle_);
    addAndMakeVisible (show2SigmaToggle_);

    for (auto* tb : { &showBoundariesToggle_, &show2SigmaToggle_ })
    {
        tb->setColour (juce::ToggleButton::textColourId, juce::Colours::white.withAlpha (0.85f));
        tb->setColour (juce::ToggleButton::tickColourId, SignalProcessorColours::cyan());
    }

    show2SigmaToggle_.setButtonText (SignalStudioUtf8::str (u8"2\u03c3 ellipses"));

    emptyLabel_.setText (SignalStudioUtf8::str (u8"Train or Classify to display 2D covariance scatter (Fisher features)."),
                         juce::dontSendNotification);
    emptyLabel_.setJustificationType (juce::Justification::centred);
    emptyLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
    emptyLabel_.setOpaque (true);
    emptyLabel_.setColour (juce::Label::backgroundColourId, kBgPlot);
    addAndMakeVisible (emptyLabel_);
}

void NbQdaCovariancePlotComponent::setScatterData (const NbQdaCovarianceScatterViz& data)
{
    data_ = data;
    emptyLabel_.setVisible (! data_.ok || data_.points.empty());
    repaint();
}

bool NbQdaCovariancePlotComponent::setFromJson (const juce::String& json)
{
    if (json.isEmpty())
    {
        clear();
        return false;
    }
    NbQdaCovarianceScatterViz parsed;
    parseScatterFromVar (juce::JSON::parse (json), parsed);
    if (! parsed.ok)
    {
        clear();
        return false;
    }
    setScatterData (parsed);
    return true;
}

void NbQdaCovariancePlotComponent::clear()
{
    data_ = {};
    emptyLabel_.setVisible (true);
    repaint();
}

void NbQdaCovariancePlotComponent::buttonClicked (juce::Button* b)
{
    if (b == &showBoundariesToggle_)
        showBoundaries_ = showBoundariesToggle_.getToggleState();
    else if (b == &show2SigmaToggle_)
        showEllipses2Sigma_ = show2SigmaToggle_.getToggleState();
    repaint();
}

void NbQdaCovariancePlotComponent::resized()
{
    auto top = getLocalBounds().reduced (4);
    auto toolbar = top.removeFromTop (24);
    showBoundariesToggle_.setBounds (toolbar.removeFromLeft (120));
    toolbar.removeFromLeft (8);
    show2SigmaToggle_.setBounds (toolbar.removeFromLeft (120));
    top.removeFromTop (4);
    emptyLabel_.setBounds (top);
}

void NbQdaCovariancePlotComponent::paint (juce::Graphics& g)
{
    g.fillAll (kBgComponent);

    if (! data_.ok || data_.points.empty())
        return;

    auto full = getLocalBounds().toFloat().reduced (4.0f);
    auto chartFrame = full.withTrimmedTop (26.0f).reduced (4.0f);
    const bool hasEvalSub = data_.evaluationDescription.isNotEmpty();

    g.setColour (kBorderOuter);
    g.drawRect (chartFrame, 1.0f);
    g.setColour (kBgFrame);
    g.fillRect (chartFrame.reduced (1.0f));

    auto plot = chartFrame.reduced (1.0f);
    g.setColour (kTitleText);
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("COVARIANCE SCATTER (2D FISHER PROJECTION)",
                plot.removeFromTop (14.0f).toNearestInt(),
                juce::Justification::centred, true);

    if (hasEvalSub)
    {
        g.setFont (juce::FontOptions (11.0f));
        g.setColour (kAxisText);
        juce::String sub = data_.evaluationDescription;
        if (data_.modelKey.isNotEmpty())
            sub << "  " << SignalStudioUtf8::str (u8"\u00b7") << "  " << data_.modelKey.toUpperCase();
        g.drawText (sub, plot.removeFromTop (13.0f).toNearestInt(), juce::Justification::centred, true);
    }

    auto plotInner = plot;
    plotInner.removeFromLeft (kMarginLeft);
    plotInner.removeFromRight (kMarginRight);
    plotInner.removeFromTop (kMarginTop);
    plotInner.removeFromBottom (kMarginBottom);

    g.setColour (kBgPlot);
    g.fillRect (plotInner);

    double minX = data_.xMin, maxX = data_.xMax;
    double minY = data_.yMin, maxY = data_.yMax;
    for (const auto& p : data_.points)
    {
        minX = juce::jmin (minX, p.x);
        maxX = juce::jmax (maxX, p.x);
        minY = juce::jmin (minY, p.y);
        maxY = juce::jmax (maxY, p.y);
    }
    if (maxX - minX < 1e-9) { minX -= 0.5; maxX += 0.5; }
    if (maxY - minY < 1e-9) { minY -= 0.5; maxY += 0.5; }
    const double padX = (maxX - minX) * 0.06;
    const double padY = (maxY - minY) * 0.06;
    minX -= padX;
    maxX += padX;
    minY -= padY;
    maxY += padY;

    AxisScale scale;
    scale.minX = minX;
    scale.maxX = maxX;
    scale.minY = minY;
    scale.maxY = maxY;
    scale.xStep = niceStep (maxX - minX, 5);
    scale.yStep = niceStep (maxY - minY, 5);

    const auto xToPx = [&] (double x) -> float {
        return plotInner.getX()
             + (float) ((x - minX) / (maxX - minX)) * plotInner.getWidth();
    };
    const auto yToPx = [&] (double y) -> float {
        return plotInner.getBottom()
             - (float) ((y - minY) / (maxY - minY)) * plotInner.getHeight();
    };

    drawScientificGrid (g, plotInner, scale, xToPx, yToPx);

    {
        juce::Graphics::ScopedSaveState clip (g);
        g.reduceClipRegion (plotInner.toNearestInt());

        if (showEllipses2Sigma_)
        {
            for (size_t k = 0; k < data_.classes.size(); ++k)
            {
                const auto col = NbQdaGaussianPlotComponent::colourForClass ((int) k).withAlpha (0.22f);
                g.setColour (col);
                strokePolyline (g, data_.classes[k].ellipse2Sigma, xToPx, yToPx, 1.0f, false, true);
            }
        }

        for (size_t k = 0; k < data_.classes.size(); ++k)
        {
            const auto col = NbQdaGaussianPlotComponent::colourForClass ((int) k);
            g.setColour (col.withAlpha (0.55f));
            strokePolyline (g, data_.classes[k].ellipse1Sigma, xToPx, yToPx, 1.5f, false, true);
            g.fillEllipse (xToPx (data_.classes[k].meanX) - 3.0f,
                           yToPx (data_.classes[k].meanY) - 3.0f,
                           6.0f, 6.0f);
        }

        for (const auto& p : data_.points)
        {
            int classIndex = 0;
            for (size_t k = 0; k < data_.classes.size(); ++k)
            {
                if (data_.classes[k].classId == p.classId)
                {
                    classIndex = (int) k;
                    break;
                }
            }
            const auto col = NbQdaGaussianPlotComponent::colourForClass (classIndex);
            const bool misclassified = p.predicted != p.classId;
            g.setColour (misclassified ? juce::Colours::white.withAlpha (0.35f) : col.withAlpha (0.82f));
            const float r = misclassified ? 3.5f : 4.0f;
            g.fillEllipse (xToPx (p.x) - r, yToPx (p.y) - r, r * 2.0f, r * 2.0f);
            if (misclassified)
            {
                g.setColour (col.withAlpha (0.95f));
                g.drawEllipse (xToPx (p.x) - r, yToPx (p.y) - r, r * 2.0f, r * 2.0f, 1.2f);
            }
        }

        if (showBoundaries_)
        {
            g.setColour (kGnbBoundary.withAlpha (0.92f));
            for (const auto& pl : data_.gnbBoundaries)
                strokePolyline (g, pl, xToPx, yToPx, 2.0f, false, false);

            g.setColour (kQdaBoundary.withAlpha (0.92f));
            for (const auto& pl : data_.qdaBoundaries)
                strokePolyline (g, pl, xToPx, yToPx, 2.0f, true, false);
        }
    }

    drawAxisFrameAndLabels (g, plot, plotInner, scale, xToPx, yToPx,
                          data_.featureX.isNotEmpty() ? data_.featureX : "Feature X",
                          data_.featureY.isNotEmpty() ? data_.featureY : "Feature Y");

    g.setFont (juce::FontOptions (12.0f));
    g.setColour (kAxisText);
    juce::String sub = data_.featureX.toUpperCase() + " vs " + data_.featureY.toUpperCase();
    if (data_.modelKey.isNotEmpty())
        sub << "  " << SignalStudioUtf8::str (u8"\u00b7") << "  " << data_.modelKey.toUpperCase();
    g.drawText (sub, plotInner.withHeight (14.0f).toNearestInt(),
                juce::Justification::centredLeft, true);

    auto legend = plotInner.removeFromRight (168.0f).removeFromTop (showBoundaries_ ? 72.0f : 48.0f).reduced (6.0f);
    g.setColour (juce::Colour (0xcc141414));
    g.fillRoundedRectangle (legend, 4.0f);
    g.setColour (juce::Colour (0xff5a5a5a));
    g.drawRoundedRectangle (legend, 4.0f, 1.0f);

    auto leg = legend.reduced (8.0f);
    g.setFont (juce::FontOptions (11.0f));
    for (size_t k = 0; k < data_.classes.size(); ++k)
    {
        auto row = leg.removeFromTop (14.0f);
        g.setColour (NbQdaGaussianPlotComponent::colourForClass ((int) k));
        g.fillRect (row.getX(), row.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setColour (kTitleText);
        const juce::String letter = (k == 0 ? "A" : k == 1 ? "B" : juce::String ((int) k + 1));
        g.drawText ("Class " + letter, row.withTrimmedLeft (12.0f).toNearestInt(),
                    juce::Justification::centredLeft, true);
    }
    if (showBoundaries_)
    {
        leg.removeFromTop (4.0f);
        auto rowG = leg.removeFromTop (12.0f);
        g.setColour (kGnbBoundary);
        g.drawLine (rowG.getX(), rowG.getCentreY(), rowG.getX() + 18.0f, rowG.getCentreY(), 2.0f);
        g.setColour (kTitleText);
        g.drawText (data_.gnbBoundaryLabel.isNotEmpty() ? data_.gnbBoundaryLabel : "GNB (linear)",
                    rowG.withTrimmedLeft (22.0f).toNearestInt(), juce::Justification::centredLeft, true);
        auto rowQ = leg.removeFromTop (12.0f);
        g.setColour (kQdaBoundary);
        {
            juce::Path p;
            p.startNewSubPath (rowQ.getX(), rowQ.getCentreY());
            p.lineTo (rowQ.getX() + 18.0f, rowQ.getCentreY());
            juce::Path dashed;
            const float dash[] = { 4.0f, 3.0f };
            juce::PathStrokeType (2.0f).createDashedStroke (dashed, p, dash, 2);
            g.strokePath (dashed, juce::PathStrokeType (2.0f));
        }
        g.setColour (kTitleText);
        juce::String qLabel = data_.qdaBoundaryLabel.isNotEmpty() ? data_.qdaBoundaryLabel : "QDA (quadratic)";
        if (data_.qdaBoundaryError.isNotEmpty())
            qLabel << " (!)";
        g.drawText (qLabel, rowQ.withTrimmedLeft (22.0f).toNearestInt(), juce::Justification::centredLeft, true);
    }
}
