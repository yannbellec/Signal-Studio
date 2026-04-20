#include "Map2DWindow.h"
#include "../DebugLog.h"
#include "Recording.h"
#include "SignalProcessor.h"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <functional>
#include <limits>
#include <vector>

/** Compact checkbox + "Absolute" label; matches Percentile clip caption (8 pt italic, grey). */
class Map2DWindow::ContentComponent::TopoAbsoluteScaleControl final : public juce::Component
{
public:
    std::function<void(bool)> onStateChanged;

    void setToggleState(bool on, juce::NotificationType notify)
    {
        const bool changed = (on_ != on);
        if (!changed && notify == juce::dontSendNotification)
            return;
        on_ = on;
        repaint();
        if (changed && notify != juce::dontSendNotification && onStateChanged)
            onStateChanged(on_);
    }

    bool getToggleState() const noexcept { return on_; }

    void mouseDown(const juce::MouseEvent&) override { setToggleState(!on_, juce::sendNotificationSync); }

    void paint(juce::Graphics& g) override
    {
        auto* cc = dynamic_cast<Map2DWindow::ContentComponent*>(getParentComponent());
        const auto pv = cc != nullptr ? cc->getVisualPreset() : Map2DWindow::ContentComponent::VisualPreset::Dark;
        const bool cream = pv == Map2DWindow::ContentComponent::VisualPreset::Cream;
        const bool white = pv == Map2DWindow::ContentComponent::VisualPreset::White;

        auto full = getLocalBounds().toFloat();
        constexpr float boxSz = 7.0f;
        constexpr float gap = 4.0f;
        auto boxR = juce::Rectangle<float>(full.getX(), full.getCentreY() - boxSz * 0.5f, boxSz, boxSz);
        const auto fg = white ? juce::Colour(0xff2a2a2a).withAlpha(0.9f)
                              : cream ? juce::Colour(0xff5c534c).withAlpha(0.9f)
                                      : juce::Colour(0xff7d7d7d).withAlpha(0.88f);
        g.setColour(fg);
        g.drawRoundedRectangle(boxR, 1.0f, 1.0f);
        if (on_)
        {
            juce::Path chk;
            chk.startNewSubPath(boxR.getX() + 1.5f, boxR.getCentreY() - 0.2f);
            chk.lineTo(boxR.getCentreX() - 0.2f, boxR.getBottom() - 1.8f);
            chk.lineTo(boxR.getRight() - 1.2f, boxR.getY() + 1.6f);
            g.strokePath(chk, juce::PathStrokeType(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        juce::Font cap(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 8.0f, juce::Font::italic));
        g.setFont(cap);
        g.setColour(fg);
        auto textR = full.withTrimmedLeft(boxSz + gap);
        g.drawText("Absolute", textR, juce::Justification::centredLeft, true);
    }

private:
    bool on_ = false;
};

static void logToStderr(const juce::String& msg)
{
    std::fprintf(stderr, "%s\n", msg.toRawUTF8());
    std::fflush(stderr);
}

static void logToFile(const juce::String& msg)
{
    const auto line = juce::Time::getCurrentTime().toString(true, true) + "  " + msg + "\n";

    auto file = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                    .getChildFile("SignalStudio_2DMap.log");
    if (file.appendText(line))
        return;

    // Fallback if Documents isn't writable
    auto tmp = juce::File::getSpecialLocation(juce::File::tempDirectory)
                   .getChildFile("SignalStudio_2DMap.log");
    (void) tmp.appendText(line);
}

static void log2D(const juce::String& msg)
{
    logToStderr("[2D MAP] " + msg);
    logToFile("[2D MAP] " + msg);
}

/** Même contenu que log2D + ligne dans le journal global de l’app (signal_studio_debug.log / DBG_TO_FILE). */
static void map2dDualLog(const juce::String& msg)
{
    DBG_TO_FILE("[Map2D] " << msg);
    log2D(msg);
}

/** XY déjà présents sur Recording (BIDS electrodes.tsv, etc.) : priorité sur ElectrodeRegistry. */
static bool map2dUseRecordingTopoXY (const std::vector<char>* flg,
                                       const std::vector<float>* xs,
                                       const std::vector<float>* ys,
                                       int n,
                                       int i)
{
    if (flg == nullptr || xs == nullptr || ys == nullptr)
        return false;
    if (i < 0 || i >= n)
        return false;
    if (i >= (int)flg->size() || i >= (int)xs->size() || i >= (int)ys->size())
        return false;
    if ((*flg)[(size_t)i] == 0)
        return false;
    const float x = (*xs)[(size_t)i];
    const float y = (*ys)[(size_t)i];
    return std::isfinite(x) && std::isfinite(y);
}

/** Clic maintenu + glisser vertical : haut augmente, bas diminue (Step / Window crantés, Diffusion continu). */
namespace TransportKnobDrag
{
    /** Step / Window : plus le chiffre est grand, moins un cran change souvent (moins de FFT/recalculs). */
    static constexpr float kPixelsPerStep = 28.0f;
    /** IDW power knob (4 steps): vertical drag threshold per step. */
    static constexpr float kPixelsPerIdwPowerStep = 22.0f;
    static constexpr float kDiffusionPixelsForFullRange = 130.0f;
    static constexpr float kFineAdjustScale = 0.32f;
}

/** Géométrie alignée sur ContentComponent::paint et Map2DWindow::mouseDown (boutons + barre progression). */
namespace TransportStrip
{
    static constexpr int navBandHeight = Map2DWindow::ContentComponent::transportNavBandHeight;

    static constexpr int smallBtn = 20;
    static constexpr int playBtn = 26;
    static constexpr int btnGap = 6;
    static constexpr int rightPad = 14;
    static constexpr int progressBarH = 3;
    static constexpr int progressBarGapBelowButtons = 7;
    static constexpr int progressHitPadY = 5;

    static int btnTotalW() { return smallBtn * 4 + playBtn + btnGap * 4; }

    static int navStartX(int areaRight) { return areaRight - rightPad - btnTotalW(); }

    static void navButtonYs(int stripY, int stripH, int& y0Small, int& yPlay)
    {
        y0Small = stripY + (stripH - smallBtn) / 2;
        yPlay = stripY + (stripH - playBtn) / 2;
    }

    static int rowBottomAfterNavButtons(int stripY, int stripH)
    {
        int y0, yp;
        navButtonYs(stripY, stripH, y0, yp);
        return juce::jmax(y0 + smallBtn, yp + playBtn);
    }

    static juce::Rectangle<int> progressBarVisualRect(int areaRight, int stripY, int stripH)
    {
        const int sx = navStartX(areaRight);
        const int tw = btnTotalW();
        const int barY = rowBottomAfterNavButtons(stripY, stripH) + progressBarGapBelowButtons;
        return { sx, barY, tw, progressBarH };
    }

    static juce::Rectangle<int> progressBarHitRect(int areaRight, int stripY, int stripH)
    {
        auto v = progressBarVisualRect(areaRight, stripY, stripH);
        return v.withTrimmedTop(-progressHitPadY).withTrimmedBottom(-progressHitPadY);
    }

    static int frameIndexFromProgressX(int localX, int areaRight, int lastFrameIndex)
    {
        if (lastFrameIndex < 1)
            return 0;
        const int sx = navStartX(areaRight);
        const int tw = btnTotalW();
        const float t = juce::jlimit(0.0f, 1.0f, (float)(localX - sx) / (float)tw);
        return juce::jlimit(0, lastFrameIndex, juce::roundToInt((double)t * (double)lastFrameIndex));
    }
} // namespace TransportStrip

namespace AnalysisWindowKnob
{
    static constexpr double kStepSec = 0.5;
    static constexpr double kMinSec = 0.5;
    static constexpr int kNumSteps = 8;
    static constexpr int kMaxStepIndex = kNumSteps - 1;

    static double indexToSeconds(int idx)
    {
        idx = juce::jlimit(0, kMaxStepIndex, idx);
        return kMinSec + (double)idx * kStepSec;
    }

    static int secondsToNearestStepIndex(double seconds)
    {
        const int idx = juce::roundToInt((seconds - kMinSec) / kStepSec);
        return juce::jlimit(0, kMaxStepIndex, idx);
    }

    static juce::String formatUiDuration(int stepIndex)
    {
        const double sec = indexToSeconds(stepIndex);
        if (sec < 1.0 - 1.0e-9)
            return juce::String::formatted("%.0f ms", sec * 1000.0);
        return juce::String::formatted("%.1f s", sec);
    }

    /** Angle pointeur : min (gauche-bas) → max (droite-bas), 8 positions. */
    static constexpr float kAngleMin = -2.55f;
    static constexpr float kAngleMax = 2.55f;

    static float stepIndexToPointerAngle(int idx)
    {
        idx = juce::jlimit(0, kMaxStepIndex, idx);
        const float t = (kMaxStepIndex > 0) ? ((float)idx / (float)kMaxStepIndex) : 0.0f;
        return kAngleMin + (kAngleMax - kAngleMin) * t;
    }

    /** Angle pointeur aligné sur la position souris, borné à l'arc du knob (rotation « vraie »). */
    static float clampedPointerAngleRad(float mx, float my, float cx, float cy)
    {
        return juce::jlimit(kAngleMin, kAngleMax, std::atan2(mx - cx, cy - my));
    }

    static int pointToStepIndex(float mx, float my, float cx, float cy)
    {
        const float ang = clampedPointerAngleRad(mx, my, cx, cy);
        const float t = (ang - kAngleMin) / (kAngleMax - kAngleMin);
        const float tClamped = juce::jlimit(0.0f, 1.0f, t);
        return juce::jlimit(0, kMaxStepIndex, juce::roundToInt((double)tClamped * (double)kMaxStepIndex));
    }

    static constexpr int kKnobRadius = 17;
    static constexpr int kKnobHitExtra = 8;
    static constexpr int kInterKnobGap = 30;
    /** Marge haute de la rangée ; bande réservée à la boîte valeur ; entre boîte et cercle. */
    static constexpr int kBadgeTopMargin = 5;
    /** Hauteur réservée pour la petite boîte valeur (compacte). */
    static constexpr int kValueBadgeBandH = 12;
    /** Espace entre le bas de la boîte valeur et le haut du cercle du knob. */
    static constexpr int kGapValueBoxToKnob = 10;

    static int knobCenterY(int knobRowY, int knobRowH)
    {
        juce::ignoreUnused(knobRowH);
        return knobRowY + kBadgeTopMargin + kValueBadgeBandH + kGapValueBoxToKnob + kKnobRadius;
    }

    /** Knob Step (gauche) : pas d'avancement en ms. */
    static juce::Point<int> knobCenterStep(int stripX, int knobRowY, int knobRowH)
    {
        const int cx = stripX + 16 + kKnobRadius;
        const int cy = knobCenterY(knobRowY, knobRowH);
        return juce::Point<int>(cx, cy);
    }

    /** Knob Window (droite du Step). */
    static juce::Point<int> knobCenterWindow(int stripX, int knobRowY, int knobRowH)
    {
        const auto s = knobCenterStep(stripX, knobRowY, knobRowH);
        return juce::Point<int>(s.x + 2 * kKnobRadius + kInterKnobGap, s.y);
    }

    static juce::Rectangle<int> knobHitRectStep(int stripX, int knobRowY, int knobRowH)
    {
        const auto c = knobCenterStep(stripX, knobRowY, knobRowH);
        const int ext = kKnobRadius + kKnobHitExtra;
        return juce::Rectangle<int>(c.x - ext, c.y - ext, ext * 2, ext * 2);
    }

    static juce::Rectangle<int> knobHitRectWindow(int stripX, int knobRowY, int knobRowH)
    {
        const auto c = knobCenterWindow(stripX, knobRowY, knobRowH);
        const int ext = kKnobRadius + kKnobHitExtra;
        return juce::Rectangle<int>(c.x - ext, c.y - ext, ext * 2, ext * 2);
    }
} // namespace AnalysisWindowKnob

namespace AnalysisStepKnob
{
    static constexpr int kMinMs = 50;
    static constexpr int kStepMs = 50;
    static constexpr int kMaxMs = 500;
    static constexpr int kNumSteps = (kMaxMs - kMinMs) / kStepMs + 1;
    static constexpr int kMaxStepIndex = kNumSteps - 1;

    static int indexToMs(int idx)
    {
        idx = juce::jlimit(0, kMaxStepIndex, idx);
        return kMinMs + idx * kStepMs;
    }

    static int samplesToNearestStepIndex(int stepSamples, int sampleRate)
    {
        if (sampleRate < 1)
            return 1;
        const double ms = (double)stepSamples / (double)sampleRate * 1000.0;
        const int idx = juce::roundToInt((ms - (double)kMinMs) / (double)kStepMs);
        return juce::jlimit(0, kMaxStepIndex, idx);
    }

    static juce::String formatUiMs(int stepIndex)
    {
        return juce::String(indexToMs(stepIndex)) + " ms";
    }

    static constexpr float kAngleMin = -2.55f;
    static constexpr float kAngleMax = 2.55f;

    static float stepIndexToPointerAngle(int idx)
    {
        idx = juce::jlimit(0, kMaxStepIndex, idx);
        const float t = (kMaxStepIndex > 0) ? ((float)idx / (float)kMaxStepIndex) : 0.0f;
        return kAngleMin + (kAngleMax - kAngleMin) * t;
    }

    static float clampedPointerAngleRad(float mx, float my, float cx, float cy)
    {
        return juce::jlimit(kAngleMin, kAngleMax, std::atan2(mx - cx, cy - my));
    }

    static int pointToStepIndex(float mx, float my, float cx, float cy)
    {
        const float ang = clampedPointerAngleRad(mx, my, cx, cy);
        const float t = (ang - kAngleMin) / (kAngleMax - kAngleMin);
        const float tClamped = juce::jlimit(0.0f, 1.0f, t);
        return juce::jlimit(0, kMaxStepIndex, juce::roundToInt((double)tClamped * (double)kMaxStepIndex));
    }
} // namespace AnalysisStepKnob

/** IDW ε sur [0,01 ; 0,30] : variation continue, même arc angulaire que les knobs Step/Window. */
namespace AnalysisDiffusionKnob
{
    static constexpr float kEpsilonMin = 0.01f;
    static constexpr float kEpsilonMax = 0.30f;
    static constexpr int kKnobRadius = 11;
    static constexpr int kKnobHitExtra = 6;
    static constexpr int kGapAfterPresets = 16;

    static float pointerAngleFromEpsilon(float eps)
    {
        eps = juce::jlimit(kEpsilonMin, kEpsilonMax, eps);
        const float t = (kEpsilonMax > kEpsilonMin) ? ((eps - kEpsilonMin) / (kEpsilonMax - kEpsilonMin)) : 0.0f;
        return AnalysisWindowKnob::kAngleMin
               + (AnalysisWindowKnob::kAngleMax - AnalysisWindowKnob::kAngleMin) * t;
    }

    static float epsilonFromPointerAngle(float ang)
    {
        ang = juce::jlimit(AnalysisWindowKnob::kAngleMin, AnalysisWindowKnob::kAngleMax, ang);
        const float den = AnalysisWindowKnob::kAngleMax - AnalysisWindowKnob::kAngleMin;
        const float t = (std::abs(den) > 1.0e-6f) ? ((ang - AnalysisWindowKnob::kAngleMin) / den) : 0.0f;
        return juce::jlimit(kEpsilonMin, kEpsilonMax, kEpsilonMin + t * (kEpsilonMax - kEpsilonMin));
    }

    static juce::String formatUiEpsilon(float eps)
    {
        return juce::String(juce::jlimit(kEpsilonMin, kEpsilonMax, eps), 2);
    }
} // namespace AnalysisDiffusionKnob

/** IDW puissance p ∈ {1,2,3,4} : crans 0..3, même taille / arc que le petit knob Diffusion. */
namespace AnalysisIdwPowerKnob
{
    static constexpr int kNumSteps = 4;
    static constexpr int kMaxStepIndex = kNumSteps - 1;
    static constexpr int kKnobRadius = 11;
    static constexpr int kKnobHitExtra = 6;
    static constexpr int kGapAfterDiffusionKnob = 14;

    static int stepIndexToPower(int idx)
    {
        return juce::jlimit(1, 4, juce::jlimit(0, kMaxStepIndex, idx) + 1);
    }

    static int powerToStepIndex(int p)
    {
        return juce::jlimit(0, kMaxStepIndex, p - 1);
    }

    static float stepIndexToPointerAngle(int idx)
    {
        idx = juce::jlimit(0, kMaxStepIndex, idx);
        const float t = (kMaxStepIndex > 0) ? ((float)idx / (float)kMaxStepIndex) : 0.0f;
        return AnalysisWindowKnob::kAngleMin + (AnalysisWindowKnob::kAngleMax - AnalysisWindowKnob::kAngleMin) * t;
    }

    static int pointToStepIndex(float mx, float my, float cx, float cy)
    {
        const float ang = AnalysisWindowKnob::clampedPointerAngleRad(mx, my, cx, cy);
        const float den = AnalysisWindowKnob::kAngleMax - AnalysisWindowKnob::kAngleMin;
        const float t = (std::abs(den) > 1.0e-6f) ? ((ang - AnalysisWindowKnob::kAngleMin) / den) : 0.0f;
        const float tClamped = juce::jlimit(0.0f, 1.0f, t);
        return juce::jlimit(0, kMaxStepIndex, juce::roundToInt((double)tClamped * (double)kMaxStepIndex));
    }

    static juce::String formatUiPower(int powerOneToFour)
    {
        const int p = juce::jlimit(1, 4, powerOneToFour);
        return juce::String(p);
    }
} // namespace AnalysisIdwPowerKnob

template <typename AngleFn>
static void paintRoundTransportKnob(juce::Graphics& g, float cx, float cy, int numSteps, int selectedIdx,
                                    float pointerRad, AngleFn&& angleForStepIndex, bool lightChrome, bool whiteChrome)
{
    const float r = (float)AnalysisWindowKnob::kKnobRadius;
    if (!lightChrome)
    {
        g.setColour(juce::Colour(0xff161616));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff353535));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    else if (whiteChrome)
    {
        g.setColour(juce::Colour(0xffe4e4e4));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xffa6a6a6));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    else
    {
        g.setColour(juce::Colour(0xfff3ebe2));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xffc9bfb2));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }

    for (int i = 0; i < numSteps; ++i)
    {
        const float a = angleForStepIndex(i);
        const float tx = cx + std::sin(a) * (r + 3.0f);
        const float ty = cy - std::cos(a) * (r + 3.0f);
        const juce::Colour tick = !lightChrome ? juce::Colour(0xff4a4a4a)
                                               : whiteChrome ? juce::Colour(0xff6a6a6a)
                                                             : juce::Colour(0xff7a6f62);
        g.setColour(tick.withAlpha(i == selectedIdx ? 0.95f : 0.35f));
        g.fillEllipse(tx - 1.2f, ty - 1.2f, 2.4f, 2.4f);
    }

    const float x1 = cx + std::sin(pointerRad) * (r * 0.32f);
    const float y1 = cy - std::cos(pointerRad) * (r * 0.32f);
    const float x2 = cx + std::sin(pointerRad) * (r * 0.90f);
    const float y2 = cy - std::cos(pointerRad) * (r * 0.90f);
    if (!lightChrome)
    {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f);
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.drawLine(x1, y1, x2, y2, 1.35f);
    }
    else if (whiteChrome)
    {
        g.setColour(juce::Colour(0xffc8c8c8).withAlpha(0.65f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f);
        g.setColour(juce::Colour(0xff1a1a1a).withAlpha(0.94f));
        g.drawLine(x1, y1, x2, y2, 1.35f);
    }
    else
    {
        g.setColour(juce::Colour(0xffe8dfd5).withAlpha(0.65f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f);
        g.setColour(juce::Colour(0xff2c2620).withAlpha(0.92f));
        g.drawLine(x1, y1, x2, y2, 1.35f);
    }
}

/** Knob cranté avec rayon réduit (identique au grand, échelle lignes / pastilles). */
template <typename AngleFn>
static void paintRoundSmallTransportKnob(juce::Graphics& g, float cx, float cy, float knobRadius, int numSteps,
                                         int selectedIdx, float pointerRad, AngleFn&& angleForStepIndex, bool lightChrome,
                                         bool whiteChrome)
{
    const float r = knobRadius;
    const float lineScale = r / (float)AnalysisWindowKnob::kKnobRadius;
    const float tickR = 1.15f * lineScale;
    if (!lightChrome)
    {
        g.setColour(juce::Colour(0xff161616));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff353535));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    else if (whiteChrome)
    {
        g.setColour(juce::Colour(0xffe4e4e4));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xffa6a6a6));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    else
    {
        g.setColour(juce::Colour(0xfff3ebe2));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xffc9bfb2));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }

    for (int i = 0; i < numSteps; ++i)
    {
        const float a = angleForStepIndex(i);
        const float tx = cx + std::sin(a) * (r + 3.0f * lineScale);
        const float ty = cy - std::cos(a) * (r + 3.0f * lineScale);
        const juce::Colour tick = !lightChrome ? juce::Colour(0xff4a4a4a)
                                               : whiteChrome ? juce::Colour(0xff6a6a6a)
                                                             : juce::Colour(0xff7a6f62);
        g.setColour(tick.withAlpha(i == selectedIdx ? 0.95f : 0.35f));
        g.fillEllipse(tx - tickR, ty - tickR, tickR * 2.0f, tickR * 2.0f);
    }

    const float x1 = cx + std::sin(pointerRad) * (r * 0.32f);
    const float y1 = cy - std::cos(pointerRad) * (r * 0.32f);
    const float x2 = cx + std::sin(pointerRad) * (r * 0.90f);
    const float y2 = cy - std::cos(pointerRad) * (r * 0.90f);
    if (!lightChrome)
    {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f * lineScale);
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.drawLine(x1, y1, x2, y2, 1.35f * lineScale);
    }
    else if (whiteChrome)
    {
        g.setColour(juce::Colour(0xffc8c8c8).withAlpha(0.65f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f * lineScale);
        g.setColour(juce::Colour(0xff1a1a1a).withAlpha(0.94f));
        g.drawLine(x1, y1, x2, y2, 1.35f * lineScale);
    }
    else
    {
        g.setColour(juce::Colour(0xffe8dfd5).withAlpha(0.65f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f * lineScale);
        g.setColour(juce::Colour(0xff2c2620).withAlpha(0.92f));
        g.drawLine(x1, y1, x2, y2, 1.35f * lineScale);
    }
}

/** Même style que le knob transport mais sans crans (cercle + aiguille seulement). */
static void paintSmoothTransportKnob(juce::Graphics& g, float cx, float cy, float knobRadius, float pointerRad,
                                     bool lightChrome, bool whiteChrome)
{
    const float r = knobRadius;
    const float lineScale = r / (float)AnalysisWindowKnob::kKnobRadius;
    if (!lightChrome)
    {
        g.setColour(juce::Colour(0xff161616));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xff353535));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    else if (whiteChrome)
    {
        g.setColour(juce::Colour(0xffe4e4e4));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xffa6a6a6));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }
    else
    {
        g.setColour(juce::Colour(0xfff3ebe2));
        g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
        g.setColour(juce::Colour(0xffc9bfb2));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 1.0f);
    }

    const float x1 = cx + std::sin(pointerRad) * (r * 0.32f);
    const float y1 = cy - std::cos(pointerRad) * (r * 0.32f);
    const float x2 = cx + std::sin(pointerRad) * (r * 0.90f);
    const float y2 = cy - std::cos(pointerRad) * (r * 0.90f);
    if (!lightChrome)
    {
        g.setColour(juce::Colours::black.withAlpha(0.35f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f * lineScale);
        g.setColour(juce::Colours::white.withAlpha(0.88f));
        g.drawLine(x1, y1, x2, y2, 1.35f * lineScale);
    }
    else if (whiteChrome)
    {
        g.setColour(juce::Colour(0xffc8c8c8).withAlpha(0.65f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f * lineScale);
        g.setColour(juce::Colour(0xff1a1a1a).withAlpha(0.94f));
        g.drawLine(x1, y1, x2, y2, 1.35f * lineScale);
    }
    else
    {
        g.setColour(juce::Colour(0xffe8dfd5).withAlpha(0.65f));
        g.drawLine(x1 + 0.6f, y1 + 0.6f, x2 + 0.6f, y2 + 0.6f, 1.65f * lineScale);
        g.setColour(juce::Colour(0xff2c2620).withAlpha(0.92f));
        g.drawLine(x1, y1, x2, y2, 1.35f * lineScale);
    }
}

/** Valeur courante : petite boîte centrée au-dessus du knob, fond uni. */
static void paintKnobValueBadge(juce::Graphics& g, float knobCx, float knobCy, float knobR, const juce::String& valueText,
                                bool lightChrome, bool whiteChrome)
{
#if JUCE_MAC
    const juce::String elegantFace("Didot");
#else
    const juce::String elegantFace("Georgia");
#endif
    juce::Font f(juce::FontOptions(elegantFace, 7.0f, juce::Font::plain));
    g.setFont(f);
    const int tw = juce::GlyphArrangement::getStringWidthInt(f, valueText);
    constexpr float padX = 3.5f;
    constexpr float padY = 1.5f;
    const float h = f.getHeight() + padY * 2.0f;
    const float w = (float)juce::jmax(tw, 16) + padX * 2.0f;
    constexpr float corner = 2.5f;
    const float gap = (float)AnalysisWindowKnob::kGapValueBoxToKnob;
    const float knobTop = knobCy - knobR;
    const float bottom = knobTop - gap;
    const float top = bottom - h;
    const juce::Rectangle<float> rect(knobCx - w * 0.5f, top, w, h);

    if (lightChrome)
    {
        if (whiteChrome)
        {
            g.setColour(juce::Colour(0xfff2f2f2));
            g.fillRoundedRectangle(rect, corner);
            g.setColour(juce::Colour(0xffb0b0b0).withAlpha(0.5f));
            g.drawRoundedRectangle(rect, corner, 0.55f);
            g.setColour(juce::Colour(0xff2c2c2c).withAlpha(0.94f));
        }
        else
        {
            g.setColour(juce::Colour(0xffe8dfd4));
            g.fillRoundedRectangle(rect, corner);
            g.setColour(juce::Colour(0xffb8a99a).withAlpha(0.55f));
            g.drawRoundedRectangle(rect, corner, 0.55f);
            g.setColour(juce::Colour(0xff3d3630).withAlpha(0.92f));
        }
    }
    else
    {
        g.setColour(juce::Colour(0xff343434));
        g.fillRoundedRectangle(rect, corner);
        g.setColour(juce::Colour(0xffe6e6e6).withAlpha(0.42f));
        g.drawRoundedRectangle(rect, corner, 0.55f);
        g.setColour(juce::Colour(0xfff0f0f0).withAlpha(0.9f));
    }
    g.drawText(valueText, rect.reduced(1.0f, 0.0f), juce::Justification::centred, true);
}

/** Libellé du paramètre sous le knob, police fine. */
static void paintKnobCaptionUnder(juce::Graphics& g, float knobCx, float knobCy, float knobR, const juce::String& title,
                                  bool lightChrome, bool whiteChrome)
{
    const float y = knobCy + knobR + 2.0f;
    juce::Font cap(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 8.0f, juce::Font::italic));
    g.setFont(cap);
    g.setColour(lightChrome ? (whiteChrome ? juce::Colour(0xff3a3a3a).withAlpha(0.92f)
                                           : juce::Colour(0xff6b6258).withAlpha(0.9f))
                            : juce::Colour(0xff7d7d7d).withAlpha(0.88f));
    constexpr float boxW = 76.0f;
    g.drawText(title, juce::Rectangle<float>(knobCx - boxW * 0.5f, y, boxW, 12.0f), juce::Justification::centred, true);
}

/** EMA si smoothing vue desactive ; avec smoothing 60 Hz, seul le lerp amortit (evite double lag). */
static constexpr float kAlphaDisplayEmaInertia = 0.8f;
static constexpr float kAlphaDisplayEmaReact = 0.2f;

static juce::String formatTimeMMSSmmm(double sec)
{
    const bool neg = sec < 0.0;
    if (neg)
        sec = -sec;

    const int64_t msTotal = (int64_t)juce::roundToInt(sec * 1000.0);
    const int64_t totalS = msTotal / 1000;
    const int64_t ms = msTotal % 1000;
    const int64_t m = totalS / 60;
    const int64_t s = totalS % 60;
    auto t = juce::String::formatted("%02lld:%02lld.%03lld", (long long)m, (long long)s, (long long)ms);
    return neg ? ("-" + t) : t;
}

static float computeBandPowerDb(const float* data,
                                int nSamples,
                                double sampleRate,
                                float bandLow,
                                float bandHigh)
{
    if (data == nullptr || nSamples <= 0 || sampleRate <= 0.0)
        return 0.0f;

    // Copies : retrait du DC (moyenne) avant FFT pour limiter fuite spectrale du offset / lente dérive ;
    // puis Hanning + FFT dans calculateFFTComplex.
    std::vector<float> windowSamples;
    windowSamples.assign(data, data + nSamples);
    double sum = 0.0;
    for (float v : windowSamples)
        sum += (double)v;
    const float mean = (float)(sum / (double)windowSamples.size());
    for (float& v : windowSamples)
        v -= mean;

    auto spec = SignalProcessor::calculateFFTComplex(windowSamples);
    if (spec.empty())
        return 0.0f;

    // spec = demi-spectre 0..Nyquist ; n = FFT taille virtuelle.
    const int n = (int)spec.size() * 2;
    if (n <= 0)
        return 0.0f;

    double powerSum = 0.0;
    for (int bin = 0; bin < (int)spec.size(); ++bin)
    {
        const float f = (float)bin * (float)sampleRate / (float)n;
        if (f >= bandLow && f <= bandHigh)
        {
            const float re = spec[(size_t)bin].real();
            const float im = spec[(size_t)bin].imag();
            powerSum += (double)re * (double)re + (double)im * (double)im;
        }
    }

    const float P = (float)powerSum;
    return 10.0f * std::log10(P + 1.0e-10f);
}

/** Variance d'échantillon sur un sous-échantillonnage (borné) pour rester rapide sur longs fichiers. */
static float computeSampleVarianceSubsampled(const std::vector<float>& samples)
{
    if (samples.size() < 2)
        return std::numeric_limits<float>::quiet_NaN();

    const size_t n = samples.size();
    constexpr size_t kMaxPoints = 65536;
    const size_t stride = (n <= kMaxPoints) ? 1 : (n + kMaxPoints - 1) / kMaxPoints;

    size_t count = 0;
    double mean = 0.0;
    double m2 = 0.0;
    for (size_t i = 0; i < n; i += stride)
    {
        const float x = samples[i];
        if (!std::isfinite(x))
            continue;
        ++count;
        const double dx = (double)x - mean;
        mean += dx / (double)count;
        const double dx2 = (double)x - mean;
        m2 += dx * dx2;
    }

    if (count < 2)
        return std::numeric_limits<float>::quiet_NaN();
    return (float)(m2 / (double)(count - 1));
}

/**
 * Graduations sphériques (convention Resources/electrode_registry.json _meta) :
 * θ = colatitude depuis le sommet (vertex), φ = azimut (CCW depuis le nez, vu de dessus).
 * La grille 2D utilise la projection azimuthale équidistante ; le cercle unité ≈ bord scalp (θ≈90°).
 */
static void drawSphericalTopoAngularGraduations(juce::Graphics& g, float cx, float cy, float topoScale,
                                                const juce::Colour& topoInk, bool white, bool cream)
{
    if (topoScale < 8.0f)
        return;

    const float pi = juce::MathConstants<float>::pi;
    const float lineA = white ? 0.36f : cream ? 0.34f : 0.44f;
    const float ringA = lineA * 0.5f;
    const float labA = white ? 0.52f : cream ? 0.5f : 0.68f;

    juce::Font tickF(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 6.75f, juce::Font::plain));
    g.setFont(tickF);

    const float R = topoScale;
    /** Ligne θ sous le cercle : léger décalage sous le bord bas (gy = −R). */
    constexpr float kThetaBelowHeadGap = 5.0f;
    /** Demi-largeur approximative du libellé «φ=…°» pour placer le centre hors du disque sans doubler l’écart. */
    constexpr float kPhiLabelHalfW = 16.0f;

    // Cercles θ (colatitude) : r = (θ/θ_edge) * R, θ ∈ {30°, 60°} — le bord du cercle principal ≈ θ=90°.
    g.setColour(topoInk.withAlpha(ringA));
    for (int i = 1; i <= 2; ++i)
    {
        const float frac = (float)i / 3.0f;
        const float r = frac * topoScale;
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 0.55f);
    }

    // Libellés θ uniquement sous le cercle (hors scalp), une ligne pour ne pas chevaucher les φ latéraux.
    g.setColour(topoInk.withAlpha(labA));
    {
        const juce::String deg = juce::String::fromUTF8(u8"\u00B0");
        const juce::String thetaLine = juce::String::fromUTF8(u8"\u03B8") + " 30" + deg + juce::String::fromUTF8(u8"\u00a0\u00b7\u00a0")
                                        + juce::String("60") + deg + juce::String::fromUTF8(u8"\u00a0\u00b7\u00a0") + juce::String("90") + deg;
        const float thetaY = cy + R + kThetaBelowHeadGap;
        g.drawText(thetaLine, juce::Rectangle<float>(cx - 90.0f, thetaY, 180.0f, 12.0f), juce::Justification::centred, true);
    }

    // φ (azimut CCW depuis le nez) : traits mineurs 15°, majeurs 45° + libellés — α écran = 90° + φ (nez en haut = φ=0).
    constexpr float phiMinorStepDeg = 15.0f;
    const float tickMajor = 4.5f;
    const float tickMinor = 2.8f;
    /** Centre des libellés φ sur le rayon : R + traits + petit marge + demi-largeur (évite de cumuler gap + halfW). */
    constexpr float kPhiPastTick = 2.0f;
    const float labelR = R + tickMajor + kPhiPastTick + kPhiLabelHalfW;

    for (float phiDeg = 0.0f; phiDeg < 359.5f; phiDeg += phiMinorStepDeg)
    {
        const float aRad = (90.0f + phiDeg) * (pi / 180.0f);
        const float gx = std::cos(aRad);
        const float gy = std::sin(aRad);
        const int phiInt = (int)std::lround(phiDeg);
        const bool major = (phiInt % 45 == 0);
        const float tlen = major ? tickMajor : tickMinor;
        const float aTick = major ? lineA : lineA * 0.75f;

        const float px0 = cx + gx * R;
        const float py0 = cy - gy * R;
        const float px1 = cx + gx * (R + tlen);
        const float py1 = cy - gy * (R + tlen);

        g.setColour(topoInk.withAlpha(aTick));
        g.drawLine(px0, py0, px1, py1, major ? 1.0f : 0.85f);

        if (major)
        {
            const float lx = cx + gx * labelR;
            const float ly = cy - gy * labelR;
            const juce::String s = juce::String::fromUTF8(u8"\u03C6") + "=" + juce::String(phiInt)
                                   + juce::String::fromUTF8(u8"\u00B0");
            g.setColour(topoInk.withAlpha(labA));
            g.drawText(s,
                       juce::Rectangle<float>(lx - kPhiLabelHalfW, ly - 6.0f, kPhiLabelHalfW * 2.0f, 12.0f),
                       juce::Justification::centred,
                       true);
        }
    }
}

/** Same center, scale, and vertical offset as paint() head outline — must match gridToPixels(). */
static void mapLayoutMetrics(const juce::Rectangle<float>& contentArea, float& outCx, float& outCy, float& outScale)
{
    const float w = contentArea.getWidth();
    const float h = contentArea.getHeight();
    constexpr float breathingRoomV = 40.0f;
    const float usableH = h - breathingRoomV;
    outScale = juce::jmin(w, usableH) * 0.42f;
    outCx = contentArea.getCentreX();
    outCy = contentArea.getY() + usableH * 0.5f + 20.0f;
}

/** Mode research : échelle d’affichage de la topo (cercle, contours, électrodes) ; grille graduée reste à l’échelle pleine. */
static constexpr float kResearchTopoVisualScaleFactor = 0.8f;

static juce::Point<float> topoGridToPixels(float cx, float cy, float scale, float gx, float gy)
{
    return { cx + gx * scale, cy - gy * scale };
}

/** Abscisses où une horizontale à y coupe l’intérieur d’un rounded-rect (évite le trou à droite sous les coins du haut). */
static void researchRoundedRectInnerSpanAtY(const juce::Rectangle<float>& fr, float R, float y,
                                            float& xLeft, float& xRight)
{
    const float x0 = fr.getX();
    const float y0 = fr.getY();
    const float x1 = fr.getRight();
    const float y1 = fr.getBottom();
    R = juce::jmin(R, juce::jmin(fr.getWidth(), fr.getHeight()) * 0.5f);

    if (y <= y0)
    {
        xLeft = x0 + R;
        xRight = x1 - R;
        return;
    }
    if (y >= y1)
    {
        xLeft = x0 + R;
        xRight = x1 - R;
        return;
    }

    if (y < y0 + R)
    {
        const float cy = y0 + R;
        const float t = y - cy;
        const float s = std::sqrt(juce::jmax(0.f, R * R - t * t));
        xLeft = (x0 + R) - s;
        xRight = (x1 - R) + s;
    }
    else if (y > y1 - R)
    {
        const float cy = y1 - R;
        const float t = y - cy;
        const float s = std::sqrt(juce::jmax(0.f, R * R - t * t));
        xLeft = (x0 + R) - s;
        xRight = (x1 - R) + s;
    }
    else
    {
        xLeft = x0;
        xRight = x1;
    }
}

/** Cadre gradué : `gridScale` = échelle des graduations / cadre (pleine). Topo dessinée avec ×0,8 dans paint(). */
static void drawResearchTopoGraduatedFrame(juce::Graphics& g, float cx, float cy, float gridScale,
                                           const juce::Rectangle<float>& contentArea,
                                           Map2DWindow::ContentComponent::ResearchGridLayoutMode gridLayout,
                                           const juce::Colour& topoInk, bool white, bool cream,
                                           const juce::String& recordingFileName)
{
    constexpr float cornerR = 11.0f;
    constexpr float tickMajor = 5.0f;
    constexpr int nDiv = 4;
    constexpr float mL = 28.0f, mR = 12.0f, mT = 12.0f, mB = 22.0f;

    const float lineA = white ? 0.48f : cream ? 0.46f : 0.58f;
    const float tickA = white ? 0.36f : cream ? 0.34f : 0.48f;
    const float labA = white ? 0.5f : cream ? 0.48f : 0.68f;

    juce::Font tickFont(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 8.5f, juce::Font::plain));
    g.setFont(tickFont);

    const bool layoutGrid = (gridLayout == Map2DWindow::ContentComponent::ResearchGridLayoutMode::Layout);

    auto drawFrameAndTicks = [&](const juce::Rectangle<float>& plot, const juce::Rectangle<float>& frame)
    {
        g.setFont(tickFont);
        g.setColour(topoInk.withAlpha(lineA));
        g.drawRoundedRectangle(frame, cornerR, white || cream ? 1.1f : 1.25f);

        const float yTickTop = plot.getBottom() + 2.0f;
        const float yTickBot = yTickTop + tickMajor;
        for (int i = 0; i <= nDiv; ++i)
        {
            const float t = (float)i / (float)nDiv;
            const float gx = juce::jmap(t, 0.0f, 1.0f, -1.0f, 1.0f);
            const float px = layoutGrid ? juce::jmap(gx, -1.0f, 1.0f, plot.getX(), plot.getRight())
                                        : cx + gx * gridScale;
            if (px < frame.getX() + cornerR * 0.85f || px > frame.getRight() - cornerR * 0.85f)
                continue;

            g.setColour(topoInk.withAlpha(tickA));
            g.drawLine(px, yTickTop, px, yTickBot);

            juce::String s = (std::abs(gx) < 0.05f) ? "0" : juce::String(gx, 1);
            g.setColour(topoInk.withAlpha(labA));
            g.drawText(s, juce::Rectangle<float>(px - 16.0f, yTickBot + 1.0f, 32.0f, 11.0f),
                       juce::Justification::centred, true);
        }

        const float xTickRight = plot.getX() - 2.0f;
        const float xTickLeft = xTickRight - tickMajor;
        for (int i = 0; i <= nDiv; ++i)
        {
            const float t = (float)i / (float)nDiv;
            const float gy = juce::jmap(t, 0.0f, 1.0f, -1.0f, 1.0f);
            const float py = layoutGrid ? juce::jmap(gy, 1.0f, -1.0f, plot.getY(), plot.getBottom())
                                        : cy - gy * gridScale;
            if (py < plot.getY() + 1.0f || py > plot.getBottom() - 1.0f)
                continue;

            g.setColour(topoInk.withAlpha(tickA));
            g.drawLine(xTickLeft, py, xTickRight, py);

            juce::String s = (std::abs(gy) < 0.05f) ? "0" : juce::String(gy, 1);
            g.setColour(topoInk.withAlpha(labA));
            g.drawText(s,
                       juce::Rectangle<float>(frame.getX() + 3.0f, py - 5.0f, xTickLeft - frame.getX() - 5.0f, 10.0f),
                       juce::Justification::centredRight, true);
        }

        // Cloison : horizontale jusqu’aux bords réels du rounded-rect à cette hauteur (pas x±R si y est déjà sous l’arc du haut)
        if (plot.getY() > frame.getY() + 4.0f)
        {
            const float ySep = std::floor(plot.getY()) + 0.5f;
            float xL = 0.0f, xR = 0.0f;
            researchRoundedRectInnerSpanAtY(frame, cornerR, ySep, xL, xR);
            if (xR > xL + 2.0f)
            {
                const float a = juce::jmin(1.0f, lineA * (white || cream ? 1.35f : 1.15f));
                g.setColour(topoInk.withAlpha(a));
                g.drawLine(xL, ySep, xR, ySep, 1.35f);
            }
        }
    };

    auto drawRecordingNameAboveGrid = [&](const juce::Rectangle<float>& frame, const juce::Rectangle<float>& plot)
    {
        if (recordingFileName.isEmpty())
            return;
        constexpr float kPad = 6.0f;
        const float axisX = layoutGrid ? plot.getCentreX() : cx;
        const float yTop = (float)contentArea.getY() + kPad;
        const float yBot = frame.getY() - kPad;
        if (yBot <= yTop + 4.0f)
            return;
        const float xL = juce::jmax((float)contentArea.getX() + kPad, frame.getX() + kPad);
        const float xR = axisX - kPad;
        if (xR <= xL + 20.0f)
            return;
        juce::Rectangle<float> tr(xL, yTop, xR - xL, yBot - yTop);
        juce::Font fn(juce::Font(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 8.75f, juce::Font::italic))
                          .withHorizontalScale(0.94f));
        g.setFont(fn);
        g.setColour(topoInk.withAlpha(white ? 0.72f : cream ? 0.68f : 0.88f));
        g.drawText(recordingFileName.toUpperCase(), tr, juce::Justification::centredLeft, true);
    };

    if (!layoutGrid)
    {
        const float noseTop = cy - gridScale - 10.0f;
        const float headBottom = cy + gridScale;
        const float headLeft = cx - gridScale - 6.0f;
        const float headRight = cx + gridScale + 6.0f;
        const juce::Rectangle<float> headBox(headLeft, noseTop, headRight - headLeft, headBottom - noseTop);
        const juce::Rectangle<float> plot = headBox.expanded(8.0f, 8.0f);
        const juce::Rectangle<float> frame(plot.getX() - mL, plot.getY() - mT,
                                           plot.getWidth() + mL + mR, plot.getHeight() + mT + mB);
        drawRecordingNameAboveGrid(frame, plot);
        drawFrameAndTicks(plot, frame);
    }
    else
    {
        // Layout : cadre extérieur centré dans la zone carte, gouttière **uniforme** entre trait (frame) et grille (plot).
        const float w = contentArea.getWidth();
        const float h = contentArea.getHeight();
        constexpr float kGutter = 24.0f;
        const float outerInset = juce::jmax(10.0f, juce::jmin(w, h) * 0.05f);
        juce::Rectangle<float> frame = contentArea.reduced(outerInset);
        if (frame.getWidth() < 8.0f || frame.getHeight() < 8.0f)
            frame = contentArea.reduced(6.0f);
        juce::Rectangle<float> plot = frame.reduced(kGutter);
        if (plot.getWidth() < 24.0f || plot.getHeight() < 24.0f)
        {
            const float maxG = juce::jmax(0.0f, juce::jmin(frame.getWidth(), frame.getHeight()) * 0.5f - 20.0f);
            const float g = juce::jlimit(14.0f, kGutter, juce::jmax(14.0f, maxG));
            plot = frame.reduced(g);
        }
        drawRecordingNameAboveGrid(frame, plot);
        drawFrameAndTicks(plot, frame);
    }
}

static int hitTestTitleDots(const juce::Point<int>& p, const int titleBarHeight)
{
    const int leftPad = 14, dotDiameter = 12, dotGap = 6;
    const int y = (titleBarHeight - dotDiameter) / 2;

    for (int i = 0; i < 3; ++i)
    {
        const int x = leftPad + i * (dotDiameter + dotGap);
        if (juce::Rectangle<int>(x, y, dotDiameter, dotDiameter).contains(p))
            return i;
    }
    return -1;
}

Map2DWindow::Map2DWindow(const juce::String& name, Recording* recording, bool drawHeadSilhouette)
    : juce::DocumentWindow(name, juce::Colour(0xff040404), 0),
      content_(name, drawHeadSilhouette),
      knobPointerAnimator_(*this)
{
    analysisKnobPointerVisualRad_ = AnalysisWindowKnob::stepIndexToPointerAngle(analysisWindowStepIndex_);
    analysisKnobPointerVelRad_ = 0.0f;
    analysisStepPointerVisualRad_ = AnalysisStepKnob::stepIndexToPointerAngle(analysisStepStepIndex_);
    analysisStepPointerVelRad_ = 0.0f;
    diffusionPointerVisualRad_ = AnalysisDiffusionKnob::pointerAngleFromEpsilon(content_.idwEpsilon_);
    diffusionPointerVelRad_ = 0.0f;
    idwPowerPointerVisualRad_ = AnalysisIdwPowerKnob::stepIndexToPointerAngle(
        AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_));
    idwPowerPointerVelRad_ = 0.0f;
    setLookAndFeel(&modernLookAndFeel);
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0);
    setTitleBarButtonsRequired(0, false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content_, true);
    setResizable(true, true);
    setResizeLimits(620, 220, 2400, 1600);
    setSize(600, 600);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
    toBack();
    setMinimised(false);

    log2D("Map2DWindow constructed: " + name);
    setRecording(recording);
}

Map2DWindow::~Map2DWindow()
{
    knobPointerAnimator_.stopTimer();
    exportFileChooser_.reset();
    setLookAndFeel(nullptr);
}

namespace
{
/** Même rectangle que ContentComponent::paint → `contentArea` (topo seule, sans chrome). */
static juce::Rectangle<int> mapExportBounds(const juce::Component& content)
{
    return content.getLocalBounds()
        .withTrimmedTop(Map2DWindow::ContentComponent::customTitleBarHeight
                        + Map2DWindow::ContentComponent::menuBarHeight)
        .withTrimmedBottom(Map2DWindow::ContentComponent::transportBarHeight);
}

/** Capture la zone carte ; scale = dpi/100. ImageType logiciel = pixels stables pour PNG. */
static juce::Image renderMapTopoImage(juce::Component& content, int dpi)
{
    if (dpi <= 0)
        return {};

    const auto mapArea = mapExportBounds(content);
    if (mapArea.isEmpty())
        return {};

    const float scale = (float)dpi / 100.0f;
    return content.createComponentSnapshot(mapArea, true, scale, juce::SoftwareImageType());
}

/** Dialogue natif macOS : getResult() peut être vide si l’URL n’est pas repassée en File ; URL en secours. */
static juce::File resolveSaveFileFromChooser(const juce::FileChooser& fc, const juce::String& extensionWithDot)
{
    juce::File f = fc.getResult();
    if (f.getFullPathName().isEmpty())
    {
        const juce::URL u = fc.getURLResult();
        if (u.isLocalFile())
            f = u.getLocalFile();
    }
    if (f.getFullPathName().isEmpty())
        return {};
    return f.hasFileExtension(extensionWithDot) ? f : f.withFileExtension(extensionWithDot);
}

/** PNG encode lit les pixels via BitmapData ; une image « native » peut mal s’encoder — copie logicielle fiable. */
static juce::Image flattenImageForFileExport(const juce::Image& src)
{
    if (src.isNull())
        return {};
    juce::Image flat = juce::SoftwareImageType().convert(src);
    if (! flat.isNull())
        return flat;
    flat = juce::Image(juce::Image::ARGB, src.getWidth(), src.getHeight(), true, juce::SoftwareImageType());
    juce::Graphics g(flat);
    g.drawImageAt(src, 0, 0);
    return flat;
}
} // namespace

void Map2DWindow::exportTopoPng(int dpi)
{
    juce::Image img = flattenImageForFileExport(renderMapTopoImage(content_, dpi));
    if (img.isNull())
        return;

    juce::File defaultDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    juce::String baseName = "topo_export";
    if (recording_ != nullptr && recording_->fileName.isNotEmpty())
        baseName = recording_->fileName;

    exportFileChooser_ = std::make_unique<juce::FileChooser>(
        "Export topo as PNG",
        defaultDir.getChildFile(baseName + "_" + juce::String(dpi) + "dpi.png"),
        "*.png");

    exportFileChooser_->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, img](const juce::FileChooser& fc)
        {
            const juce::File target = resolveSaveFileFromChooser(fc, ".png");
            if (target.getFullPathName().isNotEmpty())
            {
                bool wroteOk = false;
                {
                    juce::FileOutputStream out(target);
                    if (out.openedOk())
                    {
                        juce::PNGImageFormat fmt;
                        wroteOk = fmt.writeImageToStream(img, out);
                        if (! wroteOk)
                            target.deleteFile();
                    }
                }
                if (wroteOk && target.existsAsFile())
                    target.revealToUser();
            }
            juce::MessageManager::callAsync([this]() { exportFileChooser_.reset(); });
        });
}

void Map2DWindow::exportTopoSvg(int dpi)
{
    const juce::Image img = flattenImageForFileExport(renderMapTopoImage(content_, dpi));
    if (img.isNull())
        return;

    juce::MemoryOutputStream mos;
    {
        juce::PNGImageFormat fmt;
        if (! fmt.writeImageToStream(img, mos))
            return;
    }
    const juce::String b64 = juce::Base64::toBase64(mos.getData(), mos.getDataSize());

    const float outW = (float)img.getWidth();
    const float outH = (float)img.getHeight();

    juce::String svgText;
    svgText << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            << "<svg xmlns=\"http://www.w3.org/2000/svg\" xmlns:xlink=\"http://www.w3.org/1999/xlink\" "
            << "width=\"" << outW << "\" height=\"" << outH << "\">\n"
            << "  <image width=\"" << outW << "\" height=\"" << outH << "\" "
            << "xlink:href=\"data:image/png;base64," << b64 << "\"/>\n</svg>\n";

    juce::File defaultDir = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory);
    juce::String baseName = "topo_export";
    if (recording_ != nullptr && recording_->fileName.isNotEmpty())
        baseName = recording_->fileName;

    exportFileChooser_ = std::make_unique<juce::FileChooser>(
        "Export topo as SVG",
        defaultDir.getChildFile(baseName + "_" + juce::String(dpi) + "dpi.svg"),
        "*.svg");

    exportFileChooser_->launchAsync(
        juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles,
        [this, svgText](const juce::FileChooser& fc)
        {
            const juce::File target = resolveSaveFileFromChooser(fc, ".svg");
            if (target.getFullPathName().isNotEmpty() && target.replaceWithText(svgText)
                && target.existsAsFile())
                target.revealToUser();
            juce::MessageManager::callAsync([this]() { exportFileChooser_.reset(); });
        });
}

void Map2DWindow::KnobPointerAnimator::timerCallback()
{
    owner.tickTransportKnobPointerAnimations();
}

void Map2DWindow::snapTransportKnobPointersVisualToTarget()
{
    analysisKnobPointerVisualRad_ = AnalysisWindowKnob::stepIndexToPointerAngle(analysisWindowStepIndex_);
    analysisKnobPointerVelRad_ = 0.0f;
    analysisStepPointerVisualRad_ = AnalysisStepKnob::stepIndexToPointerAngle(analysisStepStepIndex_);
    analysisStepPointerVelRad_ = 0.0f;
    diffusionPointerVisualRad_ = AnalysisDiffusionKnob::pointerAngleFromEpsilon(content_.idwEpsilon_);
    diffusionPointerVelRad_ = 0.0f;
    idwPowerPointerVisualRad_ = AnalysisIdwPowerKnob::stepIndexToPointerAngle(
        AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_));
    idwPowerPointerVelRad_ = 0.0f;
    knobPointerAnimator_.stopTimer();
}

void Map2DWindow::kickTransportKnobPointerAnimation()
{
    bool needTimer = false;

    if (!analysisKnobDragActive_)
    {
        const float tw = AnalysisWindowKnob::stepIndexToPointerAngle(analysisWindowStepIndex_);
        if (std::abs(tw - analysisKnobPointerVisualRad_) > 0.0025f
            || std::abs(analysisKnobPointerVelRad_) > 0.002f)
            needTimer = true;
    }

    if (!analysisStepKnobDragActive_)
    {
        const float ts = AnalysisStepKnob::stepIndexToPointerAngle(analysisStepStepIndex_);
        if (std::abs(ts - analysisStepPointerVisualRad_) > 0.0025f
            || std::abs(analysisStepPointerVelRad_) > 0.002f)
            needTimer = true;
    }

    if (!diffusionKnobDragActive_)
    {
        const float td = AnalysisDiffusionKnob::pointerAngleFromEpsilon(content_.idwEpsilon_);
        if (std::abs(td - diffusionPointerVisualRad_) > 0.0025f
            || std::abs(diffusionPointerVelRad_) > 0.002f)
            needTimer = true;
    }

    if (!idwPowerKnobDragActive_)
    {
        const float tp = AnalysisIdwPowerKnob::stepIndexToPointerAngle(
            AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_));
        if (std::abs(tp - idwPowerPointerVisualRad_) > 0.0025f
            || std::abs(idwPowerPointerVelRad_) > 0.002f)
            needTimer = true;
    }

    if (needTimer)
        knobPointerAnimator_.startTimerHz(displayRefreshHz_);
}

void Map2DWindow::tickTransportKnobPointerAnimations()
{
    const float dt = 1.0f / (float) juce::jmax(1, displayRefreshHz_);
    constexpr float wn = 13.0f;
    constexpr float zeta = 1.08f;

    bool stillMoving = false;

    auto integrate = [&](float target, float& x, float& v, bool dragActive) {
        if (dragActive)
            return;
        const float accel = wn * wn * (target - x) - 2.0f * zeta * wn * v;
        v += accel * dt;
        x += v * dt;
        if (std::abs(target - x) < 0.0035f && std::abs(v) < 0.015f)
        {
            x = target;
            v = 0.0f;
        }
        else
            stillMoving = true;
    };

    integrate(AnalysisWindowKnob::stepIndexToPointerAngle(analysisWindowStepIndex_),
              analysisKnobPointerVisualRad_,
              analysisKnobPointerVelRad_,
              analysisKnobDragActive_);
    integrate(AnalysisStepKnob::stepIndexToPointerAngle(analysisStepStepIndex_),
              analysisStepPointerVisualRad_,
              analysisStepPointerVelRad_,
              analysisStepKnobDragActive_);
    integrate(AnalysisDiffusionKnob::pointerAngleFromEpsilon(content_.idwEpsilon_),
              diffusionPointerVisualRad_,
              diffusionPointerVelRad_,
              diffusionKnobDragActive_);
    integrate(AnalysisIdwPowerKnob::stepIndexToPointerAngle(AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_)),
              idwPowerPointerVisualRad_,
              idwPowerPointerVelRad_,
              idwPowerKnobDragActive_);

    if (!stillMoving)
        knobPointerAnimator_.stopTimer();

    content_.repaint();
}

void Map2DWindow::setRecording(Recording* recording)
{
    map2dDualLog("========== setRecording (chargement / attache enregistrement) ==========");
    map2dDualLog(juce::String("  ptr Recording=")
                   + juce::String::toHexString((juce::pointer_sized_uint)(uintptr_t)(void*)recording));

    setPlaybackActive(false);
    recording_ = recording;
    currentFrameIndex_ = 0;
    channelAlphaMeanDb_.clear();
    channelAlphaMeanValid_ = false;
    channelAlphaDisplaySmoothed_.clear();
    lastSmoothedFrameIndex_ = -1;
    analysisAccumMs_ = 0;
    content_.clearVisualSmoothingState();

    if (recording_ == nullptr)
    {
        map2dDualLog("  recording=nullptr — fenêtre analyse par défaut, topo vide.");
        windowSamples_ = 25;
        stepSamples_ = windowSamples_;
        rebuildChannelTopoInclusion();
        recomputeChannelAlphaMeans();
        refreshTopoFromRecording();
        snapTransportKnobPointersVisualToTarget();
        return;
    }

    map2dDualLog(juce::String("  fileName=\"") + recording_->fileName + "\"");
    map2dDualLog(juce::String("  sampleRate=") + juce::String(recording_->sampleRate, 4)
                   + " Hz  totalSamples=" + juce::String(recording_->totalSamples)
                   + "  totalDuration=" + juce::String(recording_->totalDuration, 4) + " s");
    map2dDualLog(juce::String("  channels=") + juce::String((int)recording_->channels.size()));

    {
        const auto& reg = ElectrodeRegistry::getInstance();
        const auto err = reg.getLoadError();
        map2dDualLog(err.isEmpty() ? juce::String("  ElectrodeRegistry: OK (pas d'erreur de chargement)")
                                   : juce::String("  ElectrodeRegistry loadError: ") + err);
    }

    const int nChLog = (int)recording_->channels.size();
    for (int ci = 0; ci < nChLog; ++ci)
    {
        const auto& ch = recording_->channels[(size_t)ci];
        const int len = (int)ch.samples.size();
        map2dDualLog(juce::String("  ch[") + juce::String(ci) + "] name=\"" + ch.name + "\" originalName=\""
                       + ch.originalName + "\" samples.len=" + juce::String(len)
                       + " hasPosition=" + juce::String(ch.hasPosition ? "oui" : "non"));
    }

    if (recording_->totalSamples > 0)
    {
        const int sr = juce::jlimit(1, 1000000, juce::roundToInt(recording_->sampleRate));
        // Fenêtre : durée réglée par le knob (crans 0,5–4 s) ; pas ~100 ms pour chevauchement.
        const double windowSec = AnalysisWindowKnob::indexToSeconds(analysisWindowStepIndex_);
        const int desiredWin = juce::jmax(1, (int)std::lround((double)sr * windowSec));
        windowSamples_ = juce::jmin(desiredWin, recording_->totalSamples);
        const int desiredStep = juce::jmax(
            1, (int)std::lround((double)sr * (double)AnalysisStepKnob::indexToMs(analysisStepStepIndex_) / 1000.0));
        stepSamples_ = juce::jmin(desiredStep, windowSamples_);
        syncAnalysisWindowStepIndexFromCurrentWindow();
        syncAnalysisStepStepIndexFromCurrentStep();

        map2dDualLog(juce::String("  analyse topo: windowSamples=") + juce::String(windowSamples_)
                       + " stepSamples=" + juce::String(stepSamples_)
                       + " (windowSec≈" + juce::String(windowSec, 3) + " s)");
        map2dDualLog(juce::String("  bande carte: ") + juce::String(mapBandLowHz_, 2) + "–"
                       + juce::String(mapBandHighHz_, 2) + " Hz  presetIdx=" + juce::String(mapEegBandPresetIndex_));
        map2dDualLog(juce::String("  totalFrames(getTotalFrameCount)=") + juce::String(getTotalFrameCount()));
    }
    else
    {
        map2dDualLog("  totalSamples==0 — pas de signal, fenêtre par défaut.");
        windowSamples_ = 25;
        stepSamples_ = windowSamples_;
    }

    rebuildChannelTopoInclusion();
    recomputeChannelAlphaMeans();
    refreshTopoFromRecording();
    snapTransportKnobPointersVisualToTarget();
    map2dDualLog("========== setRecording fin ==========");
}

void Map2DWindow::goToFrame(int frameIndex)
{
    const int n = getTotalFrameCount();
    if (n <= 0)
        currentFrameIndex_ = 0;
    else
        currentFrameIndex_ = juce::jlimit(0, n - 1, frameIndex);

    refreshTopoFromRecording();
}

void Map2DWindow::setWindowAndStep(int windowSamples, int stepSamples)
{
    windowSamples_ = juce::jmax(1, windowSamples);
    stepSamples_ = juce::jmax(1, stepSamples);
    stepSamples_ = juce::jmin(stepSamples_, windowSamples_);

    channelAlphaDisplaySmoothed_.clear();
    lastSmoothedFrameIndex_ = -1;

    const int n = getTotalFrameCount();
    if (n <= 0)
        currentFrameIndex_ = 0;
    else
        currentFrameIndex_ = juce::jmin(currentFrameIndex_, n - 1);

    recomputeChannelAlphaMeans();
    refreshTopoFromRecording();

    if (playbackActive_)
    {
        if (viewSmoothingEnabled_)
            startTimerHz(displayRefreshHz_);
        else
            startTimer(computePlaybackIntervalMs());
    }

    syncAnalysisWindowStepIndexFromCurrentWindow();
    syncAnalysisStepStepIndexFromCurrentStep();
    kickTransportKnobPointerAnimation();
}

void Map2DWindow::syncAnalysisWindowStepIndexFromCurrentWindow()
{
    if (recording_ == nullptr || recording_->sampleRate <= 0.0 || recording_->totalSamples <= 0)
        return;

    const double sr = juce::jmax(1.0e-6, recording_->sampleRate);
    const double sec = (double)windowSamples_ / sr;
    analysisWindowStepIndex_ = AnalysisWindowKnob::secondsToNearestStepIndex(sec);
}

void Map2DWindow::syncAnalysisStepStepIndexFromCurrentStep()
{
    if (recording_ == nullptr || recording_->totalSamples <= 0)
        return;

    const int sr = juce::jlimit(1, 1000000, juce::roundToInt(recording_->sampleRate));
    analysisStepStepIndex_ = AnalysisStepKnob::samplesToNearestStepIndex(stepSamples_, sr);
}

void Map2DWindow::applyAnalysisWindowStepIndex(int idx)
{
    analysisWindowStepIndex_ = juce::jlimit(0, AnalysisWindowKnob::kMaxStepIndex, idx);

    if (recording_ == nullptr || recording_->totalSamples <= 0)
    {
        if (!analysisKnobDragActive_)
            kickTransportKnobPointerAnimation();
        content_.repaint();
        return;
    }

    const int sr = juce::jlimit(1, 1000000, juce::roundToInt(recording_->sampleRate));
    int ws = juce::roundToInt(AnalysisWindowKnob::indexToSeconds(analysisWindowStepIndex_) * (double)sr);
    ws = juce::jmax(1, juce::jmin(ws, recording_->totalSamples));
    int st = juce::jmin(stepSamples_, ws);
    st = juce::jmax(1, st);
    setWindowAndStep(ws, st);
}

void Map2DWindow::applyAnalysisStepStepIndex(int idx)
{
    analysisStepStepIndex_ = juce::jlimit(0, AnalysisStepKnob::kMaxStepIndex, idx);

    if (recording_ == nullptr || recording_->totalSamples <= 0)
    {
        if (!analysisStepKnobDragActive_)
            kickTransportKnobPointerAnimation();
        content_.repaint();
        return;
    }

    const int sr = juce::jlimit(1, 1000000, juce::roundToInt(recording_->sampleRate));
    int st = juce::jmax(1, (int)std::lround((double)sr * (double)AnalysisStepKnob::indexToMs(analysisStepStepIndex_) / 1000.0));
    st = juce::jmin(st, windowSamples_);
    setWindowAndStep(windowSamples_, st);
}

void Map2DWindow::applyDiffusionEpsilon(float eps)
{
    eps = juce::jlimit(AnalysisDiffusionKnob::kEpsilonMin, AnalysisDiffusionKnob::kEpsilonMax, eps);
    const float prev = content_.idwEpsilon_;
    content_.idwEpsilon_ = eps;
    if (std::abs(eps - prev) > 1.0e-5f)
    {
        if (!content_.idwDistanceSquared_.empty())
            content_.rebuildIdwWeightsFromEpsilon();
        content_.rebuildContours(false);
    }
    if (!diffusionKnobDragActive_)
        kickTransportKnobPointerAnimation();
    content_.repaint();
}

void Map2DWindow::applyIdwPowerStepIndex(int idx)
{
    idx = juce::jlimit(0, AnalysisIdwPowerKnob::kMaxStepIndex, idx);
    const int newPower = AnalysisIdwPowerKnob::stepIndexToPower(idx);
    if (content_.idwPower_ == newPower)
    {
        if (!idwPowerKnobDragActive_)
            kickTransportKnobPointerAnimation();
        content_.repaint();
        return;
    }

    content_.idwPower_ = newPower;
    if (!content_.idwDistanceSquared_.empty())
        content_.rebuildIdwWeightsFromEpsilon();
    content_.rebuildContours(false);
    if (!idwPowerKnobDragActive_)
        kickTransportKnobPointerAnimation();
    content_.repaint();
}

int Map2DWindow::getTotalFrameCount() const
{
    if (recording_ == nullptr || stepSamples_ < 1)
        return 0;

    const int N = recording_->totalSamples;
    if (N <= 0)
        return 0;

    const double sr = juce::jmax(1.0e-6, recording_->sampleRate);
    const double stepSec = (double)stepSamples_ / sr;
    if (stepSec <= 0.0)
        return 0;

    double durSec = recording_->totalDuration;
    if (!std::isfinite(durSec) || durSec <= 0.0)
        durSec = (double)N / sr;
    else
        durSec = juce::jmin(durSec, (double)N / sr);

    const int fromDuration = (int)std::floor(durSec / stepSec + 1.0e-12);
    // Do not allow more frames than sample indices permit (start = f * step must be < N).
    const int maxFramesBySamples = (N - 1) / stepSamples_ + 1;
    return juce::jmax(1, juce::jmin(fromDuration, maxFramesBySamples));
}

void Map2DWindow::rebuildChannelTopoInclusion()
{
    channelTopoIncluded_.clear();
    if (recording_ == nullptr)
    {
        map2dDualLog("rebuildChannelTopoInclusion: pas d'enregistrement");
        return;
    }

    const int nCh = (int)recording_->channels.size();
    if (nCh == 0)
    {
        map2dDualLog("rebuildChannelTopoInclusion: 0 canaux");
        return;
    }

    channelTopoIncluded_.assign((size_t)nCh, 1);
    if (nCh < 2)
    {
        map2dDualLog(juce::String("rebuildChannelTopoInclusion: nCh=") + juce::String(nCh) + " — tout inclus (pas de filtre variance)");
        return;
    }

    std::vector<float> vars((size_t)nCh);
    for (int i = 0; i < nCh; ++i)
        vars[(size_t)i] = computeSampleVarianceSubsampled(recording_->channels[(size_t)i].samples);

    std::vector<double> finiteVars;
    finiteVars.reserve((size_t)nCh);
    for (float v : vars)
        if (std::isfinite(v) && v >= 0.0f)
            finiteVars.push_back((double)v);

    if (finiteVars.size() < 4)
    {
        map2dDualLog(juce::String("rebuildChannelTopoInclusion: finiteVars<4 — tout inclus  variance OK count=")
                       + juce::String((int)finiteVars.size()));
        return;
    }

    std::sort(finiteVars.begin(), finiteVars.end());
    const double median = finiteVars[finiteVars.size() / 2];
    if (!std::isfinite(median) || median <= 0.0)
    {
        map2dDualLog("rebuildChannelTopoInclusion: médiane variance invalide — tout inclus");
        return;
    }

    // Canaux « plats » (mort / collé) vs sœurs ; exclure aussi les variances extrêmes type artefact.
    constexpr double kDeadVsMedian = 0.03;
    constexpr double kSpikeVsMedian = 45.0;
    const double lo = juce::jmax(median * kDeadVsMedian, 1.0e-10);
    const double hi = median * kSpikeVsMedian;

    int included = 0;
    juce::String excludedIdx;
    int excludedCount = 0;
    constexpr int kMaxList = 48;
    for (int i = 0; i < nCh; ++i)
    {
        const float v = vars[(size_t)i];
        const bool ok = std::isfinite(v) && (double)v >= lo && (double)v <= hi;
        channelTopoIncluded_[(size_t)i] = ok ? 1 : 0;
        if (ok)
            ++included;
        else
        {
            ++excludedCount;
            if (excludedCount <= kMaxList)
                excludedIdx << " " << i;
        }
    }

    if (included < 3)
    {
        channelTopoIncluded_.assign((size_t)nCh, 1);
        map2dDualLog(juce::String("rebuildChannelTopoInclusion: critère variance trop strict (included=")
                       + juce::String(included) + ") — réinitialisation : tous canaux inclus");
        return;
    }

    map2dDualLog(juce::String("rebuildChannelTopoInclusion: medianVar=") + juce::String(median, 6)
                   + " lo=" + juce::String(lo, 6) + " hi=" + juce::String(hi, 2)
                   + " inclus=" + juce::String(included) + "/" + juce::String(nCh)
                   + " exclus(idx):" + excludedIdx
                   + (excludedCount > kMaxList
                          ? juce::String(" ... +") + juce::String(excludedCount - kMaxList) + " autres"
                          : juce::String()));
}

void Map2DWindow::recomputeChannelAlphaMeans()
{
    channelAlphaMeanDb_.clear();
    channelAlphaMeanValid_ = false;

    if (recording_ == nullptr || recording_->totalSamples <= 0
        || windowSamples_ < 1 || stepSamples_ < 1)
    {
        map2dDualLog(juce::String("recomputeChannelAlphaMeans: abandon (recording=")
                       + juce::String(recording_ != nullptr ? "ok" : "null")
                       + " totalSamples=" + juce::String(recording_ != nullptr ? recording_->totalSamples : 0)
                       + " W=" + juce::String(windowSamples_) + " S=" + juce::String(stepSamples_) + ")");
        return;
    }

    const int N = recording_->totalSamples;
    const int W = windowSamples_;
    const int S = stepSamples_;
    const int totalFrames = getTotalFrameCount();
    if (totalFrames <= 0)
    {
        map2dDualLog(juce::String("recomputeChannelAlphaMeans: totalFrames<=0 (N=") + juce::String(N)
                       + " W=" + juce::String(W) + " S=" + juce::String(S) + ")");
        return;
    }

    const int nCh = (int)recording_->channels.size();
    if (nCh <= 0)
    {
        map2dDualLog("recomputeChannelAlphaMeans: 0 canaux");
        return;
    }

    const float bandLowHz = mapBandLowHz_;
    const float bandHighHz = mapBandHighHz_;
    const double sr = juce::jmax(1.0e-6, recording_->sampleRate);

    constexpr int kMaxFrameProbes = 256;
    const int stride = juce::jmax(1, (totalFrames + kMaxFrameProbes - 1) / kMaxFrameProbes);

    std::vector<int> frames;
    frames.reserve((size_t)kMaxFrameProbes + 2);
    for (int f = 0; f < totalFrames; f += stride)
        frames.push_back(f);
    frames.push_back(0);
    if (totalFrames > 1)
        frames.push_back(totalFrames - 1);
    std::sort(frames.begin(), frames.end());
    frames.erase(std::unique(frames.begin(), frames.end()), frames.end());

    std::vector<double> sum((size_t)nCh, 0.0);
    std::vector<int> cnt((size_t)nCh, 0);
    const bool useInclusion = (channelTopoIncluded_.size() == (size_t)nCh);

    for (const int f : frames)
    {
        const int start = f * S;
        const int end = juce::jmin(start + W, N);
        if (start >= end)
            continue;

        for (int ci = 0; ci < nCh; ++ci)
        {
            if (useInclusion && !channelTopoIncluded_[(size_t)ci])
                continue;

            const auto& ch = recording_->channels[(size_t)ci];
            const int chLen = (int)ch.samples.size();
            if (start >= chLen)
                continue;

            const int localEnd = juce::jmin(end, chLen);
            const int countSmp = localEnd - start;
            if (countSmp <= 0)
                continue;

            const float a = computeBandPowerDb(ch.samples.data() + start, countSmp, sr, bandLowHz, bandHighHz);
            if (std::isfinite(a))
            {
                sum[(size_t)ci] += (double)a;
                ++cnt[(size_t)ci];
            }
        }
    }

    channelAlphaMeanDb_.assign((size_t)nCh, std::numeric_limits<float>::quiet_NaN());
    int anyMean = 0;
    for (int ci = 0; ci < nCh; ++ci)
    {
        if (cnt[(size_t)ci] > 0)
        {
            channelAlphaMeanDb_[(size_t)ci] = (float)(sum[(size_t)ci] / (double)cnt[(size_t)ci]);
            ++anyMean;
        }
    }

    channelAlphaMeanValid_ = (anyMean > 0);
    map2dDualLog(juce::String("recomputeChannelAlphaMeans: bande ") + juce::String(bandLowHz, 2) + "–"
                   + juce::String(bandHighHz, 2) + " Hz  frames sondés=" + juce::String((int)frames.size())
                   + " / totalFrames=" + juce::String(totalFrames) + "  useInclusion="
                   + juce::String(useInclusion ? "oui" : "non")
                   + "  canaux avec moyenne=" + juce::String(anyMean) + "/" + juce::String(nCh)
                   + "  channelAlphaMeanValid=" + juce::String(channelAlphaMeanValid_ ? "oui" : "non"));
}

void Map2DWindow::setTopoAbsoluteScale(bool absolute)
{
    if (content_.topoAbsoluteScaleToggle_ != nullptr)
        content_.topoAbsoluteScaleToggle_->setToggleState(absolute, juce::dontSendNotification);
    if (topoAbsoluteScale_ == absolute)
        return;
    topoAbsoluteScale_ = absolute;
    lastSmoothedFrameIndex_ = -1;
    refreshTopoFromRecording(TopoRefreshMode::FullSnap);
    content_.repaint();
}

void Map2DWindow::applyMapEegBandPreset(int presetIndex)
{
    static constexpr float kPresetHz[5][2] = {
        { 0.5f, 4.0f },
        { 4.0f, 8.0f },
        { 8.0f, 13.0f },
        { 13.0f, 30.0f },
        { 30.0f, 80.0f },
    };

    presetIndex = juce::jlimit(0, 4, presetIndex);
    mapEegBandPresetIndex_ = presetIndex;
    mapBandLowHz_ = kPresetHz[presetIndex][0];
    mapBandHighHz_ = kPresetHz[presetIndex][1];

    lastSmoothedFrameIndex_ = -1;

    recomputeChannelAlphaMeans();
    refreshTopoFromRecording(TopoRefreshMode::FullSnap);
}

void Map2DWindow::refreshTopoFromRecording(TopoRefreshMode mode)
{
    if (mode == TopoRefreshMode::VisualInterpolate)
    {
        if (viewSmoothingEnabled_)
            content_.stepVisualSmoothingAnimation();
        return;
    }

    if (recording_ == nullptr)
    {
        content_.clearVisualSmoothingState();
        content_.setTransportReadouts(0.0, 0, 0);
        content_.syncElectrodesFromAlpha({}, {});
        return;
    }

    const int N = recording_->totalSamples;
    const int W = windowSamples_;
    const int S = stepSamples_;
    if (N <= 0 || W < 1 || S < 1)
    {
        content_.clearVisualSmoothingState();
        content_.syncElectrodesFromAlpha({}, {});
        return;
    }

    const int totalFrames = getTotalFrameCount();
    if (totalFrames <= 0)
    {
        content_.clearVisualSmoothingState();
        content_.setTransportReadouts(0.0, 0, 0);
        content_.syncElectrodesFromAlpha({}, {});
        return;
    }

    const int maxFrame = totalFrames - 1;
    const int f = juce::jlimit(0, maxFrame, currentFrameIndex_);
    currentFrameIndex_ = f;

    // Push readouts to the band (values come from outside, paint() just draws).
    {
        const double sr = juce::jmax(1.0e-6, recording_->sampleRate);
        const double tSec = ((double)currentFrameIndex_ * (double)stepSamples_) / sr;
        content_.setTransportReadouts(tSec, currentFrameIndex_, totalFrames);
    }

    const int start = f * S;
    const int end = juce::jmin(start + W, N);
    if (start >= end)
    {
        // Still update readouts even if the slice is empty.
        content_.clearVisualSmoothingState();
        content_.syncElectrodesFromAlpha({}, {});
        return;
    }

    const size_t nChTopo = recording_->channels.size();
    if (channelAlphaDisplaySmoothed_.size() != nChTopo)
    {
        channelAlphaDisplaySmoothed_.assign(nChTopo, std::numeric_limits<float>::quiet_NaN());
        lastSmoothedFrameIndex_ = -1;
    }

    const bool seedAlphaEma = (lastSmoothedFrameIndex_ < 0)
                              || (f != lastSmoothedFrameIndex_ && f != lastSmoothedFrameIndex_ + 1);

    const float bandLowHz = mapBandLowHz_;
    const float bandHighHz = mapBandHighHz_;

    std::vector<juce::String> names;
    std::vector<float> alphaDb;
    names.reserve(recording_->channels.size());
    alphaDb.reserve(recording_->channels.size());
    std::vector<char> recTopoFlag;
    std::vector<float> recTopoX;
    std::vector<float> recTopoY;
    recTopoFlag.reserve(recording_->channels.size());
    recTopoX.reserve(recording_->channels.size());
    recTopoY.reserve(recording_->channels.size());

    std::vector<char> alphaSmoothedTouched(nChTopo, 0);

    const bool useInclusion = (channelTopoIncluded_.size() == recording_->channels.size());
    for (size_t ci = 0; ci < recording_->channels.size(); ++ci)
    {
        if (useInclusion && !channelTopoIncluded_[ci])
            continue;

        const auto& ch = recording_->channels[ci];
        const int chLen = (int)ch.samples.size();
        if (start >= chLen)
            continue;

        const int localEnd = juce::jmin(end, chLen);
        const int count = localEnd - start;
        if (count <= 0)
            continue;

        const double sr = juce::jmax(1.0e-6, recording_->sampleRate);
        const float a = computeBandPowerDb(ch.samples.data() + start, count, sr, bandLowHz, bandHighHz);

        // Relative: deviation from per-channel recording mean (~0 dB « normal »). Absolute: raw band power (dB).
        float displayDb = a;
        if (!topoAbsoluteScale_ && channelAlphaMeanValid_ && ci < channelAlphaMeanDb_.size())
        {
            const float mu = channelAlphaMeanDb_[ci];
            if (std::isfinite(mu))
                displayDb = a - mu;
        }

        float outputDb = displayDb;
        if (!viewSmoothingEnabled_)
        {
            if (std::isfinite(displayDb) && ci < channelAlphaDisplaySmoothed_.size())
            {
                const float prev = channelAlphaDisplaySmoothed_[ci];
                if (seedAlphaEma || !std::isfinite(prev))
                    outputDb = displayDb;
                else
                    outputDb = kAlphaDisplayEmaInertia * prev + kAlphaDisplayEmaReact * displayDb;
                channelAlphaDisplaySmoothed_[ci] = outputDb;
            }
            else if (ci < channelAlphaDisplaySmoothed_.size())
                channelAlphaDisplaySmoothed_[ci] = std::numeric_limits<float>::quiet_NaN();
        }

        alphaSmoothedTouched[ci] = 1;
        // Plusieurs loaders ne remplissent que `name` ; la topo utilise originalName pour le registre — fallback indispensable.
        names.push_back(ch.originalName.isNotEmpty() ? ch.originalName : ch.name);
        alphaDb.push_back(outputDb);
        {
            const bool useRec = ch.hasPosition && std::isfinite(ch.positionX) && std::isfinite(ch.positionY);
            recTopoFlag.push_back(useRec ? 1 : 0);
            recTopoX.push_back(useRec ? ch.positionX : 0.0f);
            recTopoY.push_back(useRec ? ch.positionY : 0.0f);
        }
    }

    for (size_t ci = 0; ci < nChTopo && ci < channelAlphaDisplaySmoothed_.size(); ++ci)
    {
        if (!alphaSmoothedTouched[ci])
            channelAlphaDisplaySmoothed_[ci] = std::numeric_limits<float>::quiet_NaN();
    }

    lastSmoothedFrameIndex_ = f;

    const std::vector<char>* flgPtr = recTopoFlag.empty() ? nullptr : &recTopoFlag;
    const std::vector<float>* xPtr = recTopoX.empty() ? nullptr : &recTopoX;
    const std::vector<float>* yPtr = recTopoY.empty() ? nullptr : &recTopoY;

    if (!viewSmoothingEnabled_)
        content_.syncElectrodesFromAlpha(names, alphaDb, flgPtr, xPtr, yPtr);
    else if (mode == TopoRefreshMode::FullSnap)
        content_.syncElectrodesSmoothingFull(names, alphaDb, true, flgPtr, xPtr, yPtr);
    else
        content_.updateVisualTargetsOnly(names, alphaDb, flgPtr, xPtr, yPtr);
}

void Map2DWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void Map2DWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

void Map2DWindow::mouseDown(const juce::MouseEvent& e)
{
    log2D("mouseDown x=" + juce::String(e.x) + " y=" + juce::String(e.y));
    const int titleH = ContentComponent::customTitleBarHeight;
    if (e.y < titleH)
    {
        const int btn = hitTestTitleDots(e.getPosition(), titleH);
        if (btn == 0) { minimiseButtonPressed(); return; }
        if (btn == 1) { maximiseButtonPressed(); return; }
        if (btn == 2) { closeButtonPressed(); return; }

        // Drag the window from the titlebar area, but not on the dots cluster.
        const int leftPad = 14, dotDiameter = 12, dotGap = 6;
        const int dragLeft = leftPad + 3 * (dotDiameter + dotGap) + 8;
        if (e.x >= dragLeft)
        {
            dragStarted_ = true;
            windowDragger_.startDraggingComponent(this, e);
        }
    }
    else
    {
        // Navigation buttons hit-test in the bottom band (rendered in ContentComponent::paint()).
        // Use Map2DWindow coordinates because MouseEvent::getPosition() is relative to *this*.
        auto bounds = getLocalBounds();
        const int stripH = ContentComponent::transportBarHeight;
        const int stripY = bounds.getBottom() - stripH;
        if (e.y < stripY || e.y > bounds.getBottom())
            return;

        const juce::Point<int> p = e.getPosition().toInt();

        const int knobRowY = stripY + ContentComponent::transportNavBandHeight;
        if (p.y >= knobRowY)
        {
            const int krh = ContentComponent::transportKnobRowHeight;
            const int sx = bounds.getX();

            const juce::Rectangle<int> stepHit = AnalysisWindowKnob::knobHitRectStep(sx, knobRowY, krh);
            if (stepHit.contains(p))
            {
                const auto c = AnalysisWindowKnob::knobCenterStep(sx, knobRowY, krh);
                const int idx = AnalysisStepKnob::pointToStepIndex((float)p.x, (float)p.y, (float)c.x, (float)c.y);
                applyAnalysisStepStepIndex(idx);
                analysisStepPointerVisualRad_ = AnalysisStepKnob::stepIndexToPointerAngle(analysisStepStepIndex_);
                analysisStepPointerVelRad_ = 0.0f;
                knobPointerAnimator_.stopTimer();
                transportKnobDragLastScreenY_ = (float)e.y;
                transportKnobDragAccumY_ = 0.0f;
                analysisStepKnobDragActive_ = true;
                content_.repaint();
                return;
            }

            const juce::Rectangle<int> winHit = AnalysisWindowKnob::knobHitRectWindow(sx, knobRowY, krh);
            if (winHit.contains(p))
            {
                const auto c = AnalysisWindowKnob::knobCenterWindow(sx, knobRowY, krh);
                const int idx = AnalysisWindowKnob::pointToStepIndex((float)p.x, (float)p.y, (float)c.x, (float)c.y);
                applyAnalysisWindowStepIndex(idx);
                analysisKnobPointerVisualRad_ = AnalysisWindowKnob::stepIndexToPointerAngle(analysisWindowStepIndex_);
                analysisKnobPointerVelRad_ = 0.0f;
                knobPointerAnimator_.stopTimer();
                transportKnobDragLastScreenY_ = (float)e.y;
                transportKnobDragAccumY_ = 0.0f;
                analysisKnobDragActive_ = true;
                content_.repaint();
                return;
            }

            const juce::Rectangle<int> diffHit = ContentComponent::diffusionKnobHitRectTransport(sx, knobRowY, krh);
            if (diffHit.contains(p))
            {
                const auto c = ContentComponent::diffusionKnobCenterTransport(sx, knobRowY, krh);
                const float ang = AnalysisWindowKnob::clampedPointerAngleRad(
                    (float)p.x, (float)p.y, (float)c.x, (float)c.y);
                applyDiffusionEpsilon(AnalysisDiffusionKnob::epsilonFromPointerAngle(ang));
                diffusionPointerVisualRad_ = AnalysisDiffusionKnob::pointerAngleFromEpsilon(content_.idwEpsilon_);
                diffusionPointerVelRad_ = 0.0f;
                knobPointerAnimator_.stopTimer();
                transportKnobDragLastScreenY_ = (float)e.y;
                diffusionKnobDragActive_ = true;
                content_.repaint();
                return;
            }

            const juce::Rectangle<int> powerHit = ContentComponent::idwPowerKnobHitRectTransport(sx, knobRowY, krh);
            if (powerHit.contains(p))
            {
                const auto c = ContentComponent::idwPowerKnobCenterTransport(sx, knobRowY, krh);
                const int idx = AnalysisIdwPowerKnob::pointToStepIndex((float)p.x, (float)p.y, (float)c.x, (float)c.y);
                applyIdwPowerStepIndex(idx);
                idwPowerPointerVisualRad_ = AnalysisIdwPowerKnob::stepIndexToPointerAngle(
                    AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_));
                idwPowerPointerVelRad_ = 0.0f;
                knobPointerAnimator_.stopTimer();
                transportKnobDragLastScreenY_ = (float)e.y;
                transportKnobDragAccumY_ = 0.0f;
                idwPowerKnobDragActive_ = true;
                content_.repaint();
                return;
            }
            return;
        }

        if (!recording_)
            return;

        const int smallBtn = TransportStrip::smallBtn;
        const int playBtn = TransportStrip::playBtn;
        const int btnGap = TransportStrip::btnGap;
        const int btnTotalW = TransportStrip::btnTotalW();
        const int startX = TransportStrip::navStartX(bounds.getRight());
        const int navH = TransportStrip::navBandHeight;

        const int y0Small = stripY + (navH - smallBtn) / 2;
        const int yPlay = stripY + (navH - playBtn) / 2;

        const int totalFrames = getTotalFrameCount();
        if (totalFrames <= 0)
            return;
        const int lastFrame = totalFrames - 1;
        auto seek = [&](int idx)
        {
            currentFrameIndex_ = juce::jlimit(0, lastFrame, idx);
            refreshTopoFromRecording();
        };

        {
            const juce::Rectangle<int> progHit = TransportStrip::progressBarHitRect(bounds.getRight(), stripY, navH);
            if (progHit.contains(p))
            {
                currentFrameIndex_ = TransportStrip::frameIndexFromProgressX(p.x, bounds.getRight(), lastFrame);
                refreshTopoFromRecording();
                transportProgressDragActive_ = true;
                content_.repaint();
                return;
            }
        }

        int x0 = startX;

        // 1) Retour début (double-left)
        {
            juce::Rectangle<int> r(x0, y0Small, smallBtn, smallBtn);
            if (r.contains(p))
            {
                seek(0);
                return;
            }
        }

        // 2) Frame précédente (single-left)
        x0 += smallBtn + btnGap;
        {
            juce::Rectangle<int> r(x0, y0Small, smallBtn, smallBtn);
            if (r.contains(p))
            {
                if (currentFrameIndex_ == 0)
                    return;
                seek(currentFrameIndex_ - 1);
                return;
            }
        }

        // 3) Play/Pause
        x0 += smallBtn + btnGap;
        {
            juce::Rectangle<int> r(x0, yPlay, playBtn, playBtn);
            if (r.contains(p))
            {
                setPlaybackActive(!playbackActive_);
                return;
            }
        }

        // 4) Frame suivante (single-right)
        x0 += playBtn + btnGap;
        {
            juce::Rectangle<int> r(x0, y0Small, smallBtn, smallBtn);
            if (r.contains(p))
            {
                if (currentFrameIndex_ >= lastFrame)
                    return;
                seek(currentFrameIndex_ + 1);
                return;
            }
        }

        // 5) Aller à la fin (double-right)
        x0 += smallBtn + btnGap;
        {
            juce::Rectangle<int> r(x0, y0Small, smallBtn, smallBtn);
            if (r.contains(p))
            {
                seek(lastFrame);
                return;
            }
        }
    }
}

void Map2DWindow::mouseDrag(const juce::MouseEvent& e)
{
    const float fine = e.mods.isShiftDown() ? TransportKnobDrag::kFineAdjustScale : 1.0f;

    float dy = 0.0f;
    if (diffusionKnobDragActive_ || idwPowerKnobDragActive_ || analysisStepKnobDragActive_ || analysisKnobDragActive_)
    {
        dy = transportKnobDragLastScreenY_ - (float)e.y;
        transportKnobDragLastScreenY_ = (float)e.y;
    }

    if (diffusionKnobDragActive_)
    {
        const float range = AnalysisDiffusionKnob::kEpsilonMax - AnalysisDiffusionKnob::kEpsilonMin;
        const float dEps = dy * (range / TransportKnobDrag::kDiffusionPixelsForFullRange) * fine;
        applyDiffusionEpsilon(content_.idwEpsilon_ + dEps);
        diffusionPointerVisualRad_ = AnalysisDiffusionKnob::pointerAngleFromEpsilon(content_.idwEpsilon_);
        diffusionPointerVelRad_ = 0.0f;
        knobPointerAnimator_.stopTimer();
        return;
    }

    if (idwPowerKnobDragActive_)
    {
        transportKnobDragAccumY_ += dy;
        const float threshold = TransportKnobDrag::kPixelsPerIdwPowerStep / fine;
        while (transportKnobDragAccumY_ >= threshold)
        {
            const int cur = AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_);
            if (cur >= AnalysisIdwPowerKnob::kMaxStepIndex)
            {
                transportKnobDragAccumY_ = juce::jmin(transportKnobDragAccumY_, 0.0f);
                break;
            }
            transportKnobDragAccumY_ -= threshold;
            applyIdwPowerStepIndex(cur + 1);
        }
        while (transportKnobDragAccumY_ <= -threshold)
        {
            const int cur = AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_);
            if (cur <= 0)
            {
                transportKnobDragAccumY_ = juce::jmax(transportKnobDragAccumY_, 0.0f);
                break;
            }
            transportKnobDragAccumY_ += threshold;
            applyIdwPowerStepIndex(cur - 1);
        }
        idwPowerPointerVisualRad_ = AnalysisIdwPowerKnob::stepIndexToPointerAngle(
            AnalysisIdwPowerKnob::powerToStepIndex(content_.idwPower_));
        idwPowerPointerVelRad_ = 0.0f;
        knobPointerAnimator_.stopTimer();
        content_.repaint();
        return;
    }

    if (analysisStepKnobDragActive_)
    {
        transportKnobDragAccumY_ += dy;
        const float threshold = TransportKnobDrag::kPixelsPerStep / fine;
        while (transportKnobDragAccumY_ >= threshold)
        {
            if (analysisStepStepIndex_ >= AnalysisStepKnob::kMaxStepIndex)
            {
                transportKnobDragAccumY_ = juce::jmin(transportKnobDragAccumY_, 0.0f);
                break;
            }
            transportKnobDragAccumY_ -= threshold;
            applyAnalysisStepStepIndex(analysisStepStepIndex_ + 1);
        }
        while (transportKnobDragAccumY_ <= -threshold)
        {
            if (analysisStepStepIndex_ <= 0)
            {
                transportKnobDragAccumY_ = juce::jmax(transportKnobDragAccumY_, 0.0f);
                break;
            }
            transportKnobDragAccumY_ += threshold;
            applyAnalysisStepStepIndex(analysisStepStepIndex_ - 1);
        }
        analysisStepPointerVisualRad_ = AnalysisStepKnob::stepIndexToPointerAngle(analysisStepStepIndex_);
        analysisStepPointerVelRad_ = 0.0f;
        knobPointerAnimator_.stopTimer();
        content_.repaint();
        return;
    }

    if (analysisKnobDragActive_)
    {
        transportKnobDragAccumY_ += dy;
        const float threshold = TransportKnobDrag::kPixelsPerStep / fine;
        while (transportKnobDragAccumY_ >= threshold)
        {
            if (analysisWindowStepIndex_ >= AnalysisWindowKnob::kMaxStepIndex)
            {
                transportKnobDragAccumY_ = juce::jmin(transportKnobDragAccumY_, 0.0f);
                break;
            }
            transportKnobDragAccumY_ -= threshold;
            applyAnalysisWindowStepIndex(analysisWindowStepIndex_ + 1);
        }
        while (transportKnobDragAccumY_ <= -threshold)
        {
            if (analysisWindowStepIndex_ <= 0)
            {
                transportKnobDragAccumY_ = juce::jmax(transportKnobDragAccumY_, 0.0f);
                break;
            }
            transportKnobDragAccumY_ += threshold;
            applyAnalysisWindowStepIndex(analysisWindowStepIndex_ - 1);
        }
        analysisKnobPointerVisualRad_ = AnalysisWindowKnob::stepIndexToPointerAngle(analysisWindowStepIndex_);
        analysisKnobPointerVelRad_ = 0.0f;
        knobPointerAnimator_.stopTimer();
        content_.repaint();
        return;
    }

    if (transportProgressDragActive_)
    {
        if (recording_ != nullptr)
        {
            const int totalFrames = getTotalFrameCount();
            if (totalFrames > 0)
            {
                const int lastFrame = totalFrames - 1;
                auto bounds = getLocalBounds();
                currentFrameIndex_ = TransportStrip::frameIndexFromProgressX(e.x, bounds.getRight(), lastFrame);
                refreshTopoFromRecording();
                content_.repaint();
            }
        }
        return;
    }

    if (dragStarted_)
    {
        log2D("mouseDrag x=" + juce::String(e.x) + " y=" + juce::String(e.y));
        windowDragger_.dragComponent(this, e, nullptr);
    }
}

void Map2DWindow::mouseUp(const juce::MouseEvent& e)
{
    log2D("mouseUp");
    const bool wasAnyKnobDrag = analysisKnobDragActive_ || analysisStepKnobDragActive_ || diffusionKnobDragActive_
                                || idwPowerKnobDragActive_;
    dragStarted_ = false;
    transportProgressDragActive_ = false;
    analysisKnobDragActive_ = false;
    analysisStepKnobDragActive_ = false;
    diffusionKnobDragActive_ = false;
    idwPowerKnobDragActive_ = false;
    transportKnobDragAccumY_ = 0.0f;
    if (wasAnyKnobDrag)
        kickTransportKnobPointerAnimation();
}

void Map2DWindow::setViewSmoothingEnabled(bool enabled)
{
    if (viewSmoothingEnabled_ == enabled)
        return;

    viewSmoothingEnabled_ = enabled;
    analysisAccumMs_ = 0;
    channelAlphaDisplaySmoothed_.clear();
    lastSmoothedFrameIndex_ = -1;
    if (!enabled)
        content_.clearVisualSmoothingState();
    refreshTopoFromRecording(TopoRefreshMode::FullSnap);

    if (!recording_ || !playbackActive_)
        return;

    if (viewSmoothingEnabled_)
        startTimerHz(displayRefreshHz_);
    else
        startTimer(computePlaybackIntervalMs());
}

void Map2DWindow::applyDisplayRefreshHz(int hz)
{
    if (hz != 30 && hz != 60 && hz != 120)
        hz = 60;
    if (displayRefreshHz_ == hz)
        return;
    displayRefreshHz_ = hz;
    if (knobPointerAnimator_.isTimerRunning())
    {
        knobPointerAnimator_.stopTimer();
        kickTransportKnobPointerAnimation();
    }
    if (playbackActive_ && viewSmoothingEnabled_)
        startTimerHz(displayRefreshHz_);
}

void Map2DWindow::setVisualLerpFactor(float k)
{
    k = juce::jlimit(0.01f, 1.0f, k);
    k = (float) juce::roundToInt(k * 100.0f) / 100.0f;
    visualLerpFactor_ = k;
}

void Map2DWindow::setPlaybackActive(bool active)
{
    if (active == playbackActive_)
        return;

    playbackActive_ = active;
    content_.playbackActive_ = active; // used for the glow
    content_.repaint();

    if (!recording_)
        return;

    if (playbackActive_)
    {
        // Make sure we start on a valid frame.
        const int totalFrames = getTotalFrameCount();
        if (totalFrames <= 0)
            return;
        currentFrameIndex_ = juce::jlimit(0, totalFrames - 1, currentFrameIndex_);
        analysisAccumMs_ = 0;
        if (viewSmoothingEnabled_)
            refreshTopoFromRecording(TopoRefreshMode::FullSnap);
        if (viewSmoothingEnabled_)
            startTimerHz(displayRefreshHz_);
        else
            startTimer(computePlaybackIntervalMs());
    }
    else
    {
        stopTimer();
        analysisAccumMs_ = 0;
    }
}

int Map2DWindow::computePlaybackIntervalMs() const
{
    if (!recording_ || stepSamples_ < 1 || playbackSpeedMultiplier_ <= 0.0f)
        return 100;

    const double sr = juce::jmax(1.0e-6, recording_->sampleRate);
    const double secondsPerFrame = (double)stepSamples_ / sr;
    const double secondsPerTick = secondsPerFrame / (double)playbackSpeedMultiplier_;
    const int ms = (int)juce::roundToInt(secondsPerTick * 1000.0);
    return juce::jmax(8, ms); // don't hammer the UI thread
}

void Map2DWindow::timerCallback()
{
    if (!recording_ || !playbackActive_)
        return;

    const int totalFrames = getTotalFrameCount();
    if (totalFrames <= 0)
    {
        setPlaybackActive(false);
        return;
    }

    const int last = totalFrames - 1;

    if (!viewSmoothingEnabled_)
    {
        if (currentFrameIndex_ >= last)
        {
            setPlaybackActive(false);
            currentFrameIndex_ = last;
            refreshTopoFromRecording(TopoRefreshMode::FullSnap);
            return;
        }

        ++currentFrameIndex_;
        refreshTopoFromRecording(TopoRefreshMode::FullSnap);
        return;
    }

    if (currentFrameIndex_ >= last)
    {
        setPlaybackActive(false);
        currentFrameIndex_ = last;
        refreshTopoFromRecording(TopoRefreshMode::FullSnap);
        return;
    }

    const int dt = juce::jmax(1, getTimerInterval());
    analysisAccumMs_ += dt;
    const int analysisMs = juce::jmax(1, computePlaybackIntervalMs());

    if (analysisAccumMs_ >= analysisMs && currentFrameIndex_ < last)
    {
        analysisAccumMs_ -= analysisMs;
        ++currentFrameIndex_;
        refreshTopoFromRecording(TopoRefreshMode::AnalysisTargetsOnly);
    }

    if (currentFrameIndex_ >= last)
    {
        setPlaybackActive(false);
        currentFrameIndex_ = last;
        refreshTopoFromRecording(TopoRefreshMode::FullSnap);
        return;
    }

    refreshTopoFromRecording(TopoRefreshMode::VisualInterpolate);
}

//==============================================================================
// Boutons presets EEG (même look que BandB1Window bande 2 — survol, sélection, clic visuel).

namespace
{
struct EegBandPresetSpec
{
    juce::String label;
    juce::Colour colour;
};

static const EegBandPresetSpec kEegBandPresetSpecs[5] = {
    { juce::String::fromUTF8("\xce\xb4"), juce::Colour(0xff7766ff) },
    { juce::String::fromUTF8("\xce\xb8"), juce::Colour(0xff00cfff) },
    { juce::String::fromUTF8("\xce\xb1"), juce::Colour(0xff00e87a) },
    { juce::String::fromUTF8("\xce\xb2"), juce::Colour(0xffffe100) },
    { juce::String::fromUTF8("\xce\xb3"), juce::Colour(0xffff3d6e) },
};
} // namespace

class Map2DWindow::ContentComponent::EegBandPresetButton final : public juce::Component
{
public:
    static constexpr int kBtnW = 29;
    static constexpr int kBtnH = 18;
    static constexpr int kGap = 5;
    static constexpr float kCorner = 2.6f;

    EegBandPresetButton(int presetIndex, std::function<void(int)> onVisualSelect)
        : index_(juce::jlimit(0, 4, presetIndex)),
          onVisualSelect_(std::move(onVisualSelect))
    {
        setWantsKeyboardFocus(false);
    }

    void setSelected(bool s)
    {
        if (selected_ == s)
            return;
        selected_ = s;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto& spec = kEegBandPresetSpecs[(size_t)index_];
        auto bounds = getLocalBounds().toFloat();

        auto* cc = dynamic_cast<Map2DWindow::ContentComponent*>(getParentComponent());
        const auto pv = cc != nullptr ? cc->getVisualPreset() : Map2DWindow::ContentComponent::VisualPreset::Dark;
        const bool cream = pv == Map2DWindow::ContentComponent::VisualPreset::Cream;
        const bool white = pv == Map2DWindow::ContentComponent::VisualPreset::White;

        juce::Graphics::ScopedSaveState ss(g);
        const float scale = pressed_ ? 0.96f : 1.0f;
        const auto c = bounds.getCentre();
        g.addTransform(juce::AffineTransform::scale(scale, scale, c.x, c.y));

        if (cream)
        {
            g.setColour(juce::Colour(0xffc4b8aa));
            g.fillRoundedRectangle(bounds, kCorner);
        }
        else if (white)
        {
            g.setColour(juce::Colour(0xff2c2c2c));
            g.fillRoundedRectangle(bounds, kCorner);
        }

        float fillAlpha = 0.0f;
        if (!selected_ && hover_)
            fillAlpha = 0.13f;
        else if (selected_ && !hover_)
            fillAlpha = 0.18f;
        else if (selected_ && hover_)
            fillAlpha = 0.22f;

        if (fillAlpha > 0.0f)
        {
            g.setColour(spec.colour.withAlpha(fillAlpha));
            g.fillRoundedRectangle(bounds, kCorner);
        }
        if (pressed_)
        {
            g.setColour(spec.colour.withAlpha(0.10f));
            g.fillRoundedRectangle(bounds, kCorner);
        }

        const float borderAlpha = hover_ ? 0.35f : (selected_ ? 0.40f : 0.2f);
        g.setColour(spec.colour.withAlpha(borderAlpha));
        g.drawRoundedRectangle(bounds.reduced(0.5f), kCorner, 1.0f);

        g.setColour(spec.colour);
        g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 13.0f, juce::Font::plain)));
        g.drawText(spec.label, getLocalBounds(), juce::Justification::centred, true);
    }

    void mouseEnter(const juce::MouseEvent&) override
    {
        hover_ = true;
        repaint();
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        hover_ = false;
        pressed_ = false;
        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!e.mods.isLeftButtonDown())
            return;
        pressed_ = true;
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        const bool wasPressed = pressed_;
        pressed_ = false;
        if (wasPressed && e.mouseWasClicked() && getLocalBounds().contains(e.getPosition()))
        {
            if (onVisualSelect_)
                onVisualSelect_(index_);
        }
        repaint();
    }

private:
    int index_;
    bool hover_ = false;
    bool selected_ = false;
    bool pressed_ = false;
    std::function<void(int)> onVisualSelect_;
};

juce::Point<int> Map2DWindow::ContentComponent::diffusionKnobCenterTransport(int stripX, int knobRowY, int knobRowH)
{
    const auto cw = AnalysisWindowKnob::knobCenterWindow(stripX, knobRowY, knobRowH);
    const int presetStartX = cw.x + AnalysisWindowKnob::kKnobRadius + 28;
    const int presetsEndX = presetStartX + 5 * EegBandPresetButton::kBtnW + 4 * EegBandPresetButton::kGap;
    const int cy = AnalysisWindowKnob::knobCenterY(knobRowY, knobRowH);
    const int cx = presetsEndX + AnalysisDiffusionKnob::kGapAfterPresets + AnalysisDiffusionKnob::kKnobRadius;
    return { cx, cy };
}

juce::Rectangle<int> Map2DWindow::ContentComponent::diffusionKnobHitRectTransport(int stripX, int knobRowY, int knobRowH)
{
    const auto c = diffusionKnobCenterTransport(stripX, knobRowY, knobRowH);
    const int ext = AnalysisDiffusionKnob::kKnobRadius + AnalysisDiffusionKnob::kKnobHitExtra;
    return juce::Rectangle<int>(c.x - ext, c.y - ext, ext * 2, ext * 2);
}

juce::Point<int> Map2DWindow::ContentComponent::idwPowerKnobCenterTransport(int stripX, int knobRowY, int knobRowH)
{
    const auto d = diffusionKnobCenterTransport(stripX, knobRowY, knobRowH);
    const int cx = d.x + AnalysisDiffusionKnob::kKnobRadius + AnalysisIdwPowerKnob::kGapAfterDiffusionKnob
                   + AnalysisIdwPowerKnob::kKnobRadius;
    return { cx, d.y };
}

juce::Rectangle<int> Map2DWindow::ContentComponent::idwPowerKnobHitRectTransport(int stripX, int knobRowY, int knobRowH)
{
    const auto c = idwPowerKnobCenterTransport(stripX, knobRowY, knobRowH);
    const int ext = AnalysisIdwPowerKnob::kKnobRadius + AnalysisIdwPowerKnob::kKnobHitExtra;
    return juce::Rectangle<int>(c.x - ext, c.y - ext, ext * 2, ext * 2);
}

Map2DWindow::ContentComponent::~ContentComponent() = default;

Map2DWindow::ContentComponent::ContentComponent(const juce::String& name, bool drawHeadSilhouette)
    : toolName_(name), drawHeadSilhouette_(drawHeadSilhouette)
{
    grid_.assign((size_t)gridSize_ * (size_t)gridSize_, 0.0f);
    setOpaque(true);
    addAndMakeVisible(menuBar_);

    auto syncPresetVisual = [this](int idx)
    {
        if (auto* w = findParentComponentOfClass<Map2DWindow>())
            w->applyMapEegBandPreset(idx);
        for (int j = 0; j < 5; ++j)
            if (eegBandPresetButtons_[(size_t)j])
                eegBandPresetButtons_[(size_t)j]->setSelected(j == idx);
    };
    for (int i = 0; i < 5; ++i)
    {
        eegBandPresetButtons_[(size_t)i] = std::make_unique<EegBandPresetButton>(i, syncPresetVisual);
        addAndMakeVisible(*eegBandPresetButtons_[(size_t)i]);
    }
    if (eegBandPresetButtons_[2])
        eegBandPresetButtons_[2]->setSelected(true);

    clipPercentileRangeSlider_ = std::make_unique<juce::Slider>(juce::Slider::TwoValueHorizontal,
                                                                juce::Slider::NoTextBox);
    clipPercentileRangeSlider_->setRange(0.0, 100.0, 0.5);
    clipPercentileRangeSlider_->setMinValue(2.0, juce::dontSendNotification);
    clipPercentileRangeSlider_->setMaxValue(98.0, juce::dontSendNotification);
    clipPercentileRangeSlider_->setPopupDisplayEnabled(false, false, nullptr);
    clipPercentileRangeSlider_->setColour(juce::Slider::trackColourId, juce::Colour(0xff1a1a1a));
    clipPercentileRangeSlider_->setColour(juce::Slider::rotarySliderFillColourId,
                                          juce::Colour(0xff5c4d8a).withAlpha(0.28f));
    clipPercentileRangeSlider_->setColour(juce::Slider::thumbColourId, juce::Colour(0xff9a9a9a));
    clipPercentileRangeSlider_->setVelocityBasedMode(false);
    clipPercentileRangeSlider_->setSliderSnapsToMousePosition(true);
    clipPercentileRangeSlider_->onValueChange = [this] { handleClipPercentileSliderChanged(); };
    addAndMakeVisible(*clipPercentileRangeSlider_);

    topoAbsoluteScaleToggle_ = std::make_unique<TopoAbsoluteScaleControl>();
    topoAbsoluteScaleToggle_->onStateChanged = [this](bool on)
    {
        if (auto* w = findParentComponentOfClass<Map2DWindow>())
            w->setTopoAbsoluteScale(on);
    };
    addAndMakeVisible(*topoAbsoluteScaleToggle_);

    applyPreset(preset_);
}

void Map2DWindow::ContentComponent::clearVisualSmoothingState()
{
    visualTargetAlphaDb_.clear();
    visualCurrentAlphaDb_.clear();
}

void Map2DWindow::ContentComponent::syncElectrodesSmoothingFull(const std::vector<juce::String>& names,
                                                                const std::vector<float>& alphaDbValues,
                                                                bool snapCurrentToTarget,
                                                                const std::vector<char>* recordingTopoFlag,
                                                                const std::vector<float>* recordingTopo2dX,
                                                                const std::vector<float>* recordingTopo2dY)
{
    electrodes_.clear();

    const int n = (int)juce::jmin(names.size(), alphaDbValues.size());
    if (n == 0)
    {
        map2dDualLog("syncElectrodesSmoothingFull: 0 noms — topo vide");
        clearVisualSmoothingState();
        rebuildContours();
        repaint();
        return;
    }

    if (snapCurrentToTarget)
        clearVisualSmoothingState();

    electrodes_.reserve((size_t)n);

    auto& reg = ElectrodeRegistry::getInstance();
    const auto loadErr = reg.getLoadError();
    if (loadErr.isNotEmpty())
        map2dDualLog("syncElectrodesSmoothingFull: ElectrodeRegistry loadError: " + loadErr);

    int resolved = 0;
    int unresolved = 0;
    int fromRecording = 0;
    juce::String unresolvedSample;
    constexpr int kMaxUnresLines = 96;

    for (int i = 0; i < n; ++i)
    {
        if (map2dUseRecordingTopoXY(recordingTopoFlag, recordingTopo2dX, recordingTopo2dY, n, i))
        {
            Electrode2D e;
            juce::String key = reg.canonicalize(names[(size_t)i]);
            if (key.isEmpty())
                key = names[(size_t)i];
            e.name = key.isEmpty() ? names[(size_t)i] : key;

            e.x = (*recordingTopo2dX)[(size_t)i];
            e.y = (*recordingTopo2dY)[(size_t)i];

            const float v = alphaDbValues[(size_t)i];
            visualTargetAlphaDb_[e.name] = v;
            if (snapCurrentToTarget)
                visualCurrentAlphaDb_[e.name] = v;
            else if (visualCurrentAlphaDb_.find(e.name) == visualCurrentAlphaDb_.end())
                visualCurrentAlphaDb_[e.name] = v;

            e.alphaDb = visualCurrentAlphaDb_[e.name];

            electrodes_.push_back(std::move(e));
            ++resolved;
            ++fromRecording;
            continue;
        }

        ElectrodeRegistry::ElectrodeCoords c{};
        if (!reg.resolve(names[(size_t)i], c))
        {
            ++unresolved;
            if (unresolved <= kMaxUnresLines)
                unresolvedSample << "\n    [" << i << "] \"" << names[(size_t)i] << "\"";
            continue;
        }

        Electrode2D e;
        e.name = reg.canonicalize(names[(size_t)i]);
        if (e.name.isEmpty())
            e.name = names[(size_t)i];

        e.x = c.x2d;
        e.y = c.y2d;

        const float v = alphaDbValues[(size_t)i];
        visualTargetAlphaDb_[e.name] = v;
        if (snapCurrentToTarget)
            visualCurrentAlphaDb_[e.name] = v;
        else if (visualCurrentAlphaDb_.find(e.name) == visualCurrentAlphaDb_.end())
            visualCurrentAlphaDb_[e.name] = v;

        e.alphaDb = visualCurrentAlphaDb_[e.name];

        electrodes_.push_back(std::move(e));
        ++resolved;
    }

    {
        juce::String tail;
        if (unresolved > 0)
        {
            tail << "  détail non résolus:" << unresolvedSample;
            if (unresolved > kMaxUnresLines)
                tail << "\n    ... " << juce::String(unresolved - kMaxUnresLines) << " autres";
        }
        map2dDualLog(juce::String("syncElectrodesSmoothingFull: snap=") + juce::String(snapCurrentToTarget ? "oui" : "non")
                       + " noms=" + juce::String(n) + " placés=" + juce::String(resolved) + " (dont Recording XY="
                       + juce::String(fromRecording) + ") non_résolus=" + juce::String(unresolved) + " electrodes_.size="
                       + juce::String((int)electrodes_.size()) + " " + tail);
    }

    normalizeElectrodePositionsToHeadDisk();
    rebuildContours();
    repaint();
}

void Map2DWindow::ContentComponent::updateVisualTargetsOnly(const std::vector<juce::String>& names,
                                                            const std::vector<float>& alphaDbValues,
                                                            const std::vector<char>* recordingTopoFlag,
                                                            const std::vector<float>* recordingTopo2dX,
                                                            const std::vector<float>* recordingTopo2dY)
{
    auto& reg = ElectrodeRegistry::getInstance();
    const int n = (int)juce::jmin(names.size(), alphaDbValues.size());
    for (int i = 0; i < n; ++i)
    {
        const float v = alphaDbValues[(size_t)i];

        if (map2dUseRecordingTopoXY(recordingTopoFlag, recordingTopo2dX, recordingTopo2dY, n, i))
        {
            juce::String key = reg.canonicalize(names[(size_t)i]);
            if (key.isEmpty())
                key = names[(size_t)i];
            visualTargetAlphaDb_[key] = v;
            if (visualCurrentAlphaDb_.find(key) == visualCurrentAlphaDb_.end())
                visualCurrentAlphaDb_[key] = v;
            continue;
        }

        ElectrodeRegistry::ElectrodeCoords c{};
        if (!reg.resolve(names[(size_t)i], c))
            continue;

        juce::String key = reg.canonicalize(names[(size_t)i]);
        if (key.isEmpty())
            key = names[(size_t)i];

        visualTargetAlphaDb_[key] = v;
        if (visualCurrentAlphaDb_.find(key) == visualCurrentAlphaDb_.end())
            visualCurrentAlphaDb_[key] = v;
    }
}

void Map2DWindow::ContentComponent::stepVisualSmoothingAnimation()
{
    if (electrodes_.empty())
        return;

    auto* mw = findParentComponentOfClass<Map2DWindow>();
    const float baseK = mw != nullptr ? mw->getVisualLerpFactor() : 0.15f;
    const float hz = (float) juce::jmax(1, mw != nullptr ? mw->getDisplayRefreshHz() : 60);
    const float k = juce::jlimit(0.01f, 1.0f, baseK * (60.0f / hz));

    for (auto& e : electrodes_)
    {
        auto itT = visualTargetAlphaDb_.find(e.name);
        if (itT == visualTargetAlphaDb_.end())
            continue;

        float target = itT->second;
        if (!std::isfinite(target))
            continue;

        float cur = target;
        auto itC = visualCurrentAlphaDb_.find(e.name);
        if (itC != visualCurrentAlphaDb_.end() && std::isfinite(itC->second))
            cur = itC->second;
        else
            visualCurrentAlphaDb_[e.name] = cur;

        const float newCur = cur + (target - cur) * k;
        visualCurrentAlphaDb_[e.name] = newCur;
        e.alphaDb = newCur;
    }

    rebuildContours(false);
    repaint();
}

void Map2DWindow::ContentComponent::syncElectrodesFromAlpha(const std::vector<juce::String>& names,
                                                              const std::vector<float>& alphaDbValues,
                                                              const std::vector<char>* recordingTopoFlag,
                                                              const std::vector<float>* recordingTopo2dX,
                                                              const std::vector<float>* recordingTopo2dY)
{
    electrodes_.clear();

    const int n = (int)juce::jmin(names.size(), alphaDbValues.size());
    if (n == 0)
    {
        map2dDualLog("syncElectrodesFromAlpha: 0 noms (après FFT/inclusion) — pas d’électrode à placer");
        rebuildContours();
        repaint();
        return;
    }

    electrodes_.reserve((size_t)n);

    auto& reg = ElectrodeRegistry::getInstance();
    const auto loadErr = reg.getLoadError();
    if (loadErr.isNotEmpty())
        map2dDualLog("syncElectrodesFromAlpha: ElectrodeRegistry loadError: " + loadErr);

    int resolved = 0;
    int unresolved = 0;
    int fromRecording = 0;
    juce::String unresolvedSample;
    constexpr int kMaxUnresLines = 96;

    for (int i = 0; i < n; ++i)
    {
        if (map2dUseRecordingTopoXY(recordingTopoFlag, recordingTopo2dX, recordingTopo2dY, n, i))
        {
            Electrode2D e;
            e.name = reg.canonicalize(names[(size_t)i]);
            if (e.name.isEmpty())
                e.name = names[(size_t)i];

            e.x = (*recordingTopo2dX)[(size_t)i];
            e.y = (*recordingTopo2dY)[(size_t)i];
            e.alphaDb = alphaDbValues[(size_t)i];

            electrodes_.push_back(std::move(e));
            ++resolved;
            ++fromRecording;
            continue;
        }

        ElectrodeRegistry::ElectrodeCoords c{};
        if (!reg.resolve(names[(size_t)i], c))
        {
            ++unresolved;
            if (unresolved <= kMaxUnresLines)
                unresolvedSample << "\n    [" << i << "] \"" << names[(size_t)i] << "\"";
            continue;
        }

        Electrode2D e;
        e.name = reg.canonicalize(names[(size_t)i]);
        if (e.name.isEmpty())
            e.name = names[(size_t)i];

        e.x = c.x2d;
        e.y = c.y2d;
        e.alphaDb = alphaDbValues[(size_t)i];

        electrodes_.push_back(std::move(e));
        ++resolved;
    }

    {
        juce::String tail;
        if (unresolved > 0)
        {
            tail << "  détail non résolus:" << unresolvedSample;
            if (unresolved > kMaxUnresLines)
                tail << "\n    ... " << juce::String(unresolved - kMaxUnresLines) << " autres";
        }
        map2dDualLog(juce::String("syncElectrodesFromAlpha: noms_en_entrée=") + juce::String(n)
                       + " placés=" + juce::String(resolved) + " (dont Recording XY=" + juce::String(fromRecording)
                       + ") registre_seuls=" + juce::String(resolved - fromRecording) + " non_résolus="
                       + juce::String(unresolved) + " electrodes_.size=" + juce::String((int)electrodes_.size()) + " "
                       + tail);
    }

    normalizeElectrodePositionsToHeadDisk();
    rebuildContours();
    repaint();
}

void Map2DWindow::ContentComponent::setTransportReadouts(double timeSeconds, int frameIndex, int totalFrames)
{
    ledTimeSec_ = timeSeconds;
    ledFrameIndex_ = frameIndex;
    ledTotalFrames_ = totalFrames;
    repaint();
}

void Map2DWindow::ContentComponent::normalizeElectrodePositionsToHeadDisk()
{
    if (electrodes_.empty())
    {
        idwPrecomputedWeights_.clear();
        return;
    }

    float maxR = 0.0f;
    for (const auto& e : electrodes_)
    {
        const float r = std::sqrt(e.x * e.x + e.y * e.y);
        maxR = juce::jmax(maxR, r);
    }

    if (maxR >= 1.0e-6f)
    {
        const float s = headDiskInset / maxR;
        for (auto& e : electrodes_)
        {
            e.x *= s;
            e.y *= s;
        }
    }

    rebuildIdwWeightMatrix();
}

void Map2DWindow::ContentComponent::rebuildIdwWeightsFromEpsilon()
{
    const int W = gridSize_;
    const int H = gridSize_;
    const int nEl = (int)electrodes_.size();
    const size_t nCells = (size_t)W * (size_t)H;
    const size_t expectedD2 = nCells * (size_t)nEl;
    if (nEl < 1 || idwDistanceSquared_.size() != expectedD2 || idwCellValid_.size() != nCells)
        return;

    idwPrecomputedWeights_.resize(expectedD2);
    const float eps = juce::jmax(1.0e-6f, idwEpsilon_);
    const float* d2Base = idwDistanceSquared_.data();
    float* wBase = idwPrecomputedWeights_.data();

    for (size_t cell = 0; cell < nCells; ++cell)
    {
        float* wRow = wBase + cell * (size_t)nEl;
        if (!idwCellValid_[cell])
        {
            for (int ei = 0; ei < nEl; ++ei)
                wRow[(size_t)ei] = 0.0f;
            continue;
        }

        const float* d2Row = d2Base + cell * (size_t)nEl;
        const int p = juce::jlimit(1, 4, idwPower_);
        for (int ei = 0; ei < nEl; ++ei)
        {
            const float d2 = d2Row[(size_t)ei];
            float denom = d2 + eps;
            switch (p)
            {
            case 1:
                denom = sqrtf(d2) + eps;
                break;
            case 2:
                denom = d2 + eps;
                break;
            case 3: {
                const float d = sqrtf(d2);
                denom = d2 * d + eps;
                break;
            }
            case 4:
                denom = d2 * d2 + eps;
                break;
            default:
                break;
            }
            wRow[(size_t)ei] = 1.0f / denom;
        }
    }
}

void Map2DWindow::ContentComponent::rebuildIdwWeightMatrix()
{
    const int W = gridSize_;
    const int H = gridSize_;
    const int nEl = (int)electrodes_.size();
    idwDistanceSquared_.clear();
    idwCellValid_.clear();
    idwPrecomputedWeights_.clear();
    if (nEl < 1)
        return;

    const size_t nCells = (size_t)W * (size_t)H;
    idwDistanceSquared_.resize(nCells * (size_t)nEl);
    idwCellValid_.assign(nCells, 0);

    const float span = (gridMax_ - gridMin_);
    float* d2Data = idwDistanceSquared_.data();

    for (int gy = 0; gy < H; ++gy)
    {
        const float y = gridMin_ + span * ((float)gy / (float)(H - 1));
        for (int gx = 0; gx < W; ++gx)
        {
            const float x = gridMin_ + span * ((float)gx / (float)(W - 1));
            const size_t cell = (size_t)gy * (size_t)W + (size_t)gx;
            float* row = d2Data + cell * (size_t)nEl;

            const float r2 = x * x + y * y;
            if (r2 > 1.0f)
                continue;

            idwCellValid_[cell] = 1;
            for (int ei = 0; ei < nEl; ++ei)
            {
                const auto& el = electrodes_[(size_t)ei];
                const float dx = x - el.x;
                const float dy = y - el.y;
                row[(size_t)ei] = dx * dx + dy * dy;
            }
        }
    }

    rebuildIdwWeightsFromEpsilon();
}

void Map2DWindow::ContentComponent::applyContourGridResolution(int gridExtent)
{
    if (gridExtent != 64 && gridExtent != 128 && gridExtent != 256)
        return;
    if (gridSize_ == gridExtent)
        return;

    gridSize_ = gridExtent;
    grid_.assign((size_t)gridSize_ * (size_t)gridSize_, 0.0f);
    idwPrecomputedWeights_.clear();
    idwDistanceSquared_.clear();
    idwCellValid_.clear();
    rebuildIdwWeightMatrix();
    rebuildContours();
    repaint();
}

void Map2DWindow::ContentComponent::applyContourLineDensity(int nLevels)
{
    nLevels = juce::jlimit(5, 75, nLevels);
    if (contourNLevels_ == nLevels)
        return;
    contourNLevels_ = nLevels;
    rebuildContours(false);
    repaint();
}

void Map2DWindow::ContentComponent::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(customTitleBarHeight);
    menuBar_.setBounds(area.removeFromTop(menuBarHeight));

    const int compH = getHeight();
    const int stripY = compH - transportBarHeight;
    const int knobRowY = stripY + transportNavBandHeight;
    constexpr int stripX = 0;
    const auto cw = AnalysisWindowKnob::knobCenterWindow(stripX, knobRowY, transportKnobRowHeight);
    const int presetStartX = cw.x + AnalysisWindowKnob::kKnobRadius + 28;
    const int presetY = knobRowY + (transportKnobRowHeight - EegBandPresetButton::kBtnH) / 2;
    for (int i = 0; i < 5; ++i)
        if (eegBandPresetButtons_[(size_t)i])
            eegBandPresetButtons_[(size_t)i]->setBounds(
                presetStartX + i * (EegBandPresetButton::kBtnW + EegBandPresetButton::kGap),
                presetY,
                EegBandPresetButton::kBtnW,
                EegBandPresetButton::kBtnH);

    // Percentile slider: moderate width, flush right end of the bar (knob row, vertical stack from Decay knob top).
    clipPercentileSliderBounds_ = {};
    if (clipPercentileRangeSlider_ != nullptr)
    {
        constexpr int kPercentileSliderH = 16;
        constexpr int kGapSliderCaption = 2;
        constexpr int kCaptionStackH = 11;
        constexpr int kGapCaptionToToggle = 2;
        constexpr int kAbsToggleH = 12;
        constexpr int kSliderPadL = 12;
        constexpr int kSliderPreferredW = 168;

        const auto cPow = idwPowerKnobCenterTransport(stripX, knobRowY, transportKnobRowHeight);
        const int rPow = AnalysisIdwPowerKnob::kKnobRadius;
        const int decayTop = cPow.y - rPow;

        const int stackH = kPercentileSliderH + kGapSliderCaption + kCaptionStackH;
        int sliderY = decayTop - stackH;
        if (sliderY < knobRowY)
            sliderY = knobRowY;

        const int sliderRight = getWidth() - TransportStrip::rightPad;
        const int maxW = juce::jmax(0, sliderRight - stripX - kSliderPadL);
        const int sliderW = juce::jmin(kSliderPreferredW, maxW);
        const int sliderX = sliderRight - sliderW;

        if (sliderW >= 48 && sliderX >= stripX + kSliderPadL)
        {
            clipPercentileRangeSlider_->setVisible(true);
            clipPercentileRangeSlider_->setBounds(sliderX, sliderY, sliderW, kPercentileSliderH);
            clipPercentileSliderBounds_ = { sliderX, sliderY, sliderW, kPercentileSliderH };
            if (topoAbsoluteScaleToggle_ != nullptr)
            {
                topoAbsoluteScaleToggle_->setVisible(true);
                const int toggleY = clipPercentileSliderBounds_.getBottom() + 1 + kCaptionStackH + kGapCaptionToToggle;
                topoAbsoluteScaleToggle_->setBounds(sliderX, toggleY, sliderW, kAbsToggleH);
            }
        }
        else
        {
            clipPercentileRangeSlider_->setVisible(false);
            if (topoAbsoluteScaleToggle_ != nullptr)
                topoAbsoluteScaleToggle_->setVisible(false);
        }
    }
    else if (topoAbsoluteScaleToggle_ != nullptr)
    {
        topoAbsoluteScaleToggle_->setVisible(false);
    }
}

void Map2DWindow::ContentComponent::mouseDown(const juce::MouseEvent& e)
{
    if (auto* w = findParentComponentOfClass<Map2DWindow>())
        w->mouseDown(e.getEventRelativeTo(w));
}

void Map2DWindow::ContentComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (auto* w = findParentComponentOfClass<Map2DWindow>())
        w->mouseDrag(e.getEventRelativeTo(w));
}

void Map2DWindow::ContentComponent::mouseUp(const juce::MouseEvent& e)
{
    if (auto* w = findParentComponentOfClass<Map2DWindow>())
        w->mouseUp(e.getEventRelativeTo(w));
}

juce::Point<float> Map2DWindow::ContentComponent::gridToPixels(float gx, float gy) const
{
    auto contentArea = getLocalBounds()
                           .withTrimmedTop(customTitleBarHeight + menuBarHeight)
                           .withTrimmedBottom(transportBarHeight)
                           .toFloat();
    float cx, cy, scale;
    mapLayoutMetrics(contentArea, cx, cy, scale);
    if (researchMode_)
        scale *= kResearchTopoVisualScaleFactor;
    return topoGridToPixels(cx, cy, scale, gx, gy);
}

static inline float lerp(float a, float b, float t) { return a + (b - a) * t; }

void Map2DWindow::ContentComponent::rebuildContours(bool verboseLog)
{
    if (verboseLog)
        log2D("rebuildContours begin");
    contoursByLevel_.clear();
    gridVMin_ = 0.0f;
    gridVMax_ = 0.0f;

    if (electrodes_.empty())
    {
        idwPrecomputedWeights_.clear();
        idwDistanceSquared_.clear();
        idwCellValid_.clear();
        if (verboseLog)
            log2D("rebuildContours early return: electrodes_ is empty");
        return;
    }

    // Build grid in [-1.1, 1.1]^2 puis contours alpha (isovaleurs à bornes fixes).
    const int W = gridSize_;
    const int H = gridSize_;
    const size_t nCells = (size_t)W * (size_t)H;
    if (grid_.size() != nCells)
        grid_.assign(nCells, 0.0f);

    const int nEl = (int)electrodes_.size();
    const size_t expectedWeights = nCells * (size_t)nEl;
    if (idwPrecomputedWeights_.size() != expectedWeights)
        rebuildIdwWeightMatrix();

    const float span = (gridMax_ - gridMin_);

    auto buildBandContours =
        [&](auto valueGetter,
            std::vector<std::vector<std::vector<juce::Point<float>>>>& outContours,
            float& outVMin,
            float& outVMax)
    {
        outContours.clear();
        outVMin = 0.0f;
        outVMax = 0.0f;

        bool first = true;
        int finiteCount = 0;

        // IDW : poids 1/(d^p+ε) pré-calculés × valeurs courantes par électrode.
        const float* weightBase = idwPrecomputedWeights_.data();
        for (int gy = 0; gy < H; ++gy)
        {
            for (int gx = 0; gx < W; ++gx)
            {
                const size_t cell = (size_t)gy * (size_t)W + (size_t)gx;
                const float* wRow = weightBase + cell * (size_t)nEl;

                float sumW = 0.0f;
                float sumV = 0.0f;
                for (int ei = 0; ei < nEl; ++ei)
                {
                    const float w = wRow[(size_t)ei];
                    sumW += w;
                    sumV += w * valueGetter(electrodes_[(size_t)ei]);
                }

                if (sumW <= 0.0f)
                {
                    grid_[cell] = std::numeric_limits<float>::quiet_NaN();
                    continue;
                }

                const float v = sumV / sumW;
                grid_[cell] = v;
                ++finiteCount;

                if (first)
                {
                    outVMin = outVMax = v;
                    first = false;
                }
                else
                {
                    outVMin = std::min(outVMin, v);
                    outVMax = std::max(outVMax, v);
                }
            }
        }

        if (first || !std::isfinite(outVMin) || !std::isfinite(outVMax))
        {
            if (verboseLog)
                log2D("rebuildContours early return: outVMin=" + juce::String(outVMin)
                      + " outVMax=" + juce::String(outVMax)
                      + " finiteCount=" + juce::String(finiteCount));
            return;
        }

        std::vector<float> sortedFinite;
        sortedFinite.reserve((size_t)finiteCount);
        for (size_t cell = 0; cell < nCells; ++cell)
        {
            const float v = grid_[cell];
            if (std::isfinite(v))
                sortedFinite.push_back(v);
        }
        std::sort(sortedFinite.begin(), sortedFinite.end());
        gridSortedForClipCache_ = std::move(sortedFinite);

        float isoMinLocal = outVMin;
        float isoMaxLocal = outVMax;
        if (!computeIsoBoundsFromPercentiles(isoMinLocal, isoMaxLocal))
        {
            float spread = isoMaxLocal - isoMinLocal;
            constexpr float kMinSpreadDb = 5.0f;
            if (spread < kMinSpreadDb)
            {
                const float mid = 0.5f * (isoMinLocal + isoMaxLocal);
                isoMinLocal = mid - 0.5f * kMinSpreadDb;
                isoMaxLocal = mid + 0.5f * kMinSpreadDb;
                spread = kMinSpreadDb;
            }
        }

        if (verboseLog)
        {
            log2D("rebuildContours local iso: min_local=" + juce::String(isoMinLocal, 3)
                  + " dB max_local=" + juce::String(isoMaxLocal, 3)
                  + " dB finiteCells=" + juce::String(finiteCount)
                  + " clipLo=" + juce::String((int)std::lround((double)clipPercentileLow_ * 100.0))
                  + "% clipHi=" + juce::String((int)std::lround((double)clipPercentileHigh_ * 100.0)) + "%");
        }

        if (verboseLog)
        {
            log2D("rebuildContours grid built: gridVMin=" + juce::String(outVMin)
                  + " gridVMax=" + juce::String(outVMax)
                  + " isoMin_local=" + juce::String(isoMinLocal)
                  + " isoMax_local=" + juce::String(isoMaxLocal)
                  + " finiteCount=" + juce::String(finiteCount)
                  + " contourLevels=" + juce::String(contourNLevels_));
        }

        marchingSquaresContours(isoMinLocal, isoMaxLocal, outContours);
    };

    buildBandContours([&](const Electrode2D& e) { return e.alphaDb; },
                      contoursByLevel_, gridVMin_, gridVMax_);

    if (verboseLog)
        log2D("rebuildContours end");
}

std::vector<std::vector<juce::Point<float>>> Map2DWindow::ContentComponent::chainSegments(
    const std::vector<Segment>& segments, float snap)
{
    if (segments.empty())
        return {};

    auto snapPt = [&](const juce::Point<float>& p) -> juce::Point<float>
    {
        const float x = std::round(p.x / snap) * snap;
        const float y = std::round(p.y / snap) * snap;
        return { x, y };
    };

    struct Edge { juce::Point<float> a, b; };
    std::vector<Edge> edges;
    edges.reserve(segments.size());
    for (const auto& s : segments)
        edges.push_back({ snapPt(s.a), snapPt(s.b) });

    // adjacency: point -> indices
    std::vector<std::vector<juce::Point<float>>> out;
    std::vector<bool> used(edges.size(), false);

    for (size_t start = 0; start < edges.size(); ++start)
    {
        if (used[start])
            continue;

        std::vector<juce::Point<float>> poly;
        poly.reserve(256);

        auto cur = edges[start].a;
        size_t segIdx = start;

        while (segIdx < edges.size() && !used[segIdx])
        {
            used[segIdx] = true;
            const auto a = edges[segIdx].a;
            const auto b = edges[segIdx].b;
            const auto next = (cur == a) ? b : a;
            poly.push_back(next);

            // find next segment sharing next
            size_t nextIdx = (size_t)-1;
            for (size_t j = 0; j < edges.size(); ++j)
            {
                if (used[j]) continue;
                if (edges[j].a == next || edges[j].b == next)
                {
                    nextIdx = j;
                    break;
                }
            }
            if (nextIdx == (size_t)-1)
                break;

            cur = next;
            segIdx = nextIdx;
        }

        if (poly.size() > 10)
            out.push_back(std::move(poly));
    }

    return out;
}

void Map2DWindow::ContentComponent::marchingSquaresContours(
    float isoMinLocal,
    float isoMaxLocal,
    std::vector<std::vector<std::vector<juce::Point<float>>>>& outContours)
{
    const int W = gridSize_;
    const int H = gridSize_;
    const int nLevels = juce::jmax(2, contourNLevels_);
    const float span = (gridMax_ - gridMin_);

    outContours.clear();
    outContours.resize((size_t)nLevels);

    auto sample = [&](int x, int y) -> float
    {
        return grid_[(size_t)y * (size_t)W + (size_t)x];
    };

    auto addSeg = [&](std::vector<Segment>& segs, float x1, float y1, float x2, float y2)
    {
        segs.push_back({ { x1, y1 }, { x2, y2 } });
    };

    for (int li = 0; li < nLevels; ++li)
    {
        const float tLevel = (float)li / (float)(nLevels - 1);
        const float level = lerp(isoMinLocal, isoMaxLocal, tLevel);

        std::vector<Segment> segments;
        segments.reserve(2048);

        for (int y = 0; y < H - 1; ++y)
        {
            const float y0 = gridMin_ + span * ((float)y / (float)(H - 1));
            const float y1 = gridMin_ + span * ((float)(y + 1) / (float)(H - 1));

            for (int x = 0; x < W - 1; ++x)
            {
                const float x0 = gridMin_ + span * ((float)x / (float)(W - 1));
                const float x1 = gridMin_ + span * ((float)(x + 1) / (float)(W - 1));

                const float v00 = sample(x, y);
                const float v10 = sample(x + 1, y);
                const float v01 = sample(x, y + 1);
                const float v11 = sample(x + 1, y + 1);

                if (!std::isfinite(v00) || !std::isfinite(v10) || !std::isfinite(v01) || !std::isfinite(v11))
                    continue;

                int idx = 0;
                if (v00 > level) idx |= 1;
                if (v10 > level) idx |= 2;
                if (v11 > level) idx |= 4;
                if (v01 > level) idx |= 8;

                if (idx == 0 || idx == 15)
                    continue;

                auto interp = [&](float a, float b) -> float
                {
                    const float denom = (b - a);
                    if (std::abs(denom) < 1.0e-12f) return 0.5f;
                    return (level - a) / denom;
                };

                juce::Point<float> e[4];
                const float tb = interp(v00, v10);
                const float tr = interp(v10, v11);
                const float tt = interp(v01, v11);
                const float tl = interp(v00, v01);
                e[0] = { lerp(x0, x1, tb), y0 };
                e[1] = { x1, lerp(y0, y1, tr) };
                e[2] = { lerp(x0, x1, tt), y1 };
                e[3] = { x0, lerp(y0, y1, tl) };

                switch (idx)
                {
                case 1:
                case 14:
                    addSeg(segments, e[3].x, e[3].y, e[0].x, e[0].y);
                    break;
                case 2:
                case 13:
                    addSeg(segments, e[0].x, e[0].y, e[1].x, e[1].y);
                    break;
                case 3:
                case 12:
                    addSeg(segments, e[3].x, e[3].y, e[1].x, e[1].y);
                    break;
                case 4:
                case 11:
                    addSeg(segments, e[1].x, e[1].y, e[2].x, e[2].y);
                    break;
                case 6:
                case 9:
                    addSeg(segments, e[0].x, e[0].y, e[2].x, e[2].y);
                    break;
                case 7:
                case 8:
                    addSeg(segments, e[3].x, e[3].y, e[2].x, e[2].y);
                    break;
                case 5:
                    addSeg(segments, e[3].x, e[3].y, e[2].x, e[2].y);
                    addSeg(segments, e[0].x, e[0].y, e[1].x, e[1].y);
                    break;
                case 10:
                    addSeg(segments, e[3].x, e[3].y, e[0].x, e[0].y);
                    addSeg(segments, e[1].x, e[1].y, e[2].x, e[2].y);
                    break;
                default:
                    break;
                }
            }
        }

        outContours[(size_t)li] = chainSegments(segments, 1.0e-3f);
    }
}

bool Map2DWindow::ContentComponent::computeIsoBoundsFromPercentiles(float& isoMinLocal,
                                                                     float& isoMaxLocal) const
{
    const auto& sorted = gridSortedForClipCache_;
    const size_t n = sorted.size();
    if (n < 2)
        return false;

    int iLo = (int)std::floor((double)clipPercentileLow_ * (double)(n - 1));
    int iHi = (int)std::floor((double)clipPercentileHigh_ * (double)(n - 1));
    iLo = juce::jlimit(0, (int)n - 2, iLo);
    iHi = juce::jlimit(1, (int)n - 1, iHi);
    if (iHi <= iLo)
        iHi = juce::jmin((int)n - 1, iLo + 1);

    isoMinLocal = sorted[(size_t)iLo];
    isoMaxLocal = sorted[(size_t)iHi];
    float spread = isoMaxLocal - isoMinLocal;
    constexpr float kMinSpreadDb = 5.0f;
    if (spread < kMinSpreadDb)
    {
        const float mid = 0.5f * (isoMinLocal + isoMaxLocal);
        isoMinLocal = mid - 0.5f * kMinSpreadDb;
        isoMaxLocal = mid + 0.5f * kMinSpreadDb;
    }
    return true;
}

void Map2DWindow::ContentComponent::refreshContourClipFromPercentiles()
{
    const int W = gridSize_;
    const int H = gridSize_;
    if (W < 2 || H < 2 || grid_.size() != (size_t)W * (size_t)H)
        return;

    float isoMinLocal = 0.0f;
    float isoMaxLocal = 0.0f;
    if (!computeIsoBoundsFromPercentiles(isoMinLocal, isoMaxLocal))
        return;

    marchingSquaresContours(isoMinLocal, isoMaxLocal, contoursByLevel_);
    repaint();
}

void Map2DWindow::ContentComponent::handleClipPercentileSliderChanged()
{
    if (clipPercentileRangeSlider_ == nullptr)
        return;

    double lo = clipPercentileRangeSlider_->getMinValue();
    double hi = clipPercentileRangeSlider_->getMaxValue();
    double loCl = juce::jlimit(0.0, 10.0, lo);
    double hiCl = juce::jlimit(90.0, 100.0, hi);
    if (loCl >= hiCl - 0.5)
        loCl = juce::jmax(0.0, hiCl - 0.5);

    if (loCl != lo || hiCl != hi)
        clipPercentileRangeSlider_->setMinAndMaxValues(loCl, hiCl, juce::dontSendNotification);

    clipPercentileLow_ = (float)(loCl / 100.0);
    clipPercentileHigh_ = (float)(hiCl / 100.0);
    refreshContourClipFromPercentiles();
}

void Map2DWindow::ContentComponent::paint(juce::Graphics& g)
{
    if (paintLogCountdown_ > 0)
    {
        --paintLogCountdown_;
        int polyCount = 0;
        for (const auto& lvl : contoursByLevel_)
            polyCount += (int)lvl.size();
        log2D("paint: electrodes=" + juce::String((int)electrodes_.size())
              + " totalPolylines=" + juce::String(polyCount));
    }
    auto bounds = getLocalBounds();
    const float cornerRadius = 8.0f;

    g.setColour(juce::Colour(0xff040404));
    g.fillRect(bounds);

    juce::Path windowPath;
    windowPath.addRoundedRectangle(bounds.toFloat(), cornerRadius);
    juce::DropShadow(juce::Colours::black, 36, { 0, 6 }).drawForPath(g, windowPath);

    g.setColour(juce::Colour(0xff0a0a0a));
    g.fillPath(windowPath);

    g.saveState();
    g.reduceClipRegion(windowPath);

    // Top bar
    auto tb = juce::Rectangle<int>(0, 0, bounds.getWidth(), customTitleBarHeight);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff141414), 0, (float)tb.getY(),
                                          juce::Colour(0xff101010), 0, (float)tb.getBottom(), false));
    g.fillRect(tb);
    g.setColour(juce::Colour(0xff020202));
    g.fillRect(tb.getX(), tb.getBottom() - 1, tb.getWidth(), 1);

    // Dots (visual only; clicks are handled by DocumentWindow)
    const int leftPad = 14, dotDiameter = 12, dotGap = 6;
    const float glowRadius = 2.0f;
    const juce::Colour dotColours[3] = { juce::Colour(0xffff5f57), juce::Colour(0xfffebc2e), juce::Colour(0xff28c840) };
    for (int i = 0; i < 3; ++i)
    {
        const float cx = (float)(leftPad + i * (dotDiameter + dotGap) + dotDiameter / 2);
        const float cy = (float)tb.getCentreY();
        g.setColour(dotColours[i].withAlpha(0.18f));
        g.fillEllipse(cx - dotDiameter * 0.5f - glowRadius, cy - dotDiameter * 0.5f - glowRadius,
                      (float)dotDiameter + 2.0f * glowRadius, (float)dotDiameter + 2.0f * glowRadius);
        g.setColour(dotColours[i]);
        g.fillEllipse(cx - dotDiameter * 0.5f, cy - dotDiameter * 0.5f, (float)dotDiameter, (float)dotDiameter);
    }

    const int sepX = leftPad + 3 * dotDiameter + 2 * dotGap + 8;
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRect(sepX, tb.getY() + 8, 1, customTitleBarHeight - 16);

    g.setFont(juce::Font(juce::FontOptions("Courier New", 9.0f, juce::Font::plain)));
    g.setColour(juce::Colour(0xff505050));
    g.drawText(toolName_, sepX + 10, tb.getY(), 180, customTitleBarHeight, juce::Justification::centredLeft, true);

    const bool cream = (preset_ == VisualPreset::Cream);
    const bool white = (preset_ == VisualPreset::White);
    const bool lightChrome = cream || white;

    // Map content (above band)
    auto contentArea = bounds.withTrimmedTop(customTitleBarHeight + menuBarHeight)
                             .withTrimmedBottom(ContentComponent::transportBarHeight);
    const juce::Colour plotBg = white ? juce::Colours::white
                                      : cream ? juce::Colour(0xfff8f3eb) : juce::Colours::black;
    g.setColour(plotBg);
    g.fillRect(contentArea);

    // Band background (White: pure white; Cream: warm strip; Dark: near-black)
    auto stripArea = juce::Rectangle<int>(bounds.getX(),
                                          bounds.getBottom() - ContentComponent::transportBarHeight,
                                          bounds.getWidth(),
                                          ContentComponent::transportBarHeight);
    const juce::Colour bandBg = white ? juce::Colours::white
                                      : cream ? juce::Colour(0xffebe3d6) : juce::Colour(0xff0f0f0f);
    const juce::Colour sepLine = white ? juce::Colour(0xffe5e5e5)
                                       : cream ? juce::Colour(0xffc9b8a6).withAlpha(0.85f)
                                               : juce::Colour(0xff3f3f3f);

    g.setColour(bandBg);
    g.fillRect(stripArea);

    // Separator line (top of the band)
    g.setColour(sepLine);
    g.fillRect(stripArea.getX(), stripArea.getY(), stripArea.getWidth(), 1);

    auto navBand = stripArea.withHeight(ContentComponent::transportNavBandHeight);
    const int knobRowY = stripArea.getY() + ContentComponent::transportNavBandHeight;
    const int knobRowH = ContentComponent::transportKnobRowHeight;

    g.setColour(sepLine.withAlpha(0.45f));
    g.fillRect(stripArea.getX(), knobRowY, stripArea.getWidth(), 1);

    // Two small deep-black rectangles on the left (nav band)
    const int padL = 14;
    const int rectH = 30;
    const int rectW1 = 150;
    const int rectW2 = 100;
    const int yRect = navBand.getY() + (navBand.getHeight() - rectH) / 2;
    const int xRect1 = stripArea.getX() + padL;
    const int xRect2 = xRect1 + rectW1 + 10;
    const int cornerR = 6;
    const juce::Colour rectFill = white ? juce::Colour(0xfff2f2f2)
                                        : cream ? juce::Colour(0xfff5efe6) : juce::Colour(0xff000000);
    const juce::Colour rectBorder = white ? juce::Colour(0xffc4c4c4)
                                          : cream ? juce::Colour(0xffcfc3b4) : juce::Colour(0xff1f1f1f);

    auto drawInfoRect = [&](int x, int w, const juce::String& text, bool centred)
    {
        juce::Rectangle<int> rr(x, yRect, w, rectH);
        g.setColour(rectFill);
        g.fillRoundedRectangle(rr.toFloat(), (float)cornerR);
        g.setColour(rectBorder);
        g.drawRoundedRectangle(rr.toFloat(), (float)cornerR, 1.0f);

        g.setFont(juce::Font(juce::FontOptions(juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain)));
        g.setColour(white ? juce::Colour(0xff2c2c2c).withAlpha(0.9f)
                          : cream ? juce::Colour(0xff5a524a).withAlpha(0.88f)
                                  : juce::Colour(0xff6f6f6f).withAlpha(0.70f));
        g.drawText(text, rr, juce::Justification::centred, false);
        (void)centred;
    };

    // Readouts (reçus depuis l'extérieur via Map2DWindow ; paint() ne calcule rien)
    const juce::String timeText = formatTimeMMSSmmm(ledTimeSec_);
    const juce::String frameText = juce::String::formatted("%04d", ledFrameIndex_);

    drawInfoRect(xRect1, rectW1, timeText, true);
    drawInfoRect(xRect2, rectW2, frameText, true);

    // Nav buttons on the right (visual only)
    const int smallBtn = TransportStrip::smallBtn;
    const int playBtn = TransportStrip::playBtn;
    const int btnGap = TransportStrip::btnGap;
    const int btnTotalW = TransportStrip::btnTotalW();
    const int startX = TransportStrip::navStartX(stripArea.getRight());

    auto drawButtonBg = [&](int x, int y, int w, int h, bool active)
    {
        const juce::Colour bg = white ? juce::Colour(0xffe8e8e8)
                                      : cream ? juce::Colour(0xffe4dbd1) : juce::Colour(0xff1f1f1f);
        const juce::Colour border = white ? juce::Colour(0xffadadad)
                                          : cream ? juce::Colour(0xffc9bfb2) : juce::Colour(0xff2a2a2a);
        const float radius = 5.0f;

        if (active)
        {
            const juce::Colour glow = juce::Colour(0xff8a3cff);
            g.setColour(glow.withAlpha(lightChrome ? (white ? 0.38f : 0.42f) : 0.55f));
            g.drawRoundedRectangle(juce::Rectangle<float>((float)x - 2.0f, (float)y - 2.0f, (float)w + 4.0f, (float)h + 4.0f),
                                    radius + 1.0f, 2.0f);
        }

        g.setColour(bg);
        g.fillRoundedRectangle(juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h), radius);
        g.setColour(border);
        g.drawRoundedRectangle(juce::Rectangle<float>((float)x, (float)y, (float)w, (float)h), radius, 1.0f);
    };

    auto drawIconTransport = [&](juce::Path& icon)
    {
        g.setColour(lightChrome ? juce::Colour(white ? 0xff1a1a1a : 0xff2e2820).withAlpha(0.92f)
                                : juce::Colours::white.withAlpha(0.92f));
        g.fillPath(icon);
    };

    auto triLeft = [&](float cx, float cy, float s)
    {
        juce::Path p;
        p.addTriangle(cx + s * 0.5f, cy - s * 0.5f,
                      cx + s * 0.5f, cy + s * 0.5f,
                      cx - s * 0.5f, cy);
        return p;
    };
    auto triRight = [&](float cx, float cy, float s)
    {
        juce::Path p;
        p.addTriangle(cx - s * 0.5f, cy - s * 0.5f,
                      cx - s * 0.5f, cy + s * 0.5f,
                      cx + s * 0.5f, cy);
        return p;
    };

    const bool isPlayActive = playbackActive_;

    // Left to right: first, prev, play/pause, next, last
    int x0 = startX;
    int y0 = navBand.getY() + (navBand.getHeight() - smallBtn) / 2;
    int yPlay = navBand.getY() + (navBand.getHeight() - playBtn) / 2;

    {
        drawButtonBg(x0, y0, smallBtn, smallBtn, false);
        const float cx = (float)x0 + smallBtn * 0.40f;
        const float cy = (float)y0 + smallBtn * 0.50f;
        const float s = 8.0f;
        juce::Path icon;
        icon.addPath(triLeft(cx - 3.0f, cy, s), juce::AffineTransform());
        icon.addPath(triLeft(cx + 2.0f, cy, s), juce::AffineTransform());
        drawIconTransport(icon);
    }
    {
        x0 += smallBtn + btnGap;
        drawButtonBg(x0, y0, smallBtn, smallBtn, false);
        const float cx = (float)x0 + smallBtn * 0.50f;
        const float cy = (float)y0 + smallBtn * 0.50f;
        juce::Path icon = triLeft(cx, cy, 9.0f);
        drawIconTransport(icon);
    }
    {
        x0 += smallBtn + btnGap;
        drawButtonBg(x0, yPlay, playBtn, playBtn, isPlayActive);
        const float cx = (float)x0 + playBtn * 0.52f;
        const float cy = (float)yPlay + playBtn * 0.50f;
        juce::Path icon;
        if (isPlayActive)
        {
            // Pause bars
            const float bw = playBtn * 0.14f;
            const float bh = playBtn * 0.42f;
            const float xL = cx - bw * 1.2f;
            const float xR = cx + bw * 0.2f;
            icon.addRectangle(xL, cy - bh / 2.0f, bw, bh);
            icon.addRectangle(xR, cy - bh / 2.0f, bw, bh);
        }
        else
        {
            // Play triangle
            icon = triRight(cx, cy, 11.0f);
        }
        drawIconTransport(icon);
    }
    {
        x0 += playBtn + btnGap;
        drawButtonBg(x0, y0, smallBtn, smallBtn, false);
        const float cx = (float)x0 + smallBtn * 0.50f;
        const float cy = (float)y0 + smallBtn * 0.50f;
        juce::Path icon = triRight(cx, cy, 9.0f);
        drawIconTransport(icon);
    }
    {
        x0 += smallBtn + btnGap;
        drawButtonBg(x0, y0, smallBtn, smallBtn, false);
        const float cx = (float)x0 + smallBtn * 0.40f;
        const float cy = (float)y0 + smallBtn * 0.50f;
        const float s = 8.0f;
        juce::Path icon;
        icon.addPath(triRight(cx - 2.0f, cy, s), juce::AffineTransform());
        icon.addPath(triRight(cx + 3.0f, cy, s), juce::AffineTransform());
        drawIconTransport(icon);
    }

    // Barre de progression (même largeur que la rangée de boutons, style timeline discrète)
    {
        const auto barI = TransportStrip::progressBarVisualRect(stripArea.getRight(), navBand.getY(),
                                                                TransportStrip::navBandHeight);
        const juce::Rectangle<float> bar = barI.toFloat();
        constexpr float barRadius = 1.5f;
        const juce::Colour trackCol = white ? juce::Colour(0xffe8e8e8)
                                            : cream ? juce::Colour(0xffddd3c7) : juce::Colour(0xff232323);
        const juce::Colour fillCol = white ? juce::Colour(0xff4a4a4a).withAlpha(0.85f)
                                           : cream ? juce::Colour(0xff8b7d6e).withAlpha(0.88f)
                                                   : juce::Colour(0xff7a7a7a).withAlpha(0.88f);
        const juce::Colour fillDim = white ? juce::Colour(0xff8e8e8e).withAlpha(0.5f)
                                           : cream ? juce::Colour(0xffa89888).withAlpha(0.55f)
                                                   : juce::Colour(0xff4a4a4a).withAlpha(0.55f);

        g.setColour(trackCol);
        g.fillRoundedRectangle(bar, barRadius);

        if (ledTotalFrames_ > 1)
        {
            const float prog = juce::jlimit(0.0f, 1.0f,
                                            (float)ledFrameIndex_ / (float)(ledTotalFrames_ - 1));
            const float wDone = juce::jmax(barRadius * 2.0f, bar.getWidth() * prog);
            auto done = bar.withWidth(wDone);
            g.setColour(fillCol);
            g.fillRoundedRectangle(done, barRadius);
        }
        else if (ledTotalFrames_ == 1)
        {
            g.setColour(fillDim);
            g.fillRoundedRectangle(bar, barRadius);
        }
    }

    // Knobs Step, Window, Diffusion (ε), Decay (IDW p) — animated pointers + vertical click/drag
    {
        const auto* mw = findParentComponentOfClass<Map2DWindow>();
        const int winIdx = mw != nullptr ? mw->getAnalysisWindowStepIndex() : 1;
        const int stepIdxKnob = mw != nullptr ? mw->getAnalysisStepStepIndex() : 1;
        const float winPtr = mw != nullptr ? mw->getAnalysisKnobPointerVisualAngleRad()
                                           : AnalysisWindowKnob::stepIndexToPointerAngle(winIdx);
        const float stepPtr = mw != nullptr ? mw->getAnalysisStepKnobPointerVisualAngleRad()
                                            : AnalysisStepKnob::stepIndexToPointerAngle(stepIdxKnob);
        const float diffEps = idwEpsilon_;
        const float diffPtr = mw != nullptr ? mw->getDiffusionKnobPointerVisualAngleRad()
                                            : AnalysisDiffusionKnob::pointerAngleFromEpsilon(diffEps);
        const int powerIdx = AnalysisIdwPowerKnob::powerToStepIndex(idwPower_);
        const float powerPtr = mw != nullptr ? mw->getIdwPowerKnobPointerVisualAngleRad()
                                             : AnalysisIdwPowerKnob::stepIndexToPointerAngle(powerIdx);

        const auto cs = AnalysisWindowKnob::knobCenterStep(stripArea.getX(), knobRowY, knobRowH);
        const auto cwKnob = AnalysisWindowKnob::knobCenterWindow(stripArea.getX(), knobRowY, knobRowH);
        const auto cDiff = diffusionKnobCenterTransport(stripArea.getX(), knobRowY, knobRowH);
        const auto cPow = idwPowerKnobCenterTransport(stripArea.getX(), knobRowY, knobRowH);

        const float r = (float)AnalysisWindowKnob::kKnobRadius;
        const float rDiff = (float)AnalysisDiffusionKnob::kKnobRadius;
        const float rPow = (float)AnalysisIdwPowerKnob::kKnobRadius;

        paintRoundTransportKnob(g, (float)cs.x, (float)cs.y, AnalysisStepKnob::kNumSteps, stepIdxKnob, stepPtr,
                                [](int i) { return AnalysisStepKnob::stepIndexToPointerAngle(i); }, lightChrome, white);
        paintRoundTransportKnob(g, (float)cwKnob.x, (float)cwKnob.y, AnalysisWindowKnob::kNumSteps, winIdx, winPtr,
                                [](int i) { return AnalysisWindowKnob::stepIndexToPointerAngle(i); }, lightChrome, white);
        paintSmoothTransportKnob(g, (float)cDiff.x, (float)cDiff.y, rDiff, diffPtr, lightChrome, white);
        paintRoundSmallTransportKnob(g, (float)cPow.x, (float)cPow.y, rPow, AnalysisIdwPowerKnob::kNumSteps, powerIdx,
                                     powerPtr, [](int i) { return AnalysisIdwPowerKnob::stepIndexToPointerAngle(i); },
                                     lightChrome, white);

        paintKnobValueBadge(g, (float)cs.x, (float)cs.y, r, AnalysisStepKnob::formatUiMs(stepIdxKnob), lightChrome, white);
        paintKnobValueBadge(g, (float)cwKnob.x, (float)cwKnob.y, r, AnalysisWindowKnob::formatUiDuration(winIdx), lightChrome,
                            white);
        paintKnobValueBadge(g, (float)cDiff.x, (float)cDiff.y, rDiff, AnalysisDiffusionKnob::formatUiEpsilon(diffEps),
                            lightChrome, white);
        paintKnobValueBadge(g, (float)cPow.x, (float)cPow.y, rPow, AnalysisIdwPowerKnob::formatUiPower(idwPower_), lightChrome,
                            white);
        paintKnobCaptionUnder(g, (float)cs.x, (float)cs.y, r, "Step", lightChrome, white);
        paintKnobCaptionUnder(g, (float)cwKnob.x, (float)cwKnob.y, r, "Window", lightChrome, white);
        paintKnobCaptionUnder(g, (float)cDiff.x, (float)cDiff.y, rDiff, "Diffusion", lightChrome, white);
        paintKnobCaptionUnder(g, (float)cPow.x, (float)cPow.y, rPow, "Decay", lightChrome, white);
    }

    // Caption under percentile slider (above Decay); after knobs so it paints on top of knob chrome if needed.
    if (!clipPercentileSliderBounds_.isEmpty())
    {
        const auto& sb = clipPercentileSliderBounds_;
        const float textY = (float)sb.getBottom() + 1.0f;
        juce::Font cap(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 8.0f, juce::Font::italic));
        g.setFont(cap);
        g.setColour(white ? juce::Colour(0xff4a4a4a).withAlpha(0.88f)
                          : cream ? juce::Colour(0xff6b6258).withAlpha(0.9f)
                                  : juce::Colour(0xff7d7d7d).withAlpha(0.88f));
        g.drawText("Percentile clip",
                   juce::Rectangle<float>((float)sb.getX(), textY, (float)sb.getWidth(), 11.0f),
                   juce::Justification::centred,
                   true);
    }

    // Grille (research) = échelle pleine ; topo seule réduite en mode research (voir gridToPixels).
    float cx, cy, scale;
    mapLayoutMetrics(contentArea.toFloat(), cx, cy, scale);
    const float topoScale = researchMode_ ? scale * kResearchTopoVisualScaleFactor : scale;

    const juce::Colour topoInk = white ? juce::Colour(0xff141414)
                                       : cream ? juce::Colour(0xff4a423a) : juce::Colours::white;
    if (drawHeadSilhouette_)
    {
        g.setColour(topoInk);
        g.drawEllipse(cx - topoScale, cy - topoScale, topoScale * 2.0f, topoScale * 2.0f, 1.2f);

        juce::Path nose;
        nose.startNewSubPath(cx, cy - topoScale - 10.0f);
        nose.lineTo(cx - 8.0f, cy - topoScale + 6.0f);
        nose.lineTo(cx + 8.0f, cy - topoScale + 6.0f);
        nose.closeSubPath();
        g.strokePath(nose, juce::PathStrokeType(1.2f));

        g.drawEllipse(cx - topoScale - 6.0f, cy - 8.0f, 12.0f, 16.0f, 1.2f);
        g.drawEllipse(cx + topoScale - 6.0f, cy - 8.0f, 12.0f, 16.0f, 1.2f);
    }

    // Contours (White: black–gray hierarchy on white ground)
    const juce::Colour contourColour = white ? juce::Colour(0xff1f1f1f) : topoInk;
    constexpr float contourBreakDist = 40.0f;
    auto drawContoursSet = [&](const auto& contoursByLevel, float alphaStroke)
    {
        g.setColour(contourColour.withAlpha(alphaStroke));
        for (const auto& levelGroup : contoursByLevel)
        {
            for (const auto& poly : levelGroup)
            {
                if (poly.size() < 2)
                    continue;

                juce::Path p;
                bool started = false;
                juce::Point<float> last;

                for (size_t i = 1; i < poly.size(); ++i)
                {
                    const auto a = poly[i - 1];
                    const auto b = poly[i];
                    const float ra2 = a.x * a.x + a.y * a.y;
                    const float rb2 = b.x * b.x + b.y * b.y;
                    if (ra2 > 1.0f && rb2 > 1.0f)
                        continue;

                    const auto pa = topoGridToPixels(cx, cy, topoScale, a.x, a.y);
                    const auto pb = topoGridToPixels(cx, cy, topoScale, b.x, b.y);
                    if (!started)
                    {
                        p.startNewSubPath(pa);
                        started = true;
                    }
                    else
                    {
                        if (pa.getDistanceFrom(last) > contourBreakDist)
                            p.startNewSubPath(pa);
                    }
                    p.lineTo(pb);
                    last = pb;
                }

                if (started)
                    g.strokePath(p, juce::PathStrokeType(0.8f));
            }
        }
    };

    drawContoursSet(contoursByLevel_, 1.0f);

    // Electrodes on top (White: punchy red labels; head/contours stay B/W)
    static const juce::Colour kElectrodeLabelRed(0xffe01028);
    g.setFont(juce::FontOptions(9.0f, juce::Font::plain));
    for (const auto& e : electrodes_)
    {
        const auto pix = topoGridToPixels(cx, cy, topoScale, e.x, e.y);
        const float r = 4.0f;
        g.setColour(white ? juce::Colours::white : (cream ? juce::Colour(0xfff5efe6) : juce::Colours::white));
        g.fillEllipse(pix.x - r, pix.y - r, r * 2.0f, r * 2.0f);
        g.setColour(white ? juce::Colour(0xff101010) : topoInk);
        g.drawEllipse(pix.x - r, pix.y - r, r * 2.0f, r * 2.0f, 1.0f);
        g.setColour(white ? kElectrodeLabelRed : topoInk);
        g.drawText(e.name, (int)(pix.x - 30), (int)(pix.y + 6), 60, 14, juce::Justification::centred, false);
    }

    if (researchMode_)
    {
        juce::String recordingLabel;
        if (auto* mw = findParentComponentOfClass<Map2DWindow>())
            if (Recording* rec = mw->getRecording())
                recordingLabel = rec->fileName;
        drawResearchTopoGraduatedFrame(g, cx, cy, scale, contentArea.toFloat(), researchGridLayout_, topoInk, white,
                                       cream, recordingLabel);
    }

    // θ/φ (convention scalp) — masqués si pas de silhouette.
    if (drawHeadSilhouette_)
        drawSphericalTopoAngularGraduations(g, cx, cy, topoScale, topoInk, white, cream);

    g.restoreState();
}

juce::StringArray Map2DWindow::ContentComponent::getMenuBarNames()
{
    return { "File", "Edit", "View" };
}

namespace ContourLineDensityMenu
{
    static constexpr int kChoices[] = { 5, 10, 20, 40, 75 };
    static constexpr int kChoiceCount = (int)(sizeof(kChoices) / sizeof(kChoices[0]));
    static constexpr int kMenuBaseId = 400;
} // namespace ContourLineDensityMenu

namespace TopoDisplayFpsMenu
{
    static constexpr int kEco30 = 500;
    static constexpr int kSmooth60 = 501;
    static constexpr int kHigh120 = 502;
} // namespace TopoDisplayFpsMenu

namespace TopoLerpMenu
{
    static constexpr int kVerySlow01 = 710;
    static constexpr int kDefault15 = 711;
    static constexpr int kAlt20 = 712;
    static constexpr int kSnap100 = 713;
} // namespace TopoLerpMenu

namespace ResearchViewGridMenu
{
    static constexpr int kCentered = 601;
    static constexpr int kLayout = 602;
} // namespace ResearchViewGridMenu

namespace ExportMenu
{
    static constexpr int kPng200 = 800;
    static constexpr int kPng400 = 801;
    static constexpr int kPng600 = 802;
    static constexpr int kSvg200 = 810;
    static constexpr int kSvg400 = 811;
    static constexpr int kSvg600 = 812;
} // namespace ExportMenu

juce::PopupMenu Map2DWindow::ContentComponent::getMenuForIndex(int menuIndex, const juce::String&)
{
    juce::PopupMenu m;
    if (menuIndex == 0) // File
    {
        juce::PopupMenu exportPng;
        exportPng.addItem(ExportMenu::kPng200, "PNG 200 dpi");
        exportPng.addItem(ExportMenu::kPng400, "PNG 400 dpi");
        exportPng.addItem(ExportMenu::kPng600, "PNG 600 dpi");

        juce::PopupMenu exportSvg;
        exportSvg.addItem(ExportMenu::kSvg200, "SVG 200 dpi");
        exportSvg.addItem(ExportMenu::kSvg400, "SVG 400 dpi");
        exportSvg.addItem(ExportMenu::kSvg600, "SVG 600 dpi");

        juce::PopupMenu exportMenu;
        exportMenu.addSubMenu("PNG", exportPng);
        exportMenu.addSubMenu("SVG", exportSvg);

        m.addSubMenu("Export", exportMenu);
        m.addSeparator();
        m.addItem(1, "Close");
    }
    else if (menuIndex == 1) // Edit
    {
        m.addItem(10, "Copy (placeholder)", false);
        m.addSeparator();
        m.addItem(51, "Research mode", true, researchMode_);
    }
    else if (menuIndex == 2) // View
    {
        auto* w = findParentComponentOfClass<Map2DWindow>();

        juce::PopupMenu preset;
        preset.addItem(21, "Dark", true, preset_ == VisualPreset::Dark);
        preset.addItem(24, "Cream", true, preset_ == VisualPreset::Cream);
        preset.addItem(25, "White", true, preset_ == VisualPreset::White);
        m.addSubMenu("Preset", preset);
        m.addSeparator();
        juce::PopupMenu researchViewGridMenu;
        researchViewGridMenu.addItem(ResearchViewGridMenu::kCentered,
                                     "Centered",
                                     true,
                                     researchGridLayout_ == ResearchGridLayoutMode::Centered);
        researchViewGridMenu.addItem(ResearchViewGridMenu::kLayout,
                                     "Layout",
                                     true,
                                     researchGridLayout_ == ResearchGridLayoutMode::Layout);
        juce::PopupMenu researchViewMenu;
        researchViewMenu.addSubMenu("Grid", researchViewGridMenu);
        m.addSubMenu("Research mode", researchViewMenu);
        m.addSeparator();
        juce::PopupMenu linesMenu;
        for (int i = 0; i < ContourLineDensityMenu::kChoiceCount; ++i)
        {
            const int n = ContourLineDensityMenu::kChoices[(size_t)i];
            linesMenu.addItem(ContourLineDensityMenu::kMenuBaseId + i,
                              juce::String(n) + " levels",
                              true,
                              contourNLevels_ == n);
        }
        m.addSubMenu("Lines", linesMenu);
        m.addSeparator();
        juce::PopupMenu fpsMenu;
        const int dhz = w != nullptr ? w->getDisplayRefreshHz() : 60;
        fpsMenu.addItem(TopoDisplayFpsMenu::kEco30, "Eco (30 FPS, ~33 ms)", w != nullptr, dhz == 30);
        fpsMenu.addItem(TopoDisplayFpsMenu::kSmooth60, "Smooth (60 FPS, ~16 ms) - default", w != nullptr, dhz == 60);
        fpsMenu.addItem(TopoDisplayFpsMenu::kHigh120, "High refresh (120 FPS, ~8 ms)", w != nullptr, dhz == 120);
        juce::PopupMenu lerpMenu;
        const float curLerp = w != nullptr ? w->getVisualLerpFactor() : 0.15f;
        auto lerpTick = [curLerp](float v) {
            return std::abs(curLerp - v) < 0.004f;
        };
        lerpMenu.addItem(TopoLerpMenu::kVerySlow01, "0.01 (very slow / fluid)", w != nullptr, lerpTick(0.01f));
        lerpMenu.addItem(TopoLerpMenu::kDefault15, "0.15 (default)", w != nullptr, lerpTick(0.15f));
        lerpMenu.addItem(TopoLerpMenu::kAlt20, "0.20 (alternative)", w != nullptr, lerpTick(0.20f));
        lerpMenu.addItem(TopoLerpMenu::kSnap100, "1.00 (snap / raw)", w != nullptr, lerpTick(1.0f));

        juce::PopupMenu resolutionMenu;
        const int g = gridSize_;
        resolutionMenu.addItem(101, "Fast (64x64)", true, g == 64);
        resolutionMenu.addItem(102, "Standard (128x128)", true, g == 128);
        resolutionMenu.addItem(103, "High quality (256x256)", true, g == 256);

        juce::PopupMenu renderMotorMenu;
        renderMotorMenu.addSubMenu("Resolution", resolutionMenu);
        renderMotorMenu.addSubMenu("FPS", fpsMenu);
        renderMotorMenu.addSubMenu("Interpolation speed (Lerp factor)", lerpMenu);
        m.addSubMenu("Render Motor", renderMotorMenu);
        m.addSeparator();
        const bool smoothingOn = w != nullptr && w->isViewSmoothingEnabled();
        m.addItem(22, "Smoothing", w != nullptr, smoothingOn);
    }
    return m;
}

void Map2DWindow::ContentComponent::menuItemSelected(int menuItemID, int)
{
    if (menuItemID == 1)
    {
        if (auto* w = findParentComponentOfClass<Map2DWindow>())
            w->closeButtonPressed();
    }
    else if (menuItemID == 51)
    {
        researchMode_ = !researchMode_;
        repaint();
    }
    else if (menuItemID == ResearchViewGridMenu::kCentered)
    {
        researchGridLayout_ = ResearchGridLayoutMode::Centered;
        repaint();
    }
    else if (menuItemID == ResearchViewGridMenu::kLayout)
    {
        researchGridLayout_ = ResearchGridLayoutMode::Layout;
        repaint();
    }
    else if (menuItemID == 21)
        applyPreset(VisualPreset::Dark);
    else if (menuItemID == 24)
        applyPreset(VisualPreset::Cream);
    else if (menuItemID == 25)
        applyPreset(VisualPreset::White);
    else if (menuItemID == 22)
    {
        if (auto* w = findParentComponentOfClass<Map2DWindow>())
            w->setViewSmoothingEnabled(!w->isViewSmoothingEnabled());
    }
    else if (menuItemID == TopoDisplayFpsMenu::kEco30 || menuItemID == TopoDisplayFpsMenu::kSmooth60
             || menuItemID == TopoDisplayFpsMenu::kHigh120)
    {
        if (auto* mw = findParentComponentOfClass<Map2DWindow>())
            mw->applyDisplayRefreshHz(menuItemID == TopoDisplayFpsMenu::kEco30 ? 30
                                      : (menuItemID == TopoDisplayFpsMenu::kSmooth60 ? 60 : 120));
    }
    else if (menuItemID == TopoLerpMenu::kVerySlow01 || menuItemID == TopoLerpMenu::kDefault15
             || menuItemID == TopoLerpMenu::kAlt20 || menuItemID == TopoLerpMenu::kSnap100)
    {
        if (auto* mw = findParentComponentOfClass<Map2DWindow>())
        {
            const float v = menuItemID == TopoLerpMenu::kVerySlow01 ? 0.01f
                            : menuItemID == TopoLerpMenu::kDefault15 ? 0.15f
                            : menuItemID == TopoLerpMenu::kAlt20   ? 0.20f
                                                                   : 1.0f;
            mw->setVisualLerpFactor(v);
        }
    }
    else if (menuItemID == 101)
        applyContourGridResolution(64);
    else if (menuItemID == 102)
        applyContourGridResolution(128);
    else if (menuItemID == 103)
        applyContourGridResolution(256);
    else if (menuItemID >= ContourLineDensityMenu::kMenuBaseId
             && menuItemID < ContourLineDensityMenu::kMenuBaseId + ContourLineDensityMenu::kChoiceCount)
    {
        const int idx = menuItemID - ContourLineDensityMenu::kMenuBaseId;
        applyContourLineDensity(ContourLineDensityMenu::kChoices[(size_t)idx]);
    }
    else if (menuItemID == ExportMenu::kPng200 || menuItemID == ExportMenu::kPng400 || menuItemID == ExportMenu::kPng600
             || menuItemID == ExportMenu::kSvg200 || menuItemID == ExportMenu::kSvg400
             || menuItemID == ExportMenu::kSvg600)
    {
        if (auto* w = findParentComponentOfClass<Map2DWindow>())
        {
            const int dpi = (menuItemID == ExportMenu::kPng200 || menuItemID == ExportMenu::kSvg200)
                                ? 200
                                : (menuItemID == ExportMenu::kPng400 || menuItemID == ExportMenu::kSvg400) ? 400 : 600;
            const bool png = (menuItemID == ExportMenu::kPng200 || menuItemID == ExportMenu::kPng400
                              || menuItemID == ExportMenu::kPng600);
            if (png)
                w->exportTopoPng(dpi);
            else
                w->exportTopoSvg(dpi);
        }
    }
}

void Map2DWindow::ContentComponent::applyPreset(VisualPreset p)
{
    preset_ = p;
    if (clipPercentileRangeSlider_ != nullptr)
    {
        if (preset_ == VisualPreset::Cream)
        {
            clipPercentileRangeSlider_->setColour(juce::Slider::trackColourId, juce::Colour(0xffddd3c7));
            clipPercentileRangeSlider_->setColour(juce::Slider::rotarySliderFillColourId,
                                                  juce::Colour(0xff7a6a9a).withAlpha(0.32f));
            clipPercentileRangeSlider_->setColour(juce::Slider::thumbColourId, juce::Colour(0xff6e655c));
        }
        else if (preset_ == VisualPreset::White)
        {
            clipPercentileRangeSlider_->setColour(juce::Slider::trackColourId, juce::Colour(0xffe8e8e8));
            clipPercentileRangeSlider_->setColour(juce::Slider::rotarySliderFillColourId,
                                                  juce::Colour(0xff1f1f1f).withAlpha(0.38f));
            clipPercentileRangeSlider_->setColour(juce::Slider::thumbColourId, juce::Colour(0xff4a4a4a));
        }
        else
        {
            clipPercentileRangeSlider_->setColour(juce::Slider::trackColourId, juce::Colour(0xff1a1a1a));
            clipPercentileRangeSlider_->setColour(juce::Slider::rotarySliderFillColourId,
                                                  juce::Colour(0xff5c4d8a).withAlpha(0.28f));
            clipPercentileRangeSlider_->setColour(juce::Slider::thumbColourId, juce::Colour(0xff9a9a9a));
        }
    }
    if (topoAbsoluteScaleToggle_ != nullptr)
        topoAbsoluteScaleToggle_->repaint();
    repaint();
}

