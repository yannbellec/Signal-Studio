extern const float kThresholdDbMax;
#include "BandB1Window.h"
#include "Recording.h"
#include "ModernLookAndFeel.h"
#include "SignalProcessor.h"
#include <cmath>
#include <algorithm>

//==============================================================================
// Knob LOW SLOPE : ordre coupure basse (high-pass), label "LOW" / "SLOPE", diamètre 32 px, plage 1–8
//==============================================================================
class BandB1Window::OrderLKnob : public juce::Component,
                                 public juce::SettableTooltipClient,
                                 private juce::Timer
{
public:
    static constexpr int knobDiameter = 32;
    static constexpr int minValue = 1;
    static constexpr int maxValue = 8;
    static constexpr float arcStartDeg = -140.0f;
    static constexpr float arcEndDeg = 140.0f;
    static constexpr float arcSpanDeg = arcEndDeg - arcStartDeg; // 280
    static constexpr float dragPixelsPerFullRange = 100.0f;

    OrderLKnob()
        : value_(2),
          bandColour_(0xff00e87a),
          dragStartValue_(2),
          dragStartY_(0),
          isDragging_(false),
          hasDragged_(false),
          mouseDownTimeMs_(0.0),
          flashActive_(false),
          flashEndTimeMs_(0.0)
    {
        setSize(32, 54);
        setTooltip("Low slope (rolloff coupure basse 1–8)");
    }

    int getValue() const { return value_; }
    void setValue(int v)
    {
        int nv = juce::jlimit(minValue, maxValue, v);
        if (nv != value_) { value_ = nv; repaint(); }
    }
    void setBandColour(juce::Colour c) { if (bandColour_ != c) { bandColour_ = c; repaint(); } }
    void onValueChange(std::function<void(int)> f) { onValueChange_ = std::move(f); }
    void onLongPress(std::function<void()> f) { onLongPress_ = std::move(f); }

    void triggerSyncFlash()
    {
        flashActive_ = true;
        flashEndTimeMs_ = juce::Time::getMillisecondCounterHiRes() + 200.0;
        startTimerHz(60);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const float w = (float)getWidth();
        const float cx = w * 0.5f;
        const float r = (float)knobDiameter * 0.5f;
        const float top = 0.0f;

        // Corps : gradient radial #2c2c2c → #0c0c0c
        juce::ColourGradient bodyGrad(
            juce::Colour(0xff2c2c2c), cx, top + r,
            juce::Colour(0xff0c0c0c), cx, top + r,
            true);
        bodyGrad.addColour(0.5f, juce::Colour(0xff1a1a1a));
        g.setGradientFill(bodyGrad);
        g.fillEllipse(cx - r, top, (float)knobDiameter, (float)knobDiameter);

        // Arc fond : -140° à +140°, stroke #1a1a1a, strokeWidth 2, round
        juce::Path trackPath;
        trackPath.addArc(cx - r, top, (float)knobDiameter, (float)knobDiameter,
                         juce::degreesToRadians(arcStartDeg), juce::degreesToRadians(arcEndDeg));
        g.setColour(juce::Colour(0xff1a1a1a));
        g.strokePath(trackPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Arc valeur : de arcStartDeg jusqu'à l'angle de la valeur, couleur bande, 2 px
        float valueNorm = (float)(value_ - minValue) / (float)(maxValue - minValue);
        float valueEndDeg = arcStartDeg + valueNorm * arcSpanDeg;
        juce::Path valuePath;
        valuePath.addArc(cx - r, top, (float)knobDiameter, (float)knobDiameter,
                         juce::degreesToRadians(arcStartDeg), juce::degreesToRadians(valueEndDeg));
        g.setColour(bandColour_);
        g.strokePath(valuePath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Point central : rayon 2 px, couleur bande
        g.setColour(bandColour_);
        g.fillEllipse(cx - 2.0f, top + r - 2.0f, 4.0f, 4.0f);

        // Valeur : 8px Courier New bold couleur + "×"
        const float valueY = top + (float)knobDiameter + 4.0f;
        juce::Font valueFont("Courier New", 8.0f, juce::Font::bold);
        g.setFont(valueFont);
        g.setColour(bandColour_);
        g.drawText(juce::String(value_) + juce::String::fromUTF8("\xc3\x97"), 0, (int)valueY, (int)w, 10, juce::Justification::centred, true);

        // Label spec additive : "LOW SLOPE" (deux lignes "LOW" / "SLOPE"), 6px Courier New #333333
        const float labelY = valueY + 10.0f;
        g.setColour(juce::Colour(0xff333333));
        juce::Font labelFont("Courier New", 6.0f, juce::Font::plain);
        g.setFont(labelFont);
        g.drawText("LOW", 0, (int)labelY, (int)w, 6, juce::Justification::centred, true);
        g.drawText("SLOPE", 0, (int)labelY + 6, (int)w, 6, juce::Justification::centred, true);

        if (flashActive_)
        {
            g.setColour(bandColour_.withAlpha(0.9f));
            const float borderInset = -2.0f;
            g.drawEllipse(cx - r + borderInset,
                          top + borderInset,
                          (float)knobDiameter - 2.0f * borderInset,
                          (float)knobDiameter - 2.0f * borderInset,
                          2.0f);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        dragStartValue_ = value_;
        dragStartY_ = e.getPosition().getY();
        isDragging_ = true;
        hasDragged_ = false;
        mouseDownTimeMs_ = juce::Time::getMillisecondCounterHiRes();
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!isDragging_) return;
        float deltaY = (float)(dragStartY_ - e.getPosition().getY());
        float f = (float)dragStartValue_ + (deltaY / dragPixelsPerFullRange) * (float)(maxValue - minValue);
        int nv = juce::jlimit(minValue, maxValue, (int)std::round(f));
        if (nv != value_)
        {
            value_ = nv;
            hasDragged_ = true;
            repaint();
            if (onValueChange_) onValueChange_(value_);
        }
    }
    void mouseUp(const juce::MouseEvent&) override
    {
        isDragging_ = false;
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double dt = now - mouseDownTimeMs_;
        if (!hasDragged_ && dt >= 500.0 && onLongPress_)
            onLongPress_();
    }

    void timerCallback() override
    {
        if (!flashActive_)
        {
            stopTimer();
            return;
        }
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (now >= flashEndTimeMs_)
        {
            flashActive_ = false;
            stopTimer();
        }
        repaint();
    }

private:
    int value_;
    juce::Colour bandColour_;
    int dragStartValue_;
    int dragStartY_;
    bool isDragging_;
    std::function<void(int)> onValueChange_;
    std::function<void()> onLongPress_;
    bool hasDragged_;
    double mouseDownTimeMs_;
    bool flashActive_;
    double flashEndTimeMs_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrderLKnob)
};

//==============================================================================
// Knob HIGH SLOPE : ordre coupure haute (low-pass), label "HIGH" / "SLOPE", diamètre 32 px, plage 1–8
//==============================================================================
class BandB1Window::OrderHKnob : public juce::Component,
                                 public juce::SettableTooltipClient,
                                 private juce::Timer
{
public:
    static constexpr int knobDiameter = 32;
    static constexpr int minValue = 1;
    static constexpr int maxValue = 8;
    static constexpr float arcStartDeg = -140.0f;
    static constexpr float arcEndDeg = 140.0f;
    static constexpr float arcSpanDeg = arcEndDeg - arcStartDeg;
    static constexpr float dragPixelsPerFullRange = 100.0f;

    OrderHKnob()
        : value_(2),
          bandColour_(0xff00e87a),
          dragStartValue_(2),
          dragStartY_(0),
          isDragging_(false),
          hasDragged_(false),
          mouseDownTimeMs_(0.0),
          flashActive_(false),
          flashEndTimeMs_(0.0)
    {
        setSize(32, 54);
        setTooltip("High slope (rolloff coupure haute 1–8)");
    }

    int getValue() const { return value_; }
    void setValue(int v)
    {
        int nv = juce::jlimit(minValue, maxValue, v);
        if (nv != value_) { value_ = nv; repaint(); }
    }
    void setBandColour(juce::Colour c) { if (bandColour_ != c) { bandColour_ = c; repaint(); } }
    void onValueChange(std::function<void(int)> f) { onValueChange_ = std::move(f); }
    void onLongPress(std::function<void()> f) { onLongPress_ = std::move(f); }

    void triggerSyncFlash()
    {
        flashActive_ = true;
        flashEndTimeMs_ = juce::Time::getMillisecondCounterHiRes() + 200.0;
        startTimerHz(60);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const float w = (float)getWidth();
        const float cx = w * 0.5f;
        const float r = (float)knobDiameter * 0.5f;
        const float top = 0.0f;

        juce::ColourGradient bodyGrad(
            juce::Colour(0xff2c2c2c), cx, top + r,
            juce::Colour(0xff0c0c0c), cx, top + r,
            true);
        bodyGrad.addColour(0.5f, juce::Colour(0xff1a1a1a));
        g.setGradientFill(bodyGrad);
        g.fillEllipse(cx - r, top, (float)knobDiameter, (float)knobDiameter);

        juce::Path trackPath;
        trackPath.addArc(cx - r, top, (float)knobDiameter, (float)knobDiameter,
                         juce::degreesToRadians(arcStartDeg), juce::degreesToRadians(arcEndDeg));
        g.setColour(juce::Colour(0xff1a1a1a));
        g.strokePath(trackPath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        float valueNorm = (float)(value_ - minValue) / (float)(maxValue - minValue);
        float valueEndDeg = arcStartDeg + valueNorm * arcSpanDeg;
        juce::Path valuePath;
        valuePath.addArc(cx - r, top, (float)knobDiameter, (float)knobDiameter,
                         juce::degreesToRadians(arcStartDeg), juce::degreesToRadians(valueEndDeg));
        g.setColour(bandColour_);
        g.strokePath(valuePath, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(bandColour_);
        g.fillEllipse(cx - 2.0f, top + r - 2.0f, 4.0f, 4.0f);

        const float valueY = top + (float)knobDiameter + 4.0f;
        juce::Font valueFont("Courier New", 8.0f, juce::Font::bold);
        g.setFont(valueFont);
        g.setColour(bandColour_);
        g.drawText(juce::String(value_) + juce::String::fromUTF8("\xc3\x97"), 0, (int)valueY, (int)w, 10, juce::Justification::centred, true);

        // Label spec additive : "HIGH SLOPE" (deux lignes "HIGH" / "SLOPE"), 6px Courier New #333333
        const float labelY = valueY + 10.0f;
        g.setColour(juce::Colour(0xff333333));
        juce::Font labelFont("Courier New", 6.0f, juce::Font::plain);
        g.setFont(labelFont);
        g.drawText("HIGH", 0, (int)labelY, (int)w, 6, juce::Justification::centred, true);
        g.drawText("SLOPE", 0, (int)labelY + 6, (int)w, 6, juce::Justification::centred, true);

        if (flashActive_)
        {
            g.setColour(bandColour_.withAlpha(0.9f));
            const float borderInset = -2.0f;
            g.drawEllipse(cx - r + borderInset,
                          top + borderInset,
                          (float)knobDiameter - 2.0f * borderInset,
                          (float)knobDiameter - 2.0f * borderInset,
                          2.0f);
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        dragStartValue_ = value_;
        dragStartY_ = e.getPosition().getY();
        isDragging_ = true;
        hasDragged_ = false;
        mouseDownTimeMs_ = juce::Time::getMillisecondCounterHiRes();
    }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!isDragging_) return;
        float deltaY = (float)(dragStartY_ - e.getPosition().getY());
        float f = (float)dragStartValue_ + (deltaY / dragPixelsPerFullRange) * (float)(maxValue - minValue);
        int nv = juce::jlimit(minValue, maxValue, (int)std::round(f));
        if (nv != value_)
        {
            value_ = nv;
            hasDragged_ = true;
            repaint();
            if (onValueChange_) onValueChange_(value_);
        }
    }
    void mouseUp(const juce::MouseEvent&) override
    {
        isDragging_ = false;
        const double now = juce::Time::getMillisecondCounterHiRes();
        const double dt = now - mouseDownTimeMs_;
        if (!hasDragged_ && dt >= 500.0 && onLongPress_)
            onLongPress_();
    }

    void timerCallback() override
    {
        if (!flashActive_)
        {
            stopTimer();
            return;
        }
        const double now = juce::Time::getMillisecondCounterHiRes();
        if (now >= flashEndTimeMs_)
        {
            flashActive_ = false;
            stopTimer();
        }
        repaint();
    }

private:
    int value_;
    juce::Colour bandColour_;
    int dragStartValue_;
    int dragStartY_;
    bool isDragging_;
    std::function<void(int)> onValueChange_;
    std::function<void()> onLongPress_;
    bool hasDragged_;
    double mouseDownTimeMs_;
    bool flashActive_;
    double flashEndTimeMs_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OrderHKnob)
};

//==============================================================================
// Bouton IAF : déclenche la détection du pic alpha individuel (IAF)
//==============================================================================
class BandB1Window::IafButton : public juce::Component,
                                public juce::SettableTooltipClient
{
public:
    enum class State { Idle, Computing, Success, Failure };

    IafButton()
    {
        setSize(34, 16);
        setTooltip("Détecter le pic alpha individuel (IAF)");
    }

    void setBandColour(juce::Colour c) { bandColour_ = c; repaint(); }

    void setState(State s)
    {
        state_ = s;
        if (state_ == State::Failure)
            setTooltip("Pic alpha non détectable sur ce canal/segment");
        else
            setTooltip("Détecter le pic alpha individuel (IAF)");
        repaint();
    }

    State getState() const { return state_; }

    void onClick(std::function<void()> cb) { onClick_ = std::move(cb); }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();

        juce::Colour bg, border, textCol;
        juce::String text;

        if (state_ == State::Idle || state_ == State::Computing)
        {
            bg = juce::Colours::transparentBlack;
            border = juce::Colour(0xff1a1a1a);
            textCol = hovered_ ? juce::Colour(0xff555555) : juce::Colour(0xff2e2e2e);
            text = (state_ == State::Computing ? "IAF …" : "IAF");
        }
        else if (state_ == State::Success)
        {
            bg = bandColour_.withAlpha(0.18f);
            border = bandColour_.withAlpha(0.40f);
            textCol = bandColour_;
            text = "IAF \xe2\x9c\x93"; // IAF ✓
        }
        else // Failure
        {
            bg = juce::Colour(0xff1a1a1a);
            border = juce::Colour(0xff333333);
            textCol = juce::Colour(0xff555555);
            text = "IAF \xe2\x80\x94"; // IAF —
        }

        g.setColour(bg);
        g.fillRoundedRectangle(r, 2.0f);
        g.setColour(border);
        g.drawRoundedRectangle(r.reduced(0.5f), 2.0f, 1.0f);

        g.setColour(textCol);
        g.setFont(juce::Font("Courier New", 7.0f, juce::Font::plain));
        g.drawText(text, getLocalBounds(), juce::Justification::centred, true);
    }

    void mouseEnter(const juce::MouseEvent&) override
    {
        hovered_ = true;
        repaint();
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        hovered_ = false;
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!e.mouseWasClicked()) return;
        if (!getLocalBounds().contains(e.getPosition())) return;
        if (state_ == State::Computing) return;
        if (onClick_) onClick_();
    }

private:
    juce::Colour bandColour_{ 0xff00e87a };
    State state_ = State::Idle;
    bool hovered_ = false;
    std::function<void()> onClick_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IafButton)
};

//==============================================================================
// Bouton →BAND : repositionne automatiquement la bande autour de l'IAF détecté
//==============================================================================
class BandB1Window::IafToBandButton : public juce::Component,
                                      public juce::SettableTooltipClient
{
public:
    IafToBandButton()
    {
        setSize(38, 14);
        setTooltip("Recentrer la bande sur l'IAF");
    }

    void setBandColour(juce::Colour c) { bandColour_ = c; repaint(); }

    void setEnabled(bool enabled)
    {
        enabled_ = enabled;
        repaint();
    }

    void onClick(std::function<void()> cb) { onClick_ = std::move(cb); }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();

        juce::Colour bg = juce::Colours::transparentBlack;
        juce::Colour border;
        juce::Colour textCol;

        if (!enabled_)
        {
            border = juce::Colour(0xff1a1a1a);
            textCol = juce::Colour(0xff333333);
        }
        else
        {
            const float baseBorderAlpha = hovered_ ? 0.53f : 0.27f;
            const float baseTextAlpha = hovered_ ? 0.90f : 0.60f;
            border = bandColour_.withAlpha(baseBorderAlpha);
            textCol = bandColour_.withAlpha(baseTextAlpha);
        }

        g.setColour(bg);
        g.fillRoundedRectangle(r, 2.0f);
        g.setColour(border);
        g.drawRoundedRectangle(r.reduced(0.5f), 2.0f, 1.0f);

        g.setColour(textCol);
        g.setFont(juce::Font("Courier New", 7.0f, juce::Font::plain));
        g.drawText("\xe2\x86\x92BAND", getLocalBounds(), juce::Justification::centred, true); // "→BAND"
    }

    void mouseEnter(const juce::MouseEvent&) override
    {
        hovered_ = true;
        repaint();
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        hovered_ = false;
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        if (!enabled_) return;
        if (!e.mouseWasClicked()) return;
        if (!getLocalBounds().contains(e.getPosition())) return;
        if (onClick_) onClick_();
    }

private:
    juce::Colour bandColour_{ 0xff00e87a };
    bool enabled_ = false;
    bool hovered_ = false;
    std::function<void()> onClick_;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(IafToBandButton)
};

// Presets EEG : label (δ θ α β γ), plages SCALP, rolloff asymétrique (orderLow, orderHigh) par bande
struct BandB1Preset { juce::String label; juce::Colour colour; float freqLow, freqHigh; int orderLow, orderHigh; };
static const BandB1Preset bandB1Presets[5] = {
    { juce::String::fromUTF8("\xce\xb4"), juce::Colour(0xff7766ff),  0.5f,  4.0f, 1, 2 }, // δ (delta)
    { juce::String::fromUTF8("\xce\xb8"), juce::Colour(0xff00cfff),  4.0f,  8.0f, 2, 2 }, // θ (theta)
    { juce::String::fromUTF8("\xce\xb1"), juce::Colour(0xff00e87a),  8.0f, 13.0f, 2, 4 }, // α (alpha)
    { juce::String::fromUTF8("\xce\xb2"), juce::Colour(0xffffe100), 13.0f, 30.0f, 3, 3 }, // β (beta)
    { juce::String::fromUTF8("\xce\xb3"), juce::Colour(0xffff3d6e), 30.0f, 80.0f, 2, 4 }, // γ (gamma scalp)
};
static constexpr int presetButtonW = 29;   // +30% par rapport à 22
static constexpr int presetButtonH = 18;   // +30% par rapport à 14
static constexpr int presetButtonGap = 5;  // +30% par rapport à 4
static constexpr float presetButtonCornerRadius = 2.6f;

// Boutons type de filtre global (BUT, BES, CHE) — à droite de la bande
// BUT (Butterworth) : réponse en amplitude maximalement plate en bande passante, pas d'ondulation. Rolloff -20 dB/décade par ordre. Phase non linéaire. Choix par défaut pour analyse spectrale EEG, PSD, cohérence inter-électrodes.
// BES (Bessel) : phase linéaire (délai de groupe constant), préserve la forme temporelle. Rolloff plus doux, ordre plus élevé pour même atténuation. Choix pour ERP, P300, N170, oscillations lentes, morphologie temporelle.
// CHE (Chebyshev type I) : rolloff plus raide que Butterworth, ondulation 1 dB en bande passante. Adapté quand l'isolation fréquentielle prime (ex. séparation beta/gamma en BCI).
static constexpr int typeFilterBtnW = 28;
static constexpr int typeFilterBtnH = 16;
static constexpr float typeFilterBtnRadius = 2.0f;
static constexpr int typeFilterBtnGap = 4;
static constexpr int typeFilterRightPad = 12;
static const char* const typeFilterLabels[3] = { "BUT", "BES", "CHE" }; // index 0 = gauche (BUT), 1 = BES, 2 = droite (CHE)
static const char* const typeFilterTooltips[3] = {
    "Butterworth — Réponse plate en bande passante, rolloff -20 dB/décade par ordre. Par défaut pour PSD, cohérence EEG.",
    "Bessel — Phase linéaire, préserve la forme temporelle. Pour ERP, P300, N170, oscillations lentes.",
    "Chebyshev type I — Rolloff raide, ondulation 1 dB en bande. Pour isolation stricte (ex. beta/gamma BCI)."
};

// Bande : label "BAND—MB" à gauche, séparateur vertical, puis presets
static constexpr int secondBandLeftPad = 12;
static constexpr int bandSeparatorMargin = 6;
static constexpr int bandSeparatorWidth = 1;
static constexpr int bandSeparatorHeight = 14;
static juce::Font getBandLabelFont() { return juce::Font("Courier New", 9.0f, juce::Font::bold); }
static const juce::String bandLabelEmDash() { return juce::String::fromUTF8("\xe2\x80\x94"); } // U+2014 —
static float getBandLabelWidth()
{
    const juce::Font f = getBandLabelFont();
    return f.getStringWidth("BAND") + f.getStringWidth(bandLabelEmDash()) + f.getStringWidth("MB");
}

// Sélecteur normalisation PSD (ABS / REL / Z) dans la top bar : après presets, séparateur 1px #1e1e1e, 14px haut, 6px marge
static constexpr int normBtnW = 28;
static constexpr int normBtnH = 16;
static constexpr int normGroupWidth = normBtnW * 3;  // trois boutons adjacents
static constexpr int normHoverTransitionMs = 100;

// À droite des boutons type : séparateur vertical puis pastilles de navigation des bandes
static constexpr int bandPillSize = 16;
static constexpr float bandPillRadius = 2.0f;
static constexpr int bandPillGap = 4;
static constexpr int bandPillHoverTransitionMs = 80;

// Boutons "+" (ajout) et "×" (suppression) : 16×16 px, bord 2 px, bordure en pointillés
static constexpr int addBandButtonSize = 16;
static constexpr float addBandButtonRadius = 2.0f;
static constexpr int addBandButtonHoverMs = 80;
static constexpr int maxBands = 6;

// Séparateur + bouton ON/BYP global (à droite des boutons +/×)
static constexpr int onBypButtonW = 28;
static constexpr int onBypButtonH = 18;
static constexpr float onBypButtonRadius = 2.0f;

// Zone 2 — Canvas principal (sous la bande des presets)
static constexpr int canvasMainWidth = 720;
static constexpr int canvasMainHeight = 390;
static constexpr int canvasMarginLeft = 38;   // labels dB + axe vertical
static constexpr int canvasMarginRight = 12;
static constexpr int canvasMarginTop = 14;
static constexpr int canvasMarginBottom = 26; // labels fréquence + axe horizontal
// Zone de tracé active : (marginLeft, marginTop) → (width - marginLeft - marginRight, height - marginTop - marginBottom) = 670×350
static constexpr int canvasPlotWidth = canvasMainWidth - canvasMarginLeft - canvasMarginRight;   // 670
static constexpr int canvasPlotHeight = canvasMainHeight - canvasMarginTop - canvasMarginBottom; // 350
static const juce::Colour canvasBackgroundColour(0xff070707);

//==============================================================================
BandB1Window::BandB1Window(const juce::String& name, Recording* initialRecording)
    : DocumentWindow(name, juce::Colour(0xff040404), 0),
      toolName_(name),
      content(name, initialRecording)
{
    setLookAndFeel(&modernLookAndFeel);
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0);
    setTitleBarButtonsRequired(0, false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content, true);
    setResizable(true, true);
    setResizeLimits(900, 400, 1600, 1200);
    centreWithSize(900, 600);
    setVisible(true);
    toBack();
    setMinimised(false);
}

BandB1Window::~BandB1Window()
{
    setLookAndFeel(nullptr);
}

void BandB1Window::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void BandB1Window::minimiseButtonPressed()
{
    setMinimised(true);
}

//==============================================================================
BandB1Window::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
{
    toolName_ = name;
    (void)initialRecording;
    setOpaque(true);

    // Par défaut, activer l'overlay de phase pour les outils BAND B2 (mode PHASE).
    if (toolName_.equalsIgnoreCase("BAND B2"))
        responseOverlayMode_ = ResponseOverlayMode::Phase;

    if (toolName_.equalsIgnoreCase("BAND B2"))
    {
        thrSlider_ = std::make_unique<juce::Slider>(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow);
        thrSlider_->setRange(-68.0, (double)kThresholdDbMax, 0.5);
        thrSlider_->setValue(-30.0, juce::dontSendNotification);
        thrSlider_->setTextValueSuffix({});
        thrSlider_->setNumDecimalPlacesToDisplay(1);
        thrSlider_->setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        thrSlider_->setPopupDisplayEnabled(false, false, this);
        thrSlider_->textFromValueFunction = [](double) { return juce::String(); };
        thrSlider_->setColour(juce::Slider::textBoxTextColourId, juce::Colours::transparentBlack);
        thrSlider_->getProperties().set("hideRotaryValueText", true);
        thrSlider_->onValueChange = [this]()
        {
            if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
                return;
            auto* w = findParentComponentOfClass<BandB1Window>();
            if (psdNormalizationMode_ == PsdNormalizationMode::Relative && w && w->onBandB2ThresholdPercentChanged)
            {
                const float pct = (float)thrSlider_->getValue();
                w->onBandB2ThresholdPercentChanged(bandB1ToolIndex_, juce::jlimit(0.0f, 100.0f, pct));
                updateThrLabelsFromValue(currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].thresholdDb);
            }
            else
            {
                float v = (float)thrSlider_->getValue();
                v = (psdNormalizationMode_ == PsdNormalizationMode::ZScore)
                    ? juce::jlimit(-68.0f, kThresholdDbMax, v)
                    : juce::jlimit(displayDbMin_, displayDbMax_, v);
                currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].thresholdDb = v;
                updateThrLabelsFromValue(v);
            }
            if (w && w->onParameterChanged) w->onParameterChanged();
            repaint();
        };
        addAndMakeVisible(*thrSlider_);

        thrLabel_ = std::make_unique<juce::Label>();
        thrLabel_->setText("THR", juce::dontSendNotification);
        thrLabel_->setJustificationType(juce::Justification::centredLeft);
        thrLabel_->setFont(juce::Font("Courier New", 12.0f, juce::Font::bold));
        addAndMakeVisible(*thrLabel_);

        thrValueLabel_ = std::make_unique<juce::Label>();
        thrValueLabel_->setText("-30 dB", juce::dontSendNotification);
        thrValueLabel_->setJustificationType(juce::Justification::centredLeft);
        thrValueLabel_->setFont(juce::Font("Courier New", 11.0f, juce::Font::plain));
        thrValueLabel_->setColour(juce::Label::textColourId, juce::Colour(0xff888888));
        addAndMakeVisible(*thrValueLabel_);

        thrPercentLabel_ = std::make_unique<juce::Label>();
        thrPercentLabel_->setJustificationType(juce::Justification::centredLeft);
        thrPercentLabel_->setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
        thrPercentLabel_->setColour(juce::Label::textColourId, juce::Colour(0xff444444));
        addAndMakeVisible(*thrPercentLabel_);
        thrPercentLabel_->setVisible(false);

        thrZModeHintLabel_ = std::make_unique<juce::Label>();
        thrZModeHintLabel_->setJustificationType(juce::Justification::centredLeft);
        thrZModeHintLabel_->setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
        thrZModeHintLabel_->setColour(juce::Label::textColourId, juce::Colour(0xff555555));
        thrZModeHintLabel_->setText("seuil applique en dB (epoques)", juce::dontSendNotification);
        addAndMakeVisible(*thrZModeHintLabel_);
        thrZModeHintLabel_->setVisible(false);

        thresholdModeLabel_ = std::make_unique<juce::Label>();
        thresholdModeLabel_->setText("When above THR", juce::dontSendNotification);
        thresholdModeLabel_->setJustificationType(juce::Justification::centredLeft);
        thresholdModeLabel_->setFont(juce::Font("Courier New", 11.0f, juce::Font::plain));
        addAndMakeVisible(*thresholdModeLabel_);

        thresholdModeCombo_ = std::make_unique<juce::ComboBox>();
        thresholdModeCombo_->addItem("Flag only", 1);
        thresholdModeCombo_->addItem("Reject epoch", 2);
        thresholdModeCombo_->addItem("Interpolate epoch", 3);
        thresholdModeCombo_->setSelectedId(1, juce::dontSendNotification);
        thresholdModeCombo_->onChange = [this]()
        {
            auto* w = findParentComponentOfClass<BandB1Window>();
            if (!w || !w->onBandB2ThresholdModeChanged) return;
            const int id = thresholdModeCombo_->getSelectedId();
            if (id < 1 || id > 3) return;
            auto mode = static_cast<Recording::BandB2ThresholdMode>(id - 1);
            w->onBandB2ThresholdModeChanged(mode);
            if (w->onParameterChanged) w->onParameterChanged();
        };
        addAndMakeVisible(*thresholdModeCombo_);

        orderLowKnob_ = std::make_unique<OrderLKnob>();
        orderLowKnob_->onValueChange([this](int v)
        {
            if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
                return;
            currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].orderLow = v;
            if (auto* w = findParentComponentOfClass<BandB1Window>())
                if (w->onParameterChanged) w->onParameterChanged();
            repaint();
        });
        orderLowKnob_->onLongPress([this]()
        {
            if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
                return;
            if (!orderHighKnob_)
                return;

            const int target = orderHighKnob_->getValue();
            currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].orderLow = target;
            orderLowKnob_->setValue(target);

            if (auto* w = findParentComponentOfClass<BandB1Window>())
                if (w->onParameterChanged) w->onParameterChanged();

            orderLowKnob_->triggerSyncFlash();
            orderHighKnob_->triggerSyncFlash();
            repaint();
        });
        addAndMakeVisible(*orderLowKnob_);

        // Baseline PSD (mode Z) : début / fin en secondes
        psdBaselineLabel_ = std::make_unique<juce::Label>();
        psdBaselineLabel_->setText("Baseline (s)", juce::dontSendNotification);
        psdBaselineLabel_->setJustificationType(juce::Justification::centredLeft);
        psdBaselineLabel_->setFont(juce::Font("Courier New", 10.0f, juce::Font::plain));
        addAndMakeVisible(*psdBaselineLabel_);
        psdBaselineStartEditor_ = std::make_unique<juce::TextEditor>();
        psdBaselineStartEditor_->setMultiLine(false);
        psdBaselineStartEditor_->setFont(juce::Font("Courier New", 11.0f, juce::Font::plain));
        psdBaselineStartEditor_->setInputRestrictions(20, "0123456789.");
        psdBaselineStartEditor_->setText("0");
        psdBaselineStartEditor_->onReturnKey = [this]() { applyPsdBaselineFromEditors(); };
        psdBaselineStartEditor_->onFocusLost = [this]() { applyPsdBaselineFromEditors(); };
        addAndMakeVisible(*psdBaselineStartEditor_);
        psdBaselineEndEditor_ = std::make_unique<juce::TextEditor>();
        psdBaselineEndEditor_->setMultiLine(false);
        psdBaselineEndEditor_->setFont(juce::Font("Courier New", 11.0f, juce::Font::plain));
        psdBaselineEndEditor_->setInputRestrictions(20, "0123456789.");
        psdBaselineEndEditor_->setText("30");
        psdBaselineEndEditor_->onReturnKey = [this]() { applyPsdBaselineFromEditors(); };
        psdBaselineEndEditor_->onFocusLost = [this]() { applyPsdBaselineFromEditors(); };
        addAndMakeVisible(*psdBaselineEndEditor_);

        orderHighKnob_ = std::make_unique<OrderHKnob>();
        orderHighKnob_->onValueChange([this](int v)
        {
            if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
                return;
            currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].orderHigh = v;
            if (auto* w = findParentComponentOfClass<BandB1Window>())
                if (w->onParameterChanged) w->onParameterChanged();
            repaint();
        });
        orderHighKnob_->onLongPress([this]()
        {
            if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
                return;
            if (!orderLowKnob_)
                return;

            const int target = orderLowKnob_->getValue();
            currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].orderHigh = target;
            orderHighKnob_->setValue(target);

            if (auto* w = findParentComponentOfClass<BandB1Window>())
                if (w->onParameterChanged) w->onParameterChanged();

            orderLowKnob_->triggerSyncFlash();
            orderHighKnob_->triggerSyncFlash();
            repaint();
        });
        addAndMakeVisible(*orderHighKnob_);

        iafButton_ = std::make_unique<IafButton>();
        iafButton_->onClick([this]() { triggerIafDetection(); });
        addAndMakeVisible(*iafButton_);

        iafValueLabel_ = std::make_unique<juce::Label>();
        iafValueLabel_->setJustificationType(juce::Justification::centredLeft);
        iafValueLabel_->setFont(juce::Font("Courier New", 9.0f, juce::Font::bold));
        iafValueLabel_->setColour(juce::Label::textColourId, juce::Colours::white);
        iafValueLabel_->setText({}, juce::dontSendNotification);
        iafValueLabel_->setVisible(false);
        addAndMakeVisible(*iafValueLabel_);

        iafValueSubLabel_ = std::make_unique<juce::Label>();
        iafValueSubLabel_->setJustificationType(juce::Justification::centredLeft);
        iafValueSubLabel_->setFont(juce::Font("Courier New", 6.0f, juce::Font::plain));
        iafValueSubLabel_->setColour(juce::Label::textColourId, juce::Colour(0xff333333));
        iafValueSubLabel_->setText("= pic \xce\xb1", juce::dontSendNotification);
        iafValueSubLabel_->setVisible(false);
        addAndMakeVisible(*iafValueSubLabel_);

        iafToBandButton_ = std::make_unique<IafToBandButton>();
        iafToBandButton_->setEnabled(false);
        iafToBandButton_->onClick([this]()
        {
            if (!currentRecording_ || !iafDetected_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
                return;

            auto& t = currentRecording_->appliedTools[(size_t)bandB1ToolIndex_];
            const float minF = minFreqHz_;
            const float maxF = getMaxFreqHz();
            const float halfWidth = 2.0f;
            float newLow = juce::jlimit(minF, maxF, iafHz_ - halfWidth);
            float newHigh = juce::jlimit(minF, maxF, iafHz_ + halfWidth);
            if (newHigh <= newLow)
                newHigh = juce::jlimit(minF, maxF, newLow + 0.5f);

            startIafBandAnimation(newLow, newHigh);
        });
        addAndMakeVisible(*iafToBandButton_);
    }
}

BandB1Window::ContentComponent::~ContentComponent() = default;

void BandB1Window::ContentComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();
    const float cornerRadius = 8.0f;
    const juce::Colour pageBg(0xff040404);       // fond global quasi noir (style FabFilter)
    const juce::Colour windowBg(0xff0c0c0c);     // fenêtre légèrement plus claire

    // ----- Fond global de la page (quasi noir) -----
    g.setColour(pageBg);
    g.fillRect(bounds);

    juce::Rectangle<float> windowRect(bounds.toFloat());
    juce::Path windowPath;
    windowPath.addRoundedRectangle(windowRect, cornerRadius);

    // ----- Ombre portée très profonde (relief style pro) -----
    juce::DropShadow shadow(juce::Colours::black, 36, juce::Point<int>(0, 6));
    shadow.drawForPath(g, windowPath);

    // ----- Fenêtre : bord arrondi 8px, fond légèrement plus clair -----
    g.setColour(windowBg);
    g.fillPath(windowPath);

    // ----- Contenu clippé dans la fenêtre arrondie -----
    g.saveState();
    g.reduceClipRegion(windowPath);

    // ----- Title bar : bande la plus haute, légèrement plus claire que le fond du plugin -----
    auto titleBarBounds = juce::Rectangle<int>(0, 0, bounds.getWidth(), customTitleBarHeight);
    juce::ColourGradient titleGrad(juce::Colour(0xff141414), 0.0f, (float)titleBarBounds.getY(),
                                   juce::Colour(0xff101010), 0.0f, (float)titleBarBounds.getBottom(), false);
    g.setGradientFill(titleGrad);
    g.fillRect(titleBarBounds);
    // Ligne de 1 pixel très sombre séparant la title bar du reste
    g.setColour(juce::Colour(0xff020202));
    g.fillRect(titleBarBounds.getX(), titleBarBounds.getBottom() - 1, titleBarBounds.getWidth(), 1);

    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const float glowRadius = 2.0f;
    const juce::Colour dotColours[3] = {
        juce::Colour(0xffff5f57), juce::Colour(0xfffebc2e), juce::Colour(0xff28c840)
    };
    for (int i = 0; i < 3; ++i)
    {
        float cx = (float)(leftPad + i * (dotDiameter + dotGap) + dotDiameter / 2);
        float cy = (float)titleBarBounds.getCentreY();
        juce::Colour c = dotColours[i];
        g.setColour(c.withAlpha(0.18f));
        g.fillEllipse(cx - dotDiameter * 0.5f - glowRadius, cy - dotDiameter * 0.5f - glowRadius,
                      (float)dotDiameter + 2.0f * glowRadius, (float)dotDiameter + 2.0f * glowRadius);
        g.setColour(c);
        g.fillEllipse(cx - dotDiameter * 0.5f, cy - dotDiameter * 0.5f, (float)dotDiameter, (float)dotDiameter);
    }

    const int sepX = leftPad + 3 * dotDiameter + 2 * dotGap + 8;
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRect(sepX, titleBarBounds.getY() + 8, 1, customTitleBarHeight - 16);

    // ----- Typographie Courier New monospace (outil technique de précision) -----
    juce::Font monoFont("Courier New", 9.0f, juce::Font::plain);

    juce::String suiteText = "FILTER PROCESSOR SUITE";
    g.setColour(juce::Colour(0xff404040));
    float em = monoFont.getHeight();
    float extra = 0.2f * em;
    float tx = (float)(sepX + 10);
    g.setFont(monoFont);
    for (juce::juce_wchar c : suiteText)
    {
        float w = monoFont.getStringWidth(juce::String::charToString(c));
        g.drawText(juce::String::charToString(c), juce::roundToInt(tx), titleBarBounds.getY(), juce::roundToInt(w + extra), customTitleBarHeight, juce::Justification::centredLeft, true);
        tx += w + extra;
    }

    const int viewW = 40;
    const int ledBlockW = 8 + 6 + 42;
    int rightX = getWidth() - 8;
    rightX -= ledBlockW + 8;
    int ledX = rightX;
    int ledY = titleBarBounds.getY() + (customTitleBarHeight - 8) / 2;
    g.setColour(bypass_ ? juce::Colour(0xff444444) : juce::Colour(0xff28c840));
    g.fillRect(ledX, ledY, 8, 8);
    g.setColour(juce::Colour(0xff333333));
    g.drawRect(ledX, ledY, 8, 8, 1);
    g.setFont(monoFont);
    g.setColour(juce::Colour(0xff505050));
    g.drawText(bypass_ ? "BYPASS" : "ACTIVE", ledX + 8 + 6, titleBarBounds.getY(), 44, customTitleBarHeight, juce::Justification::centredLeft, true);
    rightX -= 8;
    rightX -= viewW;
    g.setFont(monoFont);
    g.setColour(juce::Colour(0xff505050));
    g.drawText("View", rightX, titleBarBounds.getY(), viewW, customTitleBarHeight, juce::Justification::centred, true);

    // ----- Bande en dessous : deux fois la hauteur de la title bar, plus claire, grisée sombre -----
    auto secondBandBounds = juce::Rectangle<int>(0, customTitleBarHeight, bounds.getWidth(), secondBandHeight);
    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRect(secondBandBounds);

    // ----- À gauche de la bande : "BAND—MB" (9px gras Courier New, #00cfff, shadow 0 0 8px #00cfff33 ; tiret — en #ffffff1f) -----
    const juce::Font bandLabelFont = getBandLabelFont();
    const int bandLabelY = customTitleBarHeight + (secondBandHeight - (int)bandLabelFont.getHeight()) / 2;
    int bandLabelX = secondBandLeftPad;
    const juce::Colour bandLabelColour(0xff00cfff);
    const juce::Colour bandLabelShadowColour(0x3300cfff);
    const juce::Colour bandLabelDashColour(0x1fffffff);
    const juce::String emDash = bandLabelEmDash();
    auto drawTextWithShadow = [&](const juce::String& text) {
        juce::GlyphArrangement gly;
        gly.addLineOfText(bandLabelFont, text, (float)bandLabelX, (float)bandLabelY);
        juce::Path path;
        gly.createPath(path);
        juce::DropShadow shadow(bandLabelShadowColour, 8, juce::Point<int>(0, 0));
        shadow.drawForPath(g, path);
        g.setColour(bandLabelColour);
        g.fillPath(path);
        bandLabelX += (int)bandLabelFont.getStringWidth(text);
    };
    drawTextWithShadow("BAND");
    g.setColour(bandLabelDashColour);
    g.setFont(bandLabelFont);
    g.drawText(emDash, bandLabelX, bandLabelY, (int)bandLabelFont.getStringWidth(emDash), (int)bandLabelFont.getHeight(), juce::Justification::centredLeft, true);
    bandLabelX += (int)bandLabelFont.getStringWidth(emDash);
    drawTextWithShadow("MB");

    // ----- Séparateur vertical 1px × 14px, #1e1e1e, 6px marge de chaque côté -----
    const int separatorX = bandLabelX + bandSeparatorMargin;
    const int separatorY = customTitleBarHeight + (secondBandHeight - bandSeparatorHeight) / 2;
    g.setColour(juce::Colour(0xff1e1e1e));
    g.fillRect(separatorX, separatorY, bandSeparatorWidth, bandSeparatorHeight);

    // ----- Cinq boutons presets EEG (à droite du séparateur, rapprochés) : fond à 13% au survol, bord 20% (35% au survol) -----
    juce::Font presetLabelFont(juce::Font::getDefaultSansSerifFontName(), 13.0f, juce::Font::plain);
    g.setFont(presetLabelFont);
    for (int i = 0; i < 5; ++i)
    {
        auto btnBounds = getPresetButtonBounds(i).toFloat();
        if (i == presetHoverIndex_)
        {
            g.setColour(bandB1Presets[i].colour.withAlpha(0.13f));
            g.fillRoundedRectangle(btnBounds, presetButtonCornerRadius);
        }
        float borderAlpha = (i == presetHoverIndex_) ? 0.35f : 0.2f;
        g.setColour(bandB1Presets[i].colour.withAlpha(borderAlpha));
        g.drawRoundedRectangle(btnBounds.reduced(0.5f), presetButtonCornerRadius, 1.0f);
        g.setColour(bandB1Presets[i].colour);
        g.drawText(bandB1Presets[i].label, btnBounds.toNearestInt(), juce::Justification::centred, true);
    }

    // ----- Séparateur vertical 1px #1e1e1e, 14px haut, 6px marge + sélecteur normalisation PSD (ABS, REL, Z) -----
    const int presetGroupRight = getPresetButtonBounds(4).getRight() + presetButtonGap;
    const int normSepX = presetGroupRight + bandSeparatorMargin;
    const int normSepY = customTitleBarHeight + (secondBandHeight - bandSeparatorHeight) / 2;
    g.setColour(juce::Colour(0xff1e1e1e));
    g.fillRect(normSepX, normSepY, bandSeparatorWidth, bandSeparatorHeight);

    const int normGroupStartX = normSepX + bandSeparatorWidth + bandSeparatorMargin;
    const int normY = customTitleBarHeight + (secondBandHeight - normBtnH) / 2;
    const float normHoverT = (normHoverIndex_ >= 0 && (normHoverIndex_ != (int)psdNormalizationMode_ || (normHoverIndex_ == 2 && !hasZScoreData())))
        ? juce::jmin(1.0f, (float)(juce::Time::getMillisecondCounter() - normHoverTransitionStart_) / (float)normHoverTransitionMs)
        : 0.0f;
    juce::Font normFont("Courier New", 8.0f, juce::Font::plain);
    g.setFont(normFont);
    const char* normLabels[] = { "ABS", "REL", "Z" };
    for (int i = 0; i < 3; ++i)
    {
        const bool isZ = (i == 2);
        const bool disabled = isZ && !hasZScoreData();
        const bool active = !disabled && (psdNormalizationMode_ == (i == 0 ? PsdNormalizationMode::Absolute : (i == 1 ? PsdNormalizationMode::Relative : PsdNormalizationMode::ZScore)));
        const bool hover = (i == normHoverIndex_) && !active && !disabled;
        const float x = (float)(normGroupStartX + i * normBtnW);
        const juce::Rectangle<float> r(x, (float)normY, (float)normBtnW, (float)normBtnH);
        const float corner = 2.0f;
        auto drawNormButtonShape = [&](bool fill, bool stroke)
        {
            if (i == 0)
            {
                juce::Path p;
                p.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(), corner, corner, true, false, true, false);
                if (fill) g.fillPath(p);
                if (stroke) g.strokePath(p, juce::PathStrokeType(1.0f));
            }
            else if (i == 2)
            {
                juce::Path p;
                p.addRoundedRectangle(r.getX(), r.getY(), r.getWidth(), r.getHeight(), corner, corner, false, true, false, true);
                if (fill) g.fillPath(p);
                if (stroke) g.strokePath(p, juce::PathStrokeType(1.0f));
            }
            else
            {
                if (fill) g.fillRect(r);
                if (stroke) g.drawRect(r.reduced(0.5f));
            }
        };
        if (active)
        {
            g.setColour(juce::Colour(0xff1a1a1a));
            drawNormButtonShape(true, false);
            g.setColour(juce::Colour(0xff333333));
            drawNormButtonShape(false, true);
            g.setColour(juce::Colour(0xffaaaaaa));
        }
        else
        {
            if (disabled)
                g.setColour(juce::Colour(0xff1a1a1a).withAlpha(0.3f));
            else
                g.setColour(juce::Colours::transparentBlack);
            drawNormButtonShape(true, false);
            g.setColour(juce::Colour(0xff1a1a1a));
            drawNormButtonShape(false, true);
            if (disabled)
                g.setColour(juce::Colour(0xff2e2e2e).withAlpha(0.3f));
            else
                g.setColour(juce::Colour(0xff2e2e2e).interpolatedWith(juce::Colour(0xff555555), normHoverT * (hover ? 1.0f : 0.0f)));
        }
        g.drawText(normLabels[i], r.toNearestInt(), juce::Justification::centred, true);
    }

    // ----- Trois boutons type de filtre global (BUT, BES, CHE) à droite de la bande -----
    const int activeTypeIndex = getFilterDesignIndex();
    const juce::Colour bandCol = getBandColour();
    juce::Font typeFilterFont(juce::Font::getDefaultSansSerifFontName(), 11.0f, juce::Font::plain);
    g.setFont(typeFilterFont);
    const float hoverProgress = (typeFilterHoverIndex_ >= 0 && typeFilterHoverIndex_ != activeTypeIndex)
        ? juce::jmin(1.0f, (float)(juce::Time::getMillisecondCounter() - typeFilterHoverTransitionStart_) / 100.0f)
        : 0.0f;
    for (int i = 0; i < 3; ++i)
    {
        auto tb = getTypeFilterButtonBounds(i).toFloat();
        const bool active = (i == activeTypeIndex);
        const bool hover = (i == typeFilterHoverIndex_) && !active;
        const float t = hover ? hoverProgress : 0.0f;
        if (active)
        {
            g.setColour(bandCol.withAlpha(0.18f));
            g.fillRoundedRectangle(tb, typeFilterBtnRadius);
            g.setColour(bandCol.withAlpha(0.4f));
            g.drawRoundedRectangle(tb.reduced(0.5f), typeFilterBtnRadius, 1.0f);
            g.setColour(bandCol);
        }
        else
        {
            const juce::uint8 borderVal = (juce::uint8)(0x1a + (int)((0x28 - 0x1a) * t + 0.5f));
            const juce::uint8 textVal = (juce::uint8)(0x2e + (int)((0x55 - 0x2e) * t + 0.5f));
            g.setColour(juce::Colour(0xff000000 | (borderVal << 16) | (borderVal << 8) | borderVal));
            g.drawRoundedRectangle(tb.reduced(0.5f), typeFilterBtnRadius, 1.0f);
            g.setColour(juce::Colour(0xff000000 | (textVal << 16) | (textVal << 8) | textVal));
        }
        g.drawText(typeFilterLabels[i], tb.toNearestInt(), juce::Justification::centred, true);
    }

    // ----- Séparateur vertical 1px #1e1e1e, 14px de haut, 6px marge de chaque côté, puis pastilles de navigation -----
    const int typeButtonsRight = getTypeFilterButtonBounds(2).getRight();
    const int bandSepX = typeButtonsRight + bandSeparatorMargin;
    const int bandSepY = customTitleBarHeight + (secondBandHeight - bandSeparatorHeight) / 2;
    g.setColour(juce::Colour(0xff1e1e1e));
    g.fillRect(bandSepX, bandSepY, bandSeparatorWidth, bandSeparatorHeight);

    const int nBands = getBandCount();
    const float pillHoverProgress = (bandPillHoverIndex_ >= 0 && getBandToolIndexAt(bandPillHoverIndex_) != bandB1ToolIndex_)
        ? juce::jmin(1.0f, (float)(juce::Time::getMillisecondCounter() - bandPillHoverTransitionStart_) / (float)bandPillHoverTransitionMs)
        : 0.0f;
    juce::Font pillFont("Courier New", 8.0f, juce::Font::plain);
    g.setFont(pillFont);
    for (int i = 0; i < nBands; ++i)
    {
        const int toolIdx = getBandToolIndexAt(i);
        const bool active = (toolIdx == bandB1ToolIndex_);
        const juce::Colour pillCol = getBandColourForToolIndex(toolIdx);
        auto pillBounds = getBandPillBounds(i).toFloat();
        const bool hover = (i == bandPillHoverIndex_) && !active;
        const float borderAlpha = hover ? (0.2f + 0.2f * pillHoverProgress) : (active ? 0.8f : 0.2f);

        if (active)
        {
            juce::DropShadow shadow(pillCol.withAlpha(0.27f), 5, juce::Point<int>(0, 0));
            juce::Path path;
            path.addRoundedRectangle(pillBounds, bandPillRadius);
            shadow.drawForPath(g, path);
            g.setColour(pillCol.withAlpha(0.22f));
            g.fillRoundedRectangle(pillBounds, bandPillRadius);
            g.setColour(pillCol.withAlpha(0.8f));
            g.drawRoundedRectangle(pillBounds.reduced(0.5f), bandPillRadius, 1.0f);
        }
        else
        {
            g.setColour(pillCol.withAlpha(borderAlpha));
            g.drawRoundedRectangle(pillBounds.reduced(0.5f), bandPillRadius, 1.0f);
        }
        g.setColour(active ? pillCol : juce::Colour(0xff2e2e2e));
        g.drawText(juce::String(i + 1), pillBounds.toNearestInt(), juce::Justification::centred, true);
    }

    // ----- Bouton "×" de suppression (visible si au moins une bande) -----
    if (getBandCount() >= 1)
    {
        auto removeBounds = getRemoveBandButtonBounds().toFloat();
        const float removeHoverProgress = removeBandButtonHover_
            ? juce::jmin(1.0f, (float)(juce::Time::getMillisecondCounter() - removeBandButtonHoverStart_) / (float)addBandButtonHoverMs)
            : 0.0f;
        const juce::Colour removeBorderCol = juce::Colour(0xff1e1e1e).interpolatedWith(juce::Colour(0xffff3d6e).withAlpha(0.27f), removeHoverProgress);
        const juce::Colour removeTextCol = juce::Colour(0xff252525).interpolatedWith(juce::Colour(0xffff3d6e).withAlpha(0.53f), removeHoverProgress);
        juce::Path rectPath;
        rectPath.addRoundedRectangle(removeBounds, addBandButtonRadius);
        juce::PathStrokeType stroke(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        float dashLengths[] = { 2.0f, 2.0f };
        juce::Path dashedPath;
        stroke.createDashedStroke(dashedPath, rectPath, dashLengths, 2);
        g.setColour(removeBorderCol);
        g.fillPath(dashedPath);
        g.setFont(juce::Font("Courier New", 12.0f, juce::Font::plain));
        g.setColour(removeTextCol);
        g.drawText(juce::String::fromUTF8("\xc3\x97"), removeBounds.toNearestInt(), juce::Justification::centred, true);  // U+00D7 ×
    }

    // ----- Bouton "+" d'ajout de bande (visible si bandes < 6) -----
    if (getBandCount() < maxBands)
    {
        auto addBounds = getAddBandButtonBounds().toFloat();
        const float addHoverProgress = addBandButtonHover_
            ? juce::jmin(1.0f, (float)(juce::Time::getMillisecondCounter() - addBandButtonHoverStart_) / (float)addBandButtonHoverMs)
            : 0.0f;
        const juce::Colour borderCol = juce::Colour(0xff1e1e1e).interpolatedWith(juce::Colour(0xff00cfff).withAlpha(0.27f), addHoverProgress);
        const juce::Colour textCol = juce::Colour(0xff252525).interpolatedWith(juce::Colour(0xff00cfff).withAlpha(0.4f), addHoverProgress);
        juce::Path rectPath;
        rectPath.addRoundedRectangle(addBounds, addBandButtonRadius);
        juce::PathStrokeType stroke(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        float dashLengths[] = { 2.0f, 2.0f };
        juce::Path dashedPath;
        stroke.createDashedStroke(dashedPath, rectPath, dashLengths, 2);
        g.setColour(borderCol);
        g.fillPath(dashedPath);
        g.setFont(juce::Font("Courier New", 11.0f, juce::Font::plain));
        g.setColour(textCol);
        g.drawText("+", addBounds.toNearestInt(), juce::Justification::centred, true);
    }

    // ----- Séparateur vertical avant ON/BYP (1px #1e1e1e, 14px haut, 6px marge) -----
    const int onBypSepX = getWidth() - typeFilterRightPad - onBypButtonW - bandSeparatorMargin - bandSeparatorWidth - bandSeparatorMargin;
    const int onBypSepY = customTitleBarHeight + (secondBandHeight - bandSeparatorHeight) / 2;
    g.setColour(juce::Colour(0xff1e1e1e));
    g.fillRect(onBypSepX, onBypSepY, bandSeparatorWidth, bandSeparatorHeight);

    // ----- Bouton ON/BYP global (28×18, rayon 2) -----
    auto onBypBounds = getOnBypButtonBounds().toFloat();
    juce::Font onBypFont("Courier New", 7.0f, juce::Font::plain);
    if (!bypass_)
    {
        const juce::Colour bandCol = getBandColour();
        juce::DropShadow shadow(bandCol.withAlpha(0.2f), 6, juce::Point<int>(0, 0));
        juce::Path path;
        path.addRoundedRectangle(onBypBounds, onBypButtonRadius);
        shadow.drawForPath(g, path);
        g.setColour(bandCol.withAlpha(0.18f));
        g.fillRoundedRectangle(onBypBounds, onBypButtonRadius);
        g.setColour(bandCol.withAlpha(0.33f));
        g.drawRoundedRectangle(onBypBounds.reduced(0.5f), onBypButtonRadius, 1.0f);
        g.setColour(bandCol);
        g.setFont(onBypFont);
        const float em = 7.0f;
        const float letterSpacing = 0.1f * em;
        const float wO = onBypFont.getStringWidth("O");
        const float wN = onBypFont.getStringWidth("N");
        const float totalW = wO + letterSpacing + wN;
        const float startX = onBypBounds.getX() + (onBypBounds.getWidth() - totalW) * 0.5f;
        const int textY = (int)onBypBounds.getY();
        const int textH = (int)onBypBounds.getHeight();
        g.drawText("O", juce::roundToInt(startX), textY, juce::roundToInt(wO), textH, juce::Justification::centredLeft, true);
        g.drawText("N", juce::roundToInt(startX + wO + letterSpacing), textY, juce::roundToInt(wN), textH, juce::Justification::centredLeft, true);
    }
    else
    {
        g.setColour(juce::Colour(0xff0e0e0e));
        g.fillRoundedRectangle(onBypBounds, onBypButtonRadius);
        g.setColour(juce::Colour(0xff1e1e1e));
        g.drawRoundedRectangle(onBypBounds.reduced(0.5f), onBypButtonRadius, 1.0f);
        g.setColour(juce::Colour(0xff2a2a2a));
        g.setFont(onBypFont);
        g.drawText("BYP", onBypBounds.toNearestInt(), juce::Justification::centred, true);
    }

    // Ligne de 1 pixel très sombre séparant la bande du reste
    g.setColour(juce::Colour(0xff020202));
    g.fillRect(secondBandBounds.getX(), secondBandBounds.getBottom() - 1, secondBandBounds.getWidth(), 1);

    // ----- Zone 2 — Canvas principal (pleine largeur, 390 px de haut, fond #070707) -----
    const int contentTop = customTitleBarHeight + secondBandHeight;
    const int canvasW = bounds.getWidth();
    const int canvasH = canvasMainHeight;
    g.setColour(canvasBackgroundColour);
    g.fillRect(0, contentTop, canvasW, canvasH);

    // Bandes (instances BAND B1) — Couche 1 (remplissage gradient) + Couche 2 (barre supérieure 2 px)
    // Les bandes sont purement visuelles (non interactives).
    const auto canvas = getCanvasBounds();
    const auto plot = getCanvasPlotBounds();
    float displayDbMin = dbMin_, displayDbMax = dbMax_;
    if (toolName_.equalsIgnoreCase("BAND B2") && psdNormalizationMode_ == PsdNormalizationMode::Absolute)
    {
        const float minF = minFreqHz_;
        const float maxF = getMaxFreqHz();
        float dataMin = 1e30f, dataMax = -1e30f;
        auto scan = [&](const std::vector<float>& freqs, const std::vector<float>& dbs) {
            for (size_t i = 0; i < freqs.size() && i < dbs.size(); ++i)
                if (freqs[i] >= minF && freqs[i] <= maxF)
                {
                    float v = dbs[i];
                    if (v < dataMin) dataMin = v;
                    if (v > dataMax) dataMax = v;
                }
        };
        if (psdViewMode_ == PsdViewMode::In || psdViewMode_ == PsdViewMode::InOut)
            scan(psdFreqIn_, psdDbIn_);
        if (psdViewMode_ == PsdViewMode::Out || psdViewMode_ == PsdViewMode::InOut)
            scan(psdFreqOut_, psdDbOut_);
        if (peakHoldEnabled_ && !psdPeakDb_.empty() && psdFreqOut_.size() == psdPeakDb_.size())
            scan(psdFreqOut_, psdPeakDb_);
        if (dataMin <= dataMax)
        {
            float margin = juce::jmax(2.0f, (dataMax - dataMin) * 0.05f);
            displayDbMin = dataMin - margin;
            displayDbMax = dataMax + margin;
        }
        else
        {
            displayDbMin = dbMin_;
            displayDbMax = dbMax_;
        }
        displayDbMin_ = displayDbMin;
        displayDbMax_ = displayDbMax;
    }
    else
    {
        displayDbMin_ = dbMin_;
        displayDbMax_ = dbMax_;
    }

    // Auto-scale REL : plage % réelle des données affichées (même logique que drawPsdCurve)
    if (toolName_.equalsIgnoreCase("BAND B2") && psdNormalizationMode_ == PsdNormalizationMode::Relative)
    {
        const float minF = minFreqHz_;
        const float maxF = getMaxFreqHz();
        double totalPower = 0.0;
        auto addPower = [&](const std::vector<float>& freqs, const std::vector<float>& dbs) {
            for (size_t i = 0; i < freqs.size() && i < dbs.size(); ++i)
                if (freqs[i] >= minF && freqs[i] <= maxF)
                    totalPower += std::pow(10.0, (double)dbs[i] * 0.1);
        };
        if (psdViewMode_ == PsdViewMode::In || psdViewMode_ == PsdViewMode::InOut)
            addPower(psdFreqIn_, psdDbIn_);
        if (psdViewMode_ == PsdViewMode::Out || psdViewMode_ == PsdViewMode::InOut)
            addPower(psdFreqOut_, psdDbOut_);
        if (peakHoldEnabled_ && !psdPeakDb_.empty() && psdFreqOut_.size() == psdPeakDb_.size())
            addPower(psdFreqOut_, psdPeakDb_);
        float dataPctMin = 100.0f, dataPctMax = 0.0f;
        if (totalPower > 0.0)
        {
            auto scanPercent = [&](const std::vector<float>& freqs, const std::vector<float>& dbs) {
                for (size_t i = 0; i < freqs.size() && i < dbs.size(); ++i)
                {
                    if (freqs[i] < minF || freqs[i] > maxF) continue;
                    const float pct = (float)(100.0 * std::pow(10.0, (double)dbs[i] * 0.1) / totalPower);
                    if (pct < dataPctMin) dataPctMin = pct;
                    if (pct > dataPctMax) dataPctMax = pct;
                }
            };
            if (psdViewMode_ == PsdViewMode::In || psdViewMode_ == PsdViewMode::InOut)
                scanPercent(psdFreqIn_, psdDbIn_);
            if (psdViewMode_ == PsdViewMode::Out || psdViewMode_ == PsdViewMode::InOut)
                scanPercent(psdFreqOut_, psdDbOut_);
            if (peakHoldEnabled_ && !psdPeakDb_.empty() && psdFreqOut_.size() == psdPeakDb_.size())
                scanPercent(psdFreqOut_, psdPeakDb_);
        }
        if (dataPctMin <= dataPctMax)
        {
            const float margin = juce::jmax(0.5f, (dataPctMax - dataPctMin) * 0.05f);
            displayPercentMin_ = dataPctMin - margin;
            displayPercentMax_ = dataPctMax + margin;
        }
        else
        {
            displayPercentMin_ = 0.0f;
            displayPercentMax_ = 100.0f;
        }
    }
    else
    {
        displayPercentMin_ = 0.0f;
        displayPercentMax_ = 100.0f;
    }

    // Auto-scale Z : plage z réelle des données affichées
    if (toolName_.equalsIgnoreCase("BAND B2") && psdNormalizationMode_ == PsdNormalizationMode::ZScore && hasZScoreData())
    {
        const float minF = minFreqHz_;
        const float maxF = getMaxFreqHz();
        float dataZMin = 1e30f, dataZMax = -1e30f;
        auto scanZ = [&](const std::vector<float>& freqs, const std::vector<float>& zs) {
            for (size_t i = 0; i < freqs.size() && i < zs.size(); ++i)
                if (freqs[i] >= minF && freqs[i] <= maxF)
                {
                    if (zs[i] < dataZMin) dataZMin = zs[i];
                    if (zs[i] > dataZMax) dataZMax = zs[i];
                }
        };
        if (psdViewMode_ == PsdViewMode::In || psdViewMode_ == PsdViewMode::InOut)
            scanZ(psdFreqZIn_, psdZIn_);
        if (psdViewMode_ == PsdViewMode::Out || psdViewMode_ == PsdViewMode::InOut)
            scanZ(psdFreqZOut_, psdZOut_);
        if (peakHoldEnabled_ && !psdPeakZ_.empty() && psdFreqZOut_.size() == psdPeakZ_.size())
            scanZ(psdFreqZOut_, psdPeakZ_);
        if (dataZMin <= dataZMax)
        {
            const float margin = juce::jmax(0.1f, (dataZMax - dataZMin) * 0.05f);
            displayZMin_ = dataZMin - margin;
            displayZMax_ = dataZMax + margin;
        }
        else
        {
            displayZMin_ = -3.0f;
            displayZMax_ = 3.0f;
        }
    }
    else
    {
        displayZMin_ = -3.0f;
        displayZMax_ = 3.0f;
    }

    // Adapter le knob THR à la plage affichée (éviter que le knob aille au-delà du visuel)
    if (toolName_.equalsIgnoreCase("BAND B2"))
        updateThrSliderRangeAndValue();

    if (currentRecording_ != nullptr)
    {
        const float plotTop = (float)plot.getY();        // y = 14
        const float plotBottom = (float)plot.getBottom(); // y = 364

        struct BandLabelItem
        {
            int toolIdx = -1;
            float left = 0.0f, right = 0.0f, width = 0.0f;
            float lowHz = 0.0f, highHz = 0.0f;
            float thresholdDb = -30.0f;
            bool bandActive = false;
            bool selected = false;
            bool hovered = false;
            bool solo = false;
            bool linked = false;
            bool nyquistExceeded = false;
            bool overlapsNewer = false;
            bool zeroPhase = false;
            juce::Colour col;
            juce::String design;
            int orderLow = 2;
            int orderHigh = 2;
            float gain = 0.0f;
            float mix = 100.0f;
        };
        std::vector<BandLabelItem> labelItems;

        for (int toolIdx = 0; toolIdx < (int)currentRecording_->appliedTools.size(); ++toolIdx)
        {
            const auto& t = currentRecording_->appliedTools[(size_t)toolIdx];
            if (!t.name.equalsIgnoreCase(toolName_))
                continue;

            const float lowHz = t.freqLow;
            const float highHz = t.freqHigh;
            if (!(lowHz > 0.0f && highHz > lowHz))
                continue;

            const bool bandActive = (t.order != 0);
            const bool selectedAndActive = (toolIdx == bandB1ToolIndex_) && bandActive;
            const bool selected = (toolIdx == bandB1ToolIndex_);
            const bool hovered = (toolIdx == bandHoverToolIndex_);

            const float topAlpha = selectedAndActive ? 0.52f : (bandActive ? 0.24f : 0.08f);
            const float bottomAlpha = selectedAndActive ? 0.08f : (bandActive ? 0.04f : 0.02f);
            const float barAlpha = selectedAndActive ? 0.90f : (bandActive ? 0.35f : 0.15f);

            const juce::Colour bandCol = getBandColourForToolIndex(toolIdx);
            const float x1 = freqToX(lowHz);
            const float x2 = freqToX(highHz);
            const float left = juce::jmin(x1, x2);
            const float right = juce::jmax(x1, x2);
            const float w = right - left;
            if (w <= 0.5f)
                continue;

            // Couche 1 — remplissage gradient vertical (y=14→364)
            {
                juce::ColourGradient grad(bandCol.withAlpha(topAlpha), 0.0f, plotTop,
                                          bandCol.withAlpha(bottomAlpha), 0.0f, plotBottom,
                                          false);
                g.setGradientFill(grad);
                g.fillRect(juce::Rectangle<float>(left, plotTop, w, plotBottom - plotTop));
            }

            // Couche 2 — barre supérieure 2 px (y=14)
            {
                g.setColour(bandCol.withAlpha(barAlpha));
                g.fillRect(juce::Rectangle<float>(left, plotTop, w, 2.0f));
            }

            // Couche 2b — courbe de réponse Butterworth asymétrique (mode RESP) : hpMag × lpMag, pentes visibles
            {
                const juce::String design = t.filterDesign.isNotEmpty() ? t.filterDesign.toUpperCase() : juce::String("BUT");
                if (design == "BUT")
                {
                    const int orderL = juce::jlimit(1, 8, t.orderLow);
                    const int orderH = juce::jlimit(1, 8, t.orderHigh);
                    const float low = lowHz;
                    const float high = highHz;
                    const float minF = minFreqHz_;
                    const float maxF = getMaxFreqHz();
                    const float fStart = std::max(minF, low * 0.25f);
                    const float fEnd = std::min(maxF, high * 4.0f);
                    if (fEnd > fStart && low > 0.0f && high > 0.0f)
                    {
                        juce::Path respPath;
                        const int numPoints = 120;
                        bool started = false;
                        for (int i = 0; i <= numPoints; ++i)
                        {
                            const float tF = (float)i / (float)numPoints;
                            const float f = fStart * std::pow(fEnd / fStart, tF);
                            if (f <= 0.0f) continue;
                            // Butterworth : hpMag = 1/sqrt(1+(low/f)^(2*orderLow)), lpMag = 1/sqrt(1+(f/high)^(2*orderHigh))
                            const float hpMag = 1.0f / std::sqrt(1.0f + std::pow(low / f, 2.0f * (float)orderL));
                            const float lpMag = 1.0f / std::sqrt(1.0f + std::pow(f / high, 2.0f * (float)orderH));
                            const float mag = hpMag * lpMag;
                            const float magDb = mag > 1e-6f ? 20.0f * std::log10(mag) : -60.0f;
                            const float x = freqToX(f);
                            const float y = dbToY(magDb);
                            if (!started) { respPath.startNewSubPath(x, y); started = true; }
                            else respPath.lineTo(x, y);
                        }
                        if (started)
                        {
                            g.setColour(bandCol.withAlpha(selectedAndActive ? 0.75f : (bandActive ? 0.5f : 0.25f)));
                            g.strokePath(respPath, juce::PathStrokeType(1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                        }
                    }
                }
            }

            // Couche 3 — infos/labels conditionnels (dessinés plus tard au-dessus de la grille/PSD)
            {
                BandLabelItem it;
                it.toolIdx = toolIdx;
                it.left = left;
                it.right = right;
                it.width = w;
                it.lowHz = lowHz;
                it.highHz = highHz;
                it.thresholdDb = t.thresholdDb;
                it.bandActive = bandActive;
                it.selected = selected;
                it.hovered = hovered;
                it.solo = t.solo;
                it.linked = t.linked;
                if (currentRecording_->sampleRate > 0.0)
                    it.nyquistExceeded = (highHz > (float)(currentRecording_->sampleRate * 0.5));
                it.zeroPhase = t.zeroPhase;
                it.col = bandCol;
                it.design = t.filterDesign.isNotEmpty() ? t.filterDesign.toUpperCase() : juce::String("BUT");
                it.orderLow = juce::jlimit(1, 8, t.orderLow);
                it.orderHigh = juce::jlimit(1, 8, t.orderHigh);
                it.gain = t.gain;
                it.mix = t.mix;
                labelItems.push_back(it);
            }
        }

        // Couche 7 — indicateur superposition : si cette bande se superpose à une plus récente
        if (labelItems.size() >= 2)
        {
            for (size_t i = 0; i < labelItems.size(); ++i)
            {
                for (size_t j = i + 1; j < labelItems.size(); ++j)
                {
                    // plus récente = toolIdx plus grand
                    if (labelItems[j].toolIdx <= labelItems[i].toolIdx)
                        continue;
                    const float lo = std::max(labelItems[i].lowHz, labelItems[j].lowHz);
                    const float hi = std::min(labelItems[i].highHz, labelItems[j].highHz);
                    if (hi > lo)
                    {
                        labelItems[i].overlapsNewer = true;
                        break;
                    }
                }
            }
        }

        // Couche 3 — labels (au-dessus de la grille)
        const float midY = (plotTop + plotBottom) * 0.5f;
        const float yB1 = midY - 8.0f;
        const float yInterval = midY + 6.0f;
        const float yBw = yInterval + 14.0f;
        const float yFilter = yInterval + 26.0f;
        const juce::String enDash = juce::String::fromUTF8("\xe2\x80\x93"); // –

        auto fmtHz = [&](float hz) -> juce::String
        {
            const float r = std::round(hz);
            const bool isInt = std::abs(hz - r) < 1e-3f;
            if (hz < 10.0f && !isInt)
                return juce::String(hz, 2);
            if (hz < 10.0f && isInt)
                return juce::String((int)r);
            return juce::String((int)std::round(hz));
        };

        for (const auto& it : labelItems)
        {
            const float w = it.width;
            const float cx = (it.left + it.right) * 0.5f;

            // Poignées de redimensionnement fréquentiel (BAND B2 uniquement)
            if (toolName_.equalsIgnoreCase("BAND B2"))
            {
                const float handleW = 5.0f;
                const float handleH = 48.0f;
                const float plotHeight = plotBottom - plotTop;
                const float handleTop = plotTop + 0.5f * (plotHeight - handleH);
                const float handleCenterY = handleTop + handleH * 0.5f;

                auto drawHandle = [&](float edgeX)
                {
                    juce::Rectangle<float> handleBounds(edgeX - handleW * 0.5f, handleTop, handleW, handleH);

                    float baseAlpha = 0.25f;
                    int shadowRadius = 0;
                    if (it.bandActive)
                    {
                        if (it.selected)
                        {
                            baseAlpha = 1.0f;
                            shadowRadius = 10;
                        }
                        else
                        {
                            baseAlpha = 0.53f;
                            shadowRadius = 3;
                        }
                    }

                    juce::Path path;
                    path.addRoundedRectangle(handleBounds, 2.0f);

                    if (shadowRadius > 0)
                    {
                        juce::DropShadow shadow(it.col, shadowRadius, juce::Point<int>(0, 0));
                        shadow.drawForPath(g, path);
                    }

                    g.setColour(it.col.withAlpha(baseAlpha));
                    g.fillPath(path);

                    const float gripR = 1.0f;
                    const float gripX = handleBounds.getCentreX();
                    const float offsets[] = { -12.0f, -6.0f, 0.0f, 6.0f, 12.0f };
                    g.setColour(juce::Colour::fromFloatRGBA(0.0f, 0.0f, 0.0f, 0.6f));
                    for (float dy : offsets)
                    {
                        const float gy = handleCenterY + dy;
                        g.fillEllipse(gripX - gripR, gy - gripR, gripR * 2.0f, gripR * 2.0f);
                    }
                };

                drawHandle(it.left);
                drawHandle(it.right);

                // Ligne de threshold par bande (BAND B2) — en dB (ABS) ou % (REL). Pas affichée en mode Z.
                if (psdNormalizationMode_ != PsdNormalizationMode::ZScore)
                {
                    float y;
                    if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
                    {
                        auto* w = findParentComponentOfClass<BandB1Window>();
                        if (w && w->getBandB2ThresholdPercent)
                        {
                            const float thrPct = w->getBandB2ThresholdPercent(it.toolIdx);
                            if (thrPct >= 0.0f)
                                y = percentToY(thrPct);
                            else
                                y = dbToYWithRange(juce::jlimit(-68.0f, kThresholdDbMax, it.thresholdDb), displayDbMin_, displayDbMax_);
                        }
                        else
                            y = dbToY(juce::jlimit(-68.0f, kThresholdDbMax, it.thresholdDb));
                    }
                    else
                    {
                        const float clampedThreshold = juce::jlimit(-68.0f, kThresholdDbMax, it.thresholdDb);
                        y = dbToYWithRange(clampedThreshold, displayDbMin_, displayDbMax_);
                    }

                    juce::Path p;
                    p.startNewSubPath(it.left, y);
                    p.lineTo(it.right, y);

                    juce::PathStrokeType stroke(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
                    const float dashes[] = { 4.0f, 4.0f };
                    juce::Path dashed;
                    stroke.createDashedStroke(dashed, p, dashes, 2);

                    g.setColour(juce::Colours::white.withAlpha(0.20f));
                    g.strokePath(dashed, juce::PathStrokeType(1.0f));
                }
            }

            // "B1" si largeur > 20 px
            if (w > 20.0f)
            {
                const float alpha = it.selected ? 0.93f : (it.bandActive ? 0.53f : 0.25f);
                const float fontPx = it.selected ? 11.0f : 9.0f;
                juce::Font f("Courier New", fontPx, juce::Font::bold);
                g.setFont(f);
                g.setColour(it.col.withAlpha(alpha));
                const int textH = juce::roundToInt(f.getHeight());
                g.drawText("B1",
                           juce::roundToInt(it.left),
                           juce::roundToInt(yB1 - f.getHeight() * 0.5f),
                           juce::roundToInt(w),
                           textH,
                           juce::Justification::centred,
                           true);
            }

            // Intervalle si largeur > 50 px ET (active OU survolée) ET band.active==true
            if (w > 50.0f && it.bandActive && (it.selected || it.hovered))
            {
                juce::Font f("Courier New", 8.0f, juce::Font::plain);
                g.setFont(f);
                g.setColour(it.col.withAlpha(0.80f));
                const juce::String s = fmtHz(it.lowHz) + enDash + fmtHz(it.highHz) + " Hz";
                const int textH = juce::roundToInt(f.getHeight());
                g.drawText(s,
                           juce::roundToInt(it.left),
                           juce::roundToInt(yInterval - f.getHeight() * 0.5f),
                           juce::roundToInt(w),
                           textH,
                           juce::Justification::centred,
                           true);
            }

            // Couche 8 — indicateur OFF si band.active==false
            if (!it.bandActive && w > 20.0f)
            {
                juce::Font f("Courier New", 7.0f, juce::Font::bold);
                g.setFont(f);
                g.setColour(it.col.withAlpha(0.40f));
                const int textH = juce::roundToInt(f.getHeight());
                g.drawText("OFF",
                           juce::roundToInt(it.left),
                           juce::roundToInt(yInterval - f.getHeight() * 0.5f),
                           juce::roundToInt(w),
                           textH,
                           juce::Justification::centred,
                           true);
            }

            // "bw X.XXHz" si largeur > 70 px
            if (w > 70.0f)
            {
                juce::Font f("Courier New", 7.0f, juce::Font::plain);
                g.setFont(f);
                g.setColour(it.col.withAlpha(0.53f));
                const float bw = it.highHz - it.lowHz;
                const juce::String s = "bw " + juce::String(bw, 2) + "Hz";
                const int textH = juce::roundToInt(f.getHeight());
                g.drawText(s,
                           juce::roundToInt(it.left),
                           juce::roundToInt(yBw - f.getHeight() * 0.5f),
                           juce::roundToInt(w),
                           textH,
                           juce::Justification::centred,
                           true);
            }

            // Ligne 3 readout — Spec v5 : "BUT · 2×". Spec additive : labels knobs = LOW SLOPE / HIGH SLOPE (convention unique).
            // Readout : "BUT · 2×" si orderLow == orderHigh ; sinon "BUT · L2×·H4×" (L = low slope, H = high slope). + " · 0φ" si zeroPhase.
            if (w > 90.0f)
            {
                juce::Font f("Courier New", 7.0f, juce::Font::plain);
                g.setFont(f);
                g.setColour(it.col.withAlpha(0.40f));
                const juce::String dot = juce::String::fromUTF8("\xc2\xb7");   // ·
                const juce::String times = juce::String::fromUTF8("\xc3\x97"); // ×
                const juce::String phi = juce::String::fromUTF8("\xcf\x86");   // φ
                juce::String orderPart;
                if (it.orderLow == it.orderHigh)
                    orderPart = it.design + " " + dot + " " + juce::String(it.orderLow) + times;       // "BUT · 2×"
                else
                    orderPart = it.design + " " + dot + " L" + juce::String(it.orderLow) + times + dot + "H" + juce::String(it.orderHigh) + times; // "BUT · L2×·H4×"
                const juce::String s = it.zeroPhase ? orderPart + " " + dot + " 0" + phi : orderPart;
                const int textH = juce::roundToInt(f.getHeight());
                g.drawText(s,
                           juce::roundToInt(it.left),
                           juce::roundToInt(yFilter - f.getHeight() * 0.5f),
                           juce::roundToInt(w),
                           textH,
                           juce::Justification::centred,
                           true);
            }

            // Couche 4 — Indicateur SOLO
            if (it.solo)
            {
                const float soloW = 14.0f;
                const float soloH = 10.0f;
                const float x = it.right - 16.0f;
                const float y = plotTop + 4.0f; // 14 + 4
                juce::Rectangle<float> r(x, y, soloW, soloH);
                g.setColour(juce::Colours::black.withAlpha(0.6f));
                g.fillRoundedRectangle(r, 2.0f);
                juce::Font f("Courier New", 8.0f, juce::Font::bold);
                g.setFont(f);
                g.setColour(it.col.withAlpha(1.0f));
                g.drawText("S", r.toNearestInt(), juce::Justification::centred, true);
            }

            // Couche 5 — Indicateur LINK
            if (it.linked)
            {
                const float y = plotBottom - 8.0f; // y = 364 - 8
                const float r = 3.0f;             // rayon 3 px
                const float cx = (it.left + it.right) * 0.5f;
                const float sep = 8.0f;           // séparation horizontale (centre à centre)
                const float cx1 = cx - sep * 0.5f;
                const float cx2 = cx + sep * 0.5f;

                g.setColour(juce::Colours::white.withAlpha(0.30f));
                g.drawLine(cx1, y, cx2, y, 1.0f);

                g.setColour(juce::Colours::white.withAlpha(0.20f));
                g.fillEllipse(cx1 - r, y - r, 2.0f * r, 2.0f * r);
                g.fillEllipse(cx2 - r, y - r, 2.0f * r, 2.0f * r);
            }

            // Couche 11 — Indicateur mix partiel
            if (it.mix < 99.999f)
            {
                juce::Font f("Courier New", 6.0f, juce::Font::plain);
                g.setFont(f);
                g.setColour(it.col.withAlpha(0.50f));

                const int mixPct = (int)std::round(juce::jlimit(0.0f, 100.0f, it.mix));
                const juce::String s = "MIX " + juce::String(mixPct) + "%";

                const int textH = juce::roundToInt(f.getHeight());
                const float targetY = plotBottom - 5.0f; // y = 364 - 5
                const int y = juce::roundToInt(targetY - f.getHeight() * 0.5f);
                const int rightX = juce::roundToInt(it.right - 4.0f); // x = x2 - 4
                g.drawText(s,
                           0,
                           y,
                           rightX,
                           textH,
                           juce::Justification::centredRight,
                           true);
            }

            // Couche 10 — Indicateur gain non-nul (flèche 6 px)
            if (std::abs(it.gain) > 1e-6f)
            {
                const float x = it.left + 6.0f;
                const float y = plotBottom - 10.0f; // y = 364 - 10 (haut de l'icône 6×6)
                const float s = 6.0f;

                juce::Path arrow;
                if (it.gain > 0.0f)
                {
                    // vers le haut : base en bas, pointe en haut
                    arrow.startNewSubPath(x, y + s);
                    arrow.lineTo(x + s, y + s);
                    arrow.lineTo(x + s * 0.5f, y);
                }
                else
                {
                    // vers le bas : base en haut, pointe en bas
                    arrow.startNewSubPath(x, y);
                    arrow.lineTo(x + s, y);
                    arrow.lineTo(x + s * 0.5f, y + s);
                }
                arrow.closeSubPath();
                g.setColour(it.col.withAlpha(0.60f));
                g.fillPath(arrow);
            }

            // Couche 9 — Indicateur zéro-phase (0φ)
            if (it.zeroPhase && (it.bandActive || it.hovered))
            {
                juce::Font f("Courier New", 7.0f, juce::Font::plain);
                g.setFont(f);
                g.setColour(it.col.withAlpha(0.60f));
                const int textH = juce::roundToInt(f.getHeight());
                const juce::String text = juce::String::fromUTF8("0\xCF\x86"); // 0φ
                g.drawText(text,
                           juce::roundToInt(it.left + 4.0f),
                           juce::roundToInt(plotTop + 12.0f - f.getHeight() * 0.5f),
                           24,
                           textH,
                           juce::Justification::centredLeft,
                           true);
            }

            // Couche 6 — Indicateur dépassement Nyquist (band.high > SR/2)
            const float cornerY = plotTop + 4.0f; // y = 14 + 4
            const float triH = 8.0f;              // triangle 8 px de haut
            const float xBase = it.right - 10.0f; // x = x2 - 10
            if (it.nyquistExceeded)
            {
                juce::Path tri;
                tri.startNewSubPath(xBase, cornerY);
                tri.lineTo(xBase + triH, cornerY);
                tri.lineTo(xBase + triH * 0.5f, cornerY + triH);
                tri.closeSubPath();
                g.setColour(juce::Colour(0xffffaa00)); // #ffaa00
                g.fillPath(tri);
            }

            // Couche 7 — Indicateur superposition
            if (it.overlapsNewer)
            {
                const float x = xBase - (it.nyquistExceeded ? 10.0f : 0.0f);
                juce::Path tri;
                tri.startNewSubPath(x, cornerY);
                tri.lineTo(x + triH, cornerY);
                tri.lineTo(x + triH * 0.5f, cornerY + triH);
                tri.closeSubPath();
                g.setColour(juce::Colour(0xffff8c00)); // #ff8c00
                g.fillPath(tri);
            }
        }
    }

    // Grille fréquentielle pour les modes SCALP / RESEARCH
    if (freqMode_ == FrequencyMode::Scalp || freqMode_ == FrequencyMode::Research)
    {
        const juce::Colour bandBoundaryCol(0xff1e1e1e); // frontières de bandes : 0.5, 4, 8, 13, 30 Hz
        const juce::Colour secondaryCol(0xff141414);    // repères secondaires

        const float topY = (float)plot.getY();
        const float bottomY = (float)plot.getBottom();

        auto drawFreqLine = [&](float f, bool isBandBoundary)
        {
            const float x = freqToX(f);
            const int xi = juce::roundToInt(x);
            g.setColour(isBandBoundary ? bandBoundaryCol : secondaryCol);
            g.drawVerticalLine(xi, topY, bottomY);
        };

        // Frontières exactes des cinq bandes EEG standard
        const float bandEdges[] = { 0.5f, 4.0f, 8.0f, 13.0f, 30.0f };
        for (float f : bandEdges)
            drawFreqLine(f, true);

        // Repères secondaires et zones EEG selon le mode
        if (freqMode_ == FrequencyMode::Scalp)
        {
            // Zones EEG de fond (SCALP, 0.5–80 Hz) : Delta, Theta, Alpha, Beta, Gamma scalp
            const float zoneBounds[] = { 0.5f, 4.0f, 8.0f, 13.0f, 30.0f, getMaxFreqHz() };
            const juce::Colour zoneColours[] = {
                juce::Colour(0xff7766ff), // Delta
                juce::Colour(0xff00cfff), // Theta
                juce::Colour(0xff00e87a), // Alpha
                juce::Colour(0xffffe100), // Beta
                juce::Colour(0xffff3d6e)  // Gamma scalp
            };
            const int numZones = 5;
            juce::Font zoneFont("Courier New", 9.0f, juce::Font::bold);
            const float zoneTextCenterY = (float)plot.getY() + 11.0f;
            for (int i = 0; i < numZones; ++i)
            {
                const float fLeft = zoneBounds[i];
                const float fRight = zoneBounds[i + 1];
                const float xLeft = freqToX(fLeft);
                const float xRight = freqToX(fRight);
                const float w = juce::jmax(0.0f, xRight - xLeft);
                if (w <= 0.0f)
                    continue;

                juce::Rectangle<float> zoneRect(xLeft, topY, w, bottomY - topY);
                // Fond très léger (5 %)
                g.setColour(zoneColours[i].withAlpha(0.05f));
                g.fillRect(zoneRect);
                // Bord supérieur de 2 px à 12 %
                g.setColour(zoneColours[i].withAlpha(0.12f));
                g.fillRect(zoneRect.withHeight(2.0f));

                // Lettre grecque de la zone (δ, θ, α, β, γ) : 9 px, gras, couleur zone à 16 %, centrée horizontalement
                g.setFont(zoneFont);
                g.setColour(zoneColours[i].withAlpha(0.16f));
                const int textH = juce::roundToInt(zoneFont.getHeight());
                const int textY = juce::roundToInt(zoneTextCenterY - zoneFont.getHeight() * 0.5f);
                juce::Rectangle<int> textBounds(
                    juce::roundToInt(xLeft),
                    textY,
                    juce::roundToInt(w),
                    textH
                );
                if (i >= 0 && i < 5)
                    g.drawText(bandB1Presets[i].label, textBounds, juce::Justification::centred, true);
            }

            // Repères secondaires SCALP (0.5–80 Hz) : 1, 2, 3, 6, 10, 20, 50, 80 Hz
            const float secondaryFreqsScalp[] = { 1.0f, 2.0f, 3.0f, 6.0f, 10.0f, 20.0f, 50.0f, 80.0f };
            for (float f : secondaryFreqsScalp)
                drawFreqLine(f, false);
        }
        else // FrequencyMode::Research
        {
            // Zones EEG de fond identiques en fréquences absolues (0.5–80 Hz), compressées visuellement par MAX_F=120
            const float zoneBounds[] = { 0.5f, 4.0f, 8.0f, 13.0f, 30.0f, getMaxFreqHz() };
            const juce::Colour zoneColours[] = {
                juce::Colour(0xff7766ff),
                juce::Colour(0xff00cfff),
                juce::Colour(0xff00e87a),
                juce::Colour(0xffffe100),
                juce::Colour(0xffff3d6e)
            };
            const int numZones = 5;
            juce::Font zoneFont("Courier New", 9.0f, juce::Font::bold);
            const float zoneTextCenterY = (float)plot.getY() + 11.0f;
            for (int i = 0; i < numZones; ++i)
            {
                const float fLeft = zoneBounds[i];
                const float fRight = zoneBounds[i + 1];
                const float xLeft = freqToX(fLeft);
                const float xRight = freqToX(fRight);
                const float w = juce::jmax(0.0f, xRight - xLeft);
                if (w <= 0.0f)
                    continue;

                juce::Rectangle<float> zoneRect(xLeft, topY, w, bottomY - topY);
                g.setColour(zoneColours[i].withAlpha(0.05f));
                g.fillRect(zoneRect);
                g.setColour(zoneColours[i].withAlpha(0.12f));
                g.fillRect(zoneRect.withHeight(2.0f));

                g.setFont(zoneFont);
                g.setColour(zoneColours[i].withAlpha(0.16f));
                const int textH = juce::roundToInt(zoneFont.getHeight());
                const int textY = juce::roundToInt(zoneTextCenterY - zoneFont.getHeight() * 0.5f);
                juce::Rectangle<int> textBounds(
                    juce::roundToInt(xLeft),
                    textY,
                    juce::roundToInt(w),
                    textH
                );
                if (i >= 0 && i < 5)
                    g.drawText(bandB1Presets[i].label, textBounds, juce::Justification::centred, true);
            }

            // RESEARCH (0.5–120 Hz) : base SCALP + 60, 80, 100, 120 Hz
            const float secondaryFreqsResearch[] = { 1.0f, 2.0f, 3.0f, 6.0f, 10.0f, 20.0f, 50.0f, 60.0f, 80.0f, 100.0f, 120.0f };
            for (float f : secondaryFreqsResearch)
                drawFreqLine(f, false);
        }

        // Labels de fréquence en bas du canvas (Courier New 8 px, #272727)
        juce::Array<float> labelFreqs;
        juce::StringArray labelTexts;
        if (freqMode_ == FrequencyMode::Scalp)
        {
            // SCALP : labels 0.5, 1.0, 2.0, 4.0, 8.0, puis entiers ≥ 10
            const float baseFreqs[] = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 13.0f, 20.0f, 30.0f, 50.0f, 80.0f };
            const char* baseTexts[] = { "0.5", "1.0", "2.0", "4.0", "8.0", "13",  "20",  "30",  "50",  "80" };
            const int n = (int)(sizeof(baseFreqs) / sizeof(baseFreqs[0]));
            for (int i = 0; i < n; ++i)
            {
                labelFreqs.add(baseFreqs[i]);
                labelTexts.add(baseTexts[i]);
            }
        }
        else // FrequencyMode::Research
        {
            // RESEARCH : mêmes principes, avec labels supplémentaires 60, 100, 120
            const float baseFreqs[] = { 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 13.0f, 20.0f, 30.0f, 50.0f, 60.0f, 80.0f, 100.0f, 120.0f };
            const char* baseTexts[] = { "0.5", "1.0", "2.0", "4.0", "8.0", "13",  "20",  "30",  "50",  "60",  "80",  "100",  "120" };
            const int n = (int)(sizeof(baseFreqs) / sizeof(baseFreqs[0]));
            for (int i = 0; i < n; ++i)
            {
                labelFreqs.add(baseFreqs[i]);
                labelTexts.add(baseTexts[i]);
            }
        }

        juce::Font labelFont("Courier New", 8.0f, juce::Font::plain);
        g.setFont(labelFont);
        g.setColour(juce::Colour(0xff272727));

        const int labelAreaY = canvas.getBottom() - canvasMarginBottom;
        const int labelAreaH = canvasMarginBottom;

        for (int i = 0; i < labelFreqs.size(); ++i)
        {
            const float x = freqToX(labelFreqs.getReference(i));
            const int w = 40;
            const int xi = juce::roundToInt(x) - w / 2;
            g.drawText(labelTexts[i],
                       xi,
                       labelAreaY,
                       w,
                       labelAreaH,
                       juce::Justification::centred,
                       true);
        }
    }

    // Grille, zones EEG et avertissement pour le mode iEEG (0.5–500 Hz)
    if (freqMode_ == FrequencyMode::iEEG)
    {
        const juce::Colour bandBoundaryCol(0xff1e1e1e);
        const juce::Colour secondaryCol(0xff141414);

        const float topY = (float)plot.getY();
        const float bottomY = (float)plot.getBottom();

        auto drawFreqLine = [&](float f, bool isBandBoundary)
        {
            const float x = freqToX(f);
            const int xi = juce::roundToInt(x);
            g.setColour(isBandBoundary ? bandBoundaryCol : secondaryCol);
            g.drawVerticalLine(xi, topY, bottomY);
        };

        // Zones EEG de fond identiques en fréquences absolues (0.5–80 Hz), davantage compressées par MAX_F=500
        {
            const float zoneBounds[] = { 0.5f, 4.0f, 8.0f, 13.0f, 30.0f, getMaxFreqHz() };
            const juce::Colour zoneColours[] = {
                juce::Colour(0xff7766ff),
                juce::Colour(0xff00cfff),
                juce::Colour(0xff00e87a),
                juce::Colour(0xffffe100),
                juce::Colour(0xffff3d6e)
            };
            const int numZones = 5;
            juce::Font zoneFont("Courier New", 9.0f, juce::Font::bold);
            const float zoneTextCenterY = (float)plot.getY() + 11.0f;
            for (int i = 0; i < numZones; ++i)
            {
                const float fLeft = zoneBounds[i];
                const float fRight = zoneBounds[i + 1];
                const float xLeft = freqToX(fLeft);
                const float xRight = freqToX(fRight);
                const float w = juce::jmax(0.0f, xRight - xLeft);
                if (w <= 0.0f)
                    continue;

                juce::Rectangle<float> zoneRect(xLeft, topY, w, bottomY - topY);
                g.setColour(zoneColours[i].withAlpha(0.05f));
                g.fillRect(zoneRect);
                g.setColour(zoneColours[i].withAlpha(0.12f));
                g.fillRect(zoneRect.withHeight(2.0f));

                g.setFont(zoneFont);
                g.setColour(zoneColours[i].withAlpha(0.16f));
                const int textH = juce::roundToInt(zoneFont.getHeight());
                const int textY = juce::roundToInt(zoneTextCenterY - zoneFont.getHeight() * 0.5f);
                juce::Rectangle<int> textBounds(
                    juce::roundToInt(xLeft),
                    textY,
                    juce::roundToInt(w),
                    textH
                );
                if (i >= 0 && i < 5)
                    g.drawText(bandB1Presets[i].label, textBounds, juce::Justification::centred, true);
            }
        }

        // Frontières de bandes EEG standard conservées
        const float bandEdges[] = { 0.5f, 4.0f, 8.0f, 13.0f, 30.0f };
        for (float f : bandEdges)
            drawFreqLine(f, true);

        // Repères secondaires iEEG : base EEG + lignes supplémentaires hautes fréquences
        const float secondaryFreqsIEEG[] = { 1.0f, 2.0f, 3.0f, 6.0f, 10.0f, 20.0f, 50.0f,
                                             60.0f, 80.0f, 100.0f, 150.0f, 200.0f, 300.0f, 500.0f };
        for (float f : secondaryFreqsIEEG)
            drawFreqLine(f, false);

        // Labels : mêmes règles que RESEARCH, avec labels supplémentaires 150, 200, 300, 500
        const float baseFreqs[] = {
            0.5f, 1.0f, 2.0f, 4.0f, 8.0f,
            13.0f, 20.0f, 30.0f, 50.0f, 60.0f, 80.0f, 100.0f, 120.0f,
            150.0f, 200.0f, 300.0f, 500.0f
        };
        const char* baseTexts[] = {
            "0.5", "1.0", "2.0", "4.0", "8.0",
            "13",  "20",  "30",  "50",  "60",  "80",  "100",  "120",
            "150", "200", "300", "500"
        };
        juce::Font labelFont("Courier New", 8.0f, juce::Font::plain);
        g.setFont(labelFont);
        g.setColour(juce::Colour(0xff272727));

        const int labelAreaY = canvas.getBottom() - canvasMarginBottom;
        const int labelAreaH = canvasMarginBottom;
        const int n = (int)(sizeof(baseFreqs) / sizeof(baseFreqs[0]));
        for (int i = 0; i < n; ++i)
        {
            const float x = freqToX(baseFreqs[i]);
            const int w = 40;
            const int xi = juce::roundToInt(x) - w / 2;
            g.drawText(baseTexts[i],
                       xi,
                       labelAreaY,
                       w,
                       labelAreaH,
                       juce::Justification::centred,
                       true);
        }

        // Overlay d'avertissement discret en haut à gauche du canvas de tracé
        juce::Font warnFont("Courier New", 7.0f, juce::Font::plain);
        g.setFont(warnFont);
        g.setColour(juce::Colour(0xff8c0055)); // #ff8c0055
        const juce::String warnText("DELTA/THETA COMPRESSÉES");
        const int warnX = plot.getX() + 5;   // x = 38 + 5
        const int warnY = plot.getY() + 12;  // y = 14 + 12
        g.drawText(warnText,
                   warnX,
                   warnY,
                   plot.getWidth() / 2,
                   juce::roundToInt(warnFont.getHeight()) + 4,
                   juce::Justification::centredLeft,
                   true);
    }

    // Grille de fond — axe dB (mode ABS) ou % (mode REL)
    const int plotLeft   = plot.getX();
    const int plotRight  = plot.getRight();
    const int labelRightX = 34;
    juce::Font axisFont("Courier New", 8.0f, juce::Font::plain);
    g.setFont(axisFont);

    if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
    {
        // Mode REL : grille auto-scale comme ABS (plage displayPercentMin_ .. displayPercentMax_)
        const float pctMin = displayPercentMin_, pctMax = displayPercentMax_;
        const int numSteps = 8;
        for (int i = 0; i <= numSteps; ++i)
        {
            const float pct = pctMin + (pctMax - pctMin) * (float)i / (float)numSteps;
            const float y = percentToYWithRange(pct, pctMin, pctMax);
            const int yi = juce::roundToInt(y);
            g.setColour(pct == 0.0f ? juce::Colour(0xff1e1e1e) : juce::Colour(0xff131313));
            g.drawHorizontalLine(yi, (float)plotLeft, (float)plotRight);
            g.setColour(juce::Colour(0xff252525));
            const int textH = juce::roundToInt(axisFont.getHeight());
            const int textY = yi + 3 - textH / 2;
            g.drawText(juce::String(pct, 1) + "%", 0, textY, labelRightX, textH, juce::Justification::centredRight, true);
        }
    }
    else if (psdNormalizationMode_ == PsdNormalizationMode::ZScore)
    {
        // Zone -1σ à +1σ (plage de normalité) : fond #0d0d0d (position dans la plage auto-scale)
        const float yTop = zToYWithRange(1.0f, displayZMin_, displayZMax_);
        const float yBottom = zToYWithRange(-1.0f, displayZMin_, displayZMax_);
        g.setColour(juce::Colour(0xff0d0d0d));
        g.fillRect((float)plotLeft, yTop, (float)(plotRight - plotLeft), yBottom - yTop);
        // Mode Z : grille auto-scale (plage displayZMin_ .. displayZMax_)
        const float zMin = displayZMin_, zMax = displayZMax_;
        const int numSteps = 8;
        for (int i = 0; i <= numSteps; ++i)
        {
            const float z = zMin + (zMax - zMin) * (float)i / (float)numSteps;
            const float y = zToYWithRange(z, zMin, zMax);
            const int yi = juce::roundToInt(y);
            g.setColour(z == 0.0f ? juce::Colour(0xff1e1e1e) : juce::Colour(0xff131313));
            g.drawHorizontalLine(yi, (float)plotLeft, (float)plotRight);
            g.setColour(juce::Colour(0xff252525));
            const int textH = juce::roundToInt(axisFont.getHeight());
            const int textY = yi + 3 - textH / 2;
            juce::String label = (z >= 0.0f && z == (float)(int)z) ? ("+" + juce::String((int)z)) : juce::String(z, 1);
            g.drawText(label + "σ", 0, textY, labelRightX, textH, juce::Justification::centredRight, true);
        }
    }
    else
    {
        // Mode ABS : dB avec plage dynamique (auto-scale) — le signal n'est plus écrasé en haut
        const int numSteps = 8;
        for (int i = 0; i <= numSteps; ++i)
        {
            const float level = displayDbMin_ + (displayDbMax_ - displayDbMin_) * (float)i / (float)numSteps;
            const float y = dbToYWithRange(level, displayDbMin_, displayDbMax_);
            const int yi = juce::roundToInt(y);
            if (level == 0.0f)
                g.setColour(juce::Colour(0xff1e1e1e));
            else if (level > 0.0f)
                g.setColour(juce::Colour(0xff1a1a1a));
            else
                g.setColour(juce::Colour(0xff131313));
            g.drawHorizontalLine(yi, (float)plotLeft, (float)plotRight);
            g.setColour(juce::Colour(0xff252525));
            const int textH = juce::roundToInt(axisFont.getHeight());
            const int textY = yi + 3 - textH / 2;
            juce::String label = (level >= 0.0f && level == (float)(int)level) ? ("+" + juce::String((int)level)) : juce::String(level, 1);
            g.drawText(label, 0, textY, labelRightX, textH, juce::Justification::centredRight, true);
        }
    }

    // Label d'unité en haut à gauche de la zone de tracé (BAND B2 PSD)
    if (toolName_.equalsIgnoreCase("BAND B2"))
    {
        juce::String unitText;
        if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
            unitText = "% power";
        else if (psdNormalizationMode_ == PsdNormalizationMode::ZScore)
            unitText = "z-score";
        else
            unitText = "dB";
        g.setFont(juce::Font("Courier New", 8.0f, juce::Font::plain));
        g.setColour(juce::Colour(0xff252525));
        g.drawText(unitText, plot.getX() + 5, plot.getY() + 4, 80, 12, juce::Justification::centredLeft, true);
    }

    // Courbes PSD (IN, OUT, IN+OUT, Peak hold)
    // Mode ABS : dB bruts FFT. Mode REL : % de la puissance totale [MIN_F, MAX_F].
    auto drawPsdCurve = [&](const std::vector<float>& freqs,
                            const std::vector<float>& dbs,
                            juce::Colour strokeColour,
                            float strokeWidth,
                            bool dashed,
                            bool fillUnder,
                            juce::Colour fillTop,
                            juce::Colour fillBottom)
    {
        if (freqs.empty() || freqs.size() != dbs.size())
            return;

        const float minF = minFreqHz_;
        const float maxF = getMaxFreqHz();

        double totalPower = 0.0;
        if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
        {
            for (size_t i = 0; i < freqs.size(); ++i)
                if (freqs[i] >= minF && freqs[i] <= maxF)
                    totalPower += std::pow(10.0, (double)dbs[i] * 0.1);
            if (totalPower <= 0.0) return;
        }

        juce::Path p;
        bool started = false;

        for (size_t i = 0; i < freqs.size(); ++i)
        {
            float f = freqs[i];
            if (f < minF || f > maxF)
                continue;
            const float x = freqToX(f);
            float y;
            if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
            {
                const double power = std::pow(10.0, (double)dbs[i] * 0.1);
                const float percent = (totalPower > 0.0) ? (float)(100.0 * power / totalPower) : 0.0f;
                y = percentToYWithRange(percent, displayPercentMin_, displayPercentMax_);
            }
            else
                y = dbToYWithRange(dbs[i], displayDbMin_, displayDbMax_);
            if (!started)
            {
                p.startNewSubPath(x, y);
                started = true;
            }
            else
                p.lineTo(x, y);
        }

        if (!started)
            return;

        // Remplissage sous la courbe (gradient vertical) si demandé
        if (fillUnder)
        {
            juce::Path fillPath = p;
            const float bottomY = (float)plot.getBottom();

            // Fermer le chemin vers le bas de la zone de tracé
            // On part de la dernière position, descend à bottom, revient au premier x, puis ferme
            juce::Path::Iterator it(p);
            float firstX = 0.0f, firstY = 0.0f;
            bool firstSet = false;
            while (it.next())
            {
                if (!firstSet && (it.elementType == juce::Path::Iterator::lineTo
                                  || it.elementType == juce::Path::Iterator::startNewSubPath))
                {
                    firstX = it.x1;
                    firstY = it.y1;
                    firstSet = true;
                }
            }

            fillPath.lineTo(fillPath.getCurrentPosition().getX(), bottomY);
            fillPath.lineTo(firstX, bottomY);
            fillPath.closeSubPath();

            // Gradient vertical blanc 5 % en haut → 1 % en bas
            const float midX = (float)plot.getCentreX();
            juce::ColourGradient grad(fillTop, midX, (float)plot.getY(),
                                      fillBottom, midX, bottomY, false);
            g.setGradientFill(grad);
            g.fillPath(fillPath);
        }

        // Tracé de la ligne PSD (signal authentique, pas de lissage)
        juce::Path toDraw = p;
        juce::PathStrokeType stroke(strokeWidth);
        if (dashed)
        {
            float dashes[] = { 2.0f, 3.0f };
            juce::Path dashedPath;
            stroke.createDashedStroke(dashedPath, p, dashes, 2);
            toDraw.swapWithPath(dashedPath);
        }
        g.setColour(strokeColour);
        g.strokePath(toDraw, stroke);
    };

    // Mode Z : courbe (freqs, z-scores) avec zToY — signal authentique
    auto drawPsdCurveZ = [&](const std::vector<float>& freqs,
                             const std::vector<float>& zVals,
                             juce::Colour strokeColour,
                             float strokeWidth,
                             bool dashed,
                             bool fillUnder,
                             juce::Colour fillTop,
                             juce::Colour fillBottom)
    {
        if (freqs.empty() || freqs.size() != zVals.size()) return;
        const float minF = minFreqHz_;
        const float maxF = getMaxFreqHz();
        juce::Path p;
        bool started = false;
        for (size_t i = 0; i < freqs.size(); ++i)
        {
            float f = freqs[i];
            if (f < minF || f > maxF) continue;
            const float x = freqToX(f);
            const float y = zToY(zVals[i]);
            if (!started) { p.startNewSubPath(x, y); started = true; }
            else p.lineTo(x, y);
        }
        if (!started) return;
        if (fillUnder)
        {
            juce::Path fillPath = p;
            const float bottomY = (float)plot.getBottom();
            juce::Path::Iterator it(p);
            float firstX = 0.0f, firstY = 0.0f;
            bool firstSet = false;
            while (it.next())
            {
                if (!firstSet && (it.elementType == juce::Path::Iterator::lineTo || it.elementType == juce::Path::Iterator::startNewSubPath))
                { firstX = it.x1; firstY = it.y1; firstSet = true; }
            }
            fillPath.lineTo(fillPath.getCurrentPosition().getX(), bottomY);
            fillPath.lineTo(firstX, bottomY);
            fillPath.closeSubPath();
            juce::ColourGradient grad(fillTop, (float)plot.getCentreX(), (float)plot.getY(), fillBottom, (float)plot.getCentreX(), bottomY, false);
            g.setGradientFill(grad);
            g.fillPath(fillPath);
        }
        juce::Path toDraw = p;
        juce::PathStrokeType stroke(strokeWidth);
        if (dashed) { float dashes[] = { 2.0f, 3.0f }; juce::Path dashedPath; stroke.createDashedStroke(dashedPath, p, dashes, 2); toDraw.swapWithPath(dashedPath); }
        g.setColour(strokeColour);
        g.strokePath(toDraw, stroke);
    };

    const juce::Colour inColour   = juce::Colours::white.withAlpha(0.10f);
    const juce::Colour outColour  = getBandColour().withAlpha(0.18f);
    const juce::Colour peakColour = juce::Colours::white.withAlpha(0.22f);

    if (psdNormalizationMode_ == PsdNormalizationMode::ZScore && hasZScoreData())
    {
        if (psdViewMode_ == PsdViewMode::In || psdViewMode_ == PsdViewMode::InOut)
            drawPsdCurveZ(psdFreqZIn_, psdZIn_, inColour, 1.0f, false, true, juce::Colours::white.withAlpha(0.05f), juce::Colours::white.withAlpha(0.01f));
        if (psdViewMode_ == PsdViewMode::Out || psdViewMode_ == PsdViewMode::InOut)
            drawPsdCurveZ(psdFreqZOut_, psdZOut_, outColour, 1.0f, false, false, juce::Colours::transparentWhite, juce::Colours::transparentWhite);
        if (peakHoldEnabled_ && !psdPeakZ_.empty() && psdFreqZOut_.size() == psdPeakZ_.size())
            drawPsdCurveZ(psdFreqZOut_, psdPeakZ_, peakColour, 1.0f, true, false, juce::Colours::transparentWhite, juce::Colours::transparentWhite);
    }
    else
    {
        if (psdViewMode_ == PsdViewMode::In || psdViewMode_ == PsdViewMode::InOut)
            drawPsdCurve(psdFreqIn_, psdDbIn_, inColour, 1.0f, false, true, juce::Colours::white.withAlpha(0.05f), juce::Colours::white.withAlpha(0.01f));
        if (psdViewMode_ == PsdViewMode::Out || psdViewMode_ == PsdViewMode::InOut)
            drawPsdCurve(psdFreqOut_, psdDbOut_, outColour, 1.0f, false, false, juce::Colours::transparentWhite, juce::Colours::transparentWhite);
        if (peakHoldEnabled_ && !psdPeakDb_.empty() && psdFreqOut_.size() == psdPeakDb_.size())
            drawPsdCurve(psdFreqOut_, psdPeakDb_, peakColour, 1.0f, true, false, juce::Colours::transparentWhite, juce::Colours::transparentWhite);
    }

    // Ligne verticale IAF (pic alpha individuel) — uniquement BAND B2 et si une IAF valide est détectée
    if (toolName_.equalsIgnoreCase("BAND B2") && iafDetected_ && iafHz_ > 0.0f)
    {
        const auto plot = getCanvasPlotBounds();
        if (plot.getWidth() > 0 && plot.getHeight() > 0)
        {
            const float x = freqToX(iafHz_);
            juce::Path linePath;
            linePath.startNewSubPath(x, (float)plot.getY());
            linePath.lineTo(x, (float)plot.getBottom());
            juce::PathStrokeType stroke(1.0f);
            float dashes[] = { 2.0f, 4.0f };
            juce::Path dashed;
            stroke.createDashedStroke(dashed, linePath, dashes, 2);
            g.setColour(getBandColour().withAlpha(0.40f));
            g.strokePath(dashed, stroke);

            g.setFont(juce::Font("Courier New", 7.0f, juce::Font::plain));
            g.setColour(getBandColour().withAlpha(0.60f));
            const int labelW = 24;
            const int labelH = 10;
            const int labelX = juce::roundToInt(x) - labelW / 2;
            const int labelY = plot.getY() - labelH - 2;
            g.drawText("IAF", labelX, labelY, labelW, labelH, juce::Justification::centred, true);
        }
    }

    // Overlay de réponse de phase / délai de groupe (modes PHASE / GD), mutuellement exclusifs.
    if (responseOverlayMode_ == ResponseOverlayMode::Phase)
        drawPhaseResponseOverlay(g);
    else if (responseOverlayMode_ == ResponseOverlayMode::GroupDelay)
        drawGroupDelayOverlay(g);

    // Tooltips flottants pour BAND B2 (drag poignées / corps de bande / threshold)
    if (toolName_.equalsIgnoreCase("BAND B2"))
    {
        if (isDraggingHandle_)
            drawHandleTooltip(g);
        else if (isDraggingBand_)
            drawBandMoveTooltip(g);
        else if (isDraggingThreshold_)
            drawThresholdTooltip(g);
    }

    // Sélecteur mode spectre — overlay (IN / OUT / IN+OUT) puis normalisation PSD (ABS / REL)
    {
        const char* labels[] = { "IN", "OUT", "IN+OUT" };
        juce::Font btnFont("Courier New", 7.0f, juce::Font::plain);
        for (int i = 0; i < 3; ++i)
        {
            const auto r = getPsdModeButtonBounds(i).toFloat();
            const bool active = (psdViewMode_ == (i == 0 ? PsdViewMode::In : (i == 1 ? PsdViewMode::Out : PsdViewMode::InOut)));

            const juce::Colour bg = active ? juce::Colour(0xff1e1e1e) : juce::Colours::black.withAlpha(0.6f);
            const juce::Colour border = active ? juce::Colour(0xff2e2e2e) : juce::Colour(0xff1a1a1a);
            const juce::Colour text = active ? juce::Colour(0xffaaaaaa) : juce::Colour(0xff333333);

            g.setColour(bg);
            g.fillRoundedRectangle(r, 2.0f);
            g.setColour(border);
            g.drawRoundedRectangle(r.reduced(0.5f), 2.0f, 1.0f);
            g.setFont(btnFont);
            g.setColour(text);
            g.drawText(labels[i], r.toNearestInt(), juce::Justification::centred, true);
        }
    }

    // Sélecteur peak hold — overlay type DOM absolute (HOLD)
    {
        const auto r = getPeakHoldButtonBounds().toFloat();
        const bool active = peakHoldEnabled_;
        const juce::Colour bg = active ? juce::Colour(0xff1e1e1e) : juce::Colours::black.withAlpha(0.6f);
        const juce::Colour border = active ? juce::Colour(0xff2e2e2e) : juce::Colour(0xff1a1a1a);
        const juce::Colour text = active ? juce::Colour(0xffaaaaaa) : juce::Colour(0xff333333);
        juce::Font btnFont("Courier New", 7.0f, juce::Font::plain);
        g.setColour(bg);
        g.fillRoundedRectangle(r, 2.0f);
        g.setColour(border);
        g.drawRoundedRectangle(r.reduced(0.5f), 2.0f, 1.0f);
        g.setFont(btnFont);
        g.setColour(text);
        g.drawText("HOLD", r.toNearestInt(), juce::Justification::centred, true);
    }

    // Barre d'époques au-dessus du threshold (BAND B2 uniquement)
    const int epochBarH = toolName_.equalsIgnoreCase("BAND B2") ? epochBarHeight : 0;
    if (epochBarH > 0 && currentRecording_ && bandB1ToolIndex_ >= 0 && bounds.getWidth() > 0)
    {
        const int barY = contentTop + canvasH;
        juce::Rectangle<int> epochBarRect(0, barY, bounds.getWidth(), epochBarH);
        g.setColour(juce::Colour(0xff0d0d0d));
        g.fillRect(epochBarRect);

        const auto& flagsList = currentRecording_->bandB2EpochFlags;
        const Recording::BandB2EpochThresholdFlags* bandFlags = nullptr;
        for (const auto& f : flagsList)
            if (f.toolIndex == bandB1ToolIndex_) { bandFlags = &f; break; }
        if (bandFlags && !bandFlags->epochsAboveThreshold.empty())
        {
            const int nEpochs = (int)bandFlags->epochsAboveThreshold.size();
            const float segW = (float)epochBarRect.getWidth() / (float)juce::jmax(1, nEpochs);
            for (int e = 0; e < nEpochs; ++e)
            {
                const int ex = epochBarRect.getX() + juce::roundToInt((float)e * segW);
                const int ew = juce::jmax(1, juce::roundToInt((float)(e + 1) * segW) - ex);
                const bool above = bandFlags->epochsAboveThreshold[(size_t)e];
                g.setColour(above ? juce::Colour(0xffcc4422).withAlpha(0.75f) : juce::Colour(0xff1a1a1a));
                g.fillRect(ex, barY, ew, epochBarH);
            }
        }
        g.setColour(juce::Colour(0xff1e1e1e));
        g.drawHorizontalLine(barY, (float)epochBarRect.getX(), (float)epochBarRect.getRight());
    }

    // Zone 3 — Panneau de contrôle de la bande active
    const int panelY = contentTop + canvasH + epochBarH;
    const int panelH = thrBarHeight;
    if (bounds.getHeight() > panelY)
    {
        const int panelHeightClamped = juce::jmin(panelH, bounds.getHeight() - panelY);
        juce::Rectangle<int> panelBounds(0, panelY, bounds.getWidth(), panelHeightClamped);

        // Fond
        g.setColour(juce::Colour(0xff0a0a0a));
        g.fillRect(panelBounds);

        // Couleur de la bande active (ou gris neutre)
        juce::Colour activeCol = juce::Colour(0xff303030);
        if (currentRecording_ && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
            activeCol = getBandColourForToolIndex(bandB1ToolIndex_);

        // Border-top 1 px avec alpha 13 %
        g.setColour(activeCol.withAlpha(0.13f));
        g.fillRect(panelBounds.getX(), panelBounds.getY(), panelBounds.getWidth(), 1);

        // Contenu
        const int innerX = panelBounds.getX() + 12;
        const int innerW = panelBounds.getWidth() - 24;
        const int innerY = panelBounds.getY();
        const int innerH = panelBounds.getHeight();

        if (getBandCount() == 0)
        {
            juce::Font msgFont("Courier New", 10.0f, juce::Font::plain);
            msgFont.setExtraKerningFactor(0.2f);
            g.setFont(msgFont);
            g.setColour(juce::Colour(0xff2a2a2a));

            juce::Rectangle<int> msgBounds(innerX, innerY, innerW, innerH);
            g.drawText("AUCUNE BANDE \u2014 CLIQUEZ SUR LE GRAPHIQUE POUR EN CREER UNE",
                       msgBounds,
                       juce::Justification::centred,
                       true);
        }
        // Sinon : les contrôles (knob THR, etc.) sont gérés via resized() / composants enfants.

        // Le reste sous le panneau garde le fond fenêtre
        if (bounds.getHeight() > panelY + panelHeightClamped)
        {
            g.setColour(windowBg);
            g.fillRect(0,
                       panelY + panelHeightClamped,
                       bounds.getWidth(),
                       bounds.getHeight() - panelY - panelHeightClamped);
        }
    }

    g.restoreState();
}

void BandB1Window::ContentComponent::resized()
{
    if (thrSlider_ && thrLabel_)
    {
        const int epochBarH = toolName_.equalsIgnoreCase("BAND B2") ? epochBarHeight : 0;
        const int barY = customTitleBarHeight + secondBandHeight + canvasMainHeight + epochBarH;
        const auto barBounds = juce::Rectangle<int>(0, barY, getWidth(), thrBarHeight);
        const int padX = 24;
        const int labelW = 44;
        const int labelH = 24;
        const int gapAfterLabel = 14;
        const int sliderSize = 50;
        const int blockGap = 20;
        const int baselineBlockW = 140;

        const int centerY = barBounds.getY() + barBounds.getHeight() / 2;
        int barLeft = barBounds.getX() + padX;
        if (psdBaselineLabel_ && psdBaselineStartEditor_ && psdBaselineEndEditor_)
        {
            psdBaselineLabel_->setBounds(barLeft, centerY - 11, 72, 22);
            psdBaselineLabel_->setVisible(true);
            psdBaselineStartEditor_->setBounds(barLeft + 74, centerY - 11, 30, 22);
            psdBaselineStartEditor_->setVisible(true);
            psdBaselineEndEditor_->setBounds(barLeft + 106, centerY - 11, 30, 22);
            psdBaselineEndEditor_->setVisible(true);
            barLeft += baselineBlockW + blockGap;
        }
        thrLabel_->setBounds(barLeft,
                             centerY - labelH / 2,
                             labelW,
                             labelH);
        thrLabel_->setVisible(true);
        thrSlider_->setBounds(barLeft + labelW + gapAfterLabel,
                              centerY - sliderSize / 2,
                              sliderSize,
                              sliderSize);
        thrSlider_->setVisible(true);

        int rightX = barLeft + labelW + gapAfterLabel + sliderSize;
        if (thrValueLabel_)
        {
            const int valueW = 44;
            const int valueH = 18;
            const int percentH = 10;
            const int hintH = 10;
            thrValueLabel_->setBounds(rightX + 6, centerY - valueH - percentH / 2, valueW, valueH);
            thrValueLabel_->setVisible(true);
            if (thrPercentLabel_)
            {
                thrPercentLabel_->setBounds(rightX + 6, centerY - percentH / 2, valueW, percentH);
                if (currentRecording_ && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
                    updateThrLabelsFromValue(currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].thresholdDb);
            }
            if (thrZModeHintLabel_)
            {
                thrZModeHintLabel_->setBounds(rightX + 6, centerY + percentH / 2, 160, hintH);
                thrZModeHintLabel_->setVisible(toolName_.equalsIgnoreCase("BAND B2") && psdNormalizationMode_ == PsdNormalizationMode::ZScore);
            }
            rightX += 6 + valueW;
        }
        const int labelH22 = 22;
        const int comboH = 22;

        if (thresholdModeLabel_ && thresholdModeCombo_)
        {
            rightX += blockGap;
            const int modeLabelW = 100;
            const int comboW = 150;
            thresholdModeLabel_->setBounds(rightX, centerY - labelH22 / 2, modeLabelW, labelH22);
            thresholdModeLabel_->setVisible(true);
            thresholdModeCombo_->setBounds(rightX + modeLabelW + 8, centerY - comboH / 2, comboW, comboH);
            thresholdModeCombo_->setVisible(true);
            rightX += modeLabelW + 8 + comboW;

            auto* w = findParentComponentOfClass<BandB1Window>();
            if (w && w->getBandB2ThresholdMode)
            {
                auto mode = w->getBandB2ThresholdMode();
                thresholdModeCombo_->setSelectedId(static_cast<int>(mode) + 1, juce::dontSendNotification);
            }
        }

        // LOW SLOPE + gap 6 px + HIGH SLOPE : blocs plus larges pour éviter le crop (marge autour du cercle 32 px)
        if (orderLowKnob_ && orderHighKnob_)
        {
            rightX += blockGap;
            const int orderKnobGap = 6;
            const int knobW = OrderLKnob::knobDiameter;
            const int knobH = 54;
            const int firstBlockW = 48;
            const int barH = thrBarHeight;
            const int knobTop = barBounds.getY() + (barH - knobH) / 2;
            orderLowKnob_->setBounds(rightX + (firstBlockW - knobW) / 2, knobTop, knobW, knobH);
            orderLowKnob_->setVisible(true);
            rightX += firstBlockW + orderKnobGap;
            orderHighKnob_->setBounds(rightX + (firstBlockW - knobW) / 2, knobTop, knobW, knobH);
            orderHighKnob_->setVisible(true);
            rightX += firstBlockW;

            if (currentRecording_ && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
            {
                const auto& t = currentRecording_->appliedTools[(size_t)bandB1ToolIndex_];
                const juce::Colour bandCol = getBandColour();
                orderLowKnob_->setValue(juce::jlimit(1, 8, t.orderLow));
                orderLowKnob_->setBandColour(bandCol);
                orderHighKnob_->setValue(juce::jlimit(1, 8, t.orderHigh));
                orderHighKnob_->setBandColour(bandCol);
                if (iafButton_) iafButton_->setBandColour(bandCol);
                if (iafToBandButton_) iafToBandButton_->setBandColour(bandCol);
                if (iafValueLabel_)
                    iafValueLabel_->setColour(juce::Label::textColourId, bandCol);
            }
        }

        // IAF controls (bouton IAF, valeur et bouton →BAND) — uniquement BAND B2
        if (toolName_.equalsIgnoreCase("BAND B2") && iafButton_ && iafToBandButton_)
        {
            const int iafBtnW = 34;
            const int iafBtnH = 16;
            const int iafGap = 10;
            const int iafBlockGap = 12;

            const int iafBtnX = rightX + iafBlockGap;
            const int iafBtnY = centerY - iafBtnH / 2;
            iafButton_->setBounds(iafBtnX, iafBtnY, iafBtnW, iafBtnH);
            iafButton_->setVisible(true);

            const int iafToBandW = 38;
            const int iafToBandH = 14;
            const int iafToBandX = iafBtnX;
            const int iafToBandY = iafBtnY + iafBtnH + 4;
            iafToBandButton_->setBounds(iafToBandX, iafToBandY, iafToBandW, iafToBandH);
            iafToBandButton_->setVisible(true);

            if (iafValueLabel_ && iafValueSubLabel_)
            {
                const int valX = iafBtnX + iafBtnW + iafGap;
                const int valY = iafBtnY - 2;
                iafValueLabel_->setBounds(valX, valY, 80, 14);
                iafValueSubLabel_->setBounds(valX, valY + 10, 80, 10);
                iafValueLabel_->setVisible(iafDetected_);
                iafValueSubLabel_->setVisible(iafDetected_);
            }
        }
    }
}

juce::Rectangle<int> BandB1Window::ContentComponent::getCanvasBounds() const
{
    const int top = customTitleBarHeight + secondBandHeight;
    return juce::Rectangle<int>(0, top, getWidth(), canvasMainHeight);
}

juce::Rectangle<int> BandB1Window::ContentComponent::getCanvasPlotBounds() const
{
    const auto canvas = getCanvasBounds();
    return juce::Rectangle<int>(
        canvas.getX() + canvasMarginLeft,
        canvas.getY() + canvasMarginTop,
        canvas.getWidth() - canvasMarginLeft - canvasMarginRight,
        canvas.getHeight() - canvasMarginTop - canvasMarginBottom
    );
}

juce::Rectangle<int> BandB1Window::ContentComponent::getPresetButtonBounds(int index) const
{
    if (index < 0 || index >= 5) return {};
    const int presetStartX = secondBandLeftPad + (int)getBandLabelWidth() + bandSeparatorMargin + bandSeparatorWidth + bandSeparatorMargin;
    const int totalW = presetButtonW * 5 + presetButtonGap * 4;
    const int startY = customTitleBarHeight + (secondBandHeight - presetButtonH) / 2;
    return juce::Rectangle<int>(presetStartX + index * (presetButtonW + presetButtonGap), startY, presetButtonW, presetButtonH);
}

int BandB1Window::ContentComponent::getPresetIndexAt(int x, int y) const
{
    if (y < customTitleBarHeight || y >= customTitleBarHeight + secondBandHeight)
        return -1;
    for (int i = 0; i < 5; ++i)
        if (getPresetButtonBounds(i).contains(x, y))
            return i;
    return -1;
}

static int getPillsAndButtonsTotalWidth(int bandCount)
{
    int w = (bandCount > 0) ? (bandCount * bandPillSize + (bandCount - 1) * bandPillGap) : 0;
    if (bandCount >= 1)
        w += bandPillGap + addBandButtonSize;  // bouton × (suppression)
    if (bandCount < maxBands)
        w += bandPillGap + addBandButtonSize;  // bouton + (ajout)
    w += bandSeparatorMargin + bandSeparatorWidth + bandSeparatorMargin;  // séparateur avant ON/BYP
    w += onBypButtonW;  // bouton ON/BYP
    return w;
}

juce::Rectangle<int> BandB1Window::ContentComponent::getTypeFilterButtonBounds(int index) const
{
    if (index < 0 || index > 2) return {};
    const int nBands = getBandCount();
    const int pillsTotalW = getPillsAndButtonsTotalWidth(nBands);
    const int separatorBlockW = bandSeparatorMargin + bandSeparatorWidth + bandSeparatorMargin;
    const int typeTotalW = typeFilterBtnW * 3 + typeFilterBtnGap * 2;
    const int startX = getWidth() - typeFilterRightPad - pillsTotalW - separatorBlockW - typeTotalW;
    const int y = customTitleBarHeight + (secondBandHeight - typeFilterBtnH) / 2;
    return juce::Rectangle<int>(startX + index * (typeFilterBtnW + typeFilterBtnGap), y, typeFilterBtnW, typeFilterBtnH);
}

int BandB1Window::ContentComponent::getTypeFilterIndexAt(int x, int y) const
{
    if (y < customTitleBarHeight || y >= customTitleBarHeight + secondBandHeight)
        return -1;
    for (int i = 0; i < 3; ++i)
        if (getTypeFilterButtonBounds(i).contains(x, y))
            return i;
    return -1;
}

int BandB1Window::ContentComponent::getFilterDesignIndex() const
{
    if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return 0;
    const juce::String d = currentRecording_->appliedTools[bandB1ToolIndex_].filterDesign.toUpperCase();
    if (d == "BES") return 1;
    if (d == "CHE") return 2;
    return 0; // BUT par défaut
}

juce::Colour BandB1Window::ContentComponent::getBandColour() const
{
    const float center = (bandFreqLow_ + bandFreqHigh_) * 0.5f;
    int best = 0;
    float bestDist = 1e9f;
    for (int i = 0; i < 5; ++i)
    {
        float pc = (bandB1Presets[i].freqLow + bandB1Presets[i].freqHigh) * 0.5f;
        float dist = std::abs(pc - center);
        if (dist < bestDist) { bestDist = dist; best = i; }
    }
    return bandB1Presets[best].colour;
}

int BandB1Window::ContentComponent::getBandCount() const
{
    if (!currentRecording_) return 0;
    int n = 0;
    for (const auto& t : currentRecording_->appliedTools)
        if (t.name.equalsIgnoreCase(toolName_)) ++n;
    return n;
}

int BandB1Window::ContentComponent::getBandToolIndexAt(int pillIndex) const
{
    if (!currentRecording_ || pillIndex < 0) return -1;
    int idx = 0;
    for (int i = 0; i < (int)currentRecording_->appliedTools.size(); ++i)
    {
        if (currentRecording_->appliedTools[i].name.equalsIgnoreCase(toolName_))
        {
            if (idx == pillIndex) return i;
            ++idx;
        }
    }
    return -1;
}

juce::Rectangle<int> BandB1Window::ContentComponent::getBandPillBounds(int pillIndex) const
{
    if (pillIndex < 0 || pillIndex >= getBandCount()) return {};
    const int nBands = getBandCount();
    const int typeTotalW = typeFilterBtnW * 3 + typeFilterBtnGap * 2;
    const int separatorBlockW = bandSeparatorMargin + bandSeparatorWidth + bandSeparatorMargin;
    const int typeStartX = getWidth() - typeFilterRightPad - getPillsAndButtonsTotalWidth(nBands) - separatorBlockW - typeTotalW;
    const int pillsStartX = typeStartX + typeTotalW + separatorBlockW;
    const int pillY = customTitleBarHeight + (secondBandHeight - bandPillSize) / 2;
    return juce::Rectangle<int>(pillsStartX + pillIndex * (bandPillSize + bandPillGap), pillY, bandPillSize, bandPillSize);
}

int BandB1Window::ContentComponent::getBandPillIndexAt(int x, int y) const
{
    if (y < customTitleBarHeight || y >= customTitleBarHeight + secondBandHeight)
        return -1;
    const int n = getBandCount();
    for (int i = 0; i < n; ++i)
        if (getBandPillBounds(i).contains(x, y))
            return i;
    return -1;
}

juce::Colour BandB1Window::ContentComponent::getBandColourForToolIndex(int toolIndex) const
{
    if (!currentRecording_ || toolIndex < 0 || toolIndex >= (int)currentRecording_->appliedTools.size())
        return bandB1Presets[0].colour;
    const auto& t = currentRecording_->appliedTools[toolIndex];
    float low = t.freqLow, high = t.freqHigh;
    if (low <= 0.0f && high <= 0.0f) return bandB1Presets[0].colour;
    const float center = (low + high) * 0.5f;
    int best = 0;
    float bestDist = 1e9f;
    for (int i = 0; i < 5; ++i)
    {
        float pc = (bandB1Presets[i].freqLow + bandB1Presets[i].freqHigh) * 0.5f;
        float dist = std::abs(pc - center);
        if (dist < bestDist) { bestDist = dist; best = i; }
    }
    return bandB1Presets[best].colour;
}

void BandB1Window::ContentComponent::updateThrLabelsFromValue(float thresholdDb)
{
    const float clamped = juce::jlimit(-68.0f, kThresholdDbMax, thresholdDb);
    if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
    {
        auto* w = findParentComponentOfClass<BandB1Window>();
        if (thrValueLabel_ && w && w->getBandB2ThresholdPercent && bandB1ToolIndex_ >= 0)
        {
            const float pct = w->getBandB2ThresholdPercent(bandB1ToolIndex_);
            if (pct >= 0.0f)
            {
                thrValueLabel_->setText(juce::String(pct, 1) + " %", juce::dontSendNotification);
                if (thrPercentLabel_) thrPercentLabel_->setVisible(false);
                return;
            }
        }
    }
    if (thrValueLabel_)
        thrValueLabel_->setText(juce::String(juce::roundToInt(clamped)) + " dB", juce::dontSendNotification);
    if (thrZModeHintLabel_)
        thrZModeHintLabel_->setVisible(toolName_.equalsIgnoreCase("BAND B2") && psdNormalizationMode_ == PsdNormalizationMode::ZScore);
    if (thrPercentLabel_)
    {
        if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
        {
            auto* w = findParentComponentOfClass<BandB1Window>();
            if (w && w->getBandB2ThresholdPercent && bandB1ToolIndex_ >= 0)
            {
                const float pct = w->getBandB2ThresholdPercent(bandB1ToolIndex_);
                if (pct >= 0.0f)
                {
                    thrPercentLabel_->setText("= " + juce::String(pct, 1) + "%", juce::dontSendNotification);
                    thrPercentLabel_->setVisible(true);
                    return;
                }
            }
        }
        thrPercentLabel_->setVisible(false);
    }
}

void BandB1Window::ContentComponent::updateThrSliderRangeAndValue()
{
    if (!thrSlider_ || !currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;
    const auto& t = currentRecording_->appliedTools[(size_t)bandB1ToolIndex_];
    auto* w = findParentComponentOfClass<BandB1Window>();

    if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
    {
        thrSlider_->setRange(0.0, 100.0, 0.1);
        float pct = (w && w->getBandB2ThresholdPercent) ? w->getBandB2ThresholdPercent(bandB1ToolIndex_) : 0.0f;
        if (pct < 0.0f) pct = 0.0f;
        thrSlider_->setValue((double)juce::jlimit(0.0f, 100.0f, pct), juce::dontSendNotification);
    }
    else if (psdNormalizationMode_ == PsdNormalizationMode::ZScore)
    {
        thrSlider_->setRange(-68.0, (double)kThresholdDbMax, 0.5);
        thrSlider_->setValue((double)juce::jlimit(-68.0f, kThresholdDbMax, t.thresholdDb), juce::dontSendNotification);
    }
    else
    {
        const double sliderDbMax = (double)juce::jmax(displayDbMax_, kThresholdDbMax);
        thrSlider_->setRange((double)displayDbMin_, sliderDbMax, 0.5);
        thrSlider_->setValue((double)juce::jlimit(displayDbMin_, (float)sliderDbMax, t.thresholdDb), juce::dontSendNotification);
    }
    updateThrLabelsFromValue(t.thresholdDb);
}

void BandB1Window::ContentComponent::syncStateFromCurrentBand()
{
    if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;
    const auto& t = currentRecording_->appliedTools[bandB1ToolIndex_];
    bypass_ = (t.order == 0);
    if (t.freqLow > 0.0f || t.freqHigh > 0.0f)
    {
        bandFreqLow_ = t.freqLow;
        bandFreqHigh_ = t.freqHigh;
    }
    if (toolName_.equalsIgnoreCase("BAND B2") && thrSlider_)
        updateThrSliderRangeAndValue();
    else if (thrSlider_)
    {
        thrSlider_->setValue(juce::jlimit(-68.0, (double)kThresholdDbMax, (double)t.thresholdDb), juce::dontSendNotification);
        updateThrLabelsFromValue(t.thresholdDb);
    }
    if (orderLowKnob_ && orderHighKnob_ && toolName_.equalsIgnoreCase("BAND B2"))
    {
        const juce::Colour bandCol = getBandColour();
        orderLowKnob_->setValue(juce::jlimit(1, 8, t.orderLow));
        orderLowKnob_->setBandColour(bandCol);
        orderHighKnob_->setValue(juce::jlimit(1, 8, t.orderHigh));
        orderHighKnob_->setBandColour(bandCol);
    }
}

juce::Rectangle<int> BandB1Window::ContentComponent::getRemoveBandButtonBounds() const
{
    if (getBandCount() < 1) return {};
    const int nBands = getBandCount();
    const int typeTotalW = typeFilterBtnW * 3 + typeFilterBtnGap * 2;
    const int separatorBlockW = bandSeparatorMargin + bandSeparatorWidth + bandSeparatorMargin;
    const int typeStartX = getWidth() - typeFilterRightPad - getPillsAndButtonsTotalWidth(nBands) - separatorBlockW - typeTotalW;
    const int pillsStartX = typeStartX + typeTotalW + separatorBlockW;
    const int removeX = pillsStartX + nBands * (bandPillSize + bandPillGap);
    const int removeY = customTitleBarHeight + (secondBandHeight - addBandButtonSize) / 2;
    return juce::Rectangle<int>(removeX, removeY, addBandButtonSize, addBandButtonSize);
}

juce::Rectangle<int> BandB1Window::ContentComponent::getAddBandButtonBounds() const
{
    if (getBandCount() >= maxBands) return {};
    const int nBands = getBandCount();
    const int typeTotalW = typeFilterBtnW * 3 + typeFilterBtnGap * 2;
    const int separatorBlockW = bandSeparatorMargin + bandSeparatorWidth + bandSeparatorMargin;
    const int typeStartX = getWidth() - typeFilterRightPad - getPillsAndButtonsTotalWidth(nBands) - separatorBlockW - typeTotalW;
    const int pillsStartX = typeStartX + typeTotalW + separatorBlockW;
    const int addX = pillsStartX + nBands * (bandPillSize + bandPillGap)
        + (nBands >= 1 ? (bandPillGap + addBandButtonSize) : 0);
    const int addY = customTitleBarHeight + (secondBandHeight - addBandButtonSize) / 2;
    return juce::Rectangle<int>(addX, addY, addBandButtonSize, addBandButtonSize);
}

bool BandB1Window::ContentComponent::hitTestAddBandButton(int x, int y) const
{
    return getAddBandButtonBounds().contains(x, y);
}

bool BandB1Window::ContentComponent::hitTestRemoveBandButton(int x, int y) const
{
    return getRemoveBandButtonBounds().contains(x, y);
}

juce::Rectangle<int> BandB1Window::ContentComponent::getOnBypButtonBounds() const
{
    const int x = getWidth() - typeFilterRightPad - onBypButtonW;
    const int y = customTitleBarHeight + (secondBandHeight - onBypButtonH) / 2;
    return juce::Rectangle<int>(x, y, onBypButtonW, onBypButtonH);
}

bool BandB1Window::ContentComponent::hitTestOnBypButton(int x, int y) const
{
    return getOnBypButtonBounds().contains(x, y);
}

juce::Rectangle<int> BandB1Window::ContentComponent::getPsdModeButtonBounds(int index) const
{
    if (index < 0 || index > 2) return {};
    const auto plot = getCanvasPlotBounds();
    const int left = plot.getX() + 6; // left = 38 + 6
    const int top = plot.getY() + 4;  // top = canvasTop + 14 + 4
    static constexpr int w = 22;
    static constexpr int h = 12;
    static constexpr int gap = 2;
    return juce::Rectangle<int>(left + index * (w + gap), top, w, h);
}

int BandB1Window::ContentComponent::getPsdModeButtonIndexAt(int x, int y) const
{
    for (int i = 0; i < 3; ++i)
        if (getPsdModeButtonBounds(i).contains(x, y))
            return i;
    return -1;
}

juce::Rectangle<int> BandB1Window::ContentComponent::getPsdNormalizationButtonBounds(int index) const
{
    if (index < 0 || index > 2) return {};
    const int presetGroupRight = getPresetButtonBounds(4).getRight();
    const int normGroupStartX = presetGroupRight + bandSeparatorMargin + bandSeparatorWidth + bandSeparatorMargin;
    const int normY = customTitleBarHeight + (secondBandHeight - normBtnH) / 2;
    return juce::Rectangle<int>(normGroupStartX + index * normBtnW, normY, normBtnW, normBtnH);
}

int BandB1Window::ContentComponent::getPsdNormalizationButtonIndexAt(int x, int y) const
{
    for (int i = 0; i < 3; ++i)
    {
        if (!getPsdNormalizationButtonBounds(i).contains(x, y))
            continue;
        if (i == 2 && !hasZScoreData())
            return -1;  // Z désactivé : pas de clic
        return i;
    }
    return -1;
}

juce::Rectangle<int> BandB1Window::ContentComponent::getPeakHoldButtonBounds() const
{
    const auto plot = getCanvasPlotBounds();
    static constexpr int w = 28;
    static constexpr int h = 12;
    const int top = plot.getY() + 4;          // même top que les boutons IN/OUT/IN+OUT
    const int rightPad = 12 + 12;             // right = 12 + 12 px
    const int x = plot.getRight() - rightPad - w;
    return juce::Rectangle<int>(x, top, w, h);
}

bool BandB1Window::ContentComponent::hitTestPeakHoldButton(int x, int y) const
{
    return getPeakHoldButtonBounds().contains(x, y);
}

bool BandB1Window::ContentComponent::hitTestBandHandle(int x, int y, int& toolIndexOut, bool& isLeftOut) const
{
    toolIndexOut = -1;
    isLeftOut = false;

    if (!currentRecording_)
        return false;

    if (!toolName_.equalsIgnoreCase("BAND B2"))
        return false;

    const auto plot = getCanvasPlotBounds();
    if (!plot.contains(x, y))
        return false;

    const float plotTop = (float)plot.getY();
    const float plotBottom = (float)plot.getBottom();
    const float handleW = 5.0f;
    const float handleH = 48.0f;
    const float plotHeight = plotBottom - plotTop;
    const float handleTop = plotTop + 0.5f * (plotHeight - handleH);

    const float fx = (float)x;
    const float fy = (float)y;

    for (int toolIdx = 0; toolIdx < (int)currentRecording_->appliedTools.size(); ++toolIdx)
    {
        const auto& t = currentRecording_->appliedTools[(size_t)toolIdx];
        if (!t.name.equalsIgnoreCase(toolName_))
            continue;

        const float lowHz = t.freqLow;
        const float highHz = t.freqHigh;
        if (!(lowHz > 0.0f && highHz > lowHz))
            continue;

        const float x1 = freqToX(lowHz);
        const float x2 = freqToX(highHz);
        const float left = juce::jmin(x1, x2);
        const float right = juce::jmax(x1, x2);
        const float w = right - left;
        if (w <= 0.5f)
            continue;

        const juce::Rectangle<float> leftBounds(left - handleW * 0.5f, handleTop, handleW, handleH);
        const juce::Rectangle<float> rightBounds(right - handleW * 0.5f, handleTop, handleW, handleH);

        if (leftBounds.contains(fx, fy))
        {
            toolIndexOut = toolIdx;
            isLeftOut = true;
            return true;
        }
        if (rightBounds.contains(fx, fy))
        {
            toolIndexOut = toolIdx;
            isLeftOut = false;
            return true;
        }
    }

    return false;
}

bool BandB1Window::ContentComponent::hitTestBandBody(int x, int y, int& toolIndexOut) const
{
    toolIndexOut = -1;

    if (!currentRecording_)
        return false;

    if (!toolName_.equalsIgnoreCase("BAND B2"))
        return false;

    const auto plot = getCanvasPlotBounds();
    if (!plot.contains(x, y))
        return false;

    const float plotTop = (float)plot.getY();
    const float plotBottom = (float)plot.getBottom();
    const float fy = (float)y;

    float bestW = 1e9f;

    for (int toolIdx = 0; toolIdx < (int)currentRecording_->appliedTools.size(); ++toolIdx)
    {
        const auto& t = currentRecording_->appliedTools[(size_t)toolIdx];
        if (!t.name.equalsIgnoreCase(toolName_))
            continue;

        const float lowHz = t.freqLow;
        const float highHz = t.freqHigh;
        if (!(lowHz > 0.0f && highHz > lowHz))
            continue;

        const float x1 = freqToX(lowHz);
        const float x2 = freqToX(highHz);
        const float left = juce::jmin(x1, x2);
        const float right = juce::jmax(x1, x2);
        const float w = right - left;
        if (w <= 0.5f)
            continue;

        if (fy < plotTop || fy > plotBottom)
            continue;

        if ((float)x >= left && (float)x <= right)
        {
            if (w < bestW)
            {
                bestW = w;
                toolIndexOut = toolIdx;
            }
        }
    }

    return (toolIndexOut >= 0);
}

static bool isPointNearLineY(float yPoint, float yLine, float tolerance)
{
    return std::abs(yPoint - yLine) <= tolerance;
}

static bool isPointBetweenX(float xPoint, float x1, float x2)
{
    return xPoint >= x1 && xPoint <= x2;
}

/** Plafond dB pour le threshold : au-delà de dbMax_ affichage, le signal peut monter plus haut. */
const float kThresholdDbMax = 96.0f;
static float clampThresholdDb(float v)
{
    return juce::jlimit(-68.0f, kThresholdDbMax, v);
}

void BandB1Window::ContentComponent::applyPsdBaselineFromEditors()
{
    if (!psdBaselineStartEditor_ || !psdBaselineEndEditor_) return;
    auto* w = findParentComponentOfClass<BandB1Window>();
    if (!w || !w->onPsdBaselineChanged) return;
    double startSec = psdBaselineStartEditor_->getText().getDoubleValue();
    double endSec = psdBaselineEndEditor_->getText().getDoubleValue();
    if (currentRecording_ && currentRecording_->totalDuration > 0.0)
    {
        startSec = juce::jlimit(0.0, currentRecording_->totalDuration, startSec);
        endSec = juce::jlimit(0.0, currentRecording_->totalDuration, endSec);
    }
    if (endSec <= startSec) endSec = startSec + 1.0;
    w->onPsdBaselineChanged(startSec, endSec);
}

void BandB1Window::ContentComponent::setRecording(Recording* rec)
{
    currentRecording_ = rec;
    if (psdBaselineStartEditor_ && psdBaselineEndEditor_ && rec && toolName_.equalsIgnoreCase("BAND B2"))
    {
        const double start = rec->psdBaselineStartSec >= 0.0 ? rec->psdBaselineStartSec : 0.0;
        const double end = rec->psdBaselineEndSec > start ? rec->psdBaselineEndSec : (rec->totalDuration > 0.0 ? rec->totalDuration : 30.0);
        psdBaselineStartEditor_->setText(juce::String(start, 1), juce::dontSendNotification);
        psdBaselineEndEditor_->setText(juce::String(end, 1), juce::dontSendNotification);
    }
    if (currentRecording_ && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
    {
        const auto& t = currentRecording_->appliedTools[bandB1ToolIndex_];
        bypass_ = (t.order == 0);
        if (t.freqLow > 0.0f || t.freqHigh > 0.0f)
        {
            bandFreqLow_ = t.freqLow;
            bandFreqHigh_ = t.freqHigh;
        }
    }
}

BandB1Window::ContentComponent::HitResult BandB1Window::ContentComponent::getHit(int mx, int my) const
{
    HitResult result;

    if (!currentRecording_ || !toolName_.equalsIgnoreCase("BAND B2"))
        return result;

    const auto plot = getCanvasPlotBounds();
    const float plotTop = (float)plot.getY();
    const float plotBottom = (float)plot.getBottom();
    const float plotLeft = (float)plot.getX();
    const float plotRight = (float)plot.getRight();

    const float fx = (float)mx;
    const float fy = (float)my;

    auto inYBand = [&](float y) { return y >= plotTop && y <= plotBottom; };

    // Parcourt les bandes en ordre inverse (plus récente en premier)
    for (int toolIdx = (int)currentRecording_->appliedTools.size() - 1; toolIdx >= 0; --toolIdx)
    {
        const auto& t = currentRecording_->appliedTools[(size_t)toolIdx];
        if (!t.name.equalsIgnoreCase(toolName_))
            continue;

        const float lowHz = t.freqLow;
        const float highHz = t.freqHigh;
        if (!(lowHz > 0.0f && highHz > lowHz))
            continue;

        const float xLow = freqToX(lowHz);
        const float xHigh = freqToX(highHz);
        const float left = juce::jmin(xLow, xHigh);
        const float right = juce::jmax(xLow, xHigh);
        if (right - left <= 0.5f)
            continue;

        // Threshold (priorité au-dessus du corps pour la ligne THR) — Y en dB (ABS) ou % (REL)
        {
            float thrY;
            if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
            {
                auto* w = findParentComponentOfClass<BandB1Window>();
                if (w && w->getBandB2ThresholdPercent)
                {
                    const float pct = w->getBandB2ThresholdPercent(toolIdx);
                    thrY = (pct >= 0.0f) ? percentToY(pct) : dbToYWithRange(clampThresholdDb(t.thresholdDb), displayDbMin_, displayDbMax_);
                }
                else
                    thrY = dbToYWithRange(clampThresholdDb(t.thresholdDb), displayDbMin_, displayDbMax_);
            }
            else
                thrY = dbToYWithRange(clampThresholdDb(t.thresholdDb), displayDbMin_, displayDbMax_);
            if (std::abs(fy - thrY) < 5.0f && fx >= left && fx <= right)
            {
                result.type = HitResult::Type::Threshold;
                result.toolIndex = toolIdx;
                return result;
            }
        }

        // Move (corps de bande) — prioritaire sur les poignées pour que le déplacement garde la même largeur
        const float handleMargin = 8.0f;
        if (fx >= left + handleMargin && fx <= right - handleMargin && inYBand(fy))
        {
            result.type = HitResult::Type::Move;
            result.toolIndex = toolIdx;
            return result;
        }

        // Poignée gauche (bord gauche uniquement)
        if (std::abs(fx - left) < handleMargin && inYBand(fy))
        {
            result.type = HitResult::Type::Left;
            result.toolIndex = toolIdx;
            return result;
        }

        // Poignée droite (bord droit uniquement)
        if (std::abs(fx - right) < handleMargin && inYBand(fy))
        {
            result.type = HitResult::Type::Right;
            result.toolIndex = toolIdx;
            return result;
        }
    }

    // Aucune bande : clic dans le canvas pour créer
    if (fx >= plotLeft && fx <= plotRight && inYBand(fy))
    {
        result.type = HitResult::Type::Create;
        result.toolIndex = -1;
    }

    return result;
}

void BandB1Window::ContentComponent::applyBypassToRecording()
{
    if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;
    auto& t = currentRecording_->appliedTools[bandB1ToolIndex_];
    t.order = bypass_ ? 0 : 1;
    if (auto* w = findParentComponentOfClass<BandB1Window>())
        if (w->onParameterChanged) w->onParameterChanged();
}

void BandB1Window::ContentComponent::applyPresetToBandOrCreate(int presetIndex)
{
    if (presetIndex < 0 || presetIndex >= 5 || !currentRecording_)
        return;
    const float low = bandB1Presets[presetIndex].freqLow;
    const float high = bandB1Presets[presetIndex].freqHigh;

    const bool hasBand = (bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size());
    if (hasBand)
    {
        auto& t = currentRecording_->appliedTools[bandB1ToolIndex_];
        t.freqLow = low;
        t.freqHigh = high;
        t.orderLow = juce::jlimit(1, 8, bandB1Presets[presetIndex].orderLow);
        t.orderHigh = juce::jlimit(1, 8, bandB1Presets[presetIndex].orderHigh);
        syncStateFromCurrentBand();
    }

    bandFreqLow_ = low;
    bandFreqHigh_ = high;
    if (auto* w = findParentComponentOfClass<BandB1Window>())
    {
        if (hasBand && w->onParameterChanged) w->onParameterChanged();
    }
    repaint();
}

float BandB1Window::ContentComponent::getMaxFreqHz() const
{
    switch (freqMode_)
    {
        case FrequencyMode::Research: return 120.0f; // mode RESEARCH
        case FrequencyMode::iEEG:     return 500.0f; // mode iEEG
        case FrequencyMode::Scalp:
        default:                      return 80.0f;  // mode SCALP (par défaut)
    }
}

float BandB1Window::ContentComponent::freqToX(float f) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginLeft = (float)plot.getX();
    const float width = (float)plot.getWidth();
    const float minF = minFreqHz_;
    const float maxF = getMaxFreqHz();

    if (f <= 0.0f)
        f = minF;
    if (f < minF)
        f = minF;
    if (f > maxF)
        f = maxF;

    const float num = std::log10(f / minF);
    const float den = std::log10(maxF / minF);
    if (den <= 0.0f)
        return marginLeft;

    const float t = num / den; // 0..1
    return marginLeft + t * width;
}

float BandB1Window::ContentComponent::xToFreq(float x) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginLeft = (float)plot.getX();
    const float width = (float)plot.getWidth();
    const float minF = minFreqHz_;
    const float maxF = getMaxFreqHz();

    if (width <= 0.0f)
        return minF;

    float t = (x - marginLeft) / width;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    const float ratio = maxF / minF;
    return minF * std::pow(ratio, t);
}

float BandB1Window::ContentComponent::dbToY(float db) const
{
    return dbToYWithRange(db, dbMin_, dbMax_);
}

float BandB1Window::ContentComponent::dbToYWithRange(float db, float rangeMin, float rangeMax) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginTop = (float)plot.getY();
    const float height = (float)plot.getHeight();

    float d = db;
    if (d > rangeMax) d = rangeMax;
    if (d < rangeMin) d = rangeMin;

    const float range = rangeMax - rangeMin;
    if (range <= 0.0f)
        return marginTop;

    const float t = (rangeMax - d) / range; // 0..1, 0 = haut, 1 = bas
    return marginTop + t * height;
}

void BandB1Window::ContentComponent::drawPhaseResponseOverlay(juce::Graphics& g)
{
    if (!currentRecording_ || currentRecording_->sampleRate <= 0.0)
        return;

    const auto plot = getCanvasPlotBounds();
    const float plotTop = (float)plot.getY();
    const float plotBottom = (float)plot.getBottom();
    const float plotHeight = plotBottom - plotTop;
    if (plotHeight <= 0.0f)
        return;

    const double sampleRate = currentRecording_->sampleRate;

    // Impulsion pour approximer la réponse de phase totale de la cascade de bandes actives.
    const int fftSize = 4096;
    std::vector<float> impulse(fftSize, 0.0f);
    impulse[0] = 1.0f;

    // Appliquer en cascade tous les BAND Bx actifs de ce type de fenêtre (BAND B1 ou BAND B2).
    for (const auto& t : currentRecording_->appliedTools)
    {
        if (!t.name.equalsIgnoreCase(toolName_))
            continue;
        if (t.order == 0 || t.freqLow <= 0.0f || t.freqHigh <= t.freqLow)
            continue;

        const double center = (double)(t.freqLow + t.freqHigh) * 0.5;
        const double bandwidth = (double)(t.freqHigh - t.freqLow);
        const double q = (bandwidth > 0.0) ? (center / bandwidth) : 1.0;

        juce::IIRFilter filter;
        filter.setCoefficients(juce::IIRCoefficients::makeBandPass(sampleRate, center, q));
        for (auto& s : impulse)
            s = filter.processSingleSampleRaw(s);
    }

    auto spectrum = SignalProcessor::calculateFFTComplex(impulse, fftSize);
    if (spectrum.empty())
        return;

    const int n = (int)spectrum.size() * 2; // FFT length
    const float minF = minFreqHz_;
    const float maxF = getMaxFreqHz();

    auto phaseDegToY = [&](float phaseDeg) -> float
    {
        const float phaseMax = 180.0f;
        const float phaseMin = -180.0f;
        float p = juce::jlimit(phaseMin, phaseMax, phaseDeg);
        const float t = (phaseMax - p) / (phaseMax - phaseMin); // 0 = haut (+180), 1 = bas (-180)
        return plotTop + t * plotHeight;
    };

    juce::Path phasePath;
    bool started = false;

    for (int bin = 0; bin < (int)spectrum.size(); ++bin)
    {
        const float f = (float)bin * (float)sampleRate / (float)n;
        if (f < minF || f > maxF)
            continue;

        const auto c = spectrum[(size_t)bin];
        if (std::abs(c) < 1e-6f)
            continue;

        const float phaseRad = std::atan2(std::imag(c), std::real(c));
        const float phaseDeg = juce::radiansToDegrees(phaseRad);

        const float x = freqToX(f);
        const float y = phaseDegToY(phaseDeg);

        if (!started)
        {
            phasePath.startNewSubPath(x, y);
            started = true;
        }
        else
        {
            phasePath.lineTo(x, y);
        }
    }

    if (started)
    {
        juce::PathStrokeType stroke(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        const float dashes[] = { 4.0f, 4.0f };
        juce::Path dashed;
        stroke.createDashedStroke(dashed, phasePath, dashes, 2);

        g.setColour(juce::Colours::white.withAlpha(0.25f));
        g.strokePath(dashed, juce::PathStrokeType(1.0f));
    }

    // Graduations Y secondaires sur le bord droit : +180°, +90°, 0°, -90°, -180°
    const int labelX = plot.getRight() + 4;
    juce::Font labelFont("Courier New", 7.0f, juce::Font::plain);
    g.setFont(labelFont);

    auto drawPhaseLabel = [&](const juce::String& text, float phaseDeg)
    {
        const float y = phaseDegToY(phaseDeg);
        const int textH = 10;
        juce::Rectangle<int> r(labelX, (int)(y - textH * 0.5f), 40, textH);
        g.setColour(juce::Colours::white.withAlpha(0.20f));
        g.drawText(text, r, juce::Justification::centredLeft, true);
    };

    drawPhaseLabel("+180°", 180.0f);
    drawPhaseLabel("+90°", 90.0f);
    drawPhaseLabel("0°", 0.0f);
    drawPhaseLabel("-90°", -90.0f);
    drawPhaseLabel("-180°", -180.0f);
}

void BandB1Window::ContentComponent::drawGroupDelayOverlay(juce::Graphics& g)
{
    if (!currentRecording_ || currentRecording_->sampleRate <= 0.0)
        return;

    const auto plot = getCanvasPlotBounds();
    const float plotTop = (float)plot.getY();
    const float plotBottom = (float)plot.getBottom();
    const float plotHeight = plotBottom - plotTop;
    if (plotHeight <= 0.0f)
        return;

    const double sampleRate = currentRecording_->sampleRate;

    // Vérifier les bandes actives et zero-phase
    bool anyActive = false;
    bool allZeroPhase = true;
    for (const auto& t : currentRecording_->appliedTools)
    {
        if (!t.name.equalsIgnoreCase(toolName_))
            continue;
        if (t.order == 0 || t.freqLow <= 0.0f || t.freqHigh <= t.freqLow)
            continue;
        anyActive = true;
        if (!t.zeroPhase)
            allZeroPhase = false;
    }
    if (!anyActive)
        return;

    const int fftSize = 4096;
    std::vector<float> impulse(fftSize, 0.0f);
    impulse[0] = 1.0f;

    if (!allZeroPhase)
    {
        // Appliquer en cascade tous les BAND Bx actifs (même modèle que pour la phase).
        for (const auto& t : currentRecording_->appliedTools)
        {
            if (!t.name.equalsIgnoreCase(toolName_))
                continue;
            if (t.order == 0 || t.freqLow <= 0.0f || t.freqHigh <= t.freqLow)
                continue;

            const double center = (double)(t.freqLow + t.freqHigh) * 0.5;
            const double bandwidth = (double)(t.freqHigh - t.freqLow);
            const double q = (bandwidth > 0.0) ? (center / bandwidth) : 1.0;

            juce::IIRFilter filter;
            filter.setCoefficients(juce::IIRCoefficients::makeBandPass(sampleRate, center, q));
            for (auto& s : impulse)
                s = filter.processSingleSampleRaw(s);
        }
    }

    auto spectrum = SignalProcessor::calculateFFTComplex(impulse, fftSize);
    if (spectrum.empty())
        return;

    const int numFreqs = (int)spectrum.size();
    const int n = numFreqs * 2; // FFT length
    const float minF = minFreqHz_;
    const float maxF = getMaxFreqHz();

    // Phase non dépliée pour tous les bins
    std::vector<float> phase(numFreqs, 0.0f);
    for (int k = 0; k < numFreqs; ++k)
    {
        const auto c = spectrum[(size_t)k];
        phase[(size_t)k] = std::atan2(std::imag(c), std::real(c));
    }

    // Dépliage simple de la phase pour assurer la continuité
    for (int k = 1; k < numFreqs; ++k)
    {
        float dp = phase[(size_t)k] - phase[(size_t)(k - 1)];
        if (dp > juce::MathConstants<float>::pi)
            phase[(size_t)k] -= 2.0f * juce::MathConstants<float>::pi;
        else if (dp < -juce::MathConstants<float>::pi)
            phase[(size_t)k] += 2.0f * juce::MathConstants<float>::pi;
    }

    std::vector<float> gdMs(numFreqs, 0.0f);
    float maxGdMs = 0.0f;
    const double deltaOmega = 2.0 * juce::MathConstants<double>::pi / (double)n; // rad/sample

    if (!allZeroPhase)
    {
        // Différences finies centrées : GD ≈ -dφ/dω (en samples), converti en ms.
        for (int k = 1; k < numFreqs - 1; ++k)
        {
            const float f = (float)k * (float)sampleRate / (float)n;
            if (f < minF || f > maxF)
                continue;

            const float dphi = phase[(size_t)(k + 1)] - phase[(size_t)(k - 1)];
            const double gdSamples = -(double)dphi / (2.0 * deltaOmega);
            double gdMsVal = gdSamples * 1000.0 / sampleRate;
            if (gdMsVal < 0.0)
                gdMsVal = 0.0;

            gdMs[(size_t)k] = (float)gdMsVal;
            if (gdMsVal > (double)maxGdMs)
                maxGdMs = (float)gdMsVal;
        }

        // Bords : recopier les voisins
        if (numFreqs >= 2)
        {
            gdMs[0] = gdMs[1];
            gdMs[(size_t)(numFreqs - 1)] = gdMs[(size_t)(numFreqs - 2)];
        }
    }

    // Si toutes les bandes actives sont zero-phase, courbe horizontale à 0 ms.
    if (allZeroPhase)
        maxGdMs = 0.0f;

    const float axisMaxMs = (maxGdMs > 0.0f ? maxGdMs * 1.2f : 1.0f);

    auto gdMsToY = [&](float gdValMs) -> float
    {
        float v = juce::jlimit(0.0f, axisMaxMs, gdValMs);
        const float t = (axisMaxMs > 0.0f) ? (v / axisMaxMs) : 0.0f; // 0 = 0 ms (haut), 1 = max (bas)
        return plotTop + t * plotHeight;
    };

    juce::Path gdPath;
    bool started = false;

    for (int k = 0; k < numFreqs; ++k)
    {
        const float f = (float)k * (float)sampleRate / (float)n;
        if (f < minF || f > maxF)
            continue;

        const float gdVal = allZeroPhase ? 0.0f : gdMs[(size_t)k];
        const float x = freqToX(f);
        const float y = gdMsToY(gdVal);

        if (!started)
        {
            gdPath.startNewSubPath(x, y);
            started = true;
        }
        else
        {
            gdPath.lineTo(x, y);
        }
    }

    if (started)
    {
        juce::PathStrokeType stroke(1.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        const float dashes[] = { 4.0f, 4.0f };
        juce::Path dashed;
        stroke.createDashedStroke(dashed, gdPath, dashes, 2);

        juce::Colour gdColour(0xffe10000); // #ffe100 avec alpha appliqué ensuite
        gdColour = juce::Colour::fromRGB(0xff, 0xe1, 0x00);
        g.setColour(gdColour.withAlpha(0.25f));
        g.strokePath(dashed, juce::PathStrokeType(1.0f));
    }

    // Labels Y sur le bord droit : 0 ms, milieu, max
    const int labelX = plot.getRight() + 4;
    juce::Font labelFont("Courier New", 7.0f, juce::Font::plain);
    g.setFont(labelFont);

    auto drawGdLabel = [&](const juce::String& text, float msVal)
    {
        const float y = gdMsToY(msVal);
        const int textH = 10;
        juce::Rectangle<int> r(labelX, (int)(y - textH * 0.5f), 46, textH);
        g.setColour(juce::Colours::white.withAlpha(0.20f));
        g.drawText(text, r, juce::Justification::centredLeft, true);
    };

    drawGdLabel("0 ms", 0.0f);
    if (axisMaxMs > 0.0f)
    {
        const float midMs = axisMaxMs * 0.5f;
        const float topMs = axisMaxMs;
        drawGdLabel(juce::String(midMs, 1) + " ms", midMs);
        drawGdLabel(juce::String(topMs, 1) + " ms", topMs);
    }
}

void BandB1Window::ContentComponent::drawHandleTooltip(juce::Graphics& g)
{
    if (!currentRecording_ || draggingHandleToolIndex_ < 0 || draggingHandleToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;

    const auto& t = currentRecording_->appliedTools[(size_t)draggingHandleToolIndex_];
    const float freqHz = draggingHandleIsLeft_ ? t.freqLow : t.freqHigh;
    if (!(freqHz > 0.0f))
        return;

    const auto canvas = getCanvasBounds();
    const float canvasTop = (float)canvas.getY();

    // Position horizontale : x = freqToX(f)
    const float x = freqToX(freqHz);

    // Texte fréquence
    juce::String freqText;
    if (freqHz < 10.0f)
        freqText = juce::String(freqHz, 2) + " Hz";
    else if (freqHz < 100.0f)
        freqText = juce::String(freqHz, 1) + " Hz";
    else
        freqText = juce::String((int)std::round(freqHz)) + " Hz";

    // Texte période
    const double periodMs = 1000.0 / (double)freqHz;
    juce::String periodText = "T=" + juce::String(periodMs, 1) + "ms";

    juce::Font freqFont("Courier New", 9.0f, juce::Font::bold);
    juce::Font periodFont("Courier New", 7.0f, juce::Font::plain);

    const int paddingH = 4;
    const int paddingV = 3;

    const int line1W = (int)freqFont.getStringWidth(freqText);
    const int line2W = (int)periodFont.getStringWidth(periodText);
    const int textW = juce::jmax(line1W, line2W);
    const int line1H = (int)freqFont.getHeight();
    const int line2H = (int)periodFont.getHeight();
    const int textH = line1H + line2H;

    const int boxW = textW + paddingH * 2;
    const int boxH = textH + paddingV * 2;

    // y cible : 165 px depuis le top du canvas, moins hauteur tooltip et 6 px
    const float targetY = canvasTop + 165.0f - (float)boxH - 6.0f;

    const float boxX = x - (float)boxW * 0.5f;
    const float boxY = targetY;

    juce::Rectangle<float> boxRect(boxX, boxY, (float)boxW, (float)boxH);

    // Fond + bord
    g.setColour(juce::Colour::fromFloatRGBA(17.0f / 255.0f, 17.0f / 255.0f, 17.0f / 255.0f, 0.92f));
    g.fillRoundedRectangle(boxRect, 3.0f);

    const juce::Colour bandCol = getBandColourForToolIndex(draggingHandleToolIndex_);
    g.setColour(bandCol.withAlpha(0.60f));
    g.drawRoundedRectangle(boxRect, 3.0f, 1.0f);

    // Texte
    g.setColour(bandCol);
    g.setFont(freqFont);
    const int textStartX = (int)(boxRect.getX() + paddingH);
    int textY = (int)(boxRect.getY() + paddingV);
    g.drawText(freqText, textStartX, textY, textW, line1H, juce::Justification::centredLeft, true);

    g.setColour(juce::Colour::fromRGB(0x66, 0x66, 0x66));
    g.setFont(periodFont);
    textY += line1H;
    g.drawText(periodText, textStartX, textY, textW, line2H, juce::Justification::centredLeft, true);
}

void BandB1Window::ContentComponent::drawBandMoveTooltip(juce::Graphics& g)
{
    if (!currentRecording_ || draggingBandToolIndex_ < 0 || draggingBandToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;

    const auto& t = currentRecording_->appliedTools[(size_t)draggingBandToolIndex_];
    const float lowHz = t.freqLow;
    const float highHz = t.freqHigh;
    if (!(lowHz > 0.0f && highHz > lowHz))
        return;

    const auto canvas = getCanvasBounds();
    const float canvasTop = (float)canvas.getY();

    const float centerHz = 0.5f * (lowHz + highHz);
    const float x = freqToX(centerHz);

    auto fmtHz = [](float hz) -> juce::String
    {
        if (hz < 10.0f)
            return juce::String(hz, 2);
        if (hz < 100.0f)
            return juce::String(hz, 1);
        return juce::String((int)std::round(hz));
    };

    const juce::String enDash = juce::String::fromUTF8("\xe2\x80\x93"); // –

    // Ligne 1 : "low–high Hz"
    juce::String freqRangeText = fmtHz(lowHz) + enDash + fmtHz(highHz) + " Hz";

    // Ligne 2 : "bw Xhz" (bande passante)
    const float bwHz = highHz - lowHz;
    juce::String bwText;
    if (bwHz < 10.0f)
        bwText = "bw " + juce::String(bwHz, 2) + "hz";
    else if (bwHz < 100.0f)
        bwText = "bw " + juce::String(bwHz, 1) + "hz";
    else
        bwText = "bw " + juce::String((int)std::round(bwHz)) + "hz";

    juce::Font line1Font("Courier New", 9.0f, juce::Font::bold);
    juce::Font line2Font("Courier New", 7.0f, juce::Font::plain);

    const int paddingH = 4;
    const int paddingV = 3;

    const int line1W = (int)line1Font.getStringWidth(freqRangeText);
    const int line2W = (int)line2Font.getStringWidth(bwText);
    const int textW = juce::jmax(line1W, line2W);
    const int line1H = (int)line1Font.getHeight();
    const int line2H = (int)line2Font.getHeight();
    const int textH = line1H + line2H;

    const int boxW = textW + paddingH * 2;
    const int boxH = textH + paddingV * 2;

    const float targetY = canvasTop + 165.0f - (float)boxH - 6.0f;
    const float boxX = x - (float)boxW * 0.5f;
    const float boxY = targetY;

    juce::Rectangle<float> boxRect(boxX, boxY, (float)boxW, (float)boxH);

    // Fond + bord
    g.setColour(juce::Colour::fromFloatRGBA(17.0f / 255.0f, 17.0f / 255.0f, 17.0f / 255.0f, 0.92f));
    g.fillRoundedRectangle(boxRect, 3.0f);

    const juce::Colour bandCol = getBandColourForToolIndex(draggingBandToolIndex_);
    g.setColour(bandCol.withAlpha(0.60f));
    g.drawRoundedRectangle(boxRect, 3.0f, 1.0f);

    // Texte
    g.setColour(bandCol);
    g.setFont(line1Font);
    const int textStartX = (int)(boxRect.getX() + paddingH);
    int textY = (int)(boxRect.getY() + paddingV);
    g.drawText(freqRangeText, textStartX, textY, textW, line1H, juce::Justification::centredLeft, true);

    g.setColour(juce::Colour::fromRGB(0x66, 0x66, 0x66));
    g.setFont(line2Font);
    textY += line1H;
    g.drawText(bwText, textStartX, textY, textW, line2H, juce::Justification::centredLeft, true);
}

void BandB1Window::ContentComponent::drawThresholdTooltip(juce::Graphics& g)
{
    if (!currentRecording_ || draggingThresholdToolIndex_ < 0 || draggingThresholdToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;

    const auto& t = currentRecording_->appliedTools[(size_t)draggingThresholdToolIndex_];
    const float lowHz = t.freqLow;
    const float highHz = t.freqHigh;
    if (!(lowHz > 0.0f && highHz > lowHz))
        return;

    const float centerHz = 0.5f * (lowHz + highHz);
    const float x = freqToX(centerHz);
    float yLine;
    juce::String text;
    if (psdNormalizationMode_ == PsdNormalizationMode::Relative)
    {
        auto* w = findParentComponentOfClass<BandB1Window>();
        if (w && w->getBandB2ThresholdPercent)
        {
            const float pct = w->getBandB2ThresholdPercent(draggingThresholdToolIndex_);
            yLine = (pct >= 0.0f) ? percentToY(pct) : dbToYWithRange(clampThresholdDb(t.thresholdDb), displayDbMin_, displayDbMax_);
            text = (pct >= 0.0f) ? (juce::String(pct, 1) + " %") : (juce::String(clampThresholdDb(t.thresholdDb), 1) + " dB");
        }
        else
        {
            yLine = dbToYWithRange(clampThresholdDb(t.thresholdDb), displayDbMin_, displayDbMax_);
            text = juce::String(clampThresholdDb(t.thresholdDb), 1) + " dB";
        }
    }
    else
    {
        const float thrDb = clampThresholdDb(t.thresholdDb);
        yLine = dbToYWithRange(thrDb, displayDbMin_, displayDbMax_);
        text = juce::String(thrDb, 1) + " dB";
    }

    juce::Font font("Courier New", 9.0f, juce::Font::bold);

    const int paddingH = 4;
    const int paddingV = 3;

    const int textW = (int)font.getStringWidth(text);
    const int textH = (int)font.getHeight();

    const int boxW = textW + paddingH * 2;
    const int boxH = textH + paddingV * 2;

    // Positionné juste au-dessus de la ligne de threshold, centré sur la bande
    const float boxX = x - (float)boxW * 0.5f;
    const float boxY = yLine - (float)boxH - 6.0f;

    juce::Rectangle<float> boxRect(boxX, boxY, (float)boxW, (float)boxH);

    // Fond + bord
    g.setColour(juce::Colour::fromFloatRGBA(17.0f / 255.0f, 17.0f / 255.0f, 17.0f / 255.0f, 0.92f));
    g.fillRoundedRectangle(boxRect, 3.0f);

    const juce::Colour bandCol = getBandColourForToolIndex(draggingThresholdToolIndex_);
    g.setColour(bandCol.withAlpha(0.60f));
    g.drawRoundedRectangle(boxRect, 3.0f, 1.0f);

    // Texte
    g.setColour(bandCol);
    g.setFont(font);
    const int textStartX = (int)(boxRect.getX() + paddingH);
    const int textY = (int)(boxRect.getY() + paddingV);
    g.drawText(text, textStartX, textY, textW, textH, juce::Justification::centredLeft, true);
}

void BandB1Window::ContentComponent::showBandRangeEditor(int toolIndex)
{
    if (!currentRecording_ || toolIndex < 0 || toolIndex >= (int)currentRecording_->appliedTools.size())
        return;

    const auto& t = currentRecording_->appliedTools[(size_t)toolIndex];
    if (!(t.freqLow > 0.0f && t.freqHigh > t.freqLow))
        return;

    // Détruire l'éditeur précédent s'il existe
    bandRangeEditor_.reset();
    bandRangeEditorToolIndex_ = toolIndex;

    const float xLow = freqToX(t.freqLow);
    const float xHigh = freqToX(t.freqHigh);
    const float cx = 0.5f * (xLow + xHigh);

    const auto canvas = getCanvasBounds();
    const int w = 65;
    const int h = 18;
    const int x = (int)(cx - w * 0.5f);
    const int y = canvas.getY() + 20; // Légèrement au-dessus de la bande

    auto editor = std::make_unique<juce::TextEditor>();
    editor->setBounds(x, y, w, h);
    editor->setJustification(juce::Justification::centred);
    editor->setIndents(0, 0);
    editor->setBorder(juce::BorderSize<int>(0));
    editor->setMultiLine(false);
    editor->setEscapeAndReturnKeysConsumed(false);

    const juce::Colour bg(0xff111111);
    const juce::Colour bandCol = getBandColourForToolIndex(toolIndex);

    editor->setColour(juce::TextEditor::backgroundColourId, bg);
    editor->setColour(juce::TextEditor::outlineColourId, bandCol);
    editor->setColour(juce::TextEditor::textColourId, bandCol);
    editor->setFont(juce::Font("Courier New", 9.0f, juce::Font::bold));

    // Valeur initiale "low–high" en Hz (sans suffixe "Hz" dans l'input)
    auto fmtHz = [](float hz) -> juce::String
    {
        if (hz < 10.0f)
            return juce::String(hz, 2);
        if (hz < 100.0f)
            return juce::String(hz, 1);
        return juce::String((int)std::round(hz));
    };
    const juce::String enDash = juce::String::fromUTF8("\xe2\x80\x93"); // –
    const juce::String initial = fmtHz(t.freqLow) + enDash + fmtHz(t.freqHigh);

    editor->setText(initial, juce::dontSendNotification);
    editor->selectAll();
    editor->addListener(this);

    bandRangeEditor_ = std::move(editor);
    addAndMakeVisible(*bandRangeEditor_);
    bandRangeEditor_->grabKeyboardFocus();
    repaint();
}

void BandB1Window::ContentComponent::applyBandRangeEditor(bool applyChanges)
{
    if (!bandRangeEditor_)
        return;

    const int toolIndex = bandRangeEditorToolIndex_;
    auto editor = std::move(bandRangeEditor_);
    bandRangeEditorToolIndex_ = -1;

    if (!applyChanges || !currentRecording_ || toolIndex < 0 || toolIndex >= (int)currentRecording_->appliedTools.size())
    {
        editor.reset();
        repaint();
        return;
    }

    auto& t = currentRecording_->appliedTools[(size_t)toolIndex];

    juce::String text = editor->getText().trim();
    editor.reset();

    if (text.isEmpty())
    {
        repaint();
        return;
    }

    // Supporte "-" ou "–" comme séparateur
    int sepIndex = text.indexOfChar('-');
    if (sepIndex < 0)
        sepIndex = text.indexOfChar((juce_wchar)0x2013); // en dash

    if (sepIndex <= 0 || sepIndex >= text.length() - 1)
    {
        repaint();
        return;
    }

    juce::String lowStr = text.substring(0, sepIndex).trim();
    juce::String highStr = text.substring(sepIndex + 1).trim();

    double lowHz = lowStr.getDoubleValue();
    double highHz = highStr.getDoubleValue();
    if (!(lowHz > 0.0 && highHz > lowHz))
    {
        repaint();
        return;
    }

    const double sampleRate = currentRecording_->sampleRate;
    const float maxF = getMaxFreqHz();
    const float nyquist = (sampleRate > 0.0) ? (float)(sampleRate * 0.5) : maxF;
    const float maxHigh = std::min(maxF, nyquist);

    const float minBandwidth = 0.5f;

    float low = (float)lowHz;
    float high = (float)highHz;

    if (high - low < minBandwidth)
        high = low + minBandwidth;

    low = juce::jlimit(0.5f, maxHigh - minBandwidth, low);
    high = juce::jlimit(low + minBandwidth, maxHigh, high);

    t.freqLow = low;
    t.freqHigh = high;

    if (bandB1ToolIndex_ == toolIndex)
    {
        bandFreqLow_ = t.freqLow;
        bandFreqHigh_ = t.freqHigh;
    }

    if (auto* w = findParentComponentOfClass<BandB1Window>())
        if (w->onParameterChanged) w->onParameterChanged();

    repaint();
}

void BandB1Window::ContentComponent::showBandContextMenu(int toolIndex, juce::Point<int> screenPos)
{
    if (!currentRecording_ || toolIndex < 0 || toolIndex >= (int)currentRecording_->appliedTools.size())
        return;

    juce::PopupMenu m;
    m.addItem(1, "Solo cette bande");
    m.addItem(2, "Lier a la suivante");  // Lier à la suivante (sans accent)
    m.addItem(3, "Delier");              // Délier (sans accent)
    m.addSeparator();
    m.addItem(4, "Preset Alpha (8\u201313 Hz)");
    m.addItem(5, "Preset Theta (4\u20138 Hz)");
    m.addItem(6, "Preset Delta (0.5-4 Hz)");
    m.addSeparator();
    m.addItem(7, "Parametres par defaut"); // Paramètres par défaut (sans accents)
    m.addItem(8, "Supprimer la bande");

    juce::PopupMenu::Options opts;
    juce::Rectangle<int> target(screenPos.x, screenPos.y, 120, 1);
    opts = opts.withTargetScreenArea(target)
               .withMinimumWidth(120);

    m.showMenuAsync(opts, [this, toolIndex](int result)
    {
        if (!currentRecording_ || toolIndex < 0 || toolIndex >= (int)currentRecording_->appliedTools.size())
            return;

        using juce::String;

        if (result == 1) // Solo cette bande
        {
            for (auto& t : currentRecording_->appliedTools)
                if (t.name.equalsIgnoreCase(toolName_))
                    t.solo = false;
            currentRecording_->appliedTools[(size_t)toolIndex].solo = true;
        }
        else if (result == 2) // Lier à la suivante
        {
            int nextIdx = -1;
            for (int i = toolIndex + 1; i < (int)currentRecording_->appliedTools.size(); ++i)
            {
                if (currentRecording_->appliedTools[(size_t)i].name.equalsIgnoreCase(toolName_))
                {
                    nextIdx = i;
                    break;
                }
            }
            if (nextIdx >= 0)
            {
                currentRecording_->appliedTools[(size_t)toolIndex].linked = true;
                currentRecording_->appliedTools[(size_t)nextIdx].linked = true;
            }
        }
        else if (result == 3) // Délier
        {
            currentRecording_->appliedTools[(size_t)toolIndex].linked = false;
        }
        else if (result == 4) // Preset Alpha (8–13 Hz) — mêmes orderLow/orderHigh que le bouton α
        {
            auto& t = currentRecording_->appliedTools[(size_t)toolIndex];
            const int idx = 2; // alpha
            t.freqLow = bandB1Presets[idx].freqLow;
            t.freqHigh = bandB1Presets[idx].freqHigh;
            t.orderLow = juce::jlimit(1, 8, bandB1Presets[idx].orderLow);
            t.orderHigh = juce::jlimit(1, 8, bandB1Presets[idx].orderHigh);
        }
        else if (result == 5) // Preset Theta (4–8 Hz) — mêmes orderLow/orderHigh que le bouton θ
        {
            auto& t = currentRecording_->appliedTools[(size_t)toolIndex];
            const int idx = 1; // theta
            t.freqLow = bandB1Presets[idx].freqLow;
            t.freqHigh = bandB1Presets[idx].freqHigh;
            t.orderLow = juce::jlimit(1, 8, bandB1Presets[idx].orderLow);
            t.orderHigh = juce::jlimit(1, 8, bandB1Presets[idx].orderHigh);
        }
        else if (result == 6) // Preset Delta (0.5–4 Hz) — mêmes orderLow/orderHigh que le bouton δ
        {
            auto& t = currentRecording_->appliedTools[(size_t)toolIndex];
            const int idx = 0; // delta
            t.freqLow = bandB1Presets[idx].freqLow;
            t.freqHigh = bandB1Presets[idx].freqHigh;
            t.orderLow = juce::jlimit(1, 8, bandB1Presets[idx].orderLow);
            t.orderHigh = juce::jlimit(1, 8, bandB1Presets[idx].orderHigh);
        }
        else if (result == 7) // Paramètres par défaut
        {
            auto& t = currentRecording_->appliedTools[(size_t)toolIndex];
            t.orderLow = 2;
            t.orderHigh = 2;
            t.gain = 0.0f;
            t.filterDesign = "BUT";
            t.zeroPhase = false;
            t.thresholdDb = -30.0f;
            t.mix = 100.0f;
            t.solo = false;
            t.linked = false;
        }
        else if (result == 8) // Supprimer la bande
        {
            // Logique similaire au bouton "×"
            std::vector<int> bandIndices;
            for (int i = 0; i < (int)currentRecording_->appliedTools.size(); ++i)
                if (currentRecording_->appliedTools[i].name.equalsIgnoreCase(toolName_))
                    bandIndices.push_back(i);

            int currentPillIndex = -1;
            for (int i = 0; i < (int)bandIndices.size(); ++i)
                if (bandIndices[i] == toolIndex) { currentPillIndex = i; break; }

            if (currentPillIndex >= 0)
            {
                currentRecording_->appliedTools.erase(currentRecording_->appliedTools.begin() + toolIndex);
                const int newCount = (int)bandIndices.size() - 1;
                if (newCount == 0)
                {
                    bandB1ToolIndex_ = -1;
                }
                else
                {
                    const int newPos = (currentPillIndex == 0) ? 0 : currentPillIndex - 1;
                    const int oldIdx = bandIndices[newPos];
                    bandB1ToolIndex_ = (oldIdx < toolIndex) ? oldIdx : oldIdx - 1;
                    syncStateFromCurrentBand();
                }

                if (auto* w = findParentComponentOfClass<BandB1Window>())
                {
                    if (w->onParameterChanged) w->onParameterChanged();
                    if (w->onBandListChanged) w->onBandListChanged();
                }

                repaint();
                return;
            }
        }

        // Clamp presets et défauts dans la plage valide, mettre à jour bande active
        if (result >= 1 && result <= 7)
        {
            auto& t = currentRecording_->appliedTools[(size_t)toolIndex];

            const double sampleRate = currentRecording_->sampleRate;
            const float maxF = getMaxFreqHz();
            const float nyquist = (sampleRate > 0.0) ? (float)(sampleRate * 0.5) : maxF;
            const float maxHigh = std::min(maxF, nyquist);
            const float minBandwidth = 0.5f;

            if (t.freqHigh - t.freqLow < minBandwidth)
                t.freqHigh = t.freqLow + minBandwidth;

            t.freqLow = juce::jlimit(0.5f, maxHigh - minBandwidth, t.freqLow);
            t.freqHigh = juce::jlimit(t.freqLow + minBandwidth, maxHigh, t.freqHigh);

            if (bandB1ToolIndex_ == toolIndex)
            {
                bandFreqLow_ = t.freqLow;
                bandFreqHigh_ = t.freqHigh;
            }

            if (auto* w = findParentComponentOfClass<BandB1Window>())
                if (w->onParameterChanged) w->onParameterChanged();

            repaint();
        }
    });
}

float BandB1Window::ContentComponent::yToDb(float y) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginTop = (float)plot.getY();
    const float height = (float)plot.getHeight();

    if (height <= 0.0f)
        return dbMin_;

    float t = (y - marginTop) / height;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    const float range = dbMax_ - dbMin_;
    return dbMax_ - t * range;
}

float BandB1Window::ContentComponent::percentToY(float percent) const
{
    // Échelle fixe 0..100 % pour threshold / tooltip ; la courbe utilise percentToYWithRange(displayPercentMin_, displayPercentMax_).
    return percentToYWithRange(percent, 0.0f, 100.0f);
}

float BandB1Window::ContentComponent::percentToYWithRange(float percent, float rangeMin, float rangeMax) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginTop = (float)plot.getY();
    const float height = (float)plot.getHeight();
    if (height <= 0.0f) return marginTop;
    float p = percent;
    if (p > rangeMax) p = rangeMax;
    if (p < rangeMin) p = rangeMin;
    const float range = rangeMax - rangeMin;
    if (range <= 0.0f) return marginTop;
    const float t = (p - rangeMin) / range;  // 0..1, 0 = min, 1 = max ; haut = 100%
    return marginTop + height * (1.0f - t);
}

float BandB1Window::ContentComponent::yToPercent(float y) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginTop = (float)plot.getY();
    const float height = (float)plot.getHeight();
    if (height <= 0.0f) return 0.0f;
    float t = (y - marginTop) / height;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return (1.0f - t) * 100.0f;  // haut = 100 %, bas = 0 %
}

float BandB1Window::ContentComponent::zToY(float z) const
{
    return zToYWithRange(z, displayZMin_, displayZMax_);
}

float BandB1Window::ContentComponent::zToYWithRange(float z, float rangeMin, float rangeMax) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginTop = (float)plot.getY();
    const float height = (float)plot.getHeight();
    if (height <= 0.0f) return marginTop;
    float zc = z;
    if (zc > rangeMax) zc = rangeMax;
    if (zc < rangeMin) zc = rangeMin;
    const float range = rangeMax - rangeMin;
    if (range <= 0.0f) return marginTop;
    const float t = (zc - rangeMin) / range;
    return marginTop + height * (1.0f - t);  // z max = haut
}

float BandB1Window::ContentComponent::yToZ(float y) const
{
    const auto plot = getCanvasPlotBounds();
    const float marginTop = (float)plot.getY();
    const float height = (float)plot.getHeight();
    if (height <= 0.0f) return 0.0f;
    float t = (y - marginTop) / height;
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    return zMax_ - t * (zMax_ - zMin_);
}

void BandB1Window::ContentComponent::setPsdViewMode(PsdViewMode m)
{
    if (psdViewMode_ != m)
    {
        psdViewMode_ = m;
        repaint();
    }
}

void BandB1Window::ContentComponent::triggerIafDetection()
{
    if (!toolName_.equalsIgnoreCase("BAND B2") || !iafButton_)
        return;

    iafButton_->setState(IafButton::State::Computing);
    iafDetected_ = false;
    iafDetectionFailed_ = false;
    iafHz_ = 0.0f;
    iafPowerDb_ = 0.0f;
    if (iafValueLabel_) iafValueLabel_->setVisible(false);
    if (iafValueSubLabel_) iafValueSubLabel_->setVisible(false);
    if (iafToBandButton_) iafToBandButton_->setEnabled(false);

    float iafHz = 0.0f, iafDb = 0.0f;
    const bool ok = computeIafFromCurrentPsd(iafHz, iafDb);
    if (!ok)
    {
        iafButton_->setState(IafButton::State::Failure);
        iafDetected_ = false;
        iafDetectionFailed_ = true;
        repaint();
        return;
    }

    iafHz_ = iafHz;
    iafPowerDb_ = iafDb;
    iafDetected_ = true;
    iafDetectionFailed_ = false;
    iafButton_->setState(IafButton::State::Success);

    if (iafValueLabel_)
    {
        juce::String txt = juce::String(iafHz_, 1) + " Hz";
        iafValueLabel_->setText(txt, juce::dontSendNotification);
        iafValueLabel_->setVisible(true);
    }
    if (iafValueSubLabel_)
        iafValueSubLabel_->setVisible(true);
    if (iafToBandButton_)
        iafToBandButton_->setEnabled(true);

    repaint();
}

bool BandB1Window::ContentComponent::computeIafFromCurrentPsd(float& iafHzOut, float& iafPowerDbOut) const
{
    // Utilise la PSD OUT actuelle (dB) pour détecter le pic alpha individuel dans [7.5, 13.5] Hz.
    if (psdFreqOut_.empty() || psdFreqOut_.size() != psdDbOut_.size())
        return false;

    std::vector<float> freqs;
    std::vector<float> vals;
    freqs.reserve(psdFreqOut_.size());
    vals.reserve(psdDbOut_.size());

    for (size_t i = 0; i < psdFreqOut_.size(); ++i)
    {
        const float f = psdFreqOut_[i];
        if (f >= 7.5f && f <= 13.5f)
        {
            freqs.push_back(f);
            vals.push_back(psdDbOut_[i]);
        }
    }

    if (freqs.size() < 3)
        return false;

    const size_t n = freqs.size();
    const float sigmaHz = 0.5f;
    const float twoSigma2 = 2.0f * sigmaHz * sigmaHz;

    std::vector<float> smooth(n);
    for (size_t j = 0; j < n; ++j)
    {
        double num = 0.0;
        double den = 0.0;
        const float fj = freqs[j];
        for (size_t i = 0; i < n; ++i)
        {
            const float df = freqs[i] - fj;
            if (std::abs(df) > 3.0f * sigmaHz)
                continue;
            const float w = std::exp(-(df * df) / twoSigma2);
            num += (double)w * (double)vals[i];
            den += (double)w;
        }
        smooth[j] = (den > 0.0) ? (float)(num / den) : vals[j];
    }

    size_t idxMax = 0;
    float maxVal = smooth[0];
    for (size_t i = 1; i < n; ++i)
    {
        if (smooth[i] > maxVal)
        {
            maxVal = smooth[i];
            idxMax = i;
        }
    }

    double sum = 0.0;
    int count = 0;
    for (size_t i = 0; i < n; ++i)
    {
        if (i == idxMax) continue;
        sum += (double)smooth[i];
        ++count;
    }
    if (count <= 0)
        return false;

    const float baselineDb = (float)(sum / (double)count);
    const float diffDb = maxVal - baselineDb;
    if (diffDb < 3.0f)
        return false;

    iafHzOut = freqs[idxMax];
    iafPowerDbOut = maxVal;
    return true;
}

void BandB1Window::ContentComponent::startIafBandAnimation(float newLowHz, float newHighHz)
{
    if (!currentRecording_ || bandB1ToolIndex_ < 0 || bandB1ToolIndex_ >= (int)currentRecording_->appliedTools.size())
        return;

    auto& t = currentRecording_->appliedTools[(size_t)bandB1ToolIndex_];
    iafBandAnimStartLowHz_ = t.freqLow;
    iafBandAnimStartHighHz_ = t.freqHigh;
    iafBandAnimTargetLowHz_ = newLowHz;
    iafBandAnimTargetHighHz_ = newHighHz;
    iafBandAnimActive_ = true;
    iafBandAnimStartMs_ = juce::Time::getMillisecondCounterHiRes();
    startTimer(16);
}

void BandB1Window::ContentComponent::setPsdNormalizationMode(PsdNormalizationMode m)
{
    if (psdNormalizationMode_ != m)
    {
        psdNormalizationMode_ = m;
        if (currentRecording_ && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
            updateThrLabelsFromValue(currentRecording_->appliedTools[(size_t)bandB1ToolIndex_].thresholdDb);
        repaint();
    }
}

void BandB1Window::ContentComponent::setPsdIn(const std::vector<float>& freqs, const std::vector<float>& db)
{
    psdFreqIn_ = freqs;
    psdDbIn_ = db;
    repaint();
}

void BandB1Window::ContentComponent::setPsdOut(const std::vector<float>& freqs, const std::vector<float>& db)
{
    psdFreqOut_ = freqs;
    psdDbOut_ = db;

    // Peak hold sur la courbe OUT : maximum historique bin par bin (uniquement si activé)
    if (peakHoldEnabled_)
    {
        if (psdPeakDb_.size() != db.size())
        {
            psdPeakDb_ = db;
        }
        else
        {
            for (size_t i = 0; i < db.size(); ++i)
                psdPeakDb_[i] = std::max(psdPeakDb_[i], db[i]);
        }
    }

    repaint();
}

void BandB1Window::ContentComponent::setPsdInZ(const std::vector<float>& freqs, const std::vector<float>& zScore)
{
    psdFreqZIn_ = freqs;
    psdZIn_ = zScore;
    repaint();
}

void BandB1Window::ContentComponent::setPsdOutZ(const std::vector<float>& freqs, const std::vector<float>& zScore)
{
    psdFreqZOut_ = freqs;
    psdZOut_ = zScore;
    if (peakHoldEnabled_)
    {
        if (psdPeakZ_.size() != zScore.size())
            psdPeakZ_ = zScore;
        else
            for (size_t i = 0; i < zScore.size(); ++i)
                psdPeakZ_[i] = std::max(psdPeakZ_[i], zScore[i]);
    }
    repaint();
}

void BandB1Window::ContentComponent::setPsdPeakHoldEnabled(bool enabled)
{
    if (peakHoldEnabled_ != enabled)
    {
        peakHoldEnabled_ = enabled;
        if (peakHoldEnabled_ && psdPeakDb_.empty() && !psdDbOut_.empty())
            psdPeakDb_ = psdDbOut_;
        repaint();
    }
}

void BandB1Window::ContentComponent::resetPsdPeakHold()
{
    psdPeakDb_.clear();
    psdPeakZ_.clear();
    repaint();
}

juce::Rectangle<int> BandB1Window::ContentComponent::getDraggableTitleBarBounds() const
{
    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const int dragLeft = leftPad + 3 * (dotDiameter + dotGap) + dotDiameter + 8;
    const int viewW = 40;
    const int ledBlockW = 8 + 6 + 42;
    const int dragRight = getWidth() - 8 - ledBlockW - 8 - viewW;
    const int w = juce::jmax(0, dragRight - dragLeft);
    return juce::Rectangle<int>(dragLeft, 0, w, customTitleBarHeight);
}

bool BandB1Window::ContentComponent::hitTestLedArea(int x, int y) const
{
    const int rightW = 8 + 6 + 42;
    return y >= 0 && y < customTitleBarHeight && x >= getWidth() - 8 - rightW;
}

int BandB1Window::ContentComponent::getTitleBarButtonIndexAt(int x, int y) const
{
    if (y < 0 || y >= customTitleBarHeight) return -1;
    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const float cy = customTitleBarHeight * 0.5f;
    const int hitRadius = dotDiameter / 2 + 4;
    for (int i = 0; i < 3; ++i)
    {
        float cx = (float)(leftPad + i * (dotDiameter + dotGap) + dotDiameter / 2);
        float dx = (float)x - cx;
        float dy = (float)y - cy;
        if (dx * dx + dy * dy <= (float)(hitRadius * hitRadius))
            return i;
    }
    return -1;
}

void BandB1Window::ContentComponent::mouseDown(const juce::MouseEvent& e)
{
    if (e.y < customTitleBarHeight)
    {
        int btn = getTitleBarButtonIndexAt(e.x, e.y);
        if (btn >= 0)
        {
            auto* w = findParentComponentOfClass<BandB1Window>();
            if (w)
            {
                if (btn == 0) w->minimiseButtonPressed();
                else if (btn == 1) w->maximiseButtonPressed();
                else if (btn == 2) w->closeButtonPressed();
            }
            return;
        }
        if (hitTestLedArea(e.x, e.y))
        {
            bypass_ = !bypass_;
            applyBypassToRecording();
            repaint();
            return;
        }
        if (getDraggableTitleBarBounds().contains(e.x, e.y))
        {
            dragStarted = false;
            auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
            if (rw && rw->isOnDesktop())
            {
                dragStarted = true;
                windowDragger.startDraggingComponent(rw, e);
            }
        }
        return;
    }

    // Seconde bande (presets δθαβγ, ABS/REL/Z, type filtre, pastilles) : normalisation PSD
    if (e.y >= customTitleBarHeight && e.y < customTitleBarHeight + secondBandHeight)
    {
        const int normIdx = getPsdNormalizationButtonIndexAt(e.x, e.y);
        if (normIdx >= 0)
        {
            if (normIdx == 2 && !hasZScoreData())
                return;  // Z indisponible sans baseline
            PsdNormalizationMode m = (normIdx == 0 ? PsdNormalizationMode::Absolute : (normIdx == 1 ? PsdNormalizationMode::Relative : PsdNormalizationMode::ZScore));
            setPsdNormalizationMode(m);
            repaint();
            return;
        }
    }

    // Sélecteur mode spectre (overlay sur le canvas)
    if (e.y >= customTitleBarHeight + secondBandHeight)
    {
        // Clic droit sur une bande : menu contextuel
        if (e.mods.isPopupMenu() && currentRecording_ && toolName_.equalsIgnoreCase("BAND B2"))
        {
            auto hit = getHit(e.x, e.y);
            using Type = HitResult::Type;
            int toolIndex = -1;
            if (hit.type == Type::Left || hit.type == Type::Right || hit.type == Type::Threshold || hit.type == Type::Move)
                toolIndex = hit.toolIndex;

            if (toolIndex >= 0 && toolIndex < (int)currentRecording_->appliedTools.size())
            {
                auto screenPos = e.getScreenPosition();
                showBandContextMenu(toolIndex, screenPos);
                return;
            }
        }

        const int idx = getPsdModeButtonIndexAt(e.x, e.y);
        if (idx >= 0)
        {
            setPsdViewMode(idx == 0 ? PsdViewMode::In : (idx == 1 ? PsdViewMode::Out : PsdViewMode::InOut));
            return;
        }

        const int normIdx = getPsdNormalizationButtonIndexAt(e.x, e.y);
        if (normIdx >= 0)
        {
            if (normIdx == 2 && !hasZScoreData())
                return;  // Z indisponible sans baseline
            PsdNormalizationMode m = (normIdx == 0 ? PsdNormalizationMode::Absolute : (normIdx == 1 ? PsdNormalizationMode::Relative : PsdNormalizationMode::ZScore));
            setPsdNormalizationMode(m);
            return;
        }

        if (hitTestPeakHoldButton(e.x, e.y))
        {
            setPsdPeakHoldEnabled(!peakHoldEnabled_);
            return;
        }

        if (currentRecording_ && toolName_.equalsIgnoreCase("BAND B2"))
        {
            auto hit = getHit(e.x, e.y);
            using Type = HitResult::Type;

            if (hit.type == Type::Left || hit.type == Type::Right)
            {
                if (hit.toolIndex >= 0)
                {
                    isDraggingHandle_ = true;
                    draggingHandleToolIndex_ = hit.toolIndex;
                    draggingHandleIsLeft_ = (hit.type == Type::Left);
                    draggingHandleStartX_ = (float)e.x;

                    const auto& t = currentRecording_->appliedTools[(size_t)hit.toolIndex];
                    draggingHandleStartLow_ = t.freqLow;
                    draggingHandleStartHigh_ = t.freqHigh;

                    // Sélectionner immédiatement la bande active
                    bandB1ToolIndex_ = hit.toolIndex;
                    syncStateFromCurrentBand();
                }
                return;
            }

            if (hit.type == Type::Threshold)
            {
                if (hit.toolIndex >= 0)
                {
                    isDraggingThreshold_ = true;
                    draggingThresholdToolIndex_ = hit.toolIndex;
                    draggingThresholdStartY_ = (float)e.y;

                    const auto& t = currentRecording_->appliedTools[(size_t)hit.toolIndex];
                    draggingThresholdStartThreshold_ = t.thresholdDb;

                    // Sélectionner immédiatement la bande active
                    bandB1ToolIndex_ = hit.toolIndex;
                    syncStateFromCurrentBand();
                }
                return;
            }

            if (hit.type == Type::Move)
            {
                if (hit.toolIndex >= 0)
                {
                    isDraggingBand_ = true;
                    draggingBandToolIndex_ = hit.toolIndex;
                    draggingBandStartX_ = e.getMouseDownX();

                    const auto& t = currentRecording_->appliedTools[(size_t)hit.toolIndex];
                    draggingBandStartLow_ = t.freqLow;
                    draggingBandBw_ = t.freqHigh - t.freqLow;

                    // Sélectionner immédiatement la bande active
                    bandB1ToolIndex_ = hit.toolIndex;
                    syncStateFromCurrentBand();

                    // Préparer les bandes liées (si cette bande est linked)
                    draggingLinkedIndices_.clear();
                    draggingLinkedStartLow_.clear();
                    draggingLinkedBw_.clear();

                    if (t.linked)
                    {
                        for (int i = 0; i < (int)currentRecording_->appliedTools.size(); ++i)
                        {
                            if (i == hit.toolIndex) continue;
                            const auto& other = currentRecording_->appliedTools[(size_t)i];
                            if (!other.name.equalsIgnoreCase(toolName_)) continue;
                            if (!other.linked) continue;
                            if (!(other.freqLow > 0.0f && other.freqHigh > other.freqLow)) continue;

                            draggingLinkedIndices_.push_back(i);
                            draggingLinkedStartLow_.push_back(other.freqLow);
                            draggingLinkedBw_.push_back(other.freqHigh - other.freqLow);
                        }
                    }
                }
                return;
            }

            if (hit.type == Type::Create)
            {
                // Création d'une nouvelle bande B2 si moins de 6 bandes existent déjà
                if (getBandCount() >= 6)
                    return;

                const double sampleRate = currentRecording_->sampleRate;
                const float maxF = getMaxFreqHz();
                const float nyquist = (sampleRate > 0.0) ? (float)(sampleRate * 0.5) : maxF;
                const float maxHigh = std::min(maxF, nyquist);

                const float centerHz = xToFreq((float)e.x);
                float low = centerHz - 2.0f;
                float high = centerHz + 2.0f;

                low = juce::jlimit(0.5f, maxF - 0.5f, low);
                high = juce::jlimit(1.0f, maxHigh, high);
                if (high <= low)
                    high = juce::jmin(maxHigh, low + 0.5f);

                Recording::ToolInstance ti;
                ti.name = toolName_;
                ti.freqLow = low;
                ti.freqHigh = high;
                ti.order = 2;
                ti.orderLow = 2;
                ti.orderHigh = 2;
                ti.gain = 0.0f;
                ti.filterDesign = "BUT";
                ti.zeroPhase = false;
                ti.thresholdDb = -30.0f;
                ti.mix = 100.0f;
                ti.solo = false;
                ti.linked = false;

                currentRecording_->appliedTools.push_back(ti);
                const int newIdx = (int)currentRecording_->appliedTools.size() - 1;

                bandB1ToolIndex_ = newIdx;
                syncStateFromCurrentBand();

                if (auto* w = findParentComponentOfClass<BandB1Window>())
                {
                    if (w->onParameterChanged) w->onParameterChanged();
                    if (w->onBandListChanged) w->onBandListChanged();
                }

                // Init drag "right" sur la nouvelle bande
                isDraggingHandle_ = true;
                draggingHandleToolIndex_ = newIdx;
                draggingHandleIsLeft_ = false;
                isCreatingBand_ = true;
                creatingStartX_ = (float)e.x;

                repaint();
                return;
            }
        }
    }

    // Clic preset : applique les fréquences à la bande active, ou crée une nouvelle bande si aucune n'existe
    int presetIdx = getPresetIndexAt(e.x, e.y);
    if (presetIdx >= 0)
    {
        applyPresetToBandOrCreate(presetIdx);
        return;
    }
    // Clic sur un bouton type de filtre (BUT, BES, CHE)
    int typeIdx = getTypeFilterIndexAt(e.x, e.y);
    if (typeIdx >= 0 && currentRecording_ && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
    {
        auto& t = currentRecording_->appliedTools[bandB1ToolIndex_];
        t.filterDesign = typeFilterLabels[typeIdx];
        if (auto* w = findParentComponentOfClass<BandB1Window>())
            if (w->onParameterChanged) w->onParameterChanged();
        repaint();
        return;
    }
    // Clic sur une pastille de bande : sélectionne cette bande et met à jour le panneau
    int pillIdx = getBandPillIndexAt(e.x, e.y);
    if (pillIdx >= 0)
    {
        const int toolIdx = getBandToolIndexAt(pillIdx);
        if (toolIdx >= 0)
        {
            bandB1ToolIndex_ = toolIdx;
            syncStateFromCurrentBand();
            repaint();
        }
        return;
    }
    // Clic sur le bouton ON/BYP global : bascule actif / bypass
    if (hitTestOnBypButton(e.x, e.y))
    {
        bypass_ = !bypass_;
        applyBypassToRecording();
        repaint();
        return;
    }
    // Clic sur le bouton "×" : supprime la bande active, sélectionne la précédente (ou la première)
    if (hitTestRemoveBandButton(e.x, e.y) && currentRecording_ && getBandCount() >= 1
        && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
    {
        std::vector<int> oldIndices;
        for (int i = 0; i < (int)currentRecording_->appliedTools.size(); ++i)
            if (currentRecording_->appliedTools[i].name.equalsIgnoreCase(toolName_))
                oldIndices.push_back(i);
        int currentPillIndex = -1;
        for (int i = 0; i < (int)oldIndices.size(); ++i)
            if (oldIndices[i] == bandB1ToolIndex_) { currentPillIndex = i; break; }
        if (currentPillIndex >= 0)
        {
            currentRecording_->appliedTools.erase(currentRecording_->appliedTools.begin() + bandB1ToolIndex_);
            const int newCount = (int)oldIndices.size() - 1;
            if (newCount == 0)
            {
                bandB1ToolIndex_ = -1;
            }
            else
            {
                const int newPos = (currentPillIndex == 0) ? 0 : currentPillIndex - 1;
                const int oldIdx = oldIndices[newPos];
                bandB1ToolIndex_ = (oldIdx < bandB1ToolIndex_) ? oldIdx : oldIdx - 1;
                syncStateFromCurrentBand();
            }
            if (auto* w = findParentComponentOfClass<BandB1Window>())
            {
                if (w->onParameterChanged) w->onParameterChanged();
                if (w->onBandListChanged) w->onBandListChanged();
            }
            repaint();
        }
        return;
    }
    // Clic sur le bouton "+" : ajouter une nouvelle bande au pipeline (max 6 bandes)
    if (hitTestAddBandButton(e.x, e.y) && currentRecording_ && getBandCount() < maxBands)
    {
        const double sampleRate = currentRecording_->sampleRate;
        const float maxF = getMaxFreqHz();
        const float nyquist = (sampleRate > 0.0) ? (float)(sampleRate * 0.5) : maxF;
        const float maxHigh = std::min(maxF, nyquist);

        // Plage par défaut (alpha 8–13 Hz) ; l'utilisateur peut déplacer/redimensionner ensuite
        float low = 8.0f;
        float high = 13.0f;
        low = juce::jlimit(0.5f, maxHigh - 0.5f, low);
        high = juce::jlimit(low + 0.5f, maxHigh, high);

        Recording::ToolInstance ti;
        ti.name = toolName_;
        ti.freqLow = low;
        ti.freqHigh = high;
        ti.order = 2;
        ti.orderLow = 2;
        ti.orderHigh = 2;
        ti.gain = 0.0f;
        ti.filterDesign = "BUT";
        ti.zeroPhase = false;
        ti.thresholdDb = -30.0f;
        ti.mix = 100.0f;
        ti.solo = false;
        ti.linked = false;

        currentRecording_->appliedTools.push_back(ti);
        const int newIdx = (int)currentRecording_->appliedTools.size() - 1;

        bandB1ToolIndex_ = newIdx;
        syncStateFromCurrentBand();

        if (auto* w = findParentComponentOfClass<BandB1Window>())
        {
            if (w->onParameterChanged) w->onParameterChanged();
            if (w->onBandListChanged) w->onBandListChanged();
        }
        repaint();
    }
}

void BandB1Window::ContentComponent::mouseMove(const juce::MouseEvent& e)
{
    juce::MouseCursor cursor = juce::MouseCursor::NormalCursor;

    const int psdIdx = getPsdModeButtonIndexAt(e.x, e.y);
    int normOverIndex = -1;
    for (int i = 0; i < 3; ++i)
        if (getPsdNormalizationButtonBounds(i).contains(e.x, e.y)) { normOverIndex = i; break; }
    if (normOverIndex >= 0 && (normOverIndex != 2 || hasZScoreData()))
        cursor = juce::MouseCursor::PointingHandCursor;
    if (psdIdx >= 0 || hitTestPeakHoldButton(e.x, e.y))
    {
        cursor = juce::MouseCursor::PointingHandCursor;
    }
    else if (toolName_.equalsIgnoreCase("BAND B2") && currentRecording_)
    {
        auto hit = getHit(e.x, e.y);
        using Type = HitResult::Type;

        if (hit.type == Type::Left || hit.type == Type::Right)
            cursor = juce::MouseCursor::LeftRightResizeCursor;
        else if (hit.type == Type::Threshold)
            cursor = juce::MouseCursor::UpDownResizeCursor;
        else if (hit.type == Type::Move)
            cursor = juce::MouseCursor::PointingHandCursor; // "grab"
        else if (hit.type == Type::Create)
            cursor = juce::MouseCursor::CrosshairCursor;
        else
            cursor = juce::MouseCursor::NormalCursor;
    }

    setMouseCursor(cursor);

    // Hover bande (aucun drag actif) : première bande en ordre inverse dont mx est dans [fToX(low), fToX(high)] et my dans [14,364]
    if (!isDraggingHandle_ && !isDraggingBand_ && !isDraggingThreshold_)
    {
        int newHover = -1;
        if (currentRecording_ != nullptr)
        {
            const auto plot = getCanvasPlotBounds();
            const float plotTop = (float)plot.getY();
            const float plotBottom = (float)plot.getBottom();
            const float fx = (float)e.x;
            const float fy = (float)e.y;

            if (fy >= plotTop && fy <= plotBottom)
            {
                for (int toolIdx = (int)currentRecording_->appliedTools.size() - 1; toolIdx >= 0; --toolIdx)
                {
                    const auto& t = currentRecording_->appliedTools[(size_t)toolIdx];
                    if (!t.name.equalsIgnoreCase(toolName_))
                        continue;
                    if (!(t.freqLow > 0.0f && t.freqHigh > t.freqLow))
                        continue;

                    const float x1 = freqToX(t.freqLow);
                    const float x2 = freqToX(t.freqHigh);
                    const float left = juce::jmin(x1, x2);
                    const float right = juce::jmax(x1, x2);
                    if (fx >= left && fx <= right)
                    {
                        newHover = toolIdx;
                        break;
                    }
                }
            }
        }
        if (newHover != bandHoverToolIndex_)
        {
            bandHoverToolIndex_ = newHover;
            repaint();
        }
    }

    int idx = getPresetIndexAt(e.x, e.y);
    if (idx != presetHoverIndex_)
    {
        presetHoverIndex_ = idx;
        repaint();
    }
    int typeIdx = getTypeFilterIndexAt(e.x, e.y);
    if (typeIdx != typeFilterHoverIndex_)
    {
        typeFilterHoverIndex_ = typeIdx;
        if (typeIdx >= 0)
            setTooltip(typeFilterTooltips[typeIdx]);
        else
            setTooltip(juce::String());
        if (typeIdx >= 0 && typeIdx != getFilterDesignIndex())
        {
            typeFilterHoverTransitionStart_ = juce::Time::getMillisecondCounter();
            startTimer(16);
        }
        else if (bandPillHoverIndex_ < 0 && normHoverIndex_ < 0)
            stopTimer();
        repaint();
    }
    if (normOverIndex != normHoverIndex_)
    {
        const int oldNorm = normHoverIndex_;
        normHoverIndex_ = normOverIndex;
        if (normOverIndex == 2 && !hasZScoreData())
            setTooltip("Définir une baseline dans le fichier");
        else if (oldNorm == 2)
            setTooltip(juce::String());
        if (normOverIndex >= 0)
        {
            normHoverTransitionStart_ = juce::Time::getMillisecondCounter();
            startTimer(16);
        }
        else if (typeFilterHoverIndex_ < 0 && bandPillHoverIndex_ < 0)
            stopTimer();
        repaint();
    }
    int pillIdx = getBandPillIndexAt(e.x, e.y);
    if (pillIdx != bandPillHoverIndex_)
    {
        bandPillHoverIndex_ = pillIdx;
        if (pillIdx >= 0 && getBandToolIndexAt(pillIdx) != bandB1ToolIndex_)
        {
            bandPillHoverTransitionStart_ = juce::Time::getMillisecondCounter();
            startTimer(16);
        }
        else if (typeFilterHoverIndex_ < 0 && normHoverIndex_ < 0 && !addBandButtonHover_)
            stopTimer();
        repaint();
    }
    bool addHover = hitTestAddBandButton(e.x, e.y);
    if (addHover != addBandButtonHover_)
    {
        addBandButtonHover_ = addHover;
        if (addHover)
        {
            addBandButtonHoverStart_ = juce::Time::getMillisecondCounter();
            startTimer(16);
        }
        else if (typeFilterHoverIndex_ < 0 && bandPillHoverIndex_ < 0 && normHoverIndex_ < 0 && !removeBandButtonHover_)
            stopTimer();
        repaint();
    }
    bool removeHover = hitTestRemoveBandButton(e.x, e.y);
    if (removeHover != removeBandButtonHover_)
    {
        removeBandButtonHover_ = removeHover;
        if (removeHover)
        {
            removeBandButtonHoverStart_ = juce::Time::getMillisecondCounter();
            startTimer(16);
        }
        else if (typeFilterHoverIndex_ < 0 && bandPillHoverIndex_ < 0 && normHoverIndex_ < 0 && !addBandButtonHover_)
            stopTimer();
        repaint();
    }
}

void BandB1Window::ContentComponent::mouseExit(const juce::MouseEvent&)
{
    if (presetHoverIndex_ != -1 || typeFilterHoverIndex_ != -1 || bandPillHoverIndex_ != -1 || normHoverIndex_ != -1 || addBandButtonHover_ || removeBandButtonHover_)
    {
        presetHoverIndex_ = -1;
        typeFilterHoverIndex_ = -1;
        bandPillHoverIndex_ = -1;
        normHoverIndex_ = -1;
        addBandButtonHover_ = false;
        removeBandButtonHover_ = false;
        setTooltip(juce::String());
        stopTimer();
        repaint();
    }

    if (bandHoverToolIndex_ != -1)
    {
        bandHoverToolIndex_ = -1;
        repaint();
    }
}

void BandB1Window::ContentComponent::mouseDoubleClick(const juce::MouseEvent& e)
{
    if (!currentRecording_ || !toolName_.equalsIgnoreCase("BAND B2"))
        return;

    const auto plot = getCanvasPlotBounds();
    if (!plot.contains(e.x, e.y))
        return;

    auto hit = getHit(e.x, e.y);
    using Type = HitResult::Type;

    int toolIndex = -1;
    if (hit.type == Type::Left || hit.type == Type::Right || hit.type == Type::Threshold || hit.type == Type::Move)
        toolIndex = hit.toolIndex;

    if (toolIndex < 0 || toolIndex >= (int)currentRecording_->appliedTools.size())
        return;

    showBandRangeEditor(toolIndex);
}

void BandB1Window::ContentComponent::timerCallback()
{
    const juce::int64 now = juce::Time::getMillisecondCounter();
    const juce::int64 typeElapsed = (typeFilterHoverIndex_ >= 0 && typeFilterHoverIndex_ != getFilterDesignIndex())
        ? (now - typeFilterHoverTransitionStart_) : 100;
    const juce::int64 pillElapsed = (bandPillHoverIndex_ >= 0 && getBandToolIndexAt(bandPillHoverIndex_) != bandB1ToolIndex_)
        ? (now - bandPillHoverTransitionStart_) : (juce::int64)bandPillHoverTransitionMs;
    const juce::int64 normElapsed = (normHoverIndex_ >= 0) ? (now - normHoverTransitionStart_) : (juce::int64)normHoverTransitionMs;
    const juce::int64 addElapsed = addBandButtonHover_ ? (now - addBandButtonHoverStart_) : (juce::int64)addBandButtonHoverMs;
    const juce::int64 removeElapsed = removeBandButtonHover_ ? (now - removeBandButtonHoverStart_) : (juce::int64)addBandButtonHoverMs;

    // Animation de recentrage automatique de la bande autour de l'IAF (→BAND)
    if (iafBandAnimActive_ && currentRecording_ && bandB1ToolIndex_ >= 0 && bandB1ToolIndex_ < (int)currentRecording_->appliedTools.size())
    {
        const double nowHi = juce::Time::getMillisecondCounterHiRes();
        const double dt = nowHi - iafBandAnimStartMs_;
        const double durationMs = 200.0;
        double t = dt / durationMs;
        if (t >= 1.0)
        {
            t = 1.0;
            iafBandAnimActive_ = false;
        }
        const float alpha = (float)t;
        auto& tool = currentRecording_->appliedTools[(size_t)bandB1ToolIndex_];
        tool.freqLow = iafBandAnimStartLowHz_ + alpha * (iafBandAnimTargetLowHz_ - iafBandAnimStartLowHz_);
        tool.freqHigh = iafBandAnimStartHighHz_ + alpha * (iafBandAnimTargetHighHz_ - iafBandAnimStartHighHz_);
        if (!iafBandAnimActive_)
        {
            tool.freqLow = iafBandAnimTargetLowHz_;
            tool.freqHigh = iafBandAnimTargetHighHz_;
        }
        if (auto* w = findParentComponentOfClass<BandB1Window>())
            if (w->onParameterChanged) w->onParameterChanged();
    }

    const bool allHoversDone = (typeElapsed >= 100 && pillElapsed >= bandPillHoverTransitionMs && normElapsed >= normHoverTransitionMs && addElapsed >= addBandButtonHoverMs && removeElapsed >= addBandButtonHoverMs);
    if (allHoversDone && !iafBandAnimActive_)
        stopTimer();
    repaint();
}

void BandB1Window::ContentComponent::textEditorReturnKeyPressed(juce::TextEditor& editor)
{
    if (bandRangeEditor_ && &editor == bandRangeEditor_.get())
        applyBandRangeEditor(true);
}

void BandB1Window::ContentComponent::textEditorEscapeKeyPressed(juce::TextEditor& editor)
{
    if (bandRangeEditor_ && &editor == bandRangeEditor_.get())
        applyBandRangeEditor(false);
}

void BandB1Window::ContentComponent::textEditorFocusLost(juce::TextEditor& editor)
{
    if (bandRangeEditor_ && &editor == bandRangeEditor_.get())
        applyBandRangeEditor(true);
}

void BandB1Window::ContentComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (isDraggingThreshold_)
    {
        if (currentRecording_ && draggingThresholdToolIndex_ >= 0 && draggingThresholdToolIndex_ < (int)currentRecording_->appliedTools.size())
        {
            auto* w = findParentComponentOfClass<BandB1Window>();
            if (psdNormalizationMode_ == PsdNormalizationMode::Relative && w && w->onBandB2ThresholdPercentChanged)
            {
                const float percent = yToPercent((float)e.y);
                w->onBandB2ThresholdPercentChanged(draggingThresholdToolIndex_, juce::jlimit(0.0f, 100.0f, percent));
            }
            else
            {
                auto& t = currentRecording_->appliedTools[draggingThresholdToolIndex_];
                const float dy = (float)e.y - draggingThresholdStartY_;
                const float deltaDb = (dy / 350.0f) * 80.0f;
                float newThr = draggingThresholdStartThreshold_ - deltaDb;
                t.thresholdDb = clampThresholdDb(newThr);
            }
            if (bandB1ToolIndex_ == draggingThresholdToolIndex_)
                updateThrSliderRangeAndValue();
            if (w && w->onParameterChanged) w->onParameterChanged();
            repaint();
        }
        return;
    }

    // Initialisation paresseuse du drag de bande (corps) pour BAND B2
    if (!isDraggingBand_ && !isDraggingHandle_ && !dragStarted && e.mods.isLeftButtonDown())
    {
        if (toolName_.equalsIgnoreCase("BAND B2") && currentRecording_ != nullptr)
        {
            int bodyToolIdx = -1;
            if (hitTestBandBody(e.getMouseDownX(), e.getMouseDownY(), bodyToolIdx))
            {
                isDraggingBand_ = true;
                draggingBandToolIndex_ = bodyToolIdx;
                draggingBandStartX_ = e.getMouseDownX();

                if (bodyToolIdx >= 0 && bodyToolIdx < (int)currentRecording_->appliedTools.size())
                {
                    const auto& t = currentRecording_->appliedTools[(size_t)bodyToolIdx];
                    draggingBandStartLow_ = t.freqLow;
                    draggingBandBw_ = t.freqHigh - t.freqLow;

                    // Sélectionner immédiatement la bande active
                    bandB1ToolIndex_ = bodyToolIdx;
                    syncStateFromCurrentBand();

                    // Préparer les bandes liées (si cette bande est linked)
                    draggingLinkedIndices_.clear();
                    draggingLinkedStartLow_.clear();
                    draggingLinkedBw_.clear();

                    if (t.linked)
                    {
                        for (int i = 0; i < (int)currentRecording_->appliedTools.size(); ++i)
                        {
                            if (i == bodyToolIdx) continue;
                            const auto& other = currentRecording_->appliedTools[(size_t)i];
                            if (!other.name.equalsIgnoreCase(toolName_)) continue;
                            if (!other.linked) continue;
                            if (!(other.freqLow > 0.0f && other.freqHigh > other.freqLow)) continue;

                            draggingLinkedIndices_.push_back(i);
                            draggingLinkedStartLow_.push_back(other.freqLow);
                            draggingLinkedBw_.push_back(other.freqHigh - other.freqLow);
                        }
                    }
                }
            }
        }
    }

    if (isDraggingBand_)
    {
        if (currentRecording_ && draggingBandToolIndex_ >= 0 && draggingBandToolIndex_ < (int)currentRecording_->appliedTools.size())
        {
            // Pendant drag "move" → curseur "grabbing"
            setMouseCursor(juce::MouseCursor::DraggingHandCursor);

            const double sampleRate = currentRecording_->sampleRate;
            const float maxF = getMaxFreqHz();
            const float nyquist = (sampleRate > 0.0) ? (float)(sampleRate * 0.5) : maxF;
            const float maxHighGlobal = std::min(maxF, nyquist);

            // df = xToF(mx) - xToF(startX)
            const float fNow = xToFreq((float)e.x);
            const float fStart = xToFreq((float)draggingBandStartX_);
            const float df = fNow - fStart;

            // Bande principale
            {
                auto& t = currentRecording_->appliedTools[(size_t)draggingBandToolIndex_];
                const float bw = draggingBandBw_;
                float newLow = draggingBandStartLow_ + df;
                const float maxLow = maxHighGlobal - bw;
                newLow = juce::jlimit(0.5f, maxLow, newLow);
                float newHigh = newLow + bw;

                t.freqLow = newLow;
                t.freqHigh = newHigh;

                if (bandB1ToolIndex_ == draggingBandToolIndex_)
                {
                    bandFreqLow_ = t.freqLow;
                    bandFreqHigh_ = t.freqHigh;
                }
            }

            // Bandes liées (si linked)
            for (size_t i = 0; i < draggingLinkedIndices_.size(); ++i)
            {
                int idx = draggingLinkedIndices_[i];
                if (idx < 0 || idx >= (int)currentRecording_->appliedTools.size())
                    continue;

                auto& t = currentRecording_->appliedTools[(size_t)idx];
                const float startLow = draggingLinkedStartLow_[i];
                const float bw = draggingLinkedBw_[i];

                float newLow = startLow + df;
                const float maxLow = maxHighGlobal - bw;
                newLow = juce::jlimit(0.5f, maxLow, newLow);
                float newHigh = newLow + bw;

                t.freqLow = newLow;
                t.freqHigh = newHigh;
            }

            if (auto* w = findParentComponentOfClass<BandB1Window>())
                if (w->onParameterChanged) w->onParameterChanged();

            repaint();
        }
        return;
    }

    if (isDraggingHandle_)
    {
        if (currentRecording_ && draggingHandleToolIndex_ >= 0 && draggingHandleToolIndex_ < (int)currentRecording_->appliedTools.size())
        {
            auto& t = currentRecording_->appliedTools[draggingHandleToolIndex_];

            const float minBandwidth = 0.5f;

            if (draggingHandleIsLeft_)
            {
                // df = xToF(mx) - xToF(startX)
                const float fNow = xToFreq((float)e.x);
                const float fStart = xToFreq(draggingHandleStartX_);
                const float df = fNow - fStart;

                float newLow = draggingHandleStartLow_ + df;
                const float maxLow = t.freqHigh - minBandwidth;
                newLow = juce::jlimit(0.5f, maxLow, newLow);

                t.freqLow = newLow;
            }
            else
            {
                // df = xToF(mx) - xToF(startX)
                const float fNow = xToFreq((float)e.x);
                const float fStart = xToFreq(draggingHandleStartX_);
                const float df = fNow - fStart;

                float newHigh = draggingHandleStartHigh_ + df;
                const double sampleRate = currentRecording_->sampleRate;
                const float maxF = getMaxFreqHz();
                const float nyquist = (sampleRate > 0.0) ? (float)(sampleRate * 0.5) : maxF;
                const float maxHigh = std::min(maxF, nyquist);
                const float minRight = t.freqLow + minBandwidth;

                if (isCreatingBand_ && draggingHandleToolIndex_ >= 0)
                {
                    const float dxPx = std::abs((float)e.x - creatingStartX_);
                    if (dxPx <= 5.0f)
                    {
                        // Zone morte de 5 px : garder la bande initiale
                        repaint();
                        return;
                    }

                    // Dès que le déplacement > 5 px, low est fixé à xToFreq(startX), high suit la souris
                    float anchorLow = xToFreq(creatingStartX_);
                    if (anchorLow < minFreqHz_) anchorLow = minFreqHz_;
                    float minRightCreate = anchorLow + minBandwidth;
                    newHigh = juce::jlimit(minRightCreate, maxHigh, newHigh);

                    t.freqLow = anchorLow;
                    t.freqHigh = newHigh;

                    isCreatingBand_ = false;
                }
                else
                {
                    newHigh = juce::jlimit(minRight, maxHigh, newHigh);
                    t.freqHigh = newHigh;
                }
            }

            if (bandB1ToolIndex_ == draggingHandleToolIndex_)
            {
                bandFreqLow_ = t.freqLow;
                bandFreqHigh_ = t.freqHigh;
            }

            if (auto* w = findParentComponentOfClass<BandB1Window>())
                if (w->onParameterChanged) w->onParameterChanged();

            repaint();
        }
        return;
    }

    if (!dragStarted) return;
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw)
        windowDragger.dragComponent(rw, e, nullptr);
}

void BandB1Window::ContentComponent::mouseUp(const juce::MouseEvent&)
{
    dragStarted = false;
    isDraggingHandle_ = false;
    isDraggingBand_ = false;
    isDraggingThreshold_ = false;
    isCreatingBand_ = false;
    setMouseCursor(juce::MouseCursor::NormalCursor);
}
