#include "R1RejectWindow.h"
#include "Recording.h"
#include "../ElectrodeRegistry.h"
#include <BinaryData.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include <algorithm>
#include <memory>
#include <cmath>
#include <limits>
#include <random>
#include <vector>
#include <array>

namespace
{
juce::Typeface::Ptr getProTitleTypeface()
{
    static const juce::Typeface::Ptr tf = juce::Typeface::createSystemTypefaceFor(
        BinaryData::pro_ttf, (size_t) BinaryData::pro_ttfSize);
    return tf;
}

juce::Font makeProTitleFont(float heightPt)
{
    if (auto tf = getProTitleTypeface())
        return juce::Font(juce::FontOptions().withTypeface(tf).withHeight(heightPt));
    return juce::Font(juce::FontOptions(heightPt, juce::Font::plain));
}
} // namespace

void R1DetectorKnobLookAndFeel::drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                                                 float sliderPosProportional, float rotaryStartAngle,
                                                 float rotaryEndAngle, juce::Slider& slider)
{
    auto area = juce::Rectangle<float>((float) x, (float) y, (float) width, (float) height).reduced(2.0f);
    const float cx = area.getCentreX();
    const float cy = area.getCentreY();
    const float R = juce::jmin(area.getWidth(), area.getHeight()) * 0.5f;
    if (R < 3.5f)
        return;

    const float rInner = R * 0.68f;
    const float rCap = rInner * 0.834f;
    auto outerEllipse = juce::Rectangle<float>(cx - R, cy - R, R * 2.f, R * 2.f);
    auto pitEllipse = juce::Rectangle<float>(cx - rInner, cy - rInner, rInner * 2.f, rInner * 2.f);
    auto capEllipse = juce::Rectangle<float>(cx - rCap, cy - rCap, rCap * 2.f, rCap * 2.f);

    // --- Face avant gris foncé mat + puits circulaire sculpté ---
    const juce::Colour faceMatte(0xff3a3d43);
    g.setColour(faceMatte);
    g.fillEllipse(outerEllipse);

    juce::ColourGradient pitGrad(juce::Colour(0xff181a1f), cx, cy + rInner * 0.06f,
                                 juce::Colour(0xff3e4249), cx, cy - rInner * 0.78f, true);
    pitGrad.addColour(0.28f, juce::Colour(0xff1f2228));
    pitGrad.addColour(0.52f, juce::Colour(0xff2a2d34));
    pitGrad.addColour(0.72f, juce::Colour(0xff343840));
    g.setGradientFill(pitGrad);
    g.fillEllipse(pitEllipse);

    g.setColour(juce::Colour(0xff08090a).withAlpha(0.28f));
    g.drawEllipse(pitEllipse.reduced(0.9f), 1.05f);

    const float rimW = juce::jlimit(0.55f, 0.85f, R * 0.038f);
    const float bandStationary = juce::jmax(2.6f, R * 0.10f);
    float rBlackOuter = R - rimW - 0.35f;
    float rBlackInner = rBlackOuter - bandStationary;
    if (rBlackInner < rInner + 1.8f)
        rBlackInner = rInner + juce::jmax(2.2f, R * 0.055f);
    const float midStationary = (rBlackOuter + rBlackInner) * 0.5f;

    // Anneau stationnaire noir mat profond — juste à l’intérieur du futur liséré gris (base fixe)
    {
        juce::Path stationaryRing;
        stationaryRing.addEllipse(juce::Rectangle<float>(cx - midStationary, cy - midStationary, midStationary * 2.f, midStationary * 2.f));
        g.setColour(juce::Colour(0xff070708));
        g.strokePath(stationaryRing,
                      juce::PathStrokeType(rBlackOuter - rBlackInner, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Bord externe du puits : trait très fin gris clair (au-dessus du noir)
    g.setColour(juce::Colour(0xffe8e8ec).withAlpha(0.58f));
    g.drawEllipse(outerEllipse, rimW);

    g.setColour(juce::Colours::white.withAlpha(0.045f));
    g.drawEllipse(pitEllipse, 0.75f);

    // Référence statique unique à 12 h sur l’anneau noir stationnaire
    {
        const float dRef = juce::jlimit(1.7f, 2.7f, bandStationary * 0.42f);
        const auto pRef = juce::Point<float>(cx, cy - midStationary);
        const float refA = slider.isEnabled() ? 1.0f : 0.45f;
        g.setColour(juce::Colour(0xffd0d0d4).withAlpha(0.9f * refA));
        g.fillEllipse(juce::Rectangle<float>(dRef, dRef).withCentre(pRef));
        g.setColour(juce::Colours::white.withAlpha(0.38f * refA));
        g.fillEllipse(juce::Rectangle<float>(dRef * 0.3f, dRef * 0.3f).withCentre(pRef.translated(-0.35f, -0.4f)));
        g.setColour(juce::Colour(0xff050506).withAlpha(0.18f * refA));
        g.fillEllipse(juce::Rectangle<float>(dRef * 1.12f, dRef * 1.12f).withCentre(pRef.translated(0.3f, 0.35f)));
    }

    // --- Siège dans le puits : ombre douce entre paroi du puits et capuchon (relief / insertion) ---
    if (rInner > rCap + 1.2f)
    {
        const float seatMidR = (rCap + rInner) * 0.5f;
        const float gap = rInner - rCap;
        const float seatThick = juce::jmax(1.25f, gap * 0.94f);
        juce::Path seatRing;
        seatRing.addEllipse(juce::Rectangle<float>(cx - seatMidR, cy - seatMidR, seatMidR * 2.f, seatMidR * 2.f));
        g.setColour(juce::Colour(0xff000008).withAlpha(0.34f));
        g.strokePath(seatRing,
                     juce::PathStrokeType(seatThick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(juce::Colour(0xff000000).withAlpha(0.14f));
        g.strokePath(seatRing,
                     juce::PathStrokeType(seatThick + 1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const float lx = cx - rCap * 0.42f;
    const float ly = cy - rCap * 0.48f;
    const float sx = cx + rCap * 0.52f;
    const float sy = cy + rCap * 0.55f;

    // --- Capuchon (bouton rotatif) : grand disque en relief, magenta / rose vif vibrant, inséré dans le puits ---
    juce::ColourGradient capBody(juce::Colour(0xffff8cf5), lx, ly,
                                 juce::Colour(0xffc4107a), sx, sy, true);
    capBody.addColour(0.18f, juce::Colour(0xffff66ee));
    capBody.addColour(0.35f, juce::Colour(0xffff1eb8));
    capBody.addColour(0.52f, juce::Colour(0xffff1493));
    capBody.addColour(0.68f, juce::Colour(0xffff0d8c));
    capBody.addColour(0.82f, juce::Colour(0xffe31278));
    capBody.addColour(0.92f, juce::Colour(0xffa60d58));
    g.setGradientFill(capBody);
    g.fillEllipse(capEllipse);

    // --- Volume doux (ombre sans durcir le magenta satin) ---
    juce::ColourGradient capDepth(juce::Colours::transparentBlack, cx - rCap * 0.18f, cy - rCap * 0.14f,
                                  juce::Colour(0x48000000), sx, sy, true);
    capDepth.addColour(0.55f, juce::Colour(0x28000000));
    g.saveState();
    {
        juce::Path capClip;
        capClip.addEllipse(capEllipse.toFloat());
        g.reduceClipRegion(capClip);
        g.setGradientFill(capDepth);
        g.fillEllipse(capEllipse);
    }
    g.restoreState();

    // --- Texture satinée : stries très fines, contraste léger (brossé mat) ---
    g.saveState();
    {
        juce::Path capClip;
        capClip.addEllipse(capEllipse.toFloat());
        g.reduceClipRegion(capClip);
        const float step = juce::jmax(0.72f, rCap * 0.048f);
        for (float dy = -rCap; dy <= rCap; dy += step)
        {
            const float yy = cy + dy;
            const float stripe = 0.5f + 0.5f * std::sin(dy * 0.095f + rCap * 0.07f);
            const float envelope = juce::jlimit(0.f, 1.f, 1.f - std::abs(dy) / (rCap * 1.08f));
            const float aLift = (0.012f + 0.011f * stripe) * envelope;
            const float aDim = (0.008f + 0.009f * (1.f - stripe)) * envelope;
            const float lw = juce::jlimit(1.05f, 1.55f, rCap * 0.026f);

            g.setColour(juce::Colours::white.withAlpha(aLift));
            g.drawLine(cx - rCap * 1.02f, yy, cx + rCap * 1.02f, yy, lw);
            g.setColour(juce::Colour(0xff2a0818).withAlpha(aDim * 0.65f));
            g.drawLine(cx - rCap * 1.02f, yy + step * 0.52f, cx + rCap * 1.02f, yy + step * 0.52f, lw * 0.88f);
        }
        // Voile très léger pour uniformiser le satin (pas brillant)
        g.setColour(juce::Colour(0xfff8dce8).withAlpha(0.035f));
        g.fillEllipse(capEllipse.reduced(rCap * 0.06f));
    }
    g.restoreState();

    // --- Reflets lumineux mats (zones diffuses, pas un spot dur) ---
    {
        auto zoneA = juce::Rectangle<float>(cx - rCap * 0.58f, cy - rCap * 0.82f, rCap * 1.02f, rCap * 0.68f);
        juce::ColourGradient matGlow(juce::Colour(0xffffeef8).withAlpha(0.14f), zoneA.getCentreX(), zoneA.getY() + zoneA.getHeight() * 0.15f,
                                     juce::Colours::transparentWhite, zoneA.getCentreX(), zoneA.getBottom(), true);
        matGlow.addColour(0.45f, juce::Colour(0xffffe4f2).withAlpha(0.09f));
        g.saveState();
        juce::Path capClip;
        capClip.addEllipse(capEllipse.toFloat());
        g.reduceClipRegion(capClip);
        g.setGradientFill(matGlow);
        g.fillEllipse(zoneA);

        auto zoneB = juce::Rectangle<float>(cx - rCap * 0.35f, cy - rCap * 0.55f, rCap * 0.55f, rCap * 0.45f);
        juce::ColourGradient sideBloom(juce::Colour(0xffffcde8).withAlpha(0.11f), zoneB.getX(), zoneB.getCentreY(),
                                       juce::Colours::transparentWhite, zoneB.getRight(), zoneB.getCentreY(), false);
        g.setGradientFill(sideBloom);
        g.fillEllipse(zoneB);
        g.restoreState();
    }

    // --- Pourtour biseauté satiné : transitions douces, ombres et lumières roses ---
    {
        const float bev = juce::jmax(1.85f, rCap * 0.058f);
        const float edgeA = slider.isEnabled() ? 1.0f : 0.42f;

        g.setColour(juce::Colour(0xff3a1525).withAlpha(0.14f * edgeA));
        g.drawEllipse(capEllipse.expanded(0.62f), 1.05f);

        g.setColour(juce::Colour(0xff140208).withAlpha(0.22f * edgeA));
        g.drawEllipse(capEllipse.reduced(bev * 0.42f), juce::jlimit(1.15f, 2.05f, bev * 0.48f));

        g.setColour(juce::Colour(0xffa83068).withAlpha(0.16f * edgeA));
        g.drawEllipse(capEllipse.reduced(bev * 0.22f), 1.05f);

        g.setColour(juce::Colour(0xffffc8e2).withAlpha(0.26f * edgeA));
        g.drawEllipse(capEllipse.reduced(0.18f), 0.95f);

        g.setColour(juce::Colour(0xfff5d8e8).withAlpha(0.18f * edgeA));
        g.drawEllipse(capEllipse.reduced(-0.08f), 0.72f);

        g.setColour(juce::Colour(0xffffa8ce).withAlpha(0.14f * edgeA));
        g.drawEllipse(capEllipse.reduced(-0.22f), 0.58f);

        g.setColour(juce::Colour(0xff501028).withAlpha(0.12f * edgeA));
        g.drawEllipse(capEllipse.expanded(0.28f), 0.85f);
    }

    // --- Indicateur de valeur : ligne radiale + point (même convention d’angle que le thumb JUCE / RotaryVerticalDrag) ---
    const float valueAngle =
        rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const float pointerAngle = valueAngle - juce::MathConstants<float>::halfPi;

    const float rBottom = rCap * 0.36f;
    const float rTop = rCap * 0.945f;
    const float wLine = juce::jlimit(2.75f, 4.35f, rCap * 0.095f);
    const float barH = rTop - rBottom;
    const float halfW = wLine * 0.5f;
    const auto barLocal = juce::Rectangle<float>(-halfW, -rTop, wLine, barH);
    const float capR = wLine * 0.48f;
    const float edgeA = slider.isEnabled() ? 1.0f : 0.38f;

    g.saveState();
    {
        juce::Path capClip;
        capClip.addEllipse(capEllipse.toFloat());
        g.reduceClipRegion(capClip);

        g.addTransform(juce::AffineTransform::translation(cx, cy));
        g.addTransform(juce::AffineTransform::rotation(pointerAngle + juce::MathConstants<float>::halfPi));

        g.setColour(juce::Colour(0xff1a030f).withAlpha(0.38f * edgeA));
        g.fillRoundedRectangle(barLocal.translated(0.75f, 0.95f), capR);

        g.setColour(juce::Colour(0xff3a081c).withAlpha(0.22f * edgeA));
        g.fillRoundedRectangle(barLocal.translated(0.45f, 0.55f), capR * 0.92f);

        juce::ColourGradient ridge(juce::Colour(0xffffffff).withAlpha(0.42f * edgeA),
                                   barLocal.getX() + 0.15f, barLocal.getCentreY(),
                                   juce::Colour(0xffff9ed0).withAlpha(0.98f * edgeA),
                                   barLocal.getRight(), barLocal.getCentreY(),
                                   false);
        ridge.addColour(0.25f, juce::Colour(0xfffff6fc).withAlpha(0.98f * edgeA));
        ridge.addColour(0.45f, juce::Colour(0xffffcce8).withAlpha(0.98f * edgeA));
        ridge.addColour(0.62f, juce::Colour(0xffffa8d4).withAlpha(0.97f * edgeA));
        ridge.addColour(0.78f, juce::Colour(0xffff8cc4).withAlpha(0.96f * edgeA));
        g.setGradientFill(ridge);
        g.fillRoundedRectangle(barLocal, capR);

        g.setColour(juce::Colours::white.withAlpha(0.42f * edgeA));
        g.fillRect(juce::Rectangle<float>(barLocal.getX() + 0.28f, barLocal.getY() + capR * 0.32f,
                                          juce::jmax(0.75f, wLine * 0.26f), barH - capR * 0.62f));

        const float dotR = juce::jlimit(2.05f, 3.45f, rCap * 0.064f);
        const float dotLocalY = -rTop + dotR * 0.42f;
        const auto dotCentre = juce::Point<float>(0.f, dotLocalY);
        juce::ColourGradient dotGrad(juce::Colour(0xffffffff).withAlpha(0.98f * edgeA),
                                     dotCentre.x - dotR * 0.15f, dotCentre.y - dotR * 0.42f,
                                     juce::Colour(0xffffc8e8).withAlpha(0.96f * edgeA),
                                     dotCentre.x + dotR * 0.42f, dotCentre.y + dotR * 0.35f,
                                     true);
        dotGrad.addColour(0.55f, juce::Colour(0xffffe0f4).withAlpha(0.98f * edgeA));
        g.setGradientFill(dotGrad);
        g.fillEllipse(juce::Rectangle<float>(dotR * 2.05f, dotR * 2.05f).withCentre(dotCentre));

        g.setColour(juce::Colours::white.withAlpha(0.88f * edgeA));
        g.fillEllipse(juce::Rectangle<float>(dotR * 0.34f, dotR * 0.34f)
                            .withCentre(dotCentre.translated(-dotR * 0.1f, -dotR * 0.16f)));
    }
    g.restoreState();
}

R1InertialListViewport::R1InertialListViewport() = default;

R1InertialListViewport::~R1InertialListViewport()
{
    stopTimer();
}

void R1InertialListViewport::mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel)
{
    juce::ignoreUnused(e);
    auto* c = getViewedComponent();
    if (c == nullptr)
        return;

    scrollY_ = (float)getViewPositionY();

    const float impulse = (wheel.deltaY + wheel.deltaX * 0.35f) * 15.f;
    velY_ += impulse;
    velY_ = juce::jlimit(-95.f, 95.f, velY_);

    if (!isTimerRunning())
        startTimerHz(60);
}

void R1InertialListViewport::timerCallback()
{
    auto* c = getViewedComponent();
    if (c == nullptr)
    {
        stopTimer();
        return;
    }

    const int viewH = juce::jmax(0, getHeight());
    const int contentH = c->getHeight();
    const int maxScroll = juce::jmax(0, contentH - viewH);

    scrollY_ += velY_;
    velY_ *= 0.91f;

    if (scrollY_ <= 0.f)
    {
        scrollY_ = 0.f;
        if (velY_ < 0.f)
            velY_ = 0.f;
    }
    else if (scrollY_ >= (float)maxScroll)
    {
        scrollY_ = (float)maxScroll;
        if (velY_ > 0.f)
            velY_ = 0.f;
    }

    setViewPosition(0, juce::roundToInt(scrollY_));
    scrollY_ = (float)getViewPositionY();

    if (std::abs(velY_) < 0.25f)
    {
        velY_ = 0.f;
        stopTimer();
    }
}

/** Accent UI par preset (aligné liste / toggles droite / onde). */
static juce::Colour r1UiAccentColour(bool whiteBg, bool creamBg) noexcept
{
    if (whiteBg)
        return juce::Colour(0xff2980b9);
    if (creamBg)
        return juce::Colour(0xff6b5b95);
    return juce::Colour(0xff5dade2);
}

/** Rayures liste : fond clair → léger voile noir alterné ; fond sombre → voile blanc. */
static void r1ListZebraBandColours(const juce::Colour& plotBg,
                                   bool whiteBg,
                                   bool creamBg,
                                   juce::Colour& outEven,
                                   juce::Colour& outOdd) noexcept
{
    if (whiteBg || creamBg)
    {
        const float a0 = whiteBg ? 0.042f : 0.036f;
        const float a1 = whiteBg ? 0.098f : 0.086f;
        outEven = plotBg.overlaidWith(juce::Colours::black.withAlpha(a0));
        outOdd = plotBg.overlaidWith(juce::Colours::black.withAlpha(a1));
    }
    else
    {
        outEven = plotBg.overlaidWith(juce::Colours::white.withAlpha(0.062f));
        outOdd = plotBg.overlaidWith(juce::Colours::white.withAlpha(0.132f));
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

/** XY présents sur Recording (BIDS electrodes.tsv, etc.) : priorité sur ElectrodeRegistry. */
static bool r1UseRecordingTopoXY(const std::vector<char>* flg,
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

static juce::Point<float> topoGridToPixels(float cx, float cy, float scale, float gx, float gy)
{
    return { cx + gx * scale, cy - gy * scale };
}

namespace R1MenuIds
{
    static constexpr int kViewDark = 1;
    static constexpr int kViewCream = 2;
    static constexpr int kViewWhite = 3;
}

static juce::Colour r1QualityFillColour(R1ElectrodeQualityState s, bool whiteBg)
{
    switch (s)
    {
        case R1ElectrodeQualityState::Good:
            return juce::Colour(0xff27ae60);
        case R1ElectrodeQualityState::Suspect:
            return juce::Colour(0xfff39c12);
        case R1ElectrodeQualityState::Bad:
            return juce::Colour(0xffe74c3c);
        case R1ElectrodeQualityState::Forced:
            return juce::Colour(0xff2980b9);
        case R1ElectrodeQualityState::Corrupted:
            return whiteBg ? juce::Colours::white : juce::Colour(0xfff2f2f2);
        default:
            return juce::Colours::grey;
    }
}

static void drawQualityDot(juce::Graphics& g,
                           float cx,
                           float cy,
                           float r,
                           R1ElectrodeQualityState s,
                           bool whiteBg)
{
    const auto fill = r1QualityFillColour(s, whiteBg);
    g.setColour(fill);
    g.fillEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f);
    if (s == R1ElectrodeQualityState::Corrupted && whiteBg)
    {
        g.setColour(juce::Colour(0xff909090));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 0.85f);
    }
    else
    {
        const float lum = fill.getBrightness();
        g.setColour(lum > 0.55f ? juce::Colour(0xff2a2a2a).withAlpha(0.65f)
                                : juce::Colour(0xffeeeeee).withAlpha(0.5f));
        g.drawEllipse(cx - r, cy - r, r * 2.0f, r * 2.0f, 0.65f);
    }
}

static const char* r1QualityEnglishLabel(R1ElectrodeQualityState s)
{
    switch (s)
    {
        case R1ElectrodeQualityState::Good:
            return "good";
        case R1ElectrodeQualityState::Suspect:
            return "suspect";
        case R1ElectrodeQualityState::Bad:
            return "bad";
        case R1ElectrodeQualityState::Forced:
            return "forced";
        case R1ElectrodeQualityState::Corrupted:
            return "corrupted";
        default:
            return "";
    }
}

//==============================================================================
R1RejectWindow::R1RejectWindow(const juce::String& name, Recording* recording, bool drawHeadSilhouette)
    : juce::DocumentWindow(name, juce::Colour(0xff040404), 0),
      content_(drawHeadSilhouette)
{
    setLookAndFeel(&modernLookAndFeel_);
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0);
    setTitleBarButtonsRequired(0, false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content_, true);
    setResizable(true, true);
    setResizeLimits(560, 380, 2400, 1600);
    setSize(1000, 600);
    centreWithSize(getWidth(), getHeight());
    setVisible(true);
    toBack();
    setMinimised(false);

    setRecording(recording);
}

R1RejectWindow::~R1RejectWindow()
{
    setLookAndFeel(nullptr);
}

void R1RejectWindow::setRecording(Recording* recording)
{
    recording_ = recording;
    content_.rebuildElectrodesFromRecording();
}

void R1RejectWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void R1RejectWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

void R1RejectWindow::mouseDown(const juce::MouseEvent& e)
{
    const int titleH = ContentComponent::customTitleBarHeight;
    if (e.y >= titleH)
        return;

    const int btn = hitTestTitleDots(e.getPosition(), titleH);
    if (btn == 0)
    {
        minimiseButtonPressed();
        return;
    }
    if (btn == 1)
    {
        maximiseButtonPressed();
        return;
    }
    if (btn == 2)
    {
        closeButtonPressed();
        return;
    }

    const int leftPad = 14, dotDiameter = 12, dotGap = 6;
    const int dragLeft = leftPad + 3 * (dotDiameter + dotGap) + 8;
    if (e.x >= dragLeft)
    {
        dragStarted_ = true;
        windowDragger_.startDraggingComponent(this, e);
    }
}

void R1RejectWindow::mouseDrag(const juce::MouseEvent& e)
{
    if (dragStarted_)
        windowDragger_.dragComponent(this, e, nullptr);
}

void R1RejectWindow::mouseUp(const juce::MouseEvent&)
{
    dragStarted_ = false;
}

//==============================================================================
R1RejectWindow::ContentComponent::TopoPanel::TopoPanel(ContentComponent& owner)
    : owner_(owner)
{
    setOpaque(true);
}

R1RejectWindow::ContentComponent::ColumnFiller::ColumnFiller(ContentComponent& owner)
    : owner_(owner)
{
    setOpaque(true);
}

void R1RejectWindow::ContentComponent::ColumnFiller::setDrawLeftSeparator(bool on) noexcept
{
    drawLeftSeparator_ = on;
}

void R1RejectWindow::ContentComponent::ColumnFiller::paint(juce::Graphics& g)
{
    const auto pv = owner_.getVisualPreset();
    const bool cream = (pv == VisualPreset::Cream);
    const bool white = (pv == VisualPreset::White);
    const juce::Colour plotBg = white ? juce::Colours::white : cream ? juce::Colour(0xfff8f3eb) : juce::Colours::black;
    g.fillAll(plotBg);
    if (drawLeftSeparator_)
    {
        g.setColour(juce::Colours::white.withAlpha(white ? 0.12f : cream ? 0.14f : 0.08f));
        g.fillRect(0, 0, 1, getHeight());
    }
}

void R1RejectWindow::ContentComponent::TopoPanel::paint(juce::Graphics& g)
{
    const auto pv = owner_.getVisualPreset();
    const bool cream = (pv == VisualPreset::Cream);
    const bool white = (pv == VisualPreset::White);

    auto contentArea = getLocalBounds();
    const juce::Colour plotBg = white ? juce::Colours::white : cream ? juce::Colour(0xfff8f3eb) : juce::Colours::black;
    g.fillAll(plotBg);

    float cx, cy, scale;
    mapLayoutMetrics(contentArea.toFloat(), cx, cy, scale);
    const juce::Colour topoInk = white ? juce::Colour(0xff141414)
                                       : cream ? juce::Colour(0xff4a423a) : juce::Colours::white;

    if (owner_.drawHeadSilhouette_)
    {
        g.setColour(topoInk);
        g.drawEllipse(cx - scale, cy - scale, scale * 2.0f, scale * 2.0f, 1.2f);

        juce::Path nose;
        nose.startNewSubPath(cx, cy - scale - 10.0f);
        nose.lineTo(cx - 8.0f, cy - scale + 6.0f);
        nose.lineTo(cx + 8.0f, cy - scale + 6.0f);
        nose.closeSubPath();
        g.strokePath(nose, juce::PathStrokeType(1.2f));

        g.drawEllipse(cx - scale - 6.0f, cy - 8.0f, 12.0f, 16.0f, 1.2f);
        g.drawEllipse(cx + scale - 6.0f, cy - 8.0f, 12.0f, 16.0f, 1.2f);
    }

    static const juce::Colour kElectrodeLabelRed(0xffe01028);
    constexpr float kElectrodeDotRadius = 2.5f;
    constexpr float kElectrodeLabelFontPt = 6.5f;
    g.setFont(juce::FontOptions(kElectrodeLabelFontPt, juce::Font::plain));
    for (const auto& el : owner_.electrodes_)
    {
        const auto pix = topoGridToPixels(cx, cy, scale, el.x, el.y);
        const float r = kElectrodeDotRadius;
        const R1ElectrodeQualityState st =
            (el.channelIndex >= 0 ? owner_.getElectrodeQualityState(el.channelIndex) : R1ElectrodeQualityState::Good);
        drawQualityDot(g, pix.x, pix.y, r, st, white || cream);

        const int hl = owner_.getHoveredElectrodeListRow();
        if (hl >= 0 && el.channelIndex == hl)
        {
            const float ringR = r + 4.2f;
            const juce::Colour ringStroke = r1UiAccentColour(white, cream).withAlpha(0.94f);
            g.setColour(ringStroke);
            g.drawEllipse(pix.x - ringR, pix.y - ringR, ringR * 2.0f, ringR * 2.0f, 1.45f);
        }

        g.setColour(white ? kElectrodeLabelRed : topoInk);
        g.drawText(el.name,
                   juce::Rectangle<int>((int)std::lround(pix.x - 22), (int)std::lround(pix.y + 4), 44, 10),
                   juce::Justification::centred,
                   true);
    }
}

//==============================================================================
R1RejectWindow::ContentComponent::StateLegendPanel::StateLegendPanel(ContentComponent& owner)
    : owner_(owner)
{
    setOpaque(true);
}

void R1RejectWindow::ContentComponent::StateLegendPanel::paint(juce::Graphics& g)
{
    const auto pv = owner_.getVisualPreset();
    const bool cream = (pv == VisualPreset::Cream);
    const bool white = (pv == VisualPreset::White);
    const juce::Colour plotBg = white ? juce::Colours::white : cream ? juce::Colour(0xfff8f3eb) : juce::Colours::black;
    g.fillAll(plotBg);
    g.setColour(juce::Colours::white.withAlpha(white ? 0.12f : cream ? 0.14f : 0.08f));
    g.fillRect(0, 0, 1, getHeight());

    const juce::Colour txt = white ? juce::Colour(0xff303030) : cream ? juce::Colour(0xff4a423a) : juce::Colour(0xffd0d0d0);
    juce::Font font(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 7.0f, juce::Font::plain));
    g.setFont(font);

    constexpr float dotR = 4.0f;
    constexpr float gap = 4.f;
    const float rowH = 15.f;
    const R1ElectrodeQualityState states[5] = {
        R1ElectrodeQualityState::Good,
        R1ElectrodeQualityState::Suspect,
        R1ElectrodeQualityState::Bad,
        R1ElectrodeQualityState::Forced,
        R1ElectrodeQualityState::Corrupted,
    };

    const float usableW = (float)juce::jmax(1, getWidth() - 12);
    const float third = usableW / 3.f;

    auto drawEntry = [&](int idx, float lx, float ly)
    {
        drawQualityDot(g, lx + dotR + 2.f, ly + dotR + 1.f, dotR, states[idx], white || cream);
        g.setColour(txt);
        g.drawText(juce::String(r1QualityEnglishLabel(states[idx])),
                   juce::Rectangle<int>((int)(lx + dotR * 2.f + gap + 4.f), (int)ly - 1, getWidth(), (int)rowH),
                   juce::Justification::centredLeft,
                   true);
    };

    float y = 6.f;
    drawEntry(0, 6.f, y);
    drawEntry(1, 6.f + third, y);
    drawEntry(2, 6.f + 2.f * third, y);
    y += rowH;
    drawEntry(3, 6.f, y);
    drawEntry(4, 6.f + third, y);
}

namespace
{
constexpr int kElectrodeRowHeight = 20;
constexpr int kStatsColumnWidth = 92;
constexpr int kNameColumnWidth = 118;

static float nanf()
{
    return std::numeric_limits<float>::quiet_NaN();
}

/** Variance sur un sous-échantillonnage temporel (coût ~ n/stride ; précision suffisante pour l’UI). */
static float computeSampleVarianceStrided(const std::vector<float>& s, size_t stride)
{
    if (s.size() < 2)
        return nanf();
    stride = juce::jmax((size_t)1, stride);
    double sum = 0.0;
    size_t count = 0;
    for (size_t i = 0; i < s.size(); i += stride)
    {
        const float v = s[i];
        if (!std::isfinite(v))
            continue;
        sum += (double)v;
        ++count;
    }
    if (count < 2)
        return nanf();
    const double mean = sum / (double)count;
    double acc = 0.0;
    for (size_t i = 0; i < s.size(); i += stride)
    {
        const float v = s[i];
        if (!std::isfinite(v))
            continue;
        const double d = (double)v - mean;
        acc += d * d;
    }
    return (float)(acc / (double)(count - 1));
}

static float pearsonCorrelationAligned(const float* a, const float* b, int n)
{
    if (n < 2 || a == nullptr || b == nullptr)
        return nanf();
    double sumA = 0.0, sumB = 0.0, sumAA = 0.0, sumBB = 0.0, sumAB = 0.0;
    int count = 0;
    for (int i = 0; i < n; ++i)
    {
        if (!std::isfinite(a[i]) || !std::isfinite(b[i]))
            continue;
        const double x = (double)a[i];
        const double y = (double)b[i];
        sumA += x;
        sumB += y;
        sumAA += x * x;
        sumBB += y * y;
        sumAB += x * y;
        ++count;
    }
    if (count < 2)
        return nanf();
    const double num = sumAB - sumA * sumB / (double)count;
    const double denA = sumAA - sumA * sumA / (double)count;
    const double denB = sumBB - sumB * sumB / (double)count;
    const double den = std::sqrt(juce::jmax(0.0, denA * denB));
    if (den < 1.0e-20)
        return nanf();
    return (float)(num / den);
}

/** Variance temporelle du signal entier sur un canal (variance empirique corrigée n−1). */
static double r1TemporalSampleVariance(const std::vector<float>& s)
{
    if (s.size() < 2)
        return 0.0;
    double sum = 0.0;
    size_t cnt = 0;
    for (float v : s)
    {
        if (!std::isfinite(v))
            continue;
        sum += (double)v;
        ++cnt;
    }
    if (cnt < 2)
        return 0.0;
    const double mean = sum / (double)cnt;
    double acc = 0.0;
    for (float v : s)
    {
        if (!std::isfinite(v))
            continue;
        const double d = (double)v - mean;
        acc += d * d;
    }
    return acc / (double)(cnt - 1);
}

/** Médiane : statistique robuste sur un ensemble de valeurs scalaires (ici variances inter-canaux). */
static double r1Median(std::vector<double> v)
{
    if (v.empty())
        return 0.0;
    std::sort(v.begin(), v.end());
    const size_t n = v.size();
    if ((n % 2) == 1)
        return v[n / 2];
    return 0.5 * (v[n / 2 - 1] + v[n / 2]);
}

/** MAD : médiane des |x − médiane|. */
static double r1MedianAbsoluteDeviation(const std::vector<double>& values, double median)
{
    if (values.empty())
        return 0.0;
    std::vector<double> dev;
    dev.reserve(values.size());
    for (double x : values)
        dev.push_back(std::fabs(x - median));
    return r1Median(std::move(dev));
}

/** Pas temporel pour stats : borne le nombre de pas à ~kCap (corrélation / sommes « tous canaux »). */
static size_t statsTimeStride(size_t nT)
{
    constexpr size_t kCap = 6144;
    if (nT <= kCap)
        return 1;
    return (nT + kCap - 1) / kCap;
}

struct SparseTimePoint
{
    size_t t = 0;
    double sumAll = 0.0;
    int cntAll = 0;
};

/** Sommes « tous canaux » uniquement aux temps t, t+stride, … — O((nT/stride)×C) au lieu de O(nT×C). */
static bool buildSparseTimeAggregates(const Recording& rec, size_t stride, std::vector<SparseTimePoint>& out)
{
    out.clear();
    if (rec.channels.size() < 2)
        return false;
    size_t nT = std::numeric_limits<size_t>::max();
    for (const auto& ch : rec.channels)
        nT = juce::jmin(nT, ch.samples.size());
    if (nT < 2)
        return false;
    stride = juce::jmax((size_t)1, stride);
    for (size_t t = 0; t < nT; t += stride)
    {
        double s = 0.0;
        int c = 0;
        for (const auto& ch : rec.channels)
        {
            if (t >= ch.samples.size())
                continue;
            const float v = ch.samples[t];
            if (std::isfinite(v))
            {
                s += (double)v;
                ++c;
            }
        }
        SparseTimePoint p;
        p.t = t;
        p.sumAll = s;
        p.cntAll = c;
        out.push_back(p);
    }
    return true;
}

static juce::String formatVarianceUi(float v)
{
    if (!std::isfinite(v))
        return "—";
    const double ad = std::abs((double)v);
    if (ad >= 1.0e4 || (ad > 0.0 && ad < 1.0e-3))
        return juce::String(v, 2, true); // scientific-ish
    if (ad >= 100.0)
        return juce::String(v, 1);
    return juce::String(v, 2);
}

static juce::String formatCorrUi(float r)
{
    if (!std::isfinite(r))
        return "—";
    return juce::String(r, 2);
}

constexpr int kWaveformDownsamplePoints = 96;

static void downsampleWaveform(const std::vector<float>& in, int maxOut, std::vector<float>& out)
{
    if (maxOut < 2 || in.empty())
    {
        out.clear();
        return;
    }
    if ((int)in.size() <= maxOut)
    {
        out = in;
        return;
    }
    out.resize((size_t)maxOut);
    const int last = (int)in.size() - 1;
    for (int i = 0; i < maxOut; ++i)
    {
        const float u = (float)i / (float)(maxOut - 1);
        const int idx = juce::jlimit(0, last, (int)std::lround(u * (float)last));
        out[(size_t)i] = in[(size_t)idx];
    }
}

/** Tracé léger : poly-ligne sans lissage curviligne (paint rapide). */
static void strokeDownsampledWave(juce::Graphics& g,
                                   juce::Rectangle<float> ar,
                                   const std::vector<float>& ds,
                                   const juce::Colour& col)
{
    if (ds.size() < 2 || ar.getWidth() < 2.0f)
        return;
    float mn = 0.f, mx = 0.f;
    bool first = true;
    for (float v : ds)
    {
        if (!std::isfinite(v))
            continue;
        if (first)
        {
            mn = mx = v;
            first = false;
        }
        else
        {
            mn = juce::jmin(mn, v);
            mx = juce::jmax(mx, v);
        }
    }
    if (first)
        return;
    float span = mx - mn;
    if (span < 1.0e-12f)
        span = 1.0f;
    const float cy = ar.getCentreY();
    const float halfH = ar.getHeight() * 0.42f;
    juce::Path p;
    bool started = false;
    const int npt = (int)ds.size();
    for (int i = 0; i < npt; ++i)
    {
        const float v = ds[(size_t)i];
        if (!std::isfinite(v))
            continue;
        const float u = (npt <= 1) ? 0.0f : (float)i / (float)(npt - 1);
        const float nx = ar.getX() + u * ar.getWidth();
        const float ny = cy - ((v - mn) / span - 0.5f) * 2.0f * halfH;
        if (!started)
        {
            p.startNewSubPath(nx, ny);
            started = true;
        }
        else
            p.lineTo(nx, ny);
    }
    if (started)
    {
        g.setColour(col);
        g.strokePath(p, juce::PathStrokeType(1.0f));
    }
}

//==============================================================================
/** Position 3D unitaire (sphère) pour distances spatiales ; BIDS prioritaire puis registre. */
static bool r1GetChannelUnit3D(const Recording::Channel& ch, const juce::String& nameLookup, float& ox, float& oy, float& oz)
{
    if (ch.hasPosition3d && std::isfinite(ch.position3dX) && std::isfinite(ch.position3dY) && std::isfinite(ch.position3dZ))
    {
        float x = ch.position3dX;
        float y = ch.position3dY;
        float z = ch.position3dZ;
        const float len = std::sqrt(x * x + y * y + z * z);
        if (len > 1.0e-12f)
        {
            ox = x / len;
            oy = y / len;
            oz = z / len;
            return true;
        }
    }

    ElectrodeRegistry::ElectrodeCoords c{};
    const juce::String key = nameLookup.isNotEmpty() ? nameLookup : ch.name;
    if (ElectrodeRegistry::getInstance().resolve(key, c))
    {
        float x = c.x3d;
        float y = c.y3d;
        float z = c.z3d;
        const float len = std::sqrt(x * x + y * y + z * z);
        if (len > 1.0e-12f)
        {
            ox = x / len;
            oy = y / len;
            oz = z / len;
            return true;
        }
    }
    return false;
}

/** Durée max (s) de segment quasi plat : |ΔµV| < seuil entre échantillons consécutifs. */
static double r1MaxFlatSegmentDurationSec(const std::vector<float>& s, double sampleRate, float diffThreshUv)
{
    if (s.size() < 2 || sampleRate <= 1.0e-18 || !std::isfinite(sampleRate))
        return 0.0;

    size_t maxEdges = 0;
    size_t curEdges = 0;
    const double thr = (double)diffThreshUv;

    for (size_t i = 1; i < s.size(); ++i)
    {
        const float a = s[i - 1];
        const float b = s[i];
        if (!std::isfinite(a) || !std::isfinite(b))
        {
            curEdges = 0;
            continue;
        }
        if (std::abs((double)b - (double)a) < thr)
        {
            ++curEdges;
            maxEdges = std::max(maxEdges, curEdges);
        }
        else
        {
            curEdges = 0;
        }
    }

    const size_t maxSamples = maxEdges > 0 ? maxEdges + 1 : 0;
    return (double)maxSamples / sampleRate;
}

static float chordDistSq3(float ax, float ay, float az, float bx, float by, float bz)
{
    const float dx = ax - bx;
    const float dy = ay - by;
    const float dz = az - bz;
    return dx * dx + dy * dy + dz * dz;
}

/** k plus proches voisins (distance chordale 3D sur la sphère unitaire). */
static void r1NearestNeighborsEach(size_t nc,
                                   const std::vector<char>& valid,
                                   const std::vector<float>& px,
                                   const std::vector<float>& py,
                                   const std::vector<float>& pz,
                                   int kWant,
                                   std::vector<std::vector<int>>& outNeighbors)
{
    outNeighbors.assign(nc, {});
    if (nc < 2 || kWant < 1)
        return;

    std::vector<std::pair<float, int>> cand;
    cand.reserve(nc);

    for (size_t i = 0; i < nc; ++i)
    {
        if (!valid[i])
            continue;
        cand.clear();
        for (size_t j = 0; j < nc; ++j)
        {
            if (i == j || !valid[j])
                continue;
            const float d2 = chordDistSq3(px[i], py[i], pz[i], px[j], py[j], pz[j]);
            cand.push_back({ d2, (int)j });
        }
        std::sort(cand.begin(), cand.end(), [](const auto& a, const auto& b)
                  {
                      return a.first < b.first;
                  });
        const int take = juce::jmin(kWant, (int)cand.size());
        for (int t = 0; t < take; ++t)
            outNeighbors[i].push_back(cand[(size_t)t].second);
    }
}

static float pearsonCorrelationStrided(const std::vector<float>& a, const std::vector<float>& b, size_t stride)
{
    if (a.size() != b.size() || a.size() < 2)
        return nanf();
    stride = juce::jmax((size_t)1, stride);

    double sumA = 0.0;
    double sumB = 0.0;
    double sumAA = 0.0;
    double sumBB = 0.0;
    double sumAB = 0.0;
    int count = 0;

    for (size_t i = 0; i < a.size(); i += stride)
    {
        const float va = a[i];
        const float vb = b[i];
        if (!std::isfinite(va) || !std::isfinite(vb))
            continue;
        const double x = (double)va;
        const double y = (double)vb;
        sumA += x;
        sumB += y;
        sumAA += x * x;
        sumBB += y * y;
        sumAB += x * y;
        ++count;
    }

    if (count < 2)
        return nanf();

    const double num = sumAB - sumA * sumB / (double)count;
    const double denA = sumAA - sumA * sumA / (double)count;
    const double denB = sumBB - sumB * sumB / (double)count;
    const double den = std::sqrt(juce::jmax(0.0, denA * denB));
    if (den < 1.0e-20)
        return nanf();
    return (float)(num / den);
}

/** Puissance |X(freq)|² (Goertzel), même normalisation pour tous les appels → ratios comparables. */
static double r1GoertzelPower(const std::vector<float>& data, double sampleRate, double targetHz)
{
    const int N = (int)data.size();
    if (N < 8 || sampleRate <= 0.0 || !std::isfinite(targetHz))
        return 0.0;

    const double omega = juce::MathConstants<double>::twoPi * targetHz / sampleRate;
    const double coeff = 2.0 * std::cos(omega);
    double s = 0.0;
    double s_prev = 0.0;
    double s_prev2 = 0.0;

    for (int i = 0; i < N; ++i)
    {
        const double x = std::isfinite(data[(size_t)i]) ? (double)data[(size_t)i] : 0.0;
        s = x + coeff * s_prev - s_prev2;
        s_prev2 = s_prev;
        s_prev = s;
    }

    const double cw = std::cos(omega);
    const double sw = std::sin(omega);
    const double real = s_prev - s_prev2 * cw;
    const double imag = s_prev2 * sw;
    return real * real + imag * imag;
}

/** SNR ligne : puissance ligne / puissance moyenne des bandes latérales (pas en dB). */
static double r1LineNoiseSnrRatio(const std::vector<float>& s, double sampleRate, double lineHz)
{
    const bool europe50 = (lineHz < 55.0);
    const double leftLo = europe50 ? 45.0 : 55.0;
    const double leftHi = europe50 ? 49.0 : 59.0;
    const double rightLo = europe50 ? 51.0 : 61.0;
    const double rightHi = europe50 ? 55.0 : 65.0;

    auto avgBandHz = [&](double lo, double hi)
    {
        double sum = 0.0;
        int cnt = 0;
        for (double f = lo; f <= hi + 0.01; f += 1.0)
        {
            sum += r1GoertzelPower(s, sampleRate, f);
            ++cnt;
        }
        return cnt > 0 ? sum / (double)cnt : 0.0;
    };

    const double pLine = r1GoertzelPower(s, sampleRate, lineHz);
    const double bg = 0.5 * (avgBandHz(leftLo, leftHi) + avgBandHz(rightLo, rightHi));
    constexpr double eps = 1.0e-30;
    return pLine / juce::jmax(bg, eps);
}

/** Kurtosis excess (Pearson γ₂) sur la population des échantillons finis ; ~0 pour le Gaussian. */
static double r1ExcessKurtosisScalar(const std::vector<float>& s)
{
    size_t cnt = 0;
    double sum = 0.0;
    for (float v : s)
    {
        if (!std::isfinite(v))
            continue;
        sum += (double)v;
        ++cnt;
    }
    if (cnt < 8)
        return 0.0;

    const double mean = sum / (double)cnt;
    double m2 = 0.0;
    double m4 = 0.0;
    for (float v : s)
    {
        if (!std::isfinite(v))
            continue;
        const double d = (double)v - mean;
        const double d2 = d * d;
        m2 += d2;
        m4 += d2 * d2;
    }
    m2 /= (double)cnt;
    m4 /= (double)cnt;
    if (m2 < 1.0e-30)
        return 0.0;
    const double beta2 = m4 / (m2 * m2);
    return beta2 - 3.0;
}

static float r1MedianCorrelationIdwRansac(const Recording& rec,
                                             size_t targetIdx,
                                             const std::vector<char>& posValid,
                                             const std::vector<float>& px,
                                             const std::vector<float>& py,
                                             const std::vector<float>& pz,
                                             double sampleFraction,
                                             int iterations,
                                             size_t stride,
                                             juce::Random& rng)
{
    const int nc = (int)rec.channels.size();
    if (targetIdx >= (size_t)nc || !posValid[targetIdx])
        return 1.0f;

    std::vector<int> pool;
    pool.reserve((size_t)nc);
    for (int j = 0; j < nc; ++j)
    {
        if ((size_t)j == targetIdx || !posValid[(size_t)j])
            continue;
        pool.push_back(j);
    }

    const int poolN = (int)pool.size();
    if (poolN < 3)
        return 1.0f;

    const int pickN = juce::jlimit(3, poolN, (int)std::lround(sampleFraction * (double)poolN));

    const float tx = px[targetIdx];
    const float ty = py[targetIdx];
    const float tz = pz[targetIdx];

    const auto& tgt = rec.channels[targetIdx].samples;
    size_t nT = tgt.size();
    for (const auto& ch : rec.channels)
        nT = std::min(nT, ch.samples.size());
    if (nT < (size_t)(stride * 4))
        return 1.0f;

    std::vector<float> predPts;
    std::vector<float> actPts;
    std::vector<double> corrSamples;
    corrSamples.reserve((size_t)iterations);

    std::vector<int> work;
    work.reserve((size_t)poolN);

    std::mt19937 gen((std::mt19937::result_type)rng.nextInt64());

    for (int it = 0; it < iterations; ++it)
    {
        work = pool;
        std::shuffle(work.begin(), work.end(), gen);

        predPts.clear();
        actPts.clear();

        for (size_t t = 0; t < nT; t += stride)
        {
            double wsum = 0.0;
            double wden = 0.0;
            for (int k = 0; k < pickN; ++k)
            {
                const int j = work[(size_t)k];
                const float jx = px[(size_t)j];
                const float jy = py[(size_t)j];
                const float jz = pz[(size_t)j];
                const float d2 = chordDistSq3(tx, ty, tz, jx, jy, jz);
                const double w = 1.0 / ((double)d2 + 1.0e-12);
                const float sj = rec.channels[(size_t)j].samples[t];
                if (!std::isfinite(sj))
                    continue;
                wsum += w * (double)sj;
                wden += w;
            }

            const float pv = (wden > 1.0e-30) ? (float)(wsum / wden) : nanf();
            const float av = tgt[t];
            if (std::isfinite(pv) && std::isfinite(av))
            {
                predPts.push_back(pv);
                actPts.push_back(av);
            }
        }

        const float r = pearsonCorrelationAligned(predPts.data(), actPts.data(), (int)predPts.size());
        if (std::isfinite(r))
            corrSamples.push_back((double)r);
    }

    if (corrSamples.empty())
        return nanf();

    std::sort(corrSamples.begin(), corrSamples.end());
    const size_t mid = corrSamples.size() / 2;
    if ((corrSamples.size() % 2) == 1)
        return (float)corrSamples[mid];
    return (float)(0.5 * (corrSamples[mid - 1] + corrSamples[mid]));
}

/** Remplace le signal du canal par interpolation IDW (poids 1/d²) à partir des autres canaux avec position 3D. */
static void r1IdwInterpolateChannelInPlace(Recording& rec,
                                           size_t idx,
                                           const std::vector<char>& posValid,
                                           const std::vector<float>& px,
                                           const std::vector<float>& py,
                                           const std::vector<float>& pz)
{
    if (idx >= rec.channels.size() || !posValid[idx])
        return;

    size_t nT = std::numeric_limits<size_t>::max();
    for (const auto& ch : rec.channels)
        nT = std::min(nT, ch.samples.size());
    if (nT == 0 || nT == std::numeric_limits<size_t>::max())
        return;

    auto& dst = rec.channels[idx].samples;
    if (dst.size() < nT)
        return;

    const float tx = px[idx];
    const float ty = py[idx];
    const float tz = pz[idx];

    for (size_t t = 0; t < nT; ++t)
    {
        double wsum = 0.0;
        double wden = 0.0;
        for (size_t j = 0; j < rec.channels.size(); ++j)
        {
            if (j == idx || !posValid[j])
                continue;
            const float sj = rec.channels[j].samples[t];
            if (!std::isfinite(sj))
                continue;
            const float d2 = chordDistSq3(tx, ty, tz, px[j], py[j], pz[j]);
            const double w = 1.0 / ((double)d2 + 1.0e-12);
            wsum += w * (double)sj;
            wden += w;
        }
        if (wden > 1.0e-30)
            dst[t] = (float)(wsum / wden);
    }
}

} // namespace

namespace
{
static void setupR1DetectorToggles(std::array<juce::ToggleButton, 6>& toggles)
{
    static const char* const names[6] = {
        "VARIANCE",
        "FLAT SIGNAL",
        "CORRELATION",
        "LINE NOISE",
        "KURTOSIS",
        "RANSAC",
    };
    static const char* const tips[6] = {
        "Cherche les canaux trop agités.",
        "Cherche les canaux débranchés.",
        "Cherche les canaux qui ne ressemblent pas à leurs voisins.",
        "Cherche les interférences électriques.",
        "Cherche les bruits de haute fréquence/soudains.",
        "Prédiction spatiale avancée.",
    };

    for (int i = 0; i < 6; ++i)
    {
        auto& tb = toggles[(size_t)i];
        tb.setButtonText(names[i]);
        tb.setTooltip(tips[i]);
        tb.setClickingTogglesState(true);
        tb.setToggleState(false, juce::dontSendNotification);
    }
}

} // namespace

namespace
{
constexpr int kSecTitleArea = 16;
constexpr int kMiniLabH = 12;
constexpr int kKnobTextBoxH = 15;
constexpr int kKnobRotary = 44;
constexpr int kKnobTotalH = kKnobRotary + kKnobTextBoxH + 3;
constexpr int kSectionPad = 6;
constexpr int kSectionGap = 8;
/** Décalage vertical « Suspect » / « Reject » et espace avant le knob variance (Web + slider). */
constexpr int kVarianceSusLabelLift = 3;
constexpr int kVarianceGapLabelToKnob = 6;
/** Hauteur zone Web html3 (halo + valeur) ; tous les rotatifs détecteurs utilisent cette hauteur. */
constexpr int kDetectorWebKnobH = 88;

static int preferredHeightForVarianceBlock()
{
    return kSectionPad + kSecTitleArea + kMiniLabH + kVarianceGapLabelToKnob + kDetectorWebKnobH + kSectionPad + kSectionGap;
}

static void styleDetectorParamKnob(juce::Slider& s, double lo, double hi, double step, double defValue, int decimalPlaces)
{
    s.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    s.setRotaryParameters({ juce::MathConstants<float>::pi * 1.05f,
                            juce::MathConstants<float>::pi * 2.15f,
                            true });
    s.setMouseDragSensitivity(160);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 56, kKnobTextBoxH);
    s.setRange(lo, hi, step);
    s.setValue(defValue);
    s.setNumDecimalPlacesToDisplay(decimalPlaces);
    s.textFromValueFunction = [decimalPlaces](double v)
    {
        return juce::String(v, decimalPlaces);
    };
    s.valueFromTextFunction = [](const juce::String& t)
    {
        return t.getDoubleValue();
    };
    s.setScrollWheelEnabled(false);
}

static int preferredHeightForDualBlock(bool visible)
{
    if (!visible)
        return 0;
    return kSectionPad + kSecTitleArea + kMiniLabH + kDetectorWebKnobH + kSectionPad + kSectionGap;
}

static int preferredHeightForLineNoiseDual(bool visible)
{
    if (!visible)
        return 0;
    return kSectionPad + kSecTitleArea + (kMiniLabH + kDetectorWebKnobH) + 4 + (kMiniLabH + kDetectorWebKnobH) + kSectionPad + kSectionGap;
}

static int preferredHeightForRansacBlock(bool visible)
{
    if (!visible)
        return 0;
    return kSectionPad + kSecTitleArea + (kMiniLabH + kDetectorWebKnobH) + 6 + (kMiniLabH + kDetectorWebKnobH) + kSectionPad + kSectionGap;
}

[[nodiscard]] static juce::File resolveSignalStudioWebAsset (const char* relativePath)
{
    juce::File dir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    for (int i = 0; i < 28; ++i)
    {
        const juce::File f = dir.getChildFile (relativePath);
        if (f.existsAsFile())
            return f;

        const juce::File parent = dir.getParentDirectory();
        if (parent == dir)
            break;
        dir = parent;
    }

    const juce::File cwdTry = juce::File::getCurrentWorkingDirectory().getChildFile (relativePath);
    if (cwdTry.existsAsFile())
        return cwdTry;

    return {};
}

[[nodiscard]] static float extractR1KnobFloatPayload (const juce::var& payload)
{
    if (payload.isDouble() || payload.isInt() || payload.isBool())
        return static_cast<float> (static_cast<double> (payload));
    if (const auto* obj = payload.getDynamicObject())
    {
        if (obj->hasProperty ("value"))
        {
            const juce::var& p = obj->getProperty ("value");
            if (p.isDouble() || p.isInt())
                return static_cast<float> (static_cast<double> (p));
        }
    }
    return std::numeric_limits<float>::quiet_NaN();
}

} // namespace

namespace
{
/** Indices alignés sur `DetectorParamsPanel::detectorKnobBrowsers_` (taille = detectorKnobSlotCount). */
constexpr std::array<const char*, 13> kDetectorKnobEventIds {
    "r1VarianceSuspectKnob",
    "r1VarianceRejectKnob",
    "r1FlatSuspectKnob",
    "r1FlatRejectKnob",
    "r1CorrSuspectKnob",
    "r1CorrRejectKnob",
    "r1LineSuspectKnob",
    "r1LineRejectKnob",
    "r1KurtosisSuspectKnob",
    "r1KurtosisRejectKnob",
    "r1RansacFracKnob",
    "r1RansacCorrSuspectKnob",
    "r1RansacCorrRejectKnob",
};
} // namespace

//==============================================================================
class R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::DetectorWebKnobBrowser final
    : public juce::WebBrowserComponent
{
public:
    DetectorWebKnobBrowser (juce::WebBrowserComponent::Options opts, DetectorParamsPanel& panel, int knobSlotIndex)
        : juce::WebBrowserComponent (std::move (opts)),
          panel_ (panel),
          knobSlotIndex_ (knobSlotIndex)
    {
    }

    void pageFinishedLoading (const juce::String& url) override
    {
        juce::WebBrowserComponent::pageFinishedLoading (url);
        panel_.notifyDetectorKnobWebPageLoaded (knobSlotIndex_);
    }

private:
    DetectorParamsPanel& panel_;
    int knobSlotIndex_;
};

juce::Slider* R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::sliderForKnobIndex (int knobSlotIndex) noexcept
{
    switch (knobSlotIndex)
    {
        case 0:
            return &varianceSusSlider_;
        case 1:
            return &varianceRejSlider_;
        case 2:
            return &flatSusSlider_;
        case 3:
            return &flatRejSlider_;
        case 4:
            return &corrSusSlider_;
        case 5:
            return &corrRejSlider_;
        case 6:
            return &lineSusSlider_;
        case 7:
            return &lineRejSlider_;
        case 8:
            return &kurtSusSlider_;
        case 9:
            return &kurtRejSlider_;
        case 10:
            return &ransacFracSlider_;
        case 11:
            return &ransacCorrSusSlider_;
        case 12:
            return &ransacCorrRejSlider_;
        default:
            return nullptr;
    }
}

int R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::knobIndexForSlider (const juce::Slider* s) const noexcept
{
    if (s == nullptr)
        return -1;
    if (s == &varianceSusSlider_)
        return 0;
    if (s == &varianceRejSlider_)
        return 1;
    if (s == &flatSusSlider_)
        return 2;
    if (s == &flatRejSlider_)
        return 3;
    if (s == &corrSusSlider_)
        return 4;
    if (s == &corrRejSlider_)
        return 5;
    if (s == &lineSusSlider_)
        return 6;
    if (s == &lineRejSlider_)
        return 7;
    if (s == &kurtSusSlider_)
        return 8;
    if (s == &kurtRejSlider_)
        return 9;
    if (s == &ransacFracSlider_)
        return 10;
    if (s == &ransacCorrSusSlider_)
        return 11;
    if (s == &ransacCorrRejSlider_)
        return 12;
    return -1;
}

std::unique_ptr<juce::WebBrowserComponent>
R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::createDetectorWebKnobBrowser (int knobSlotIndex)
{
    juce::Slider* const slider = sliderForKnobIndex (knobSlotIndex);
    jassert (slider != nullptr);
    jassert (knobSlotIndex >= 0 && knobSlotIndex < detectorKnobSlotCount);

    juce::WebBrowserComponent::Options opts;
#if JUCE_WINDOWS && JUCE_USE_WIN_WEBVIEW2
    opts = opts.withBackend (juce::WebBrowserComponent::Options::Backend::webview2)
               .withWinWebView2Options (
                   juce::WebBrowserComponent::Options::WinWebView2{}.withBackgroundColour (juce::Colours::transparentWhite));
#endif

    const double step = slider->getInterval() > 0.0 ? slider->getInterval() : 0.01;
    const juce::Identifier eventId (kDetectorKnobEventIds[(size_t) knobSlotIndex]);

    opts = opts
               .withAppleWkWebViewOptions (
                   juce::WebBrowserComponent::Options::AppleWkWebView{}.withAllowAccessToEnclosingDirectory (true))
               .withUserScript (
                   "(function(){var t='transparent',c='rgba(0,0,0,0)';"
                   "document.documentElement.style.background=t;"
                   "document.documentElement.style.backgroundColor=c;"
                   "if(document.body){document.body.style.background=t;document.body.style.backgroundColor=c;}"
                   "document.documentElement.style.overflow='hidden';"
                   "if(document.body){document.body.style.overflow='hidden';}"
                   "})();")
               .withNativeIntegrationEnabled (true)
               .withInitialisationData ("r1KnobMin", slider->getMinimum())
               .withInitialisationData ("r1KnobMax", slider->getMaximum())
               .withInitialisationData ("r1KnobStep", step)
               .withInitialisationData ("r1KnobDefault", slider->getValue())
               .withInitialisationData ("r1KnobEvent", juce::String (kDetectorKnobEventIds[(size_t) knobSlotIndex]))
               .withEventListener (
                   eventId,
                   [slider] (const juce::var& payload)
                   {
                       const float v = extractR1KnobFloatPayload (payload);
                       if (!std::isfinite (v))
                           return;
                       const double clamped = juce::jlimit (slider->getMinimum(),
                                                            slider->getMaximum(),
                                                            (double) v);
                       slider->setValue (clamped, juce::sendNotificationSync);
                   });

    return std::make_unique<DetectorWebKnobBrowser> (std::move (opts), *this, knobSlotIndex);
}

//==============================================================================
void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::wireDualSliderPair(juce::Slider& sus,
                                                                                                      juce::Slider& rej,
                                                                                                      bool suspectLessThanReject,
                                                                                                      int detectorToggleIndex)
{
    auto run = [this, detectorToggleIndex]()
    {
        if (column_.getDetectorToggle(detectorToggleIndex))
            column_.owner_.runR1DetectorPasses();
    };

    auto stepOf = [](juce::Slider& s)
    {
        const double i = s.getInterval();
        return i > 0.0 ? i : 0.01;
    };

    sus.onValueChange = [&, run, suspectLessThanReject, stepOf]()
    {
        if (suspectLessThanReject)
        {
            if (sus.getValue() >= rej.getValue())
                rej.setValue(juce::jmin(rej.getMaximum(), sus.getValue() + stepOf(rej)), juce::dontSendNotification);
        }
        else
        {
            if (sus.getValue() <= rej.getValue())
                rej.setValue(juce::jmax(rej.getMinimum(), sus.getValue() - stepOf(rej)), juce::dontSendNotification);
        }
        run();
    };

    rej.onValueChange = [&, run, suspectLessThanReject, stepOf]()
    {
        if (suspectLessThanReject)
        {
            if (rej.getValue() <= sus.getValue())
                sus.setValue(juce::jmax(sus.getMinimum(), rej.getValue() - stepOf(sus)), juce::dontSendNotification);
        }
        else
        {
            if (rej.getValue() >= sus.getValue())
                sus.setValue(juce::jmin(sus.getMaximum(), rej.getValue() + stepOf(sus)), juce::dontSendNotification);
        }
        run();
    };
}

R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::DetectorParamsPanel(RightElectrodeColumn& column)
    : column_(column)
{
    setOpaque(false);
    const juce::Font smallLab(juce::FontOptions(8.5f, juce::Font::plain));
    const juce::Font varianceRowLab(juce::FontOptions(9.5f, juce::Font::plain));

    varianceSusLabel_.setText("Suspect", juce::dontSendNotification);
    varianceSusLabel_.setJustificationType(juce::Justification::centred);
    varianceSusLabel_.setFont(varianceRowLab);
    styleDetectorParamKnob(varianceSusSlider_, 1.0, 10.0, 0.05, 5.5, 2);
    varianceSusSlider_.setTooltip("Variance |Z| suspect : orange si |Z| dépasse ce seuil (encore sous le rejet).");

    varianceRejLabel_.setText("Reject", juce::dontSendNotification);
    varianceRejLabel_.setJustificationType(juce::Justification::centred);
    varianceRejLabel_.setFont(varianceRowLab);
    styleDetectorParamKnob(varianceRejSlider_, 1.0, 10.0, 0.05, 6.5, 2);
    varianceRejSlider_.setTooltip("Variance |Z| reject : rouge si |Z| dépasse ce seuil (les deux côtés).");

    flatSusLabel_.setText("Suspect", juce::dontSendNotification);
    flatSusLabel_.setJustificationType(juce::Justification::centred);
    flatSusLabel_.setFont(smallLab);
    styleDetectorParamKnob(flatSusSlider_, 1.0, 10.0, 1.0, 3.0, 0);
    flatSusSlider_.setTooltip("Durée minimale plate (s), seuil suspect.");
    flatRejLabel_.setText("Reject", juce::dontSendNotification);
    flatRejLabel_.setJustificationType(juce::Justification::centred);
    flatRejLabel_.setFont(smallLab);
    styleDetectorParamKnob(flatRejSlider_, 1.0, 10.0, 1.0, 5.0, 0);
    flatRejSlider_.setTooltip("Durée minimale plate (s), seuil rejet.");

    corrSusLabel_.setText("Suspect", juce::dontSendNotification);
    corrSusLabel_.setJustificationType(juce::Justification::centred);
    corrSusLabel_.setFont(smallLab);
    styleDetectorParamKnob(corrSusSlider_, 0.10, 0.80, 0.01, 0.55, 2);
    corrSusSlider_.setTooltip("Corrélation : r moyen minimal (suspect).");
    corrRejLabel_.setText("Reject", juce::dontSendNotification);
    corrRejLabel_.setJustificationType(juce::Justification::centred);
    corrRejLabel_.setFont(smallLab);
    styleDetectorParamKnob(corrRejSlider_, 0.10, 0.80, 0.01, 0.40, 2);
    corrRejSlider_.setTooltip("Corrélation : r moyen minimal (reject).");

    lineSusLabel_.setText("Suspect", juce::dontSendNotification);
    lineSusLabel_.setJustificationType(juce::Justification::centred);
    lineSusLabel_.setFont(smallLab);
    styleDetectorParamKnob(lineSusSlider_, 1.0, 20.0, 0.1, 6.0, 1);
    lineSusSlider_.setTooltip("Ligne secteur — SNR max suspect.");
    lineRejLabel_.setText("Reject", juce::dontSendNotification);
    lineRejLabel_.setJustificationType(juce::Justification::centred);
    lineRejLabel_.setFont(smallLab);
    styleDetectorParamKnob(lineRejSlider_, 1.0, 20.0, 0.1, 10.0, 1);
    lineRejSlider_.setTooltip("Ligne secteur — SNR max reject.");

    lineFreqCombo_.addItem("50 Hz", 1);
    lineFreqCombo_.addItem("60 Hz", 2);
    lineFreqCombo_.setSelectedId(1, juce::dontSendNotification);
    lineFreqCombo_.setTooltip("Fréquence secteur pour le détecteur ligne.");
    lineFreqCombo_.setScrollWheelEnabled(false);

    kurtSusLabel_.setText("Suspect", juce::dontSendNotification);
    kurtSusLabel_.setJustificationType(juce::Justification::centred);
    kurtSusLabel_.setFont(smallLab);
    styleDetectorParamKnob(kurtSusSlider_, 1.0, 10.0, 0.1, 3.0, 1);
    kurtSusSlider_.setTooltip("Kurtosis Z suspect.");
    kurtRejLabel_.setText("Reject", juce::dontSendNotification);
    kurtRejLabel_.setJustificationType(juce::Justification::centred);
    kurtRejLabel_.setFont(smallLab);
    styleDetectorParamKnob(kurtRejSlider_, 1.0, 10.0, 0.1, 5.0, 1);
    kurtRejSlider_.setTooltip("Kurtosis Z reject.");

    ransacFracLabel_.setText("Fraction", juce::dontSendNotification);
    ransacFracLabel_.setJustificationType(juce::Justification::centredLeft);
    ransacFracLabel_.setFont(smallLab);
    styleDetectorParamKnob(ransacFracSlider_, 0.05, 0.50, 0.01, 0.25, 2);
    ransacFracSlider_.setTooltip("RANSAC : fraction d'échantillonnage.");

    ransacCorrSusLabel_.setText("Suspect", juce::dontSendNotification);
    ransacCorrSusLabel_.setJustificationType(juce::Justification::centred);
    ransacCorrSusLabel_.setFont(smallLab);
    styleDetectorParamKnob(ransacCorrSusSlider_, 0.50, 0.95, 0.01, 0.82, 2);
    ransacCorrSusSlider_.setTooltip("RANSAC : corrélation minimale (suspect).");
    ransacCorrRejLabel_.setText("Reject", juce::dontSendNotification);
    ransacCorrRejLabel_.setJustificationType(juce::Justification::centred);
    ransacCorrRejLabel_.setFont(smallLab);
    styleDetectorParamKnob(ransacCorrRejSlider_, 0.50, 0.95, 0.01, 0.75, 2);
    ransacCorrRejSlider_.setTooltip("RANSAC : corrélation minimale (reject).");

    addAndMakeVisible(varianceSusLabel_);
    addAndMakeVisible(varianceSusSlider_);
    addAndMakeVisible(varianceRejLabel_);
    addAndMakeVisible(varianceRejSlider_);
    addAndMakeVisible(flatSusLabel_);
    addAndMakeVisible(flatSusSlider_);
    addAndMakeVisible(flatRejLabel_);
    addAndMakeVisible(flatRejSlider_);
    addAndMakeVisible(corrSusLabel_);
    addAndMakeVisible(corrSusSlider_);
    addAndMakeVisible(corrRejLabel_);
    addAndMakeVisible(corrRejSlider_);
    addAndMakeVisible(lineSusLabel_);
    addAndMakeVisible(lineSusSlider_);
    addAndMakeVisible(lineRejLabel_);
    addAndMakeVisible(lineRejSlider_);
    addAndMakeVisible(lineFreqCombo_);
    addAndMakeVisible(kurtSusLabel_);
    addAndMakeVisible(kurtSusSlider_);
    addAndMakeVisible(kurtRejLabel_);
    addAndMakeVisible(kurtRejSlider_);
    addAndMakeVisible(ransacFracLabel_);
    addAndMakeVisible(ransacFracSlider_);
    addAndMakeVisible(ransacCorrSusLabel_);
    addAndMakeVisible(ransacCorrSusSlider_);
    addAndMakeVisible(ransacCorrRejLabel_);
    addAndMakeVisible(ransacCorrRejSlider_);

    wireDualSliderPair(varianceSusSlider_, varianceRejSlider_, true, 0);
    wireDualSliderPair(flatSusSlider_, flatRejSlider_, true, 1);
    wireDualSliderPair(corrSusSlider_, corrRejSlider_, false, 2);
    wireDualSliderPair(lineSusSlider_, lineRejSlider_, true, 3);
    wireDualSliderPair(kurtSusSlider_, kurtRejSlider_, true, 4);
    wireDualSliderPair(ransacCorrSusSlider_, ransacCorrRejSlider_, false, 5);

    lineFreqCombo_.onChange = [this]()
    {
        if (column_.getDetectorToggle(3))
            column_.owner_.runR1DetectorPasses();
    };

    ransacFracSlider_.onValueChange = [this]()
    {
        if (column_.getDetectorToggle(5))
            column_.owner_.runR1DetectorPasses();
    };

    for (auto* s : { &varianceSusSlider_,
                     &varianceRejSlider_,
                     &flatSusSlider_,
                     &flatRejSlider_,
                     &corrSusSlider_,
                     &corrRejSlider_,
                     &lineSusSlider_,
                     &lineRejSlider_,
                     &kurtSusSlider_,
                     &kurtRejSlider_,
                     &ransacFracSlider_,
                     &ransacCorrSusSlider_,
                     &ransacCorrRejSlider_ })
    {
        s->setVisible (false);
        s->addListener (this);
    }

    for (int i = 0; i < detectorKnobSlotCount; ++i)
    {
        detectorKnobBrowsers_[(size_t) i] = createDetectorWebKnobBrowser (i);
        detectorKnobBrowsers_[(size_t) i]->setOpaque (false);
        addAndMakeVisible (detectorKnobBrowsers_[(size_t) i].get());
    }

    const juce::File knobHtml = resolveSignalStudioWebAsset ("Assets/web/knobs/html3/knob.html");
    if (knobHtml.existsAsFile())
    {
        const juce::String url = juce::URL (knobHtml).toString (true);
        for (auto& browser : detectorKnobBrowsers_)
            if (browser != nullptr)
                browser->goToURL (url);
    }

    updateInteractivity();
}

R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::~DetectorParamsPanel()
{
    for (auto* s : { &varianceSusSlider_,
                     &varianceRejSlider_,
                     &flatSusSlider_,
                     &flatRejSlider_,
                     &corrSusSlider_,
                     &corrRejSlider_,
                     &lineSusSlider_,
                     &lineRejSlider_,
                     &kurtSusSlider_,
                     &kurtRejSlider_,
                     &ransacFracSlider_,
                     &ransacCorrSusSlider_,
                     &ransacCorrRejSlider_ })
        s->removeListener (this);

    for (auto& b : detectorKnobBrowsers_)
        b.reset();
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::notifyDetectorKnobWebPageLoaded (int knobSlotIndex)
{
    syncKnobWebFromSliderIndex (knobSlotIndex);
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::syncKnobWebFromSliderIndex (int knobSlotIndex)
{
    if (knobSlotIndex < 0 || knobSlotIndex >= detectorKnobSlotCount)
        return;

    auto& browser = detectorKnobBrowsers_[(size_t) knobSlotIndex];
    if (browser == nullptr)
        return;

    juce::Slider* const slider = sliderForKnobIndex (knobSlotIndex);
    if (slider == nullptr)
        return;

    const double v = slider->getValue();
    const juce::String js =
        "(function(){ if(window.__r1Knob&&window.__r1Knob.setValue) window.__r1Knob.setValue("
        + juce::String (v, 12) + "); })();";

    browser->evaluateJavascript (js, nullptr);
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::sliderValueChanged (juce::Slider* slider)
{
    const int ix = knobIndexForSlider (slider);
    if (ix >= 0)
        syncKnobWebFromSliderIndex (ix);
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::paint(juce::Graphics& g)
{
    static const char* const sectionTitles[6] = {
        "Variance |Z|",
        "Signal plat",
        "Correlation",
        "Ligne secteur",
        "Kurtosis",
        "RANSAC spatial",
    };
    const auto pv = column_.owner_.getVisualPreset();
    const bool cream = (pv == ContentComponent::VisualPreset::Cream);
    const bool white = (pv == ContentComponent::VisualPreset::White);
    const juce::Colour txt = white ? juce::Colour(0xff202020) : cream ? juce::Colour(0xff3d3833) : juce::Colour(0xffeaeaea);
    const float fillA = white ? 0.045f : cream ? 0.08f : 0.11f;
    const float lineA = white ? 0.12f : cream ? 0.16f : 0.22f;

    for (int i = 0; i < 6; ++i)
    {
        const auto br = sectionBounds_[(size_t)i];
        if (br.getHeight() < 4)
            continue;
        auto box = br.toFloat();
        g.setColour(txt.withAlpha(fillA));
        g.fillRoundedRectangle(box, 7.0f);
        g.setColour(txt.withAlpha(lineA));
        g.drawRoundedRectangle(box, 7.0f, 1.0f);

        auto titleArea = br.withHeight(kSecTitleArea).reduced(8, 3);
        g.setColour(txt.withAlpha(0.88f));
        g.setFont(juce::Font(juce::FontOptions(9.5f, juce::Font::bold)));
        g.drawText(juce::String::fromUTF8(sectionTitles[(size_t)i]),
                   titleArea,
                   juce::Justification::centredLeft);
    }
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::resized()
{
    sectionBounds_.fill({});

    auto r = getLocalBounds().reduced(4, 4);
    const int x = r.getX();
    int y = r.getY();
    const int w = r.getWidth();
    constexpr int colGap = 6;
    const int innerPad = 6;
    const int colW = juce::jmax(24, (w - colGap - innerPad * 2) / 2);

    auto layoutDualBlock = [&](int secIdx,
                               juce::Label& l1,
                               juce::Slider& s1,
                               int webKnob1,
                               juce::Label& l2,
                               juce::Slider& s2,
                               int webKnob2)
    {
        const int top = y;
        y += kSectionPad + kSecTitleArea;
        const int lx = x + innerPad;
        l1.setBounds(lx, y, colW, kMiniLabH);
        l2.setBounds(lx + colW + colGap, y, colW, kMiniLabH);
        y += kMiniLabH;
        if (webKnob1 >= 0 && webKnob1 < detectorKnobSlotCount && detectorKnobBrowsers_[(size_t) webKnob1] != nullptr)
            detectorKnobBrowsers_[(size_t) webKnob1]->setBounds(lx, y, colW, kDetectorWebKnobH);
        if (webKnob2 >= 0 && webKnob2 < detectorKnobSlotCount && detectorKnobBrowsers_[(size_t) webKnob2] != nullptr)
            detectorKnobBrowsers_[(size_t) webKnob2]->setBounds(lx + colW + colGap, y, colW, kDetectorWebKnobH);
        s1.setBounds(lx, y, colW, kDetectorWebKnobH);
        s2.setBounds(lx + colW + colGap, y, colW, kDetectorWebKnobH);
        y += kDetectorWebKnobH + kSectionPad;
        sectionBounds_[(size_t)secIdx] = { x, top, w, y - top };
        y += kSectionGap;
    };

    {
        const int secIdx = 0;
        const int top = y;
        y += kSectionPad + kSecTitleArea;
        const int lx = x + innerPad;
        const int labY = y - kVarianceSusLabelLift;
        varianceSusLabel_.setBounds (lx, labY, colW, kMiniLabH);
        varianceRejLabel_.setBounds (lx + colW + colGap, labY, colW, kMiniLabH);
        const int knobY = labY + kMiniLabH + kVarianceGapLabelToKnob;
        const int knobRowH = kDetectorWebKnobH;
        if (detectorKnobBrowsers_[0] != nullptr)
            detectorKnobBrowsers_[0]->setBounds (lx, knobY, colW, kDetectorWebKnobH);
        if (detectorKnobBrowsers_[1] != nullptr)
            detectorKnobBrowsers_[1]->setBounds (lx + colW + colGap, knobY, colW, kDetectorWebKnobH);
        varianceSusSlider_.setBounds (lx, knobY, colW, kDetectorWebKnobH);
        varianceRejSlider_.setBounds (lx + colW + colGap, knobY, colW, kDetectorWebKnobH);
        y = knobY + knobRowH + kSectionPad;
        sectionBounds_[(size_t) secIdx] = { x, top, w, y - top };
        y += kSectionGap;
    }
    layoutDualBlock(1, flatSusLabel_, flatSusSlider_, 2, flatRejLabel_, flatRejSlider_, 3);
    layoutDualBlock(2, corrSusLabel_, corrSusSlider_, 4, corrRejLabel_, corrRejSlider_, 5);

    {
        const int secIdx = 3;
        const int top = y;
        y += kSectionPad + kSecTitleArea;
        const int lx = x + innerPad;
        lineSusLabel_.setBounds(lx, y, colW, kMiniLabH);
        y += kMiniLabH;
        if (detectorKnobBrowsers_[6] != nullptr)
            detectorKnobBrowsers_[6]->setBounds(lx, y, colW, kDetectorWebKnobH);
        lineSusSlider_.setBounds(lx, y, colW, kDetectorWebKnobH);
        lineFreqCombo_.setBounds(lx + colW + colGap, y + (kDetectorWebKnobH - 22) / 2, colW, 22);
        y += kDetectorWebKnobH + 4;
        lineRejLabel_.setBounds(lx, y, w - innerPad * 2, kMiniLabH);
        y += kMiniLabH;
        if (detectorKnobBrowsers_[7] != nullptr)
            detectorKnobBrowsers_[7]->setBounds(lx, y, w - innerPad * 2, kDetectorWebKnobH);
        lineRejSlider_.setBounds(lx, y, w - innerPad * 2, kDetectorWebKnobH);
        y += kDetectorWebKnobH + kSectionPad;
        sectionBounds_[(size_t)secIdx] = { x, top, w, y - top };
        y += kSectionGap;
    }

    layoutDualBlock(4, kurtSusLabel_, kurtSusSlider_, 8, kurtRejLabel_, kurtRejSlider_, 9);

    {
        const int secIdx = 5;
        const int top = y;
        y += kSectionPad + kSecTitleArea;
        const int lx = x + innerPad;
        const int usableW = w - innerPad * 2;
        const int fracKnobW = juce::jmin(usableW, 118);
        ransacFracLabel_.setBounds(lx, y, usableW, kMiniLabH);
        y += kMiniLabH;
        const int fracX = lx + (usableW - fracKnobW) / 2;
        if (detectorKnobBrowsers_[10] != nullptr)
            detectorKnobBrowsers_[10]->setBounds(fracX, y, fracKnobW, kDetectorWebKnobH);
        ransacFracSlider_.setBounds(fracX, y, fracKnobW, kDetectorWebKnobH);
        y += kDetectorWebKnobH + 6;
        ransacCorrSusLabel_.setBounds(lx, y, colW, kMiniLabH);
        ransacCorrRejLabel_.setBounds(lx + colW + colGap, y, colW, kMiniLabH);
        y += kMiniLabH;
        if (detectorKnobBrowsers_[11] != nullptr)
            detectorKnobBrowsers_[11]->setBounds(lx, y, colW, kDetectorWebKnobH);
        if (detectorKnobBrowsers_[12] != nullptr)
            detectorKnobBrowsers_[12]->setBounds(lx + colW + colGap, y, colW, kDetectorWebKnobH);
        ransacCorrSusSlider_.setBounds(lx, y, colW, kDetectorWebKnobH);
        ransacCorrRejSlider_.setBounds(lx + colW + colGap, y, colW, kDetectorWebKnobH);
        y += kDetectorWebKnobH + kSectionPad;
        sectionBounds_[(size_t)secIdx] = { x, top, w, y - top };
    }

    repaint();
}

int R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getPreferredHeight() const
{
    constexpr int pad = 8;
    int h = pad;
    h += preferredHeightForVarianceBlock();
    h += preferredHeightForDualBlock(true);
    h += preferredHeightForDualBlock(true);
    h += preferredHeightForLineNoiseDual(true);
    h += preferredHeightForDualBlock(true);
    h += preferredHeightForRansacBlock(true);
    return h;
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::syncColours()
{
    const auto pv = column_.owner_.getVisualPreset();
    const bool cream = (pv == ContentComponent::VisualPreset::Cream);
    const bool white = (pv == ContentComponent::VisualPreset::White);
    const juce::Colour txt = white ? juce::Colour(0xff202020) : cream ? juce::Colour(0xff3d3833) : juce::Colour(0xffeaeaea);
    const juce::Colour tick = r1UiAccentColour(white, cream);
    const juce::Colour boxBg = white ? juce::Colours::white : cream ? juce::Colour(0xfffaf6f0) : juce::Colour(0xff1a1a1a);
    const juce::Colour boxOutline = txt.withAlpha(0.22f);

    for (auto* lab : {&varianceRejLabel_,
                      &flatSusLabel_,
                      &flatRejLabel_,
                      &corrSusLabel_,
                      &corrRejLabel_,
                      &lineSusLabel_,
                      &lineRejLabel_,
                      &kurtSusLabel_,
                      &kurtRejLabel_,
                      &ransacFracLabel_,
                      &ransacCorrSusLabel_,
                      &ransacCorrRejLabel_})
        lab->setColour(juce::Label::textColourId, txt);

    {
        const juce::Colour susCaption = white
            ? juce::Colour(0xff6a6a6a)
            : cream
                ? juce::Colour(0xff7a7368)
                : boxBg.overlaidWith(juce::Colours::white.withAlpha(0.20f));
        varianceSusLabel_.setColour(juce::Label::textColourId, susCaption);
    }

    for (auto* sld : {&varianceSusSlider_,
                      &varianceRejSlider_,
                      &flatSusSlider_,
                      &flatRejSlider_,
                      &corrSusSlider_,
                      &corrRejSlider_,
                      &lineSusSlider_,
                      &lineRejSlider_,
                      &kurtSusSlider_,
                      &kurtRejSlider_,
                      &ransacFracSlider_,
                      &ransacCorrSusSlider_,
                      &ransacCorrRejSlider_})
    {
        sld->setColour(juce::Slider::textBoxTextColourId, txt);
        sld->setColour(juce::Slider::textBoxOutlineColourId, boxOutline);
        sld->setColour(juce::Slider::textBoxBackgroundColourId, boxBg);
        sld->setColour(juce::Slider::thumbColourId, tick);
        sld->setColour(juce::Slider::trackColourId, txt.withAlpha(0.35f));
        sld->setColour(juce::Slider::backgroundColourId, juce::Colours::transparentBlack);
        sld->setColour(juce::Slider::rotarySliderFillColourId, tick.withAlpha(white ? 0.28f : cream ? 0.32f : 0.45f));
        sld->setColour(juce::Slider::rotarySliderOutlineColourId, txt.withAlpha(0.28f));
    }

    lineFreqCombo_.setColour(juce::ComboBox::backgroundColourId, boxBg);
    lineFreqCombo_.setColour(juce::ComboBox::outlineColourId, boxOutline);
    lineFreqCombo_.setColour(juce::ComboBox::textColourId, txt);
    lineFreqCombo_.setColour(juce::ComboBox::arrowColourId, txt);

    repaint();
    updateInteractivity();
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::updateInteractivity()
{
    // Toujours tout afficher : les bascules détecteurs ne masquent ni ne grisent plus les réglages.
    auto showFull = [](juce::Component& c)
    {
        c.setVisible(true);
        c.setAlpha(1.0f);
        c.setEnabled(true);
    };

    showFull(varianceSusLabel_);
    varianceSusSlider_.setVisible (false);
    showFull(varianceRejLabel_);
    varianceRejSlider_.setVisible (false);
    showFull(flatSusLabel_);
    flatSusSlider_.setVisible (false);
    showFull(flatRejLabel_);
    flatRejSlider_.setVisible (false);
    showFull(corrSusLabel_);
    corrSusSlider_.setVisible (false);
    showFull(corrRejLabel_);
    corrRejSlider_.setVisible (false);
    showFull(lineSusLabel_);
    lineSusSlider_.setVisible (false);
    showFull(lineRejLabel_);
    lineRejSlider_.setVisible (false);
    showFull(lineFreqCombo_);
    showFull(kurtSusLabel_);
    kurtSusSlider_.setVisible (false);
    showFull(kurtRejLabel_);
    kurtRejSlider_.setVisible (false);
    showFull(ransacFracLabel_);
    ransacFracSlider_.setVisible (false);
    showFull(ransacCorrSusLabel_);
    ransacCorrSusSlider_.setVisible (false);
    showFull(ransacCorrRejLabel_);
    ransacCorrRejSlider_.setVisible (false);

    for (auto& browser : detectorKnobBrowsers_)
        if (browser != nullptr)
            showFull (*browser);
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getVarianceZSuspectAbs() const noexcept
{
    return varianceSusSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getVarianceZRejectAbs() const noexcept
{
    return varianceRejSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getFlatDurSuspectSec() const noexcept
{
    return flatSusSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getFlatDurRejectSec() const noexcept
{
    return flatRejSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getCorrMeanRSuspectMin() const noexcept
{
    return corrSusSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getCorrMeanRRejectMin() const noexcept
{
    return corrRejSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getLineNoiseSnrSuspect() const noexcept
{
    return lineSusSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getLineNoiseSnrReject() const noexcept
{
    return lineRejSlider_.getValue();
}

bool R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getLineNoiseIs50Hz() const noexcept
{
    return lineFreqCombo_.getSelectedId() == 1;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getKurtosisZSuspect() const noexcept
{
    return kurtSusSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getKurtosisZReject() const noexcept
{
    return kurtRejSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getRansacSampleFraction() const noexcept
{
    return ransacFracSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getRansacCorrSuspectMin() const noexcept
{
    return ransacCorrSusSlider_.getValue();
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::DetectorParamsPanel::getRansacCorrRejectMin() const noexcept
{
    return ransacCorrRejSlider_.getValue();
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::sizeScrollContentToViewport()
{
    if (scrollContent_ == nullptr || scrollContent_->detectorParams_ == nullptr)
        return;

    int vw = columnViewport_.getMaximumVisibleWidth();
    if (vw <= 0)
        vw = juce::jmax(1, columnViewport_.getWidth() - 12);
    if (vw <= 0)
        vw = juce::jmax(1, getWidth() - 16);

    const int vh = scrollContent_->computeTotalHeight();
    scrollContent_->setSize(vw, vh);
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::scheduleScrollContentCorrection()
{
    juce::Component::SafePointer<RightElectrodeColumn> self(this);
    juce::MessageManager::callAsync([self]()
    {
        if (self != nullptr)
            self->sizeScrollContentToViewport();
    });
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::parentSizeChanged()
{
    juce::Component::parentSizeChanged();
    scheduleScrollContentCorrection();
}

//==============================================================================
R1RejectWindow::ContentComponent::RightElectrodeColumn::ScrollContent::ScrollContent(RightElectrodeColumn& column)
    : column_(column)
{
    setOpaque(false);

    suspectPolicyLabel_.setText("Suspects :", juce::dontSendNotification);
    suspectPolicyLabel_.setJustificationType(juce::Justification::centredLeft);
    suspectPolicyLabel_.setFont(juce::Font(juce::FontOptions(8.0f, juce::Font::plain)));

    suspectPolicyCombo_.addItem("Keep Suspects", 1);
    suspectPolicyCombo_.addItem("Interpolate Suspects", 2);
    suspectPolicyCombo_.addItem("Visual Inspection", 3);
    suspectPolicyCombo_.setSelectedId(1, juce::dontSendNotification);
    suspectPolicyCombo_.setTooltip(
        "Keep : laisse les canaux orange tels quels. "
        "Interpolate : remplace le signal des suspects par interpolation spatiale (voisins 3D), puis Good. "
        "Visual : garde les suspects pour que vous les passiez manuellement au clic (liste/topo).");
    suspectPolicyCombo_.setScrollWheelEnabled(false);
    suspectPolicyCombo_.onChange = [this]()
    {
        column_.owner_.runR1DetectorPasses();
    };

    addAndMakeVisible(suspectPolicyLabel_);
    addAndMakeVisible(suspectPolicyCombo_);

    setupR1DetectorToggles(detectorToggles_);
    for (auto& tb : detectorToggles_)
        addAndMakeVisible(tb);

    detectorParams_ = std::make_unique<DetectorParamsPanel>(column_);
    detectorParams_->setLookAndFeel(&column.detectorParamsLookAndFeel_);
    addAndMakeVisible(*detectorParams_);

    for (int i = 0; i < 6; ++i)
    {
        detectorToggles_[(size_t)i].onClick = [this]()
        {
            column_.onAnyDetectorToggleClicked();
        };
    }
}

int R1RejectWindow::ContentComponent::RightElectrodeColumn::ScrollContent::computeTotalHeight() const
{
    constexpr int kVMargin = 8;
    if (detectorParams_ == nullptr)
        return kVMargin + kPolicyRowH + kToggleStripH;
    return kVMargin + kPolicyRowH + kToggleStripH + detectorParams_->getPreferredHeight();
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::ScrollContent::resized()
{
    auto r = getLocalBounds().reduced(6, 4);
    if (r.getHeight() <= 0 || r.getWidth() <= 0)
        return;

    layoutSuspectPolicyRow(r.removeFromTop(kPolicyRowH));
    layoutDetectorToggles(r.removeFromTop(kToggleStripH));

    if (detectorParams_ != nullptr)
    {
        const int dh = detectorParams_->getPreferredHeight();
        detectorParams_->setBounds(r.getX(), r.getY(), r.getWidth(), dh);
    }
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::ScrollContent::layoutSuspectPolicyRow(juce::Rectangle<int> area)
{
    constexpr int labW = 60;
    auto lab = area.removeFromLeft(labW);
    suspectPolicyLabel_.setBounds(lab.reduced(0, 1));
    suspectPolicyCombo_.setBounds(area.reduced(1, 2));
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::ScrollContent::layoutDetectorToggles(juce::Rectangle<int> area)
{
    const int colW = juce::jmax(1, area.getWidth() / 2);
    const int rowH = juce::jmax(1, area.getHeight() / 3);

    for (int row = 0; row < 3; ++row)
    {
        const auto leftCell =
            juce::Rectangle<int>(area.getX(), area.getY() + row * rowH, colW, rowH).reduced(0, 0);
        const auto rightCell =
            juce::Rectangle<int>(area.getX() + colW, area.getY() + row * rowH, colW, rowH).reduced(0, 0);
        detectorToggles_[(size_t)row].setBounds(leftCell);
        detectorToggles_[(size_t)(row + 3)].setBounds(rightCell);
    }
}

R1RejectWindow::ContentComponent::RightElectrodeColumn::RightElectrodeColumn(ContentComponent& owner)
    : owner_(owner)
{
    setOpaque(true);

    scrollContent_ = std::make_unique<ScrollContent>(*this);
    addAndMakeVisible(columnViewport_);
    // Barre verticale très fine si besoin ; molette/trackpad toujours actifs.
    columnViewport_.setScrollBarsShown(true, false, true, false);
    columnViewport_.setScrollBarThickness(5);
    columnViewport_.setScrollOnDragMode(juce::Viewport::ScrollOnDragMode::nonHover);
    columnViewport_.setViewedComponent(scrollContent_.get(), false);

    syncDetectorToggleColours();
    if (scrollContent_->detectorParams_ != nullptr)
        scrollContent_->detectorParams_->updateInteractivity();
    sizeScrollContentToViewport();
}

R1RejectWindow::ContentComponent::RightElectrodeColumn::~RightElectrodeColumn() = default;

void R1RejectWindow::ContentComponent::RightElectrodeColumn::onAnyDetectorToggleClicked()
{
    if (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
    {
        scrollContent_->detectorParams_->updateInteractivity();
        sizeScrollContentToViewport();
        scheduleScrollContentCorrection();
    }
    owner_.runR1DetectorPasses();
}

bool R1RejectWindow::ContentComponent::RightElectrodeColumn::getDetectorToggle(int index) const noexcept
{
    if (index < 0 || index >= 6)
        return false;
    return scrollContent_ != nullptr ? scrollContent_->detectorToggles_[(size_t)index].getToggleState() : false;
}

R1SuspectPolicy R1RejectWindow::ContentComponent::RightElectrodeColumn::getSuspectPolicy() const noexcept
{
    switch (scrollContent_ != nullptr ? scrollContent_->suspectPolicyCombo_.getSelectedId() : 1)
    {
        case 2:
            return R1SuspectPolicy::InterpolateSuspects;
        case 3:
            return R1SuspectPolicy::VisualInspection;
        default:
            return R1SuspectPolicy::KeepSuspects;
    }
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getVarianceZSuspectAbs() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getVarianceZSuspectAbs()
               : 3.0;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getVarianceZRejectAbs() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getVarianceZRejectAbs()
               : 5.0;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getFlatDurSuspectSec() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getFlatDurSuspectSec()
               : 3.0;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getFlatDurRejectSec() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getFlatDurRejectSec()
               : 5.0;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getCorrMeanRSuspectMin() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getCorrMeanRSuspectMin()
               : 0.55;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getCorrMeanRRejectMin() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getCorrMeanRRejectMin()
               : 0.40;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getLineNoiseSnrSuspect() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getLineNoiseSnrSuspect()
               : 6.0;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getLineNoiseSnrReject() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getLineNoiseSnrReject()
               : 10.0;
}

bool R1RejectWindow::ContentComponent::RightElectrodeColumn::getLineNoiseIs50Hz() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getLineNoiseIs50Hz()
               : true;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getKurtosisZSuspect() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getKurtosisZSuspect()
               : 3.0;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getKurtosisZReject() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getKurtosisZReject()
               : 5.0;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getRansacSampleFraction() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getRansacSampleFraction()
               : 0.25;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getRansacCorrSuspectMin() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getRansacCorrSuspectMin()
               : 0.82;
}

double R1RejectWindow::ContentComponent::RightElectrodeColumn::getRansacCorrRejectMin() const noexcept
{
    return (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
               ? scrollContent_->detectorParams_->getRansacCorrRejectMin()
               : 0.75;
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::syncDetectorToggleColours()
{
    const auto pv = owner_.getVisualPreset();
    const bool cream = (pv == ContentComponent::VisualPreset::Cream);
    const bool white = (pv == ContentComponent::VisualPreset::White);
    const juce::Colour txt = white ? juce::Colour(0xff202020) : cream ? juce::Colour(0xff3d3833) : juce::Colour(0xffeaeaea);
    const juce::Colour tick = r1UiAccentColour(white, cream);
    const juce::Colour boxBg = white ? juce::Colours::white : cream ? juce::Colour(0xfffaf6f0) : juce::Colour(0xff1a1a1a);
    const juce::Colour boxOutline = txt.withAlpha(0.22f);

    if (scrollContent_ == nullptr)
        return;

    for (auto& tb : scrollContent_->detectorToggles_)
    {
        tb.setColour(juce::ToggleButton::textColourId, txt);
        tb.setColour(juce::ToggleButton::tickColourId, tick);
    }

    scrollContent_->suspectPolicyLabel_.setColour(juce::Label::textColourId, txt);
    scrollContent_->suspectPolicyCombo_.setColour(juce::ComboBox::backgroundColourId, boxBg);
    scrollContent_->suspectPolicyCombo_.setColour(juce::ComboBox::outlineColourId, boxOutline);
    scrollContent_->suspectPolicyCombo_.setColour(juce::ComboBox::textColourId, txt);
    scrollContent_->suspectPolicyCombo_.setColour(juce::ComboBox::arrowColourId, txt);

    if (scrollContent_->detectorParams_ != nullptr)
        scrollContent_->detectorParams_->syncColours();

    sizeScrollContentToViewport();
    scheduleScrollContentCorrection();
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::resized()
{
    auto area = getLocalBounds().reduced(4, 4);
    columnViewport_.setBounds(area);

    if (scrollContent_ != nullptr && scrollContent_->detectorParams_ != nullptr)
    {
        scrollContent_->detectorParams_->updateInteractivity();
        sizeScrollContentToViewport();
        scheduleScrollContentCorrection();
    }
}

void R1RejectWindow::ContentComponent::RightElectrodeColumn::paint(juce::Graphics& g)
{
    const auto pv = owner_.getVisualPreset();
    const bool cream = (pv == ContentComponent::VisualPreset::Cream);
    const bool white = (pv == ContentComponent::VisualPreset::White);
    const juce::Colour plotBg = white ? juce::Colours::white : cream ? juce::Colour(0xfff8f3eb) : juce::Colours::black;
    g.fillAll(plotBg);
    g.setColour(juce::Colours::white.withAlpha(white ? 0.12f : cream ? 0.14f : 0.08f));
    g.fillRect(0, 0, 1, getHeight());
}

//==============================================================================
struct R1RejectWindow::ContentComponent::CenterElectrodeColumn::ListBody : public juce::Component
{
    CenterElectrodeColumn& host_;

    explicit ListBody(CenterElectrodeColumn& h)
        : host_(h)
    {
        setOpaque(false);
    }

    void paint(juce::Graphics& g) override
    {
        auto* cc = host_.ownerPtr_;
        if (cc == nullptr)
            return;

        const auto pv = cc->getVisualPreset();
        const bool cream = (pv == ContentComponent::VisualPreset::Cream);
        const bool white = (pv == ContentComponent::VisualPreset::White);
        const juce::Colour plotBg = white ? juce::Colours::white
                                          : cream ? juce::Colour(0xfff8f3eb) : juce::Colours::black;
        const juce::Colour txtMuted = white ? juce::Colour(0xff404040) : cream ? juce::Colour(0xff5c534c)
                                                                               : juce::Colour(0xff909090);
        const juce::Colour txtMain = white ? juce::Colour(0xff101010) : cream ? juce::Colour(0xff2a2520)
                                                                              : juce::Colours::white;
        const juce::Colour waveCol = r1UiAccentColour(white, cream);
        juce::Colour bandEven, bandOdd;
        r1ListZebraBandColours(plotBg, white, cream, bandEven, bandOdd);
        const juce::Colour hoverBand =
            r1UiAccentColour(white, cream).withAlpha(white ? 0.15f : cream ? 0.135f : 0.27f);

        const auto& cache = host_.electrodeRowCache_;
        const int n = (int)cache.size();
        const int w = juce::jmax(1, getWidth());
        const int hoverRow = cc->getHoveredElectrodeListRow();

        juce::Font statFont(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 7.5f, juce::Font::plain));
        juce::Font nameFont(juce::FontOptions(juce::Font::getDefaultSansSerifFontName(), 8.0f, juce::Font::plain));

        const juce::Rectangle<int> clip = g.getClipBounds();
        const int rowFirst = juce::jmax(0, clip.getY() / kElectrodeRowHeight - 1);
        const int rowLast = juce::jmin(n - 1, (clip.getBottom() + kElectrodeRowHeight - 1) / kElectrodeRowHeight + 1);

        for (int row = rowFirst; row <= rowLast && row < n; ++row)
        {
            const auto rowRect = juce::Rectangle<int>(0, row * kElectrodeRowHeight, w, kElectrodeRowHeight);
            g.setColour((row % 2 == 0) ? bandEven : bandOdd);
            g.fillRect(rowRect);
            if (row == hoverRow)
            {
                g.setColour(hoverBand);
                g.fillRect(rowRect);
            }

            const auto& rowData = cache[(size_t)row];

            auto statsArea = rowRect.reduced(3, 2).removeFromLeft(kStatsColumnWidth);
            g.setFont(statFont);
            g.setColour(txtMuted);
            g.drawText("V " + formatVarianceUi(rowData.variance), statsArea.removeFromLeft(statsArea.getWidth() / 2),
                       juce::Justification::centredLeft, true);
            g.drawText("r " + formatCorrUi(rowData.corr), statsArea, juce::Justification::centredLeft, true);

            auto idArea = rowRect.reduced(3, 3).withTrimmedLeft(kStatsColumnWidth).removeFromLeft(kNameColumnWidth);
            const float dotR = 3.5f;
            const float cx = (float)idArea.getX() + dotR + 1.0f;
            const float cy = (float)idArea.getCentreY();
            const auto st = cc->getElectrodeQualityState(row);
            drawQualityDot(g, cx, cy, dotR, st, white || cream);
            g.setColour(txtMain);
            g.setFont(nameFont);
            auto textR = idArea.withTrimmedLeft((int)(dotR * 2.0f + 6.0f));
            g.drawText(rowData.label, textR, juce::Justification::centredLeft, true);

            auto waveArea = rowRect.reduced(4, 4).withTrimmedLeft(kStatsColumnWidth + kNameColumnWidth).toFloat();
            if (waveArea.getWidth() > 2.0f && rowData.waveformDs.size() > 1)
                strokeDownsampledWave(g, waveArea, rowData.waveformDs, waveCol.withAlpha(0.92f));
        }

        if (n == 0)
        {
            g.setColour(plotBg);
            g.fillRect(getLocalBounds());
            g.setColour(txtMuted);
            g.setFont(statFont);
            g.drawText("Aucun canal", getLocalBounds(), juce::Justification::centred, true);
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        auto* cc = host_.ownerPtr_;
        if (cc == nullptr)
            return;
        const int n = (int)host_.electrodeRowCache_.size();
        const int row = e.getPosition().y / kElectrodeRowHeight;
        const int r = (row >= 0 && row < n) ? row : -1;
        cc->setHoveredElectrodeListRow(r);
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        if (auto* cc = host_.ownerPtr_)
            cc->setHoveredElectrodeListRow(-1);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        auto* cc = host_.ownerPtr_;
        if (cc == nullptr)
            return;
        const int row = e.getPosition().y / kElectrodeRowHeight;
        auto* win = cc->findParentComponentOfClass<R1RejectWindow>();
        Recording* rec = win != nullptr ? win->getRecording() : nullptr;
        const int nc = (rec != nullptr) ? (int)rec->channels.size() : 0;
        if (row >= 0 && row < nc)
            cc->cycleElectrodeQualityState(row);
    }
};

R1RejectWindow::ContentComponent::CenterElectrodeColumn::CenterElectrodeColumn(ContentComponent& owner)
    : owner_(owner),
      ownerPtr_(&owner)
{
    setOpaque(true);
    viewport_.setScrollBarsShown(true, false);
    viewport_.setScrollBarThickness(8);
    listBody_ = std::make_unique<ListBody>(*this);
    viewport_.setViewedComponent(listBody_.get(), false);
    addAndMakeVisible(viewport_);
}

R1RejectWindow::ContentComponent::CenterElectrodeColumn::~CenterElectrodeColumn() = default;

void R1RejectWindow::ContentComponent::CenterElectrodeColumn::refreshElectrodeRowCache()
{
    electrodeRowCache_.clear();

    auto* win = owner_.findParentComponentOfClass<R1RejectWindow>();
    Recording* rec = win != nullptr ? win->getRecording() : nullptr;
    if (rec == nullptr || rec->channels.empty())
        return;

    size_t nT = std::numeric_limits<size_t>::max();
    for (const auto& ch : rec->channels)
        nT = juce::jmin(nT, ch.samples.size());
    if (nT == std::numeric_limits<size_t>::max())
        nT = 0;
    const size_t stride = statsTimeStride(nT);

    std::vector<SparseTimePoint> sparse;
    const bool canCorr = rec->channels.size() > 1;
    if (canCorr && nT >= 2)
        buildSparseTimeAggregates(*rec, stride, sparse);

    std::vector<float> corrA;
    std::vector<float> corrB;
    if (!sparse.empty())
    {
        corrA.reserve(sparse.size());
        corrB.reserve(sparse.size());
    }

    electrodeRowCache_.reserve(rec->channels.size());
    for (size_t row = 0; row < rec->channels.size(); ++row)
    {
        const auto& ch = rec->channels[row];
        CachedElectrodeRow cr;
        cr.label = ch.originalName.isNotEmpty() ? ch.originalName : ch.name;
        cr.variance = computeSampleVarianceStrided(ch.samples, stride);
        cr.corr = nanf();
        if (canCorr && sparse.size() > 1)
        {
            corrA.clear();
            corrB.clear();
            for (const auto& p : sparse)
            {
                const size_t t = p.t;
                if (t >= ch.samples.size())
                    continue;
                const float vi = ch.samples[t];
                double sumOther = p.sumAll;
                int cntOther = p.cntAll;
                if (std::isfinite(vi))
                {
                    sumOther -= (double)vi;
                    cntOther -= 1;
                }
                const float avgO = cntOther > 0 ? (float)(sumOther / (double)cntOther) : 0.0f;
                if (!std::isfinite(vi) || !std::isfinite(avgO))
                    continue;
                corrA.push_back(vi);
                corrB.push_back(avgO);
            }
            if ((int)corrA.size() >= 2)
                cr.corr = pearsonCorrelationAligned(corrA.data(), corrB.data(), (int)corrA.size());
        }
        downsampleWaveform(ch.samples, kWaveformDownsamplePoints, cr.waveformDs);
        electrodeRowCache_.push_back(std::move(cr));
    }
}

void R1RejectWindow::ContentComponent::CenterElectrodeColumn::syncListBodyBounds()
{
    auto* win = owner_.findParentComponentOfClass<R1RejectWindow>();
    Recording* rec = win != nullptr ? win->getRecording() : nullptr;
    const int n = (rec != nullptr) ? (int)rec->channels.size() : 0;
    const int vw = juce::jmax(1, viewport_.getWidth());
    listBody_->setSize(vw, juce::jmax(kElectrodeRowHeight, n * kElectrodeRowHeight));
}

void R1RejectWindow::ContentComponent::CenterElectrodeColumn::rebuildFromRecording()
{
    refreshElectrodeRowCache();
    syncListBodyBounds();
    owner_.setHoveredElectrodeListRow(-1);
    listBody_->repaint();
}

void R1RejectWindow::ContentComponent::CenterElectrodeColumn::repaintElectrodeList()
{
    if (listBody_ != nullptr)
        listBody_->repaint();
}

void R1RejectWindow::ContentComponent::CenterElectrodeColumn::resized()
{
    viewport_.setBounds(getLocalBounds());
    syncListBodyBounds();
    listBody_->repaint();
}

void R1RejectWindow::ContentComponent::CenterElectrodeColumn::paint(juce::Graphics& g)
{
    const auto pv = owner_.getVisualPreset();
    const bool cream = (pv == ContentComponent::VisualPreset::Cream);
    const bool white = (pv == ContentComponent::VisualPreset::White);
    const juce::Colour plotBg = white ? juce::Colours::white : cream ? juce::Colour(0xfff8f3eb) : juce::Colours::black;
    g.fillAll(plotBg);
    g.setColour(juce::Colours::white.withAlpha(white ? 0.12f : cream ? 0.14f : 0.08f));
    g.fillRect(0, 0, 1, getHeight());
}

//==============================================================================
R1RejectWindow::ContentComponent::ContentComponent(bool drawHeadSilhouette)
    : drawHeadSilhouette_(drawHeadSilhouette),
      topoPanel_(*this), legendPanel_(*this), leftBottomFiller_(*this)
{
    setOpaque(true);
    centerElectrodeColumn_ = std::make_unique<CenterElectrodeColumn>(*this);
    rightElectrodeColumn_ = std::make_unique<RightElectrodeColumn>(*this);
    addAndMakeVisible(menuBar_);
    addAndMakeVisible(topoPanel_);
    addAndMakeVisible(legendPanel_);
    addAndMakeVisible(leftBottomFiller_);
    addAndMakeVisible(*centerElectrodeColumn_);
    addAndMakeVisible(*rightElectrodeColumn_);
    leftBottomFiller_.setDrawLeftSeparator(false);
    applyPreset(preset_);
}

R1RejectWindow::ContentComponent::~ContentComponent() = default;

void R1RejectWindow::ContentComponent::normalizeElectrodePositionsToHeadDisk()
{
    if (electrodes_.empty())
        return;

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
}

void R1RejectWindow::ContentComponent::rebuildElectrodesFromRecording()
{
    electrodes_.clear();

    auto* w = findParentComponentOfClass<R1RejectWindow>();
    Recording* rec = w != nullptr ? w->getRecording() : nullptr;
    if (rec == nullptr || rec->channels.empty())
    {
        electrodeQualityStates_.clear();
        if (centerElectrodeColumn_ != nullptr)
            centerElectrodeColumn_->rebuildFromRecording();
        repaint();
        return;
    }

    {
        std::vector<R1ElectrodeQualityState> old = std::move(electrodeQualityStates_);
        electrodeQualityStates_.assign(rec->channels.size(), R1ElectrodeQualityState::Good);
        for (size_t i = 0; i < juce::jmin(old.size(), electrodeQualityStates_.size()); ++i)
            electrodeQualityStates_[i] = old[i];
    }

    std::vector<juce::String> names;
    std::vector<float> dummyAlpha;
    std::vector<char> recTopoFlag;
    std::vector<float> recTopoX;
    std::vector<float> recTopoY;
    names.reserve(rec->channels.size());
    dummyAlpha.reserve(rec->channels.size());
    recTopoFlag.reserve(rec->channels.size());
    recTopoX.reserve(rec->channels.size());
    recTopoY.reserve(rec->channels.size());

    for (const auto& ch : rec->channels)
    {
        names.push_back(ch.originalName.isNotEmpty() ? ch.originalName : ch.name);
        dummyAlpha.push_back(0.0f);
        const bool useRec = ch.hasPosition && std::isfinite(ch.positionX) && std::isfinite(ch.positionY);
        recTopoFlag.push_back(useRec ? 1 : 0);
        recTopoX.push_back(useRec ? ch.positionX : 0.0f);
        recTopoY.push_back(useRec ? ch.positionY : 0.0f);
    }

    const int n = (int)juce::jmin(names.size(), dummyAlpha.size());
    auto& reg = ElectrodeRegistry::getInstance();

    for (int i = 0; i < n; ++i)
    {
        if (r1UseRecordingTopoXY(&recTopoFlag, &recTopoX, &recTopoY, n, i))
        {
            Electrode2D e;
            e.name = reg.canonicalize(names[(size_t)i]);
            if (e.name.isEmpty())
                e.name = names[(size_t)i];
            e.x = recTopoX[(size_t)i];
            e.y = recTopoY[(size_t)i];
            e.channelIndex = i;
            electrodes_.push_back(std::move(e));
            continue;
        }

        ElectrodeRegistry::ElectrodeCoords c{};
        if (!reg.resolve(names[(size_t)i], c))
            continue;

        Electrode2D e;
        e.name = reg.canonicalize(names[(size_t)i]);
        if (e.name.isEmpty())
            e.name = names[(size_t)i];
        e.x = c.x2d;
        e.y = c.y2d;
        e.channelIndex = i;
        electrodes_.push_back(std::move(e));
    }

    normalizeElectrodePositionsToHeadDisk();
    topoPanel_.repaint();
    if (centerElectrodeColumn_ != nullptr)
        centerElectrodeColumn_->rebuildFromRecording();
    runR1DetectorPasses();
    repaint();
}

void R1RejectWindow::ContentComponent::resized()
{
    auto area = getLocalBounds();
    area.removeFromTop(customTitleBarHeight);
    menuBar_.setBounds(area.removeFromTop(menuBarHeight));

    const int bodyW = area.getWidth();
    const int wL = (int)std::lround((double)bodyW * 0.3);
    const int wC = (int)std::lround((double)bodyW * 0.4);

    auto leftCol = area.removeFromLeft(wL);
    auto centerCol = area.removeFromLeft(wC);

    constexpr int legendH = 54;
    const int topoH = juce::jmax(80, juce::jmin(leftCol.getWidth(), (int)std::lround((double)leftCol.getHeight() * 0.65)));
    topoPanel_.setBounds(leftCol.removeFromTop(topoH));
    legendPanel_.setBounds(leftCol.removeFromTop(legendH));
    leftBottomFiller_.setBounds(leftCol);
    centerElectrodeColumn_->setBounds(centerCol);
    rightElectrodeColumn_->setBounds(area);
}

void R1RejectWindow::ContentComponent::mouseDown(const juce::MouseEvent& e)
{
    if (auto* w = findParentComponentOfClass<R1RejectWindow>())
        w->mouseDown(e.getEventRelativeTo(w));
}

void R1RejectWindow::ContentComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (auto* w = findParentComponentOfClass<R1RejectWindow>())
        w->mouseDrag(e.getEventRelativeTo(w));
}

void R1RejectWindow::ContentComponent::mouseUp(const juce::MouseEvent& e)
{
    if (auto* w = findParentComponentOfClass<R1RejectWindow>())
        w->mouseUp(e.getEventRelativeTo(w));
}

void R1RejectWindow::ContentComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    const float cornerRadius = 14.0f;

    g.setColour(juce::Colour(0xff040404));
    g.fillRect(bounds);

    juce::Path windowPath;
    windowPath.addRoundedRectangle(bounds.toFloat(), cornerRadius);
    juce::DropShadow(juce::Colours::black, 36, { 0, 6 }).drawForPath(g, windowPath);

    g.setColour(juce::Colour(0xff0a0a0a));
    g.fillPath(windowPath);

    g.saveState();
    g.reduceClipRegion(windowPath);

    auto tb = juce::Rectangle<int>(0, 0, bounds.getWidth(), customTitleBarHeight);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff141414), 0, (float)tb.getY(),
                                          juce::Colour(0xff101010), 0, (float)tb.getBottom(), false));
    g.fillRect(tb);
    g.setColour(juce::Colour(0xff020202));
    g.fillRect(tb.getX(), tb.getBottom() - 1, tb.getWidth(), 1);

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

    const int titleZonePad = 20;
    const int titleZoneLeft = sepX + titleZonePad;
    const int titleZoneRight = tb.getCentreX();
    const int titleZoneW = juce::jmax(0, titleZoneRight - titleZoneLeft);

    const float wordGap = 12.0f;
    const juce::Font fontR1 = makeProTitleFont(23.0f);
    const juce::Font fontReject = makeProTitleFont(21.0f);
    const float r1W = fontR1.getStringWidthFloat("R1");
    const float rejectW = fontReject.getStringWidthFloat("Reject");
    const float rowW = r1W + wordGap + rejectW;
    float rowX0 = (float)titleZoneLeft + ((float)titleZoneW - rowW) * 0.5f;
    if (rowX0 < (float)titleZoneLeft)
        rowX0 = (float)titleZoneLeft;

    auto rowVert = juce::Rectangle<int>(
        (int)std::floor(rowX0),
        tb.getY(),
        juce::jmax(1, (int)std::ceil(rowW)),
        customTitleBarHeight);

    auto r1Rect = rowVert.removeFromLeft((int)std::ceil(r1W));
    rowVert.removeFromLeft((int)std::ceil(wordGap));
    auto rejectRect = rowVert;

    const juce::Colour r1Vivid(0xffff2525);
    g.setFont(fontR1);
    for (const auto off : { juce::Point<int>{ 1, 0 }, juce::Point<int>{ -1, 0 }, juce::Point<int>{ 0, 1 }, juce::Point<int>{ 0, -1 } })
    {
        g.setColour(r1Vivid.withAlpha(0.07f));
        g.drawText("R1", r1Rect.translated(off.x, off.y), juce::Justification::centred, false);
    }
    g.setColour(r1Vivid);
    g.drawText("R1", r1Rect, juce::Justification::centred, false);

    g.setFont(fontReject);
    g.setColour(juce::Colours::white);
    g.drawText("Reject", rejectRect, juce::Justification::centred, false);

    g.restoreState();
}

R1ElectrodeQualityState R1RejectWindow::ContentComponent::getElectrodeQualityState(int channelIndex) const noexcept
{
    if (channelIndex < 0 || channelIndex >= (int)electrodeQualityStates_.size())
        return R1ElectrodeQualityState::Good;
    return electrodeQualityStates_[(size_t)channelIndex];
}

void R1RejectWindow::ContentComponent::setElectrodeQualityState(int channelIndex, R1ElectrodeQualityState s)
{
    if (channelIndex < 0 || channelIndex >= (int)electrodeQualityStates_.size())
        return;
    electrodeQualityStates_[(size_t)channelIndex] = s;
    notifyElectrodeQualityChanged();
}

void R1RejectWindow::ContentComponent::cycleElectrodeQualityState(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= (int)electrodeQualityStates_.size())
        return;
    int v = (int)electrodeQualityStates_[(size_t)channelIndex];
    v = (v + 1) % 5;
    electrodeQualityStates_[(size_t)channelIndex] = (R1ElectrodeQualityState)v;
    notifyElectrodeQualityChanged();
}

void R1RejectWindow::ContentComponent::setHoveredElectrodeListRow(int rowIndexOrMinus1)
{
    if (hoveredElectrodeListRow_ == rowIndexOrMinus1)
        return;
    hoveredElectrodeListRow_ = rowIndexOrMinus1;
    topoPanel_.repaint();
    if (centerElectrodeColumn_ != nullptr)
        centerElectrodeColumn_->repaintElectrodeList();
}

void R1RejectWindow::ContentComponent::notifyElectrodeQualityChanged()
{
    topoPanel_.repaint();
    if (centerElectrodeColumn_ != nullptr)
        centerElectrodeColumn_->repaintElectrodeList();
}

void R1RejectWindow::ContentComponent::runR1DetectorPasses()
{
    if (rightElectrodeColumn_ == nullptr)
        return;

    bool anyToggle = false;
    for (int k = 0; k < 6; ++k)
    {
        if (rightElectrodeColumn_->getDetectorToggle(k))
        {
            anyToggle = true;
            break;
        }
    }
    if (!anyToggle)
        return;

    auto* win = findParentComponentOfClass<R1RejectWindow>();
    Recording* rec = win != nullptr ? win->getRecording() : nullptr;
    if (rec == nullptr || rec->channels.empty())
        return;
    if (electrodeQualityStates_.size() != rec->channels.size())
        return;

    const bool detVar = rightElectrodeColumn_->getDetectorToggle(0);
    const bool detFlat = rightElectrodeColumn_->getDetectorToggle(1);
    const bool detCorr = rightElectrodeColumn_->getDetectorToggle(2);
    const bool detLine = rightElectrodeColumn_->getDetectorToggle(3);
    const bool detKurt = rightElectrodeColumn_->getDetectorToggle(4);
    const bool detRansac = rightElectrodeColumn_->getDetectorToggle(5);

    const size_t nc = rec->channels.size();

    enum class DetTier : uint8_t
    {
        Good = 0,
        Suspect = 1,
        Bad = 2
    };
    std::vector<DetTier> tier(nc, DetTier::Good);
    auto bumpTier = [&](size_t idx, DetTier d)
    {
        if ((uint8_t)d > (uint8_t)tier[idx])
            tier[idx] = d;
    };

    double sampleRate = rec->sampleRate > 1.0e-9 ? rec->sampleRate : 250.0;
    if (!std::isfinite(sampleRate))
        sampleRate = 250.0;

    size_t nT = std::numeric_limits<size_t>::max();
    for (const auto& ch : rec->channels)
        nT = std::min(nT, ch.samples.size());
    if (nT == std::numeric_limits<size_t>::max())
        nT = 0;
    const size_t stride = statsTimeStride(nT > 0 ? nT : 1);

    // --- VARIANCE : double seuil sur |Z| (robuste médiane / MAD) ---
    if (detVar && nT >= 2)
    {
        const double zSus = rightElectrodeColumn_->getVarianceZSuspectAbs();
        const double zRej = rightElectrodeColumn_->getVarianceZRejectAbs();
        std::vector<double> variances;
        variances.reserve(nc);
        for (const auto& ch : rec->channels)
            variances.push_back(r1TemporalSampleVariance(ch.samples));

        const double med = r1Median(variances);
        const double mad = r1MedianAbsoluteDeviation(variances, med);
        constexpr double madFloor = 1.0e-24;
        const double madUse = juce::jmax(mad, madFloor);

        for (size_t i = 0; i < nc; ++i)
        {
            const double z = (variances[i] - med) / madUse;
            const double az = std::fabs(z);
            if (az > zRej)
                bumpTier(i, DetTier::Bad);
            else if (az > zSus)
                bumpTier(i, DetTier::Suspect);
        }
    }

    // --- FLAT : durée plate max ; suspect / reject en secondes ---
    if (detFlat && nT >= 2)
    {
        const double flatSus = rightElectrodeColumn_->getFlatDurSuspectSec();
        const double flatRej = rightElectrodeColumn_->getFlatDurRejectSec();
        constexpr float kFlatDiffUv = 0.01f;
        for (size_t i = 0; i < nc; ++i)
        {
            const double dur = r1MaxFlatSegmentDurationSec(rec->channels[i].samples, sampleRate, kFlatDiffUv);
            if (dur > flatRej)
                bumpTier(i, DetTier::Bad);
            else if (dur > flatSus)
                bumpTier(i, DetTier::Suspect);
        }
    }

    // --- CORRELATION : r moyen avec 4 voisins 3D ; min r suspect > min r reject ---
    if (detCorr && nc >= 2 && nT >= 2)
    {
        const double rSusMin = rightElectrodeColumn_->getCorrMeanRSuspectMin();
        const double rRejMin = rightElectrodeColumn_->getCorrMeanRRejectMin();
        std::vector<char> posValid(nc, 0);
        std::vector<float> px(nc), py(nc), pz(nc);
        for (size_t i = 0; i < nc; ++i)
        {
            const auto& ch = rec->channels[i];
            const juce::String nm = ch.originalName.isNotEmpty() ? ch.originalName : ch.name;
            float ox, oy, oz;
            if (r1GetChannelUnit3D(ch, nm, ox, oy, oz))
            {
                posValid[i] = 1;
                px[i] = ox;
                py[i] = oy;
                pz[i] = oz;
            }
        }

        std::vector<std::vector<int>> neighbors;
        r1NearestNeighborsEach(nc, posValid, px, py, pz, 4, neighbors);

        for (size_t i = 0; i < nc; ++i)
        {
            if (!posValid[i] || neighbors[i].empty())
                continue;

            double sumR = 0.0;
            int cntR = 0;
            for (int j : neighbors[i])
            {
                if (j < 0 || (size_t)j >= nc)
                    continue;
                const float r = pearsonCorrelationStrided(rec->channels[i].samples, rec->channels[(size_t)j].samples,
                                                            stride);
                if (std::isfinite(r))
                {
                    sumR += (double)r;
                    ++cntR;
                }
            }

            if (cntR == 0)
            {
                bumpTier(i, DetTier::Bad);
                continue;
            }

            const double meanR = sumR / (double)cntR;
            if (!std::isfinite(meanR) || meanR < rRejMin)
                bumpTier(i, DetTier::Bad);
            else if (meanR < rSusMin)
                bumpTier(i, DetTier::Suspect);
        }
    }

    // --- LINE NOISE : SNR ligne / fond ; deux seuils max ---
    if (detLine && nT >= 32)
    {
        const double lineHz = rightElectrodeColumn_->getLineNoiseIs50Hz() ? 50.0 : 60.0;
        const double snrSus = rightElectrodeColumn_->getLineNoiseSnrSuspect();
        const double snrRej = rightElectrodeColumn_->getLineNoiseSnrReject();
        for (size_t i = 0; i < nc; ++i)
        {
            const double ratio = r1LineNoiseSnrRatio(rec->channels[i].samples, sampleRate, lineHz);
            if (!std::isfinite(ratio))
                continue;
            if (ratio > snrRej)
                bumpTier(i, DetTier::Bad);
            else if (ratio > snrSus)
                bumpTier(i, DetTier::Suspect);
        }
    }

    // --- KURTOSIS : Z-score robuste sur excess kurtosis ---
    if (detKurt && nT >= 8)
    {
        const double zSusK = rightElectrodeColumn_->getKurtosisZSuspect();
        const double zRejK = rightElectrodeColumn_->getKurtosisZReject();
        std::vector<double> kurts;
        kurts.reserve(nc);
        for (const auto& ch : rec->channels)
            kurts.push_back(r1ExcessKurtosisScalar(ch.samples));

        const double medK = r1Median(kurts);
        const double madK = r1MedianAbsoluteDeviation(kurts, medK);
        constexpr double madFloorK = 1.0e-24;
        const double madUseK = juce::jmax(madK, madFloorK);

        for (size_t i = 0; i < nc; ++i)
        {
            const double z = (kurts[i] - medK) / madUseK;
            if (z > zRejK)
                bumpTier(i, DetTier::Bad);
            else if (z > zSusK)
                bumpTier(i, DetTier::Suspect);
        }
    }

    // --- RANSAC : médiane des corrélations IDW vs signal ---
    if (detRansac && nc >= 4 && nT >= (size_t)(stride * 4))
    {
        const double frac = rightElectrodeColumn_->getRansacSampleFraction();
        const double corrSusMin = rightElectrodeColumn_->getRansacCorrSuspectMin();
        const double corrRejMin = rightElectrodeColumn_->getRansacCorrRejectMin();

        std::vector<char> posValid(nc, 0);
        std::vector<float> px(nc), py(nc), pz(nc);
        for (size_t i = 0; i < nc; ++i)
        {
            const auto& ch = rec->channels[i];
            const juce::String nm = ch.originalName.isNotEmpty() ? ch.originalName : ch.name;
            float ox, oy, oz;
            if (r1GetChannelUnit3D(ch, nm, ox, oy, oz))
            {
                posValid[i] = 1;
                px[i] = ox;
                py[i] = oy;
                pz[i] = oz;
            }
        }

        juce::Random rng;
        rng.setSeedRandomly();

        for (size_t i = 0; i < nc; ++i)
        {
            const float rMed =
                r1MedianCorrelationIdwRansac(*rec, i, posValid, px, py, pz, frac, 50, stride, rng);
            if (!std::isfinite((double)rMed) || rMed < (float)corrRejMin)
                bumpTier(i, DetTier::Bad);
            else if (rMed < (float)corrSusMin)
                bumpTier(i, DetTier::Suspect);
        }
    }

    const R1SuspectPolicy suspectPol = rightElectrodeColumn_->getSuspectPolicy();

    for (size_t i = 0; i < nc; ++i)
    {
        const auto cur = electrodeQualityStates_[i];
        if (cur == R1ElectrodeQualityState::Forced || cur == R1ElectrodeQualityState::Corrupted)
            continue;

        if (tier[i] == DetTier::Bad)
            electrodeQualityStates_[i] = R1ElectrodeQualityState::Bad;
        else if (tier[i] == DetTier::Suspect)
            electrodeQualityStates_[i] = R1ElectrodeQualityState::Suspect;
        else
            electrodeQualityStates_[i] = R1ElectrodeQualityState::Good;
    }

    if (suspectPol == R1SuspectPolicy::InterpolateSuspects)
    {
        std::vector<char> posInterp(nc, 0);
        std::vector<float> ix(nc), iy(nc), iz(nc);
        for (size_t i = 0; i < nc; ++i)
        {
            const auto& ch = rec->channels[i];
            const juce::String nm = ch.originalName.isNotEmpty() ? ch.originalName : ch.name;
            float ox, oy, oz;
            if (r1GetChannelUnit3D(ch, nm, ox, oy, oz))
            {
                posInterp[i] = 1;
                ix[i] = ox;
                iy[i] = oy;
                iz[i] = oz;
            }
        }

        bool anyInterp = false;
        for (size_t i = 0; i < nc; ++i)
        {
            const auto cur = electrodeQualityStates_[i];
            if (cur != R1ElectrodeQualityState::Suspect)
                continue;
            r1IdwInterpolateChannelInPlace(*rec, (size_t)i, posInterp, ix, iy, iz);
            electrodeQualityStates_[i] = R1ElectrodeQualityState::Good;
            anyInterp = true;
        }

        if (anyInterp && centerElectrodeColumn_ != nullptr)
            centerElectrodeColumn_->rebuildFromRecording();
    }

    notifyElectrodeQualityChanged();
}

void R1RejectWindow::ContentComponent::applyPreset(VisualPreset p)
{
    preset_ = p;
    topoPanel_.repaint();
    legendPanel_.repaint();
    leftBottomFiller_.repaint();
    centerElectrodeColumn_->repaint();
    if (rightElectrodeColumn_ != nullptr)
    {
        rightElectrodeColumn_->syncDetectorToggleColours();
        rightElectrodeColumn_->repaint();
    }
    repaint();
}

juce::StringArray R1RejectWindow::ContentComponent::getMenuBarNames()
{
    return { "View" };
}

juce::PopupMenu R1RejectWindow::ContentComponent::getMenuForIndex(int menuIndex, const juce::String&)
{
    juce::PopupMenu m;
    if (menuIndex == 0)
    {
        juce::PopupMenu bg;
        bg.addItem(R1MenuIds::kViewDark, "Dark", true, preset_ == VisualPreset::Dark);
        bg.addItem(R1MenuIds::kViewCream, "Cream", true, preset_ == VisualPreset::Cream);
        bg.addItem(R1MenuIds::kViewWhite, "White", true, preset_ == VisualPreset::White);
        m.addSubMenu("Background", bg);
    }
    return m;
}

void R1RejectWindow::ContentComponent::menuItemSelected(int menuItemID, int)
{
    if (menuItemID == R1MenuIds::kViewDark)
        applyPreset(VisualPreset::Dark);
    else if (menuItemID == R1MenuIds::kViewCream)
        applyPreset(VisualPreset::Cream);
    else if (menuItemID == R1MenuIds::kViewWhite)
        applyPreset(VisualPreset::White);
}
