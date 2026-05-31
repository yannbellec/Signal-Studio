#include "NbQdaLogProbaPlotComponent.h"
#include "NbQdaGaussianPlotComponent.h"
#include "../Utf8Literal.h"
#include "SignalProcessorColours.h"
#include <cmath>

namespace
{
constexpr int kMaxDisplayTrials = 120;

const juce::Colour kBgComponent  { 0xff1a1a1a };
const juce::Colour kBgFrame      { 0xff262626 };
const juce::Colour kBgPlot       { 0xff1e1e1e };
const juce::Colour kBorderOuter  { 0xff0d0d0d };
const juce::Colour kBorderInner  { 0xff3a3a3a };
const juce::Colour kAxisText     { 0xffb0b0b0 };
const juce::Colour kTitleText    { 0xffe8e8e8 };
const juce::Colour kMisclassMark { 0xffe74c3c };
const juce::Colour kAmbigMark    { 0xfff1c40f };
const juce::Colour kLowConfMark  { 0xff9b59b6 };

juce::String classLetter (int index)
{
    if (index == 0) return "A";
    if (index == 1) return "B";
    return juce::String (index + 1);
}

int classIndexForId (const std::vector<int>& labels, int classId)
{
    for (size_t i = 0; i < labels.size(); ++i)
        if (labels[i] == classId)
            return (int) i;
    return classId;
}

void parseLogProbaFromVar (const juce::var& lv, NbQdaLogProbaTrialsViz& out)
{
    out = {};
    if (! lv.isObject())
        return;
    out.ok = (bool) lv.getProperty ("ok", false);
    out.error = lv.getProperty ("error", juce::var()).toString();
    out.modelKey = lv.getProperty ("model_key", juce::var()).toString();
    out.evaluationDescription = lv.getProperty ("evaluation_description", juce::var()).toString();
    out.sklearnMethod = lv.getProperty ("sklearn", juce::var()).toString();
    out.nTrials = (int) lv.getProperty ("n_trials", 0);
    out.logProbaMin = (double) lv.getProperty ("log_proba_min", 0.0);
    out.logProbaMax = (double) lv.getProperty ("log_proba_max", 0.0);
    out.marginThresholdAmbiguous = (double) lv.getProperty ("margin_threshold_ambiguous", 0.0);

    const auto summary = lv.getProperty ("summary", juce::var());
    if (summary.isObject())
    {
        out.nMisclassified = (int) summary.getProperty ("n_misclassified", 0);
        out.nAmbiguous = (int) summary.getProperty ("n_ambiguous", 0);
        out.nLowConfidence = (int) summary.getProperty ("n_low_confidence", 0);
        out.meanMarginLog = (double) summary.getProperty ("mean_margin_log", 0.0);
    }

    if (const auto* labels = lv.getProperty ("class_labels", juce::var()).getArray())
        for (const auto& v : *labels)
            out.classLabels.push_back ((int) v);

    if (const auto* trials = lv.getProperty ("trials", juce::var()).getArray())
        for (const auto& tv : *trials)
        {
            NbQdaLogProbaTrial t;
            t.trialIndex = (int) tv.getProperty ("trial_index", 0);
            t.timeSec = (double) tv.getProperty ("time_sec", 0.0);
            t.trueClassId = (int) tv.getProperty ("true_class_id", 0);
            t.predictedClassId = (int) tv.getProperty ("predicted_class_id", 0);
            t.marginLog = (double) tv.getProperty ("margin_log", 0.0);
            t.maxLogProba = (double) tv.getProperty ("max_log_proba", 0.0);
            t.misclassified = (bool) tv.getProperty ("is_misclassified", false);
            t.ambiguous = (bool) tv.getProperty ("is_ambiguous", false);
            t.lowConfidence = (bool) tv.getProperty ("is_low_confidence", false);
            if (const auto* lp = tv.getProperty ("log_proba", juce::var()).getArray())
                for (const auto& p : *lp)
                    t.logProba.push_back ((double) p);
            out.trials.push_back (std::move (t));
        }
}

std::vector<int> displayTrialIndices (int nTrials)
{
    std::vector<int> idx;
    if (nTrials <= 0)
        return idx;
    const int nShow = juce::jmin (nTrials, kMaxDisplayTrials);
    idx.reserve ((size_t) nShow);
    for (int i = 0; i < nShow; ++i)
    {
        const int src = (nTrials <= kMaxDisplayTrials)
                            ? i
                            : (int) std::floor ((double) i * (double) (nTrials - 1) / (double) (nShow - 1));
        idx.push_back (src);
    }
    return idx;
}

juce::Colour logProbaCellColour (int classIdx, double value, double vmin, double vmax)
{
    const double span = juce::jmax (1e-9, vmax - vmin);
    const float t = juce::jlimit (0.0f, 1.0f, (float) ((value - vmin) / span));
    const auto base = NbQdaGaussianPlotComponent::colourForClass (classIdx);
    return base.withAlpha (0.12f + 0.82f * t);
}
} // namespace

//==============================================================================
NbQdaLogProbaPlotComponent::NbQdaLogProbaPlotComponent()
{
    setOpaque (true);
    emptyLabel_.setText (SignalStudioUtf8::str (u8"Train or Classify to display per-trial log-probabilities (sklearn predict_log_proba)."),
                         juce::dontSendNotification);
    emptyLabel_.setJustificationType (juce::Justification::centred);
    emptyLabel_.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
    emptyLabel_.setOpaque (true);
    emptyLabel_.setColour (juce::Label::backgroundColourId, kBgPlot);
    addAndMakeVisible (emptyLabel_);
}

void NbQdaLogProbaPlotComponent::setLogProbaData (const NbQdaLogProbaTrialsViz& data)
{
    data_ = data;
    emptyLabel_.setVisible (! data_.ok || data_.trials.empty());
    repaint();
}

bool NbQdaLogProbaPlotComponent::setFromJson (const juce::String& json)
{
    if (json.isEmpty()) { clear(); return false; }
    NbQdaLogProbaTrialsViz parsed;
    parseLogProbaFromVar (juce::JSON::parse (json), parsed);
    if (! parsed.ok) { clear(); return false; }
    setLogProbaData (parsed);
    return true;
}

void NbQdaLogProbaPlotComponent::clear()
{
    data_ = {};
    emptyLabel_.setVisible (true);
    repaint();
}

void NbQdaLogProbaPlotComponent::resized()
{
    emptyLabel_.setBounds (getLocalBounds().reduced (8));
}

void NbQdaLogProbaPlotComponent::paint (juce::Graphics& g)
{
    g.fillAll (kBgComponent);
    if (! data_.ok || data_.trials.empty())
        return;

    const int nCls = juce::jmax (1, (int) data_.classLabels.size());
    const auto dispIdx = displayTrialIndices ((int) data_.trials.size());
    if (dispIdx.empty())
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
    g.drawText ("LOG-PROBABILITIES PER TRIAL",
                plot.removeFromTop (14.0f).toNearestInt(),
                juce::Justification::centred, true);

    g.setFont (juce::FontOptions (11.0f));
    g.setColour (kAxisText);
    juce::String sub = data_.evaluationDescription.isNotEmpty()
                           ? data_.evaluationDescription
                           : SignalStudioUtf8::str (u8"sklearn predict_log_proba");
    if (data_.modelKey.isNotEmpty())
        sub << "  " << SignalStudioUtf8::str (u8"\u00b7") << "  " << data_.modelKey.toUpperCase();
    if (data_.trials.size() > (size_t) kMaxDisplayTrials)
        sub << "  (" << juce::String (kMaxDisplayTrials) << "/" << data_.trials.size() << " trials)";
    g.drawText (sub, plot.removeFromTop (13.0f).toNearestInt(), juce::Justification::centred, true);

    auto body = plot.reduced (6.0f, 4.0f);
    auto legend = body.removeFromRight (152.0f);
    body.removeFromRight (6.0f);

    const float labelColW = 28.0f;
    const float labelRowH = 16.0f;
    const float marginStripH = 18.0f;
    const float markerH = 8.0f;

    auto heatTop = body;
    heatTop.removeFromBottom (marginStripH + labelRowH + markerH);
    auto markerRow = body.removeFromBottom (markerH);
    auto xLabelRow = body.removeFromBottom (labelRowH);
    auto marginRow = body.removeFromBottom (marginStripH);
    auto heatArea = heatTop;
    heatArea.removeFromLeft (labelColW);

    g.setColour (kBgPlot);
    g.fillRect (heatArea);

    const int nShow = (int) dispIdx.size();
    const float cellW = heatArea.getWidth() / (float) nShow;
    const float cellH = heatArea.getHeight() / (float) nCls;
    const double vmin = data_.logProbaMin;
    const double vmax = data_.logProbaMax;

    double maxMargin = 1e-9;
    for (int src : dispIdx)
        maxMargin = juce::jmax (maxMargin, data_.trials[(size_t) src].marginLog);

    for (int row = 0; row < nCls; ++row)
    {
        const float rowY = heatArea.getY() + (float) row * cellH;
        g.setColour (NbQdaGaussianPlotComponent::colourForClass (row));
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (classLetter (row),
                    (int) (heatArea.getX() - labelColW), (int) rowY,
                    (int) labelColW - 2, (int) cellH,
                    juce::Justification::centredRight, true);

        for (int c = 0; c < nShow; ++c)
        {
            const auto& trial = data_.trials[(size_t) dispIdx[(size_t) c]];
            const float colX = heatArea.getX() + (float) c * cellW;
            juce::Rectangle<float> cell (colX, rowY, cellW, cellH);

            double val = 0.0;
            if (row < (int) trial.logProba.size())
                val = trial.logProba[(size_t) row];

            g.setColour (logProbaCellColour (row, val, vmin, vmax));
            g.fillRect (cell.reduced (0.5f));

            const int trueIdx = classIndexForId (data_.classLabels, trial.trueClassId);
            if (row == trueIdx)
            {
                g.setColour (juce::Colours::white.withAlpha (0.85f));
                g.drawRect (cell.reduced (1.0f), 1.0f);
            }

            if (cellW > 22.0f && cellH > 14.0f)
            {
                g.setFont (juce::FontOptions (10.0f));
                g.setColour (kTitleText.withAlpha (0.9f));
                g.drawText (juce::String (val, 1),
                            cell.reduced (1.0f).toNearestInt(),
                            juce::Justification::centred, true);
            }
        }
    }

    g.setColour (kBorderInner);
    g.drawRect (heatArea, 1.0f);

    for (int c = 0; c < nShow; ++c)
    {
        const auto& trial = data_.trials[(size_t) dispIdx[(size_t) c]];
        const float colX = heatArea.getX() + ((float) c + 0.5f) * cellW;

        if (trial.misclassified)
        {
            g.setColour (kMisclassMark);
            g.fillEllipse (colX - 3.0f, markerRow.getY() + 1.0f, 6.0f, 6.0f);
        }
        else if (trial.ambiguous)
        {
            g.setColour (kAmbigMark);
            g.fillEllipse (colX - 3.0f, markerRow.getY() + 1.0f, 6.0f, 6.0f);
        }
        else if (trial.lowConfidence)
        {
            g.setColour (kLowConfMark);
            g.fillEllipse (colX - 3.0f, markerRow.getY() + 1.0f, 6.0f, 6.0f);
        }

        const float mFrac = (float) (trial.marginLog / maxMargin);
        g.setColour (SignalProcessorColours::cyan().withAlpha (0.35f + 0.55f * mFrac));
        g.fillRect (colX - cellW * 0.4f, marginRow.getY() + 2.0f, cellW * 0.8f, marginRow.getHeight() - 4.0f);

        if (c % juce::jmax (1, nShow / 8) == 0 || c == nShow - 1)
        {
            g.setColour (kAxisText);
            g.setFont (juce::FontOptions (10.0f));
            g.drawText (juce::String (trial.trialIndex),
                        (int) (colX - cellW * 0.5f), (int) xLabelRow.getY(),
                        (int) cellW, (int) xLabelRow.getHeight(),
                        juce::Justification::centred, true);
        }
    }

    g.setColour (kAxisText);
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Trial index", (int) heatArea.getX(), (int) xLabelRow.getY(),
                (int) heatArea.getWidth(), (int) xLabelRow.getHeight(),
                juce::Justification::centred, true);
    g.drawText ("log P(class | trial)",
                (int) (chartFrame.getX() + 4), (int) heatArea.getCentreY() - 40,
                18, 80, juce::Justification::centred, true);

    g.setColour (juce::Colour (0xcc141414));
    g.fillRoundedRectangle (legend, 4.0f);
    g.setColour (juce::Colour (0xff5a5a5a));
    g.drawRoundedRectangle (legend, 4.0f, 1.0f);

    auto leg = legend.reduced (8.0f);
    g.setColour (kTitleText);
    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText ("Summary", leg.removeFromTop (12.0f).toNearestInt(), juce::Justification::centredLeft, true);
    g.setFont (juce::FontOptions (11.0f));
    g.setColour (kAxisText);
    auto line = [&] (const juce::String& s) {
        g.drawText (s, leg.removeFromTop (11.0f).toNearestInt(), juce::Justification::centredLeft, true);
    };
    line ("Misclassified: " + juce::String (data_.nMisclassified));
    line ("Ambiguous: " + juce::String (data_.nAmbiguous));
    line ("Low confidence: " + juce::String (data_.nLowConfidence));
    line ("Mean margin: " + juce::String (data_.meanMarginLog, 2));
    leg.removeFromTop (6.0f);
    g.setColour (kMisclassMark); g.fillEllipse (leg.getX(), leg.getY() + 2, 6, 6);
    g.setColour (kTitleText);
    g.drawText ("Misclassified", leg.removeFromTop (12.0f).withTrimmedLeft (10.0f).toNearestInt(),
                juce::Justification::centredLeft, true);
    g.setColour (kAmbigMark); g.fillEllipse (leg.getX(), leg.getY() + 2, 6, 6);
    g.drawText ("Ambiguous (margin)", leg.removeFromTop (12.0f).withTrimmedLeft (10.0f).toNearestInt(),
                juce::Justification::centredLeft, true);
    g.setColour (kLowConfMark); g.fillEllipse (leg.getX(), leg.getY() + 2, 6, 6);
    g.drawText ("Low max log-proba", leg.removeFromTop (12.0f).withTrimmedLeft (10.0f).toNearestInt(),
                juce::Justification::centredLeft, true);
    leg.removeFromTop (4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.drawRect (juce::Rectangle<float> (leg.getX(), leg.getY() + 3.0f, 8.0f, 8.0f), 1.0f);
    g.setColour (kTitleText);
    g.drawText ("True class cell", leg.removeFromTop (12.0f).withTrimmedLeft (10.0f).toNearestInt(),
                juce::Justification::centredLeft, true);
}
