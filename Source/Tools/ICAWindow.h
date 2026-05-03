#pragma once

#include <cmath>
#include <JuceHeader.h>
#include "../Utf8Literal.h"
#include "Recording.h"
#include "WindowControlStrip.h"
#include "ModernLookAndFeel.h"
#include "SignalProcessorColours.h"
#include "EegIcaChannelFilter.h"
#include "FastIca.h"
#include "ICLabelClassifier.h"

/** Fenêtre outil NEURICA : 2 bandes (contrôles fenêtre + en-tête modes / preset). */
class ICAWindow : public juce::DocumentWindow
{
public:
    /** Appelé sur le fil UI après une ICA réussie (ex. rafraîchir le visualiseur). */
    std::function<void()> onIcaRunComplete;

    explicit ICAWindow(const juce::String& name, Recording* recording = nullptr)
        : juce::DocumentWindow(name, juce::Colour(0xff1B1B1E), 0),
          content_(name, *this)
    {
        setUsingNativeTitleBar(false);
        setTitleBarHeight(0);
        setResizable(true, true);
        setResizeLimits(400, 300, 2400, 1600);
        setContentNonOwned(&content_, true);
        setSize(1100, 700);
        centreWithSize(getWidth(), getHeight());
        setVisible(true);
        setAlwaysOnTop(false);
        setWantsKeyboardFocus(false);
        toBack();
        setMinimised(false);
        setRecording(recording);
    }

    ~ICAWindow() override
    {
        setLookAndFeel(nullptr);
    }

    void setRecording(Recording* recording)
    {
        recording_ = recording;
        content_.refreshFromRecording();
    }

    Recording* getRecording() const { return recording_; }

    std::function<void()> onClose;

    void closeButtonPressed() override
    {
        if (onClose) onClose();
    }

    void minimiseButtonPressed() override
    {
        setMinimised(true);
    }

    class ContentComponent : public juce::Component
    {
    public:
        /** Barre système (min/fermer). Hauteur 40 = hauteur des icônes WindowControlStrip. */
        static constexpr int topStripHeight = 40;
        static constexpr int headerHeight = 50;
        static constexpr int sectionHeaderHeight = 24;
        static constexpr int sectionPresetRowHeight = 28;
        static constexpr int oscAMetricsBarHeight = 32;
        static constexpr int sectionStripHeight = sectionHeaderHeight + sectionPresetRowHeight;
        static constexpr int bottomWhiteBandHeight = 150;
        static constexpr int algorithmColumnWidth = 110;

        /** Petits toggles ronds, pastille au-dessus du libellé (comme l’image). */
        class ModeToggle : public juce::Component
        {
        public:
            explicit ModeToggle(const juce::String& text) : labelText(text.toUpperCase()) {}

            void paint(juce::Graphics& g) override
            {
                auto r = getLocalBounds();
                int labelH = 16;
                auto textArea = r.removeFromBottom(labelH);
                auto dotArea = r; // reste = zone pastille (centrage vertical de la pastille ici)
                const float cx = (float)dotArea.getCentreX();
                const float cy = (float)dotArea.getCentreY();
                const float rad = 4.0f; // ~8px Ø

                if (selected)
                {
                    for (int i = 3; i >= 1; --i)
                    {
                        const float t = 0.08f * (float)i;
                        g.setColour(juce::Colour(0xff00D9FF).withAlpha(0.08f * (4 - i)));
                        g.fillEllipse(cx - (rad + (float)i * 1.2f), cy - (rad + (float)i * 1.2f),
                                     (rad + (float)i * 1.2f) * 2.f, (rad + (float)i * 1.2f) * 2.f);
                    }
                    g.setColour(juce::Colour(0xff00D9FF));
                    g.fillEllipse(cx - rad, cy - rad, rad * 2.f, rad * 2.f);
                }
                else
                {
                    g.setColour(juce::Colour(0xff1e2228));
                    g.fillEllipse(cx - rad, cy - rad, rad * 2.f, rad * 2.f);
                    g.setColour(juce::Colour(0xff5c646e));
                    g.drawEllipse(cx - rad, cy - rad, rad * 2.f, rad * 2.f, 0.8f);
                }

                g.setColour(juce::Colours::white.withAlpha(0.95f));
                g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
                g.drawText(labelText, textArea, juce::Justification::centred, true);
            }

            void mouseDown(const juce::MouseEvent&) override
            {
                if (onSelect) onSelect();
            }

            juce::String labelText;
            bool selected = false;
            std::function<void()> onSelect;
        };

        class PresetSelector : public juce::Component
        {
        public:
            juce::StringArray presets { juce::String::fromUTF8(u8"— Init Infomax 64ch —") };
            int presetIndex = 0;

            void paint(juce::Graphics& g) override
            {
                juce::Colour borderCol = juce::Colour(0xff6b6f76);
                juce::Colour fillCol = juce::Colour(0xff121418);
                juce::Colour btnFill = juce::Colour(0xff1a1d22);

                g.setFont(juce::FontOptions(12.0f, juce::Font::plain));
                g.setColour(juce::Colours::white.withAlpha(0.92f));

                auto leftR = leftBtn_.toFloat();
                g.setColour(btnFill);
                g.fillRect(leftR);
                g.setColour(borderCol);
                g.drawRect(leftBtn_, 1);
                g.drawText("<", leftR, juce::Justification::centred, true);

                auto rightR = rightBtn_.toFloat();
                g.setColour(btnFill);
                g.fillRect(rightR);
                g.setColour(borderCol);
                g.drawRect(rightBtn_, 1);
                g.drawText(">", rightR, juce::Justification::centred, true);

                auto midR = center_.toFloat();
                g.setColour(fillCol);
                g.fillRect(midR);
                g.setColour(borderCol);
                g.drawRect(center_, 1);
                juce::String line = (presetIndex >= 0 && presetIndex < presets.size()) ? presets[presetIndex] : "-";
                g.setColour(juce::Colours::white.withAlpha(0.95f));
                g.drawFittedText(line, center_.reduced(6, 0), juce::Justification::centred, 1);
            }

            void resized() override
            {
                const int w = getWidth();
                const int h = getHeight();
                const int aw = 22;
                leftBtn_ = { 0, 0, aw, h };
                rightBtn_ = { w - aw, 0, aw, h };
                center_ = { aw, 0, w - 2 * aw, h };
            }

            void mouseDown(const juce::MouseEvent& e) override
            {
                const juce::Point<int> p = e.getPosition();
                if (leftBtn_.contains(p))
                {
                    if (presets.size() > 0) presetIndex = (presetIndex - 1 + (int)presets.size()) % (int)presets.size();
                    repaint();
                }
                else if (rightBtn_.contains(p))
                {
                    if (presets.size() > 0) presetIndex = (presetIndex + 1) % (int)presets.size();
                    repaint();
                }
            }

        private:
            juce::Rectangle<int> leftBtn_, rightBtn_, center_;
        };

        /** Petit sélecteur [< | texte + ↕ | >] pour colonnes OSC A / B / FILTER (coins carrés). */
        class ColumnPresetSelector : public juce::Component
        {
        public:
            juce::StringArray presets;
            int presetIndex = 0;

            ColumnPresetSelector() = default;

            void paint(juce::Graphics& g) override
            {
                juce::Colour borderCol = juce::Colour(0xff6b6f76);
                juce::Colour fillCol = juce::Colour(0xff121418);
                juce::Colour btnFill = juce::Colour(0xff1a1d22);

                g.setFont(juce::FontOptions(10.5f, juce::Font::plain));
                g.setColour(juce::Colours::white.withAlpha(0.88f));

                auto leftR = leftBtn_.toFloat();
                g.setColour(btnFill);
                g.fillRect(leftR);
                g.setColour(borderCol);
                g.drawRect(leftBtn_, 1);
                g.drawText("<", leftR, juce::Justification::centred, true);

                auto rightR = rightBtn_.toFloat();
                g.setColour(btnFill);
                g.fillRect(rightR);
                g.setColour(borderCol);
                g.drawRect(rightBtn_, 1);
                g.drawText(">", rightR, juce::Justification::centred, true);

                auto midR = centerBox_.toFloat();
                g.setColour(fillCol);
                g.fillRect(midR);
                g.setColour(borderCol);
                g.drawRect(centerBox_, 1);

                juce::String line = (presetIndex >= 0 && presetIndex < presets.size()) ? presets[presetIndex] : juce::String("-");
                g.setColour(juce::Colours::white.withAlpha(0.92f));
                g.drawFittedText(line, textArea_.reduced(4, 0), juce::Justification::centredLeft, 1);

                g.setColour(juce::Colours::white.withAlpha(0.55f));
                g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
                g.drawText(juce::String::fromUTF8(u8"\u2195"), arrowBox_.toFloat(), juce::Justification::centred, true);
            }

            void resized() override
            {
                const int w = getWidth();
                const int h = getHeight();
                const int aw = 18;
                leftBtn_ = { 0, 0, aw, h };
                rightBtn_ = { w - aw, 0, aw, h };
                centerBox_ = { aw, 0, w - 2 * aw, h };
                const int arrowW = 20;
                arrowBox_ = { centerBox_.getRight() - arrowW, centerBox_.getY(), arrowW, centerBox_.getHeight() };
                textArea_ = centerBox_.withTrimmedRight(arrowW);
            }

            void mouseDown(const juce::MouseEvent& e) override
            {
                const juce::Point<int> p = e.getPosition();
                if (leftBtn_.contains(p))
                {
                    if (presets.size() > 0) presetIndex = (presetIndex - 1 + (int)presets.size()) % (int)presets.size();
                    repaint();
                }
                else if (rightBtn_.contains(p))
                {
                    if (presets.size() > 0) presetIndex = (presetIndex + 1) % (int)presets.size();
                    repaint();
                }
                else if (centerBox_.contains(p))
                {
                    juce::PopupMenu m;
                    for (int i = 0; i < presets.size(); ++i)
                        m.addItem(i + 1, presets[i]);
                    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this),
                                      [this](int r) {
                                          if (r > 0 && r <= presets.size()) { presetIndex = r - 1; repaint(); }
                                      });
                }
            }

        private:
            juce::Rectangle<int> leftBtn_, rightBtn_, centerBox_, textArea_, arrowBox_;
        };

        class HeaderButton : public juce::Component
        {
        public:
            enum class Kind { Save, Paste, Menu, Run };

            explicit HeaderButton(Kind k) : kind(k) {}

            void paint(juce::Graphics& g) override
            {
                const bool run = (kind == Kind::Run);
                const bool menu = (kind == Kind::Menu);
                const bool squareIcon = (kind == Kind::Save || kind == Kind::Paste);

                auto r = getLocalBounds();
                auto rf = r.toFloat();
                juce::Colour fill = run ? juce::Colour(0xff113b54) : juce::Colour(0xff1a1d22);
                juce::Colour border = run ? juce::Colour(0xff1ca0d6) : juce::Colour(0xff6b6f76);
                juce::Colour text = run ? juce::Colour(0xff44d0ff) : juce::Colours::white.withAlpha(0.9f);

                g.setColour(fill);
                if (run) g.fillRoundedRectangle(rf, 4.0f); else g.fillRect(rf);
                g.setColour(border);
                if (run) g.drawRoundedRectangle(rf.reduced(0.5f), 4.0f, 1.0f); else g.drawRect(r, 1);

                g.setColour(text);
                if (kind == Kind::Run)
                {
                    g.setFont(juce::FontOptions(21.0f, juce::Font::bold));
                    g.drawText(juce::String::fromUTF8(u8"\u25B8"), r.removeFromLeft(18), juce::Justification::centred, true);
                    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
                    g.drawText("RUN", r, juce::Justification::centredLeft, true);
                }
                else if (kind == Kind::Menu)
                {
                    g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
                    auto left = r.removeFromLeft(r.getWidth() - 14);
                    g.drawText("MENU", left, juce::Justification::centred, true);
                    g.setFont(juce::FontOptions(10.0f, juce::Font::plain));
                    g.drawText(juce::String::fromUTF8(u8"\u25BE"), r, juce::Justification::centred, true);
                }
                else if (squareIcon)
                {
                    auto icon = getLocalBounds().reduced(8);
                    if (kind == Kind::Save)
                    {
                        // disquette
                        g.drawRect(icon, 1);
                        g.fillRect(icon.removeFromTop(5));
                        g.setColour(fill.brighter(0.12f));
                        g.fillRect(icon.removeFromBottom(6).reduced(2, 1));
                    }
                    else
                    {
                        // clipboard
                        auto clip = icon.reduced(1);
                        g.drawRect(clip, 1);
                        auto tab = juce::Rectangle<int>(clip.getX() + 3, clip.getY() - 3, clip.getWidth() - 6, 4);
                        g.fillRect(tab);
                        g.drawLine((float)clip.getX() + 3.f, (float)clip.getY() + 5.f, (float)clip.getRight() - 3.f, (float)clip.getY() + 5.f, 1.0f);
                        g.drawLine((float)clip.getX() + 3.f, (float)clip.getY() + 9.f, (float)clip.getRight() - 3.f, (float)clip.getY() + 9.f, 1.0f);
                    }
                }
            }

            void mouseDown(const juce::MouseEvent&) override
            {
                if (onClick) onClick();
            }

            Kind kind;
            std::function<void()> onClick;
        };

        class IcaSignalListComponent : public juce::Component
        {
        public:
            void setRecording(Recording* rec)
            {
                recording_ = rec;
                updateHeight();
                repaint();
            }

            void paint(juce::Graphics& g) override
            {
                g.fillAll(juce::Colour(0xff060b13));

                if (recording_ == nullptr)
                {
                    g.setColour(juce::Colours::white.withAlpha(0.40f));
                    g.setFont(juce::FontOptions(13.0f, juce::Font::plain));
                    g.drawText("No recording", getLocalBounds(), juce::Justification::centred, true);
                    return;
                }
                if (! recording_->icaDecompositionValid || recording_->icaTimeCourses.size() < 2)
                {
                    g.setColour(juce::Colours::white.withAlpha(0.40f));
                    g.setFont(juce::FontOptions(12.0f, juce::Font::plain));
                    g.drawText(SignalStudioUtf8::str(
                                   u8"NEURICA : appuyez sur RUN pour lancer l\u2019ICA\n"
                                   u8"(les IC apparaissent ici, l\u2019EEG reste dans les canaux)."),
                               getLocalBounds().reduced(8),
                               juce::Justification::centred,
                               true);
                    return;
                }

                const int rowH = 48;
                const int rowGap = 4;
                const int leftInfoW = 34;
                const int labelPillW = 30;
                const int labelGutter = 10;
                const int rightPad = 3;
                const int waveX = leftInfoW;
                const int waveW = juce::jmax(16, getWidth() - waveX - labelGutter - labelPillW - rightPad);

                for (int i = 0; i < (int) recording_->icaTimeCourses.size(); ++i)
                {
                    const int y = i * (rowH + rowGap);
                    auto row = juce::Rectangle<int>(0, y, getWidth(), rowH);
                    if ((i & 1) == 0)
                    {
                        g.setColour(juce::Colours::white.withAlpha(0.015f));
                        g.fillRect(row);
                    }
                    g.setColour(juce::Colours::white.withAlpha(0.06f));
                    g.drawRect(row, 1);

                    g.setColour(juce::Colours::white.withAlpha(0.42f));
                    g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
                    g.drawText(juce::String(i + 1).paddedLeft('0', 2), 3, y, leftInfoW - 6, rowH, juce::Justification::centredLeft, true);

                    const auto& samples = recording_->icaTimeCourses[(size_t) i];
                    if (samples.size() < 2)
                        continue;

                    const size_t nSamp = samples.size();
                    const double sr = recording_->sampleRate > 1.0 ? recording_->sampleRate : 250.0;
                    const size_t win = juce::jmin(nSamp, (size_t) juce::jmax(600, (int) std::lround(sr * 2.5)));
                    const size_t t0 = (nSamp > win) ? (nSamp - win) / 2 : 0;
                    const size_t tEnd = t0 + win - 1;

                    float maxAbs = 1.0e-6f;
                    const size_t probeStep = juce::jmax((size_t)1, win / (size_t)768);
                    for (size_t s = t0; s <= tEnd; s += probeStep)
                        maxAbs = juce::jmax(maxAbs, std::abs(samples[s]));
                    const float centerY = (float)y + (float)rowH * 0.5f;
                    const float scaleY = ((float)rowH * 0.38f) / maxAbs;

                    const juce::Colour waveCol = juce::Colour(0xff49de85).withAlpha(0.92f);
                    g.setColour(waveCol);
                    for (int px = 0; px < waveW; ++px)
                    {
                        const double u0 = (double)px / (double)juce::jmax(1, waveW);
                        const double u1 = (double)(px + 1) / (double)juce::jmax(1, waveW);
                        size_t i0 = t0 + (size_t) std::floor(u0 * (double)(win - 1));
                        size_t i1 = t0 + (size_t) std::ceil(u1 * (double)(win - 1)) + 1;
                        i0 = juce::jmin(i0, tEnd);
                        i1 = juce::jmin(i1, tEnd + 1);
                        if (i1 <= i0) i1 = i0 + 1;
                        float vmin = samples[i0], vmax = samples[i0];
                        for (size_t ii = i0; ii < i1 && ii < nSamp; ++ii)
                        {
                            const float v = samples[ii];
                            vmin = juce::jmin(vmin, v);
                            vmax = juce::jmax(vmax, v);
                        }
                        const float x = (float)(waveX + px) + 0.5f;
                        const float yHi = centerY - vmax * scaleY;
                        const float yLo = centerY - vmin * scaleY;
                        g.drawLine(x, yHi, x, yLo, 0.65f);
                    }

                    juce::String lab = (recording_ != nullptr && (int) i < (int) recording_->icaClassifierLabels.size())
                        ? recording_->icaClassifierLabels[(size_t) i] : juce::String();
                    if (lab.isEmpty())
                        lab = "?";
                    const int pillH = 14;
                    const int pillY = y + (rowH - pillH) / 2;
                    auto pillR = juce::Rectangle<int>(getWidth() - rightPad - labelPillW, pillY, labelPillW, pillH);
                    juce::Colour pillBg = juce::Colour(0xff1e2a20);
                    juce::Colour pillText = juce::Colours::white.withAlpha(0.88f);
                    juce::String u = lab.toUpperCase();
                    if (u.contains ("BRAIN")) { pillBg = juce::Colour(0xff15251c); pillText = juce::Colour(0xff4cd97a); }
                    else if (u.contains ("EYE") || u.contains ("EOG")) { pillBg = juce::Colour(0xff2a2215); pillText = juce::Colour(0xffe8a64a); }
                    else if (u.contains ("MUSCLE") || u.contains ("EMG")) { pillBg = juce::Colour(0xff2a1515); pillText = juce::Colour(0xffff6b5c); }
                    else if (u.contains ("HEART") || u.contains ("ECG")) { pillBg = juce::Colour(0xff241528); pillText = juce::Colour(0xffb87cff); }
                    g.setColour(pillBg);
                    g.fillRoundedRectangle(pillR.toFloat(), 3.0f);
                    g.setColour(pillText.withAlpha(0.45f));
                    g.drawRoundedRectangle(pillR.toFloat().reduced(0.35f), 3.0f, 0.5f);
                    g.setFont(juce::FontOptions(5.8f, juce::Font::bold));
                    g.setColour(pillText);
                    g.drawFittedText(lab, pillR.reduced(1, 0), juce::Justification::centred, 1);
                }
            }

        private:
            void updateHeight()
            {
                const int rowH = 48;
                const int rowGap = 4;
                const int n = (recording_ != nullptr && recording_->icaDecompositionValid)
                    ? (int) recording_->icaTimeCourses.size() : 0;
                const int h = juce::jmax(1, n > 0 ? (n * (rowH + rowGap) - rowGap) : 120);
                setSize(getWidth(), h);
            }

            Recording* recording_ = nullptr;
        };

        /** Bande fine sous le preset OSC A : KEPT / REJ / BRAIN% / SNR (couleurs type maquette). */
        class OscAIcaMetricsBar : public juce::Component
        {
        public:
            void setRecording (Recording* r)
            {
                recording_ = r;
                repaint();
            }

            void paint (juce::Graphics& g) override
            {
                const auto r = getLocalBounds().toFloat();
                g.setColour (juce::Colour (0xff121214));
                g.fillRect (r);

                const juce::Colour labelCol (0xff666666);
                const juce::Colour valueNeutral (0xffD1D1D1);
                const juce::Colour valueRej (0xffE57373);
                const juce::Colour valueBrain (0xff81C784);

                int kept = 0, rej = 0;
                if (recording_ != nullptr)
                {
                    std::vector<int> ix;
                    EegIcaChannelFilter::collectIcaIclabelSensorIndices (*recording_, ix);
                    kept = (int) ix.size();
                    rej = juce::jmax (0, (int) recording_->channels.size() - kept);
                }

                juce::String brainStr = SignalStudioUtf8::str(u8"\u2014");
                juce::String snrStr = SignalStudioUtf8::str(u8"\u2014");

                if (recording_ != nullptr && recording_->icaDecompositionValid
                    && recording_->icaTimeCourses.size() >= 2
                    && recording_->icaClassifierLabels.size() == recording_->icaTimeCourses.size())
                {
                    const int K = (int) recording_->icaTimeCourses.size();
                    double brainVar = 0.0, otherVar = 1e-30, totalVar = 1e-30;
                    for (int k = 0; k < K; ++k)
                    {
                        double acc = 0.0;
                        for (float s : recording_->icaTimeCourses[(size_t) k])
                            acc += (double) s * (double) s;
                        totalVar += acc;
                        const juce::String lab = recording_->icaClassifierLabels[(size_t) k].toUpperCase();
                        if (lab.contains ("BRAIN"))
                            brainVar += acc;
                        else
                            otherVar += acc;
                    }
                    if (totalVar > 1e-20)
                    {
                        const double brainPct = 100.0 * brainVar / totalVar;
                        brainStr = juce::String (std::lround (brainPct)) + "%";
                    }
                    const double snrLin = brainVar / otherVar;
                    if (snrLin > 1.0e-18 && std::isfinite (snrLin))
                    {
                        const double snrDb = 10.0 * std::log10 (snrLin);
                        snrStr = juce::String (juce::jlimit (-99.9, 99.9, snrDb), 1) + "dB";
                    }
                }

                const int marginX = 10;
                const int nCols = 4;
                const int cellW = juce::jmax (40, (getWidth() - 2 * marginX) / nCols);

                auto drawCell = [&] (int col, const juce::String& lab, const juce::String& val, juce::Colour valCol) {
                    juce::Rectangle<int> cell (marginX + col * cellW, 0, cellW, getHeight());
                    cell = cell.reduced (2, 0);
                    g.setFont (juce::FontOptions (10.0f, juce::Font::plain));
                    g.setColour (labelCol);
                    const int labW = juce::jmin (cell.getWidth() - 6,
                                                 (int) std::ceil ((double) g.getCurrentFont().getStringWidthFloat (lab)));
                    auto labArea = cell.removeFromLeft (juce::jmin (labW + 5, cell.getWidth()));
                    g.drawText (lab, labArea, juce::Justification::centredLeft, true);
                    g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
                    g.setColour (valCol);
                    g.drawText (val, cell, juce::Justification::centredLeft, true);
                };

                drawCell (0, "KEPT", juce::String (kept), valueNeutral);
                drawCell (1, "REJ", juce::String (rej), valueRej);
                drawCell (2, "BRAIN%", brainStr, valueBrain);
                drawCell (3, "SNR", snrStr, valueNeutral);
            }

        private:
            Recording* recording_ = nullptr;
        };

        explicit ContentComponent(const juce::String& name, ICAWindow& owner)
            : toolName(name), owner_(owner)
        {
            setOpaque(true);
            label_.setText("NEURICA TOOL (placeholder)", juce::dontSendNotification);
            label_.setJustificationType(juce::Justification::centred);
            label_.setVisible(false);
            addAndMakeVisible(label_);

            algorithmLabel_.setText("ALGORITHM", juce::dontSendNotification);
            algorithmLabel_.setFont(juce::FontOptions(9.0f, juce::Font::bold));
            algorithmLabel_.setJustificationType(juce::Justification::centredLeft);
            algorithmLabel_.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.55f));
            addAndMakeVisible(algorithmLabel_);

            algorithmCombo_.addItem("[P] FastICA", 1);
            algorithmCombo_.addItem("[P] Infomax", 2);
            algorithmCombo_.addItem("[P] Extended Infomax", 3);
            algorithmCombo_.addItem("[P] Picard", 4);
            algorithmCombo_.addItem("[P] Picard-O", 5);
            algorithmCombo_.addItem("[B] SOBI", 6);
            algorithmCombo_.addItem("[B] JADE", 7);
            algorithmCombo_.addItem("[B] RICA", 8);
            algorithmCombo_.addItem("[B] SICA", 9);
            algorithmCombo_.addItem("[B] kICA", 10);
            algorithmCombo_.addItem("[B] TICA", 11);
            algorithmCombo_.addItem("[B] SlowICA", 12);
            algorithmCombo_.addItem("[R] RobustICA", 13);
            algorithmCombo_.addItem("[R] Complex ICA", 14);
            algorithmCombo_.addItem("[R] Group ICA", 15);
            algorithmCombo_.addItem("[R] VAE-ICA", 16);
            algorithmCombo_.addItem("[R] iVAE", 17);
            algorithmCombo_.addItem("[R] Flow-ICA", 18);
            algorithmCombo_.addItem("[R] TCL", 19);
            algorithmCombo_.addItem("[R] AMICA-like", 20);
            algorithmCombo_.setSelectedId(1, juce::dontSendNotification);
            addAndMakeVisible(algorithmCombo_);

            icaStatusLabel_.setFont(juce::FontOptions(8.5f));
            icaStatusLabel_.setJustificationType(juce::Justification::centredLeft);
            icaStatusLabel_.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.38f));
            addAndMakeVisible(icaStatusLabel_);

            addAndMakeVisible(windowControlStrip);
            addAndMakeVisible(presetSelector_);
            addAndMakeVisible(saveButton_);
            addAndMakeVisible(pasteButton_);
            addAndMakeVisible(menuButton_);
            addAndMakeVisible(runButton_);
            addAndMakeVisible(oscAPreset_);
            addAndMakeVisible(oscBPreset_);
            addAndMakeVisible(filterPreset_);
            oscAViewport_.setViewedComponent(&oscAList_, false);
            /** Pas de barre visible ; défilement vertical molette / trackpad (flags 3–4). */
            oscAViewport_.setScrollBarsShown (false, false, true, false);
            addAndMakeVisible(oscAViewport_);
            addAndMakeVisible(oscAMetricsBar_);

            oscAPreset_.presets.add(juce::String::fromUTF8(u8"ICLabel (DNN) — Auto-Classifier"));
            oscAPreset_.presets.add(juce::String::fromUTF8(u8"FastICA — Components"));
            oscBPreset_.presets.add(juce::String::fromUTF8(u8"Raw EEG — Butterfly"));
            oscBPreset_.presets.add(juce::String::fromUTF8(u8"Average Reference — Monitor"));
            filterPreset_.presets.add(juce::String::fromUTF8(u8"Freq Analysis — Welch"));
            filterPreset_.presets.add(juce::String::fromUTF8(u8"Spectral — Multitaper"));

            modeButtons.add(new ModeToggle("ICA"));
            modeButtons.add(new ModeToggle("RECON"));
            modeButtons.add(new ModeToggle("CLASSIFY"));
            modeButtons.add(new ModeToggle("GLOBAL"));
            for (int i = 0; i < modeButtons.size(); ++i)
            {
                addAndMakeVisible(modeButtons[i]);
                modeButtons[i]->onSelect = [this, i]() { setSelectedMode(i); };
            }
            menuButton_.onClick = [this]() {
                juce::PopupMenu m;
                m.addItem(1, "Open preset...");
                m.addItem(2, "Save preset as...");
                m.addSeparator();
                m.addItem(3, "Reset");
                m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(&menuButton_));
            };
            setSelectedMode(0);
            runButton_.onClick = [this]() { startFastIcaIfPossible(); };
            refreshFromRecording();
        }

        void refreshFromRecording()
        {
            refreshOscAView();
        }

        void paint(juce::Graphics& g) override
        {
            g.fillAll(SignalProcessorColours::background());

            juce::Rectangle<int> topBar(0, 0, getWidth(), topStripHeight);
            g.setColour(juce::Colour(0xff0B0B0D));
            g.fillRect(topBar);
            g.setColour(juce::Colours::white.withAlpha(0.1f));
            g.fillRect(topBar.getX(), topBar.getBottom() - 1, topBar.getWidth(), 1);

            juce::Rectangle<int> header(0, topStripHeight, getWidth(), headerHeight);
            g.setColour(juce::Colour(0xff14161a));
            g.fillRect(header);
            g.setColour(juce::Colours::white.withAlpha(0.1f));
            g.fillRect(header.getX(), header.getBottom() - 1, header.getWidth(), 1);

            juce::Rectangle<int> sectionsBar(0, topStripHeight + headerHeight, getWidth(), sectionStripHeight);
            g.setColour(juce::Colour(0xff111318));
            g.fillRect(sectionsBar);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.fillRect(sectionsBar.getX(), sectionsBar.getBottom() - 1, sectionsBar.getWidth(), 1);

            g.setColour(juce::Colour(0xff00D9FF));
            g.setFont(juce::FontOptions(24.0f, juce::Font::bold));
            const int leftPad = 12;
            g.drawText(toolName.toUpperCase(), juce::Rectangle<int>(leftPad, header.getY() + 2, 170, header.getHeight() - 4),
                       juce::Justification::centredLeft, true);

            const SectionGeom sec = sectionGeom();
            const int secY = sectionsBar.getY();

            auto drawSectionHeader = [&](int x, int w, const juce::String& title, const juce::String& subtitle) {
                juce::Rectangle<int> r(x, secY, w, sectionHeaderHeight);
                g.setColour(juce::Colour(0xff2af0cf));
                g.fillEllipse((float)r.getX() + 6.0f, (float)r.getCentreY() - 4.0f, 8.0f, 8.0f);
                g.setColour(juce::Colours::white.withAlpha(0.92f));
                g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
                g.drawText(title, r.withTrimmedLeft(20).withWidth(76), juce::Justification::centredLeft, true);
                if (subtitle.isNotEmpty())
                {
                    g.setColour(juce::Colours::white.withAlpha(0.38f));
                    g.setFont(juce::FontOptions(11.0f, juce::Font::plain));
                    g.drawText(subtitle, r.withTrimmedLeft(98), juce::Justification::centredLeft, true);
                }
            };

            drawSectionHeader(sec.oscAX, sec.oscAW, "OSC A", juce::String::fromUTF8(u8"— ICA COMPONENTS"));
            drawSectionHeader(sec.oscBX, sec.oscBW, "OSC B", juce::String::fromUTF8(u8"— SIGNAL MONITOR"));
            drawSectionHeader(sec.filterX, sec.filterW, "FILTER", {});

            juce::Rectangle<int> methodHdr(sec.methodX, secY, sec.methodW, sectionHeaderHeight);
            g.setColour(juce::Colour(0xff2af0cf));
            g.fillEllipse((float)methodHdr.getX() + 6.0f, (float)methodHdr.getCentreY() - 4.0f, 8.0f, 8.0f);
            g.setColour(juce::Colours::white.withAlpha(0.92f));
            g.setFont(juce::FontOptions(15.0f, juce::Font::bold));
            g.drawText("METHOD", methodHdr.withTrimmedLeft(20).withWidth(78), juce::Justification::centredLeft, true);
            {
                juce::Rectangle<int> cfg(methodHdr.getRight() - 42, methodHdr.getCentreY() - 8, 36, 16);
                g.setColour(juce::Colour(0xff1e2228));
                g.fillRoundedRectangle(cfg.toFloat(), 3.0f);
                g.setColour(juce::Colours::white.withAlpha(0.35f));
                g.drawRoundedRectangle(cfg.toFloat(), 3.0f, 0.8f);
                g.setFont(juce::FontOptions(9.0f, juce::Font::bold));
                g.setColour(juce::Colours::white.withAlpha(0.55f));
                g.drawText("CFG", cfg, juce::Justification::centred, true);
            }

            // Séparateurs METHOD | OSC A | OSC B | FILTER, prolongés verticalement jusqu’à la bande blanche
            g.setColour(juce::Colours::white.withAlpha(0.10f));
            {
                const float yLineTop = (float) secY + 3.0f;
                const float yLineBottom = (float) juce::jmax (0, getHeight() - 1 - bottomWhiteBandHeight);
                if (yLineBottom > yLineTop)
                {
                    g.drawVerticalLine (sec.methodX + sec.methodW, yLineTop, yLineBottom);
                    g.drawVerticalLine (sec.oscAX + sec.oscAW, yLineTop, yLineBottom);
                    g.drawVerticalLine (sec.oscBX + sec.oscBW, yLineTop, yLineBottom);
                }
            }

            juce::Rectangle<int> whiteBand(0, getHeight() - bottomWhiteBandHeight, getWidth(), bottomWhiteBandHeight);
            g.setColour(juce::Colours::white);
            g.fillRect(whiteBand);

            auto windowBounds = getLocalBounds().toFloat();
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.drawRoundedRectangle(windowBounds.reduced(0.5f), 4.0f, 1.0f);
        }

        void resized() override
        {
            const int stripW = WindowControlStrip::getPreferredWidth();
            const int yStrip = juce::jmax(0, (topStripHeight - WindowControlStrip::buttonSize) / 2);
            windowControlStrip.setBounds(getWidth() - stripW, yStrip, stripW, WindowControlStrip::buttonSize);

            juce::Rectangle<int> headerArea = getLocalBounds().withTrimmedTop(topStripHeight).removeFromTop(headerHeight);
            const int leftPad = 12;
            const int titleW = 160;
            const int firstToggleX = leftPad + titleW + 4;
            const int toggleW = 48;
            const int toggleGap = 2;
            const int vPad = 8;
            int x = firstToggleX;
            for (int i = 0; i < modeButtons.size(); ++i)
            {
                modeButtons[i]->setBounds(x, headerArea.getY() + vPad, toggleW, headerArea.getHeight() - vPad * 2);
                x += toggleW + toggleGap;
            }

            const int presetH = 24;
            const int gapAfterToggles = 10;
            const int presetY = headerArea.getCentreY() - presetH / 2;
            const int marginRight = 12;
            const int btnGap = 6;
            const int iconW = 26;
            const int menuW = 64;
            const int runW = 76;
            int controlsW = runW + btnGap + menuW + btnGap + iconW + btnGap + iconW;
            int controlsRight = getWidth() - marginRight;
            int controlsLeft = controlsRight - controlsW;

            runButton_.setBounds(controlsLeft, presetY - 1, runW, presetH + 2);
            controlsLeft += runW + btnGap;
            menuButton_.setBounds(controlsLeft, presetY, menuW, presetH);
            controlsLeft += menuW + btnGap;
            pasteButton_.setBounds(controlsLeft, presetY, iconW, presetH);
            controlsLeft += iconW + btnGap;
            saveButton_.setBounds(controlsLeft, presetY, iconW, presetH);

            const int presetRight = runButton_.getX() - 8;
            const int minPresetW = 150;
            const int maxPresetW = 280;
            const int afterTogglesX = x + gapAfterToggles;
            const int availW = juce::jmax(0, presetRight - afterTogglesX);
            int presetW = juce::jmin(maxPresetW, juce::jmax(minPresetW, availW));
            if (availW < minPresetW)
                presetW = availW;
            presetSelector_.setBounds(presetRight - presetW, presetY, presetW, presetH);

            const SectionGeom sec = sectionGeom();
            const int yPresetRow = topStripHeight + headerHeight + sectionHeaderHeight;
            const int ph = sectionPresetRowHeight - 6;
            const int py = yPresetRow + 3;
            // Largeur = intervalle exact entre les lignes verticales (même X que le tracé paint)
            const int oscAContentX  = sec.methodX + sec.methodW;
            const int oscAContentW  = juce::jmax(40, (sec.oscAX + sec.oscAW)  - (sec.methodX + sec.methodW));
            const int oscBContentX  = sec.oscAX + sec.oscAW;
            const int oscBContentW  = juce::jmax(40, (sec.oscBX + sec.oscBW)  - (sec.oscAX + sec.oscAW));
            const int filterContentX  = sec.oscBX + sec.oscBW;
            const int filterContentW  = juce::jmax(40, (sec.filterX + sec.filterW) - (sec.oscBX + sec.oscBW));

            oscAPreset_.setBounds(oscAContentX, py, oscAContentW, ph);
            oscBPreset_.setBounds(oscBContentX, py, oscBContentW, ph);
            filterPreset_.setBounds(filterContentX, py, filterContentW, ph);

            oscAMetricsBar_.setBounds(oscAContentX, oscAPreset_.getBottom(),
                                      oscAContentW, oscAMetricsBarHeight);

            auto body = getLocalBounds().withTrimmedTop(topStripHeight + headerHeight + sectionStripHeight);
            body.removeFromTop(40); // marge demandée sous l'en-tête avant la zone basse
            body.removeFromBottom(bottomWhiteBandHeight);
            {
                int aw = juce::jmin(algorithmColumnWidth, body.getWidth());
                auto leftCol = body.removeFromLeft(aw);
                const int hLab = 14;
                const int hCombo = 24;
                const int hStatus = 16;
                algorithmLabel_.setBounds(leftCol.removeFromTop(hLab));
                algorithmCombo_.setBounds(leftCol.removeFromTop(hCombo));
                icaStatusLabel_.setBounds(leftCol.removeFromTop(hStatus));
            }
            label_.setBounds(body.reduced(10));

            /** Collée sous la barre métriques, même largeur que le preset (colonne OSC A). */
            const int viewY = oscAMetricsBar_.getBottom();
            const int viewH = juce::jmax(60, getHeight() - viewY - bottomWhiteBandHeight);
            oscAViewport_.setBounds(oscAContentX, viewY, juce::jmax(100, oscAContentW), viewH);
            oscAList_.setSize(juce::jmax(1, oscAViewport_.getWidth()), oscAList_.getHeight());
            refreshOscAView();
        }

        void mouseDown(const juce::MouseEvent& e) override
        {
            if (e.y < topStripHeight && !windowControlStrip.getBounds().contains(e.getPosition()))
            {
                if (auto* dw = findParentComponentOfClass<juce::DocumentWindow>())
                    windowDragger.startDraggingComponent(dw, e);
            }
        }

        void mouseDrag(const juce::MouseEvent& e) override
        {
            if (auto* dw = findParentComponentOfClass<juce::DocumentWindow>())
                windowDragger.dragComponent(dw, e, nullptr);
        }

    private:
        struct SectionGeom
        {
            int methodX = 0, methodW = 0, oscAX = 0, oscAW = 0, oscBX = 0, oscBW = 0, filterX = 0, filterW = 0;
        };

        SectionGeom sectionGeom() const
        {
            SectionGeom g;
            const int W = getWidth();
            const int margin = 8;
            const int s1W = 150;
            const int s2W = 320;
            const int s3W = 320;
            int sx = margin;
            g.methodX = sx;
            g.methodW = s1W;
            sx += s1W;
            g.oscAX = sx + 4;
            g.oscAW = s2W - 4;
            sx += s2W;
            g.oscBX = sx + 4;
            g.oscBW = s3W - 4;
            sx += s3W;
            g.filterX = sx + 4;
            g.filterW = juce::jmax(0, W - (sx + margin));
            return g;
        }

        void setSelectedMode(int index)
        {
            selectedMode = juce::jlimit(0, modeButtons.size() - 1, index);
            for (int i = 0; i < modeButtons.size(); ++i)
                modeButtons[i]->selected = (i == selectedMode);
            repaint();
        }

        void startFastIcaIfPossible()
        {
            auto* rec = owner_.getRecording();
            if (rec == nullptr)
            {
                icaStatusLabel_.setText("no recording", juce::dontSendNotification);
                return;
            }

            if (algorithmCombo_.getSelectedId() < 1)
            {
                icaStatusLabel_.setText("select algorithm", juce::dontSendNotification);
                return;
            }

            icaStatusLabel_.setText("running...", juce::dontSendNotification);
            runButton_.setEnabled(false);

            juce::Component::SafePointer<ContentComponent> safeThis(this);
            const int algoSelection = algorithmCombo_.getSelectedId();
            if (algoSelection >= 13)
            {
                juce::AlertWindow::showMessageBoxAsync(
                    juce::AlertWindow::WarningIcon,
                    "NEURICA - Research Algorithm",
                    "Selected ICA algorithm is marked Research and may be slower or less stable.");
            }
            juce::Thread::launch([safeThis, rec, algoSelection]() {
                juce::String err;
                juce::String icaAsyncWarning;
                bool ok = false;
                bool dnnOk = true;
                juce::String dnnErr;
                try
                {
                    juce::String algoKey = "fastica";
                    switch (algoSelection)
                    {
                        case 2: algoKey = "infomax"; break;
                        case 3: algoKey = "extended-infomax"; break;
                        case 4: algoKey = "picard"; break;
                        case 5: algoKey = "picard-o"; break;
                        case 6: algoKey = "sobi"; break;
                        case 7: algoKey = "jade"; break;
                        case 8: algoKey = "rica"; break;
                        case 9: algoKey = "sica"; break;
                        case 10: algoKey = "kica"; break;
                        case 11: algoKey = "tica"; break;
                        case 12: algoKey = "slowica"; break;
                        case 13: algoKey = "robustica"; break;
                        case 14: algoKey = "complex-ica"; break;
                        case 15: algoKey = "group-ica"; break;
                        case 16: algoKey = "vae-ica"; break;
                        case 17: algoKey = "ivae"; break;
                        case 18: algoKey = "flow-ica"; break;
                        case 19: algoKey = "tcl"; break;
                        case 20: algoKey = "amica"; break;
                        default: break;
                    }
                    ok = FastIca::runOnRecording (*rec, err, &icaAsyncWarning, algoKey);
                    if (ok)
                    {
                        ICLabelClassifier dnn;
                        dnnOk = dnn.classify (*rec, dnnErr);
                    }
                }
                catch (const std::exception& e)
                {
                    ok = false;
                    err = e.what();
                }
                catch (...)
                {
                    ok = false;
                    err = "Exception inconnue pendant l’ICA ou le classifieur.";
                }

                juce::MessageManager::callAsync([safeThis, ok, err, dnnOk, dnnErr, rec, icaAsyncWarning]() {
                    if (safeThis == nullptr)
                        return;
                    if (ok)
                    {
                        juce::String st = "done";
                        if (rec != nullptr && rec->icaFittedTimeSamples > 0)
                        {
                            const int sensorT = EegIcaChannelFilter::firstIcaSensorNumSamples (*rec);
                            if (sensorT > rec->icaFittedTimeSamples)
                                st << " · IC " << rec->icaFittedTimeSamples << "/" << sensorT << " pts";
                        }
                        if (icaAsyncWarning.isNotEmpty())
                            st << " · canaux asynchrones";
                        if (! dnnOk)
                            st << " · ICLabel KO";
                        safeThis->icaStatusLabel_.setText(st, juce::dontSendNotification);
                        safeThis->refreshOscAView();
                        if (safeThis->owner_.onIcaRunComplete)
                            safeThis->owner_.onIcaRunComplete();
                        if (icaAsyncWarning.isNotEmpty())
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::AlertWindow::WarningIcon,
                                "NEURICA - Canaux asynchrones",
                                icaAsyncWarning);
                        if (! dnnOk && dnnErr.isNotEmpty())
                            juce::AlertWindow::showMessageBoxAsync(
                                juce::AlertWindow::WarningIcon, "NEURICA - ICLabel", dnnErr);
                    }
                    else
                    {
                        safeThis->icaStatusLabel_.setText("error", juce::dontSendNotification);
                        juce::AlertWindow::showMessageBoxAsync(
                            juce::AlertWindow::WarningIcon, "NEURICA - Fast ICA", err);
                    }
                    safeThis->runButton_.setEnabled(true);
                });
            });
        }

        void refreshOscAView()
        {
            oscAMetricsBar_.setRecording(owner_.getRecording());
            oscAList_.setRecording(owner_.getRecording());
            oscAList_.setSize(juce::jmax(1, oscAViewport_.getWidth()), oscAList_.getHeight());
            oscAViewport_.setViewPosition(0, juce::jmin(oscAViewport_.getViewPositionY(),
                                                        juce::jmax(0, oscAList_.getHeight() - oscAViewport_.getHeight())));
        }

        juce::String toolName;
        ICAWindow& owner_;
        juce::Label label_;
        juce::Label algorithmLabel_;
        juce::ComboBox algorithmCombo_;
        juce::Label icaStatusLabel_;
        WindowControlStrip windowControlStrip;
        juce::OwnedArray<ModeToggle> modeButtons;
        PresetSelector presetSelector_;
        HeaderButton saveButton_ { HeaderButton::Kind::Save };
        HeaderButton pasteButton_ { HeaderButton::Kind::Paste };
        HeaderButton menuButton_ { HeaderButton::Kind::Menu };
        HeaderButton runButton_ { HeaderButton::Kind::Run };
        ColumnPresetSelector oscAPreset_;
        OscAIcaMetricsBar oscAMetricsBar_;
        ColumnPresetSelector oscBPreset_;
        ColumnPresetSelector filterPreset_;
        juce::Viewport oscAViewport_;
        IcaSignalListComponent oscAList_;
        int selectedMode = 0;
        juce::ComponentDragger windowDragger;
    };

    // `recording_` before `content_` : ContentComponent ctor uses getRecording().
private:
    Recording* recording_ = nullptr;

public:
    ContentComponent content_;
};
