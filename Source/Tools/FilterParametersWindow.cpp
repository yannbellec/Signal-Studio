#include "FilterParametersWindow.h"
#include "Recording.h"
#include "DebugLog.h"
#include <cmath>

// --- SpectrumGraph Implementation ---

FilterParametersWindow::SpectrumGraph::SpectrumGraph(GraphicalSettings& s, const juce::String& name) 
    : settings(s), toolName(name) 
{
    currentType = (toolName == "FILTER PRO") ? "Bell" : toolName;
    if (currentType == "LOW PASS") currentType = "Low-Pass";
    else if (currentType == "HIGH PASS") currentType = "High-Pass";
    else if (currentType == "NOTCH") currentType = "Notch";
    else if (currentType == "BAND PASS") currentType = "Band-Pass";
    
    previousType = currentType;
    setMouseCursor(juce::MouseCursor::CrosshairCursor);
    startTimerHz(30); // Réduit de 60 à 30 Hz pour améliorer les performances 
}

void FilterParametersWindow::SpectrumGraph::timerCallback() 
{ 
    // Ne rien faire si le composant n'est pas visible
    if (!isVisible())
        return;
        
    const float now = (float)juce::Time::getMillisecondCounterHiRes();
    
    // --- Mode Cross-fade (300ms ease-smooth) ---
    auto easeSmooth = [](float& current, float target) {
        float diff = target - current;
        if (std::abs(diff) < 0.001f) { current = target; return; }
        current += diff * 0.15f; // Environ 300ms à 60Hz
    };
    
    easeSmooth(originalOpacity, targetOriginalOpacity);
    easeSmooth(filteredOpacity, targetFilteredOpacity);

    // --- Badge Slide-in Animation (250ms ease-smooth) ---
    auto easeBadge = [](float& current, float target) {
        float diff = target - current;
        if (std::abs(diff) < 0.001f) { current = target; return; }
        current += diff * 0.18f; // Légèrement plus rapide que le fondu pour 250ms
    };

    easeBadge(originalBadgePos, targetOriginalOpacity > 0.5f ? 1.0f : 0.0f);
    easeBadge(filteredBadgePos, targetFilteredOpacity > 0.5f ? 1.0f : 0.0f);

    // --- Update Visual EQ Bars (20 bars) with scrolling ---
    if (visualBars.size() != 20) visualBars.assign(20, 0.0f);
    
    // Vitesse 60px/s (60Hz -> 1px/frame)
    barScrollOffset += 1.0f;
    
    if (!actualFftDataDb.empty() && !actualFftFreqs.empty()) {
        float width = (float)getWidth();
        float currentTotalEnergy = 0.0f;
        if (width > 0) {
            for (int i = 0; i < 20; ++i) {
                float baseX = i * (width / 20.0f);
                float currentX = std::fmod(baseX + barScrollOffset, width);
                float freq = mapXToFreq(currentX, width);
                
                float energy = -100.0f;
                for (size_t j = 0; j < actualFftFreqs.size(); ++j) {
                    if (actualFftFreqs[j] >= freq) {
                        energy = actualFftDataDb[j];
                        break;
                    }
                }
                
                float normHeight = juce::jmap(energy, -80.0f, 10.0f, 0.0f, 1.0f);
                normHeight = juce::jlimit(0.05f, 1.0f, normHeight);
                visualBars[i] = normHeight; 
                currentTotalEnergy += normHeight;
            }
        }
        // Decay RMS level
        float targetRms = currentTotalEnergy / 20.0f;
        rmsLevel += (targetRms - rmsLevel) * 0.2f;

        // --- Update Stats every 100ms ---
        auto nowMs = juce::Time::getMillisecondCounter();
        if (nowMs - lastStatUpdateTime >= 100)
        {
            lastStatUpdateTime = nowMs;
            currentRmsDb = juce::jmap(targetRms, 0.0f, 1.0f, -80.0f, 10.0f);
            
            float currentMin = 100.0f;
            float currentMax = -100.0f;
            for (float db : actualFftDataDb) {
                if (db < currentMin) currentMin = db;
                if (db > currentMax) currentMax = db;
            }
            minDb = currentMin;
            maxDb = currentMax;
        }
    }

    if (morphStartTime > 0)
    {
        float elapsed = now - morphStartTime;
        if (elapsed < 400.0f) morphProgress = elapsed / 400.0f;
        else { morphProgress = 1.0f; morphStartTime = 0; previousType = currentType; }
    }
    const float step = 1.0f / 7.2f; 
    if (isMouseOverPoint) hoverProgress = std::min(1.0f, hoverProgress + step);
    else hoverProgress = std::max(0.0f, hoverProgress - step);
    
    if (releaseAnimStartTime > 0)
    {
        float elapsed = now - releaseAnimStartTime;
        if (elapsed < 150.0f) shakeOffset = 2.0f * std::sin((elapsed / 150.0f) * juce::MathConstants<float>::pi * 6.0f);
        else shakeOffset = 0;
        if (elapsed < 400.0f) flashOpacity = 1.0f - (elapsed / 400.0f);
        else flashOpacity = 0;
        if (elapsed < 500.0f) releaseScaleProgress = elapsed / 500.0f;
        else { releaseScaleProgress = 1.0f; releaseAnimStartTime = 0; }
    }
    repaint(); 
}

void FilterParametersWindow::SpectrumGraph::mouseMove(const juce::MouseEvent& e)
{
    isMouseOverPoint = e.position.getDistanceFrom(lastPointPos) < 15.0f;
    setMouseCursor(isMouseOverPoint || isDragging ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::CrosshairCursor);
}

void FilterParametersWindow::SpectrumGraph::mouseDown(const juce::MouseEvent& e)
{
    if (e.position.getDistanceFrom(lastPointPos) < 20.0f)
    {
        isDragging = true;
        releaseAnimStartTime = 0;
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
    }
}

void FilterParametersWindow::SpectrumGraph::mouseDrag(const juce::MouseEvent& e)
{
    if (isDragging)
    {
        float newX = juce::jlimit(0.0f, (float)getWidth(), (float)e.x);
        settings.filterCutoff = juce::jlimit(0.5f, 100.0f, mapXToFreq(newX, (float)getWidth()));

        auto area = getLocalBounds().toFloat();
        float totalH = area.getHeight() - 30.0f;
        float zeroY = area.getCentreY();
        float unitH = totalH / 120.0f;
        float newGain = (zeroY - (float)e.y) / unitH;
        newGain = juce::jlimit(-60.0f, 60.0f, newGain);
        if (std::abs(newGain) < 1.0f) newGain = 0.0f;
        settings.filterGain = newGain;

        if (auto* cc = findParentComponentOfClass<ContentComponent>())
            if (auto* fpw = cc->findParentComponentOfClass<FilterParametersWindow>())
                if (fpw->onParameterChanged) fpw->onParameterChanged();
        repaint();
    }
}

void FilterParametersWindow::SpectrumGraph::mouseUp(const juce::MouseEvent& e)
{
    if (isDragging)
    {
        isDragging = false;
        releaseAnimStartTime = (float)juce::Time::getMillisecondCounterHiRes();
        releaseScaleProgress = 0;
    }
    mouseMove(e);
}

void FilterParametersWindow::SpectrumGraph::triggerMorph(const juce::String& newType)
{
    if (currentType == newType) return;
    previousType = currentType;
    currentType = newType;
    morphStartTime = (float)juce::Time::getMillisecondCounterHiRes();
    morphProgress = 0;
    repaint();
}

juce::IIRCoefficients FilterParametersWindow::SpectrumGraph::getCoefficientsForType(const juce::String& type, bool& valid)
{
    juce::IIRCoefficients coeffs; valid = false;
    if (type == "Low-Pass") { coeffs = juce::IIRCoefficients::makeLowPass(settings.sampleRate, settings.filterCutoff); valid = true; }
    else if (type == "High-Pass") { coeffs = juce::IIRCoefficients::makeHighPass(settings.sampleRate, settings.filterCutoff); valid = true; }
    else if (type == "Notch") { coeffs = juce::IIRCoefficients::makeNotchFilter(settings.sampleRate, settings.filterCutoff, settings.filterQ); valid = true; }
    else if (type == "Band-Pass") { coeffs = juce::IIRCoefficients::makeBandPass(settings.sampleRate, settings.filterCutoff, settings.filterQ); valid = true; }
    else if (type == "Bell") { coeffs = juce::IIRCoefficients::makePeakFilter(settings.sampleRate, settings.filterCutoff, settings.filterQ, std::pow(10.0, settings.filterGain / 20.0)); valid = true; return coeffs; }
    else if (type == "Low-Shelf") { float q = settings.filterSlope / 12.0f * 0.707f; coeffs = juce::IIRCoefficients::makeLowShelf(settings.sampleRate, settings.filterCutoff, q, std::pow(10.0, settings.filterGain / 20.0)); valid = true; return coeffs; }
    else if (type == "High-Shelf") { float q = settings.filterSlope / 12.0f * 0.707f; coeffs = juce::IIRCoefficients::makeHighShelf(settings.sampleRate, settings.filterCutoff, q, std::pow(10.0, settings.filterGain / 20.0)); valid = true; return coeffs; }
    else if (toolName == "FILTER PRO") { coeffs = juce::IIRCoefficients(std::pow(10.0, settings.filterGain / 20.0), 0.0, 0.0, 1.0, 0.0, 0.0); valid = true; return coeffs; }
    if (valid) { float g = std::pow(10.0f, settings.filterGain / 20.0f); coeffs.coefficients[0] *= g; coeffs.coefficients[1] *= g; coeffs.coefficients[2] *= g; }
    return coeffs;
}

float FilterParametersWindow::SpectrumGraph::calculateFilterResponseAt(float freq, float centerFreq, float gainDb, const juce::String& type, float q)
{
    float responseDb = 0.0f;
    float slope = settings.filterSlope; 
    int order = settings.filterOrder;
    
    juce::String t = type.toLowerCase();

    if (t == "bell") { 
        float bw = centerFreq / q; 
        float r = (freq - centerFreq) / bw; 
        responseDb = gainDb / (1.0f + std::pow(r * r, order / 2.0f)); 
    }
    else if (t == "notch") { 
        float bw = centerFreq / (q * 2.0f); 
        float r = (freq - centerFreq) / bw; 
        // La profondeur est maintenant pilotée par gainDb (le point de contrôle)
        responseDb = gainDb / (1.0f + std::pow(r * r * (slope / 12.0f), order / 2.0f)); 
    }
    else if (t == "high-pass" || t == "high pass") { 
        if (freq < centerFreq) {
            float octaves = std::log2(centerFreq / freq);
            responseDb = -slope * (order / 2.0f) * octaves;
        }
        responseDb += gainDb;
    }
    else if (t == "low-pass" || t == "low pass") { 
        if (freq > centerFreq) {
            float octaves = std::log2(freq / centerFreq);
            responseDb = -slope * (order / 2.0f) * octaves;
        }
        responseDb += gainDb;
    }
    else if (t == "band-pass" || t == "band pass") {
        float bw = centerFreq / q; 
        float low = centerFreq - bw * 0.5f, high = centerFreq + bw * 0.5f;
        if (freq < low) responseDb = -slope * (order / 2.0f) * std::log2(low / freq);
        else if (freq > high) responseDb = -slope * (order / 2.0f) * std::log2(freq / high);
        responseDb += gainDb;
    }
    else if (t == "low-shelf") { 
        float octaves = std::log2(freq / centerFreq);
        float gainFactor = gainDb / (1.0f + std::exp(octaves * (slope / 6.0f) * (order / 2.0f)));
        responseDb = gainFactor;
    }
    else if (t == "high-shelf") { 
        float octaves = std::log2(freq / centerFreq);
        float gainFactor = gainDb / (1.0f + std::exp(-octaves * (slope / 6.0f) * (order / 2.0f)));
        responseDb = gainFactor;
    }
    else {
        responseDb = gainDb;
    }
    
    return responseDb;
}

float FilterParametersWindow::SpectrumGraph::mapFreqToX(float freq, float width)
{
    // Répartition équilibrée : chaque bande (Delta, Theta, Alpha, Beta, Gamma) occupe 20%
    struct Band { float f; float x; };
    static const std::vector<Band> bands = {
        { 0.5f,   0.0f }, // Delta
        { 4.0f,   0.2f }, // Theta
        { 8.0f,   0.4f }, // Alpha
        { 13.0f,  0.6f }, // Beta
        { 30.0f,  0.8f }, // Gamma
        { 100.0f, 1.0f }  // Fin
    };

    if (freq <= bands[0].f) return bands[0].x * width;
    if (freq >= bands.back().f) return bands.back().x * width;

    for (size_t i = 0; i < bands.size() - 1; ++i)
    {
        if (freq >= bands[i].f && freq <= bands[i+1].f)
        {
            // Interpolation logarithmique à l'intérieur de la bande
            float fMin = bands[i].f;
            float fMax = bands[i+1].f;
            float xMin = bands[i].x;
            float xMax = bands[i+1].x;
            
            float logF = std::log10(freq);
            float logMin = std::log10(fMin);
            float logMax = std::log10(fMax);
            
            float t = (logF - logMin) / (logMax - logMin);
            return (xMin + t * (xMax - xMin)) * width;
        }
    }
    return 0;
}

float FilterParametersWindow::SpectrumGraph::mapXToFreq(float x, float width)
{
    struct Band { float f; float x; };
    static const std::vector<Band> bands = {
        { 0.5f,   0.0f },
        { 4.0f,   0.2f },
        { 8.0f,   0.4f },
        { 13.0f,  0.6f },
        { 30.0f,  0.8f },
        { 100.0f, 1.0f }
    };

    float nx = x / width;
    if (nx <= bands[0].x) return bands[0].f;
    if (nx >= bands.back().x) return bands.back().f;

    for (size_t i = 0; i < bands.size() - 1; ++i)
    {
        if (nx >= bands[i].x && nx <= bands[i+1].x)
        {
            float fMin = bands[i].f;
            float fMax = bands[i+1].f;
            float xMin = bands[i].x;
            float xMax = bands[i+1].x;
            
            float t = (nx - xMin) / (xMax - xMin);
            
            float logMin = std::log10(fMin);
            float logMax = std::log10(fMax);
            float logF = logMin + t * (logMax - logMin);
            
            return std::pow(10.0f, logF);
        }
    }
    return 0.5f;
}

double FilterParametersWindow::SpectrumGraph::getMagnitude(const juce::IIRCoefficients& c, double freq, double sr)
{
    double w = 2.0 * juce::MathConstants<double>::pi * freq / sr;
    std::complex<double> z(std::cos(w), -std::sin(w)), z2 = z * z;
    auto* b = c.coefficients;
    std::complex<double> num = (double)b[0] + (double)b[1] * z + (double)b[2] * z2;
    std::complex<double> den = (double)b[3] + (double)b[4] * z + (double)b[5] * z2;
    return std::abs(den) < 1e-9 ? 0.0 : std::abs(num / den);
}

float FilterParametersWindow::SpectrumGraph::easeBounce(float t) { return 1.0f + 1.70158f * std::pow(t - 1.0f, 3.0f) + 1.70158f * std::pow(t - 1.0f, 2.0f); }
float FilterParametersWindow::SpectrumGraph::easeElasticOut(float t) { if (t==0||t==1) return t; float p=0.3f; return std::pow(2.0f,-10.0f*t)*std::sin((t-p/4.0f)*juce::MathConstants<float>::twoPi/p)+1.0f; }

void FilterParametersWindow::SpectrumGraph::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    float totalH = area.getHeight() - 30.0f; // Garder de la place pour les labels en bas
    float zeroY = area.getCentreY(); // 0dB au centre verticalement
    float unitH = totalH / 120.0f; // 120dB de dynamique totale (+20 à -100)
    
    g.setColour(juce::Colour(0xff1a1a1a)); g.fillRoundedRectangle(area, 5.0f);

    // --- Bandes de fréquences colorées ---
    if (settings.showBands) {
        struct Band { float s, e; juce::Colour c; juce::String n; };
        std::vector<Band> bands = {
            { 0.5f,  4.0f,   juce::Colours::darkviolet, "DELTA" },
            { 4.0f,  8.0f,   juce::Colours::blue,       "THETA" },
            { 8.0f,  13.0f,  juce::Colours::green,      "ALPHA" },
            { 13.0f, 30.0f,  juce::Colours::orange,     "BETA"  },
            { 30.0f, 100.0f, juce::Colours::red,        "GAMMA" }
        };
        
        for (const auto& b : bands) {
            float xStart = mapFreqToX(b.s, area.getWidth());
            float xEnd = mapFreqToX(b.e, area.getWidth());
            float bandW = xEnd - xStart;

            g.setColour(b.c.withAlpha(0.08f)); 
            g.fillRect(area.getX() + xStart, area.getY(), bandW, area.getHeight());
            
            g.setColour(b.c.withAlpha(0.4f)); 
            g.setFont(10.0f); 
            g.drawText(b.n, area.getX() + xStart, 5, bandW, 20, juce::Justification::centredTop);
        }
    }

    if (settings.showGrid) {
        g.setColour(juce::Colours::white.withAlpha(0.05f));
        // Lignes de gain (dB)
        for (float db : {20.0f, 0.0f, -20.0f, -40.0f, -60.0f, -80.0f}) {
            float y = zeroY - (db * unitH);
            if (y >= area.getY() && y <= area.getBottom()) {
                g.drawHorizontalLine((int)y, area.getX(), area.getRight());
                g.setFont(10.0f);
                g.drawText(juce::String((int)db) + " dB", area.getX() + 5, y - 12, 50, 12, juce::Justification::left);
            }
        }
        // Lignes de fréquence (Hz)
        for (float f : {0.5f, 4.0f, 8.0f, 13.0f, 30.0f, 100.0f}) {
            float x = area.getX() + mapFreqToX(f, area.getWidth());
            g.drawVerticalLine((int)x, area.getY(), area.getBottom());
            g.setColour(juce::Colours::white.withAlpha(0.3f));
            g.drawText(juce::String(f, f < 1.0f ? 1 : 0) + "Hz", x - 25, area.getBottom() - 15, 50, 15, juce::Justification::centred);
            g.setColour(juce::Colours::white.withAlpha(0.05f));
        }
    }

    if (settings.showFilterResponse) {
        juce::Path p; bool first = true;
        juce::String type = (morphStartTime > 0 && morphProgress < 1.0f) ? currentType : (getActiveType ? getActiveType() : toolName);
        for (float x=0; x<area.getWidth(); x+=area.getWidth()/200.0f) {
            float db = calculateFilterResponseAt(mapXToFreq(x, area.getWidth()), settings.filterCutoff, settings.filterGain, type, settings.filterQ);
            float y = zeroY - (db * unitH);
            y = juce::jlimit(area.getY(), area.getBottom() - 5.0f, y);
            if (first) { p.startNewSubPath(area.getX()+x, y); first=false; } else p.lineTo(area.getX()+x, y);
        }
        auto filterColor = juce::Colour(0xffff6b35);
        g.setColour(filterColor.withAlpha(0.3f)); g.strokePath(p, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(filterColor); g.strokePath(p, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        
        float dbAtP = calculateFilterResponseAt(settings.filterCutoff, settings.filterCutoff, settings.filterGain, type, settings.filterQ);
        float cX = area.getX()+mapFreqToX(settings.filterCutoff, area.getWidth())+shakeOffset, cY = zeroY - (dbAtP * unitH);
        cY = juce::jlimit(area.getY(), area.getBottom() - 5.0f, cY);
        lastPointPos = {cX, cY};
        
        float s = isDragging ? 1.3f : 1.0f + 0.25f*easeBounce(hoverProgress);
        juce::Rectangle<float> pb(0,0,20*s,20*s); pb.setCentre(cX,cY);
        g.setColour(filterColor); g.drawEllipse(pb, 2.0f + hoverProgress);
        g.setColour(juce::Colour(0xffff8c5a).interpolatedWith(juce::Colour(0xffffab7a), hoverProgress));
        g.fillEllipse(pb.reduced(3.0f*s));
        g.setColour(juce::Colours::white.withAlpha(0.8f)); g.fillEllipse(cX-2*s, cY-2*s, 4*s, 4*s);

        if (isMouseOverPoint || isDragging) {
            juce::String tt = juce::String(settings.filterCutoff, 1) + "Hz / " + juce::String(dbAtP, 1) + "dB";
            g.setFont(juce::Font(juce::FontOptions("Inter", 12.0f, juce::Font::bold))); g.setColour(juce::Colours::white);
            g.drawText(tt, cX-50, cY-30, 100, 20, juce::Justification::centred);
        }
    }

    if (!actualFftDataDb.empty() && actualFftFreqs.size() == actualFftDataDb.size()) {
        const float dbOffset = 0.0f; // Suppression de l'offset, affichage au niveau réel (0dB)
        juce::Colour cyan = juce::Colour(0xff00d9ff);

        // --- 1. SPECTRE ORIGINAL (GHOST - RÉFÉRENCE GRISE) ---
        if (originalOpacity > 0.001f && !originalFftDataDb.empty() && originalFftDataDb.size() == actualFftFreqs.size()) {
            juce::Path gp; bool first = true;
            for (size_t i = 0; i < actualFftFreqs.size(); ++i) {
                float f = actualFftFreqs[i]; if (f > 100.0f) break;
                float x = area.getX() + mapFreqToX(f, area.getWidth());
                float y = zeroY - ((originalFftDataDb[i] + dbOffset) * unitH);
                y = juce::jlimit(area.getY(), area.getBottom() - 5.0f, y);
                if (first) { gp.startNewSubPath(x, y); first = false; } else gp.lineTo(x, y);
            }

            juce::Colour originalCol = juce::Colour(0xff78909c);
            float baseOpacity = 0.3f * originalOpacity;

            // Effet de Blur 1px (on dessine la ligne un peu plus large avec moins d'opacité en dessous)
            g.setColour(originalCol.withAlpha(baseOpacity * 0.5f));
            g.strokePath(gp, juce::PathStrokeType(2.5f)); // Lueur diffuse
            
            g.setColour(originalCol.withAlpha(baseOpacity));
            g.strokePath(gp, juce::PathStrokeType(1.2f)); // Ligne principale
        }

        // --- 2. SPECTRE FILTRÉ (COURBE CYAN DYNAMIQUE) ---
        if (filteredOpacity > 0.001f) {
            juce::Path op; bool first = true;
            for (size_t i = 0; i < actualFftFreqs.size(); ++i) {
                float f = actualFftFreqs[i]; if (f > 100.0f) break;
                float x = area.getX() + mapFreqToX(f, area.getWidth());
                float db = actualFftDataDb[i];
                float y = zeroY - ((db + dbOffset) * unitH);
                y = juce::jlimit(area.getY(), area.getBottom() - 5.0f, y);
                if (first) { op.startNewSubPath(x, y); first = false; } else op.lineTo(x, y);
            }
            
            // Couleur #00d9ff avec opacité 0.8 pour contraste maximum
            g.setColour(cyan.withAlpha(0.8f * filteredOpacity));
            g.strokePath(op, juce::PathStrokeType(2.5f)); // Légèrement plus épais pour le contraste

            if (settings.showFill) {
                juce::Path fillPath = op;
                fillPath.lineTo(area.getRight(), area.getBottom());
                fillPath.lineTo(area.getX(), area.getBottom());
                fillPath.closeSubPath();
                
                juce::ColourGradient fillGrad(cyan.withAlpha(0.2f * filteredOpacity), 0, area.getY(),
                                             juce::Colours::transparentBlack, 0, area.getBottom(), false);
                g.setGradientFill(fillGrad);
                g.fillPath(fillPath);
            }
        }

        // --- 3. BADGES FLOTTANTS (BEFORE / AFTER) ---
        auto drawBadge = [this, &g, area](const juce::String& text, float opacity, float slidePos, bool leftSide) {
            if (opacity < 0.01f) return;

            g.setFont(juce::Font("Inter", 9.0f, juce::Font::bold));
            int textW = g.getCurrentFont().getStringWidth(text);
            int badgeW = textW + 20;
            int badgeH = 20;

            // Calcul de la position X avec slide-in
            float margin = 10.0f;
            float offScreenX = leftSide ? -badgeW : area.getRight() + 5.0f;
            float targetX = leftSide ? area.getX() + margin : area.getRight() - badgeW - margin;
            float currentX = offScreenX + (targetX - offScreenX) * slidePos;
            
            float currentY = area.getY() + margin;

            juce::Rectangle<float> badgeRect(currentX, currentY, (float)badgeW, (float)badgeH);
            
            // Background rgba(12,12,18,0.9)
            g.setColour(juce::Colour(12, 12, 18).withAlpha(0.9f * opacity));
            g.fillRoundedRectangle(badgeRect, 6.0f);

            // Border pour simuler le contraste sur fond sombre
            g.setColour(juce::Colours::white.withAlpha(0.1f * opacity));
            g.drawRoundedRectangle(badgeRect, 6.0f, 1.0f);

            // Texte Inter 9px weight 600 uppercase
            g.setColour(juce::Colours::white.withAlpha(opacity));
            g.drawText(text.toUpperCase(), badgeRect, juce::Justification::centred);
        };

        drawBadge("BEFORE", originalOpacity, originalBadgePos, true);  // Gauche
        drawBadge("AFTER", filteredOpacity, filteredBadgePos, false); // Droite
    }

    // --- 4. BARRES D'ÉNERGIE (EQ VISUALIZER) AVEC DÉFILEMENT ---
    if (settings.showAnimatedBars && filteredOpacity > 0.01f && visualBars.size() == 20) {
        float barW = 4.0f;
        float width = area.getWidth();
        juce::Colour cyan = juce::Colour(0xff00d9ff);
        
        for (int i = 0; i < 20; ++i) {
            float baseX = i * (width / 20.0f);
            float currentX = std::fmod(baseX + barScrollOffset, width);
            
            float h = visualBars[i] * (area.getHeight() * 0.4f);
            float x = area.getX() + currentX;
            float y = area.getBottom() - h - 5.0f;
            
            auto drawBar = [&](float drawX) {
                juce::Rectangle<float> r(drawX, y, barW, h);
                juce::ColourGradient grad(cyan.withAlpha(0.4f * filteredOpacity), drawX, y,
                                         juce::Colours::transparentBlack, drawX, area.getBottom(), false);
                g.setGradientFill(grad);
                g.fillRoundedRectangle(r, 2.0f);
            };

            drawBar(x);
            
            // Si la barre dépasse à droite, on dessine la partie qui revient à gauche
            if (x + barW > area.getRight()) {
                drawBar(x - width);
            }
        }
    }

    // --- 5. PEAK METER VERTICAL (RMS) ---
    if (settings.showPeakMeter && filteredOpacity > 0.01f) {
        float meterW = 12.0f;
        float meterH = 200.0f;
        float margin = 10.0f;
        
        juce::Rectangle<float> meterArea(area.getRight() - meterW - margin, 
                                        area.getCentreY() - (meterH / 2.0f), 
                                        meterW, meterH);

        // Background du meter
        g.setColour(juce::Colours::black.withAlpha(0.4f));
        g.fillRoundedRectangle(meterArea, 3.0f);
        
        // Calcul du niveau (basé sur rmsLevel)
        float levelH = rmsLevel * meterH;
        levelH = juce::jlimit(0.0f, meterH, levelH);
        
        juce::Rectangle<float> levelRect = meterArea.withTrimmedTop(meterH - levelH);
        
        if (levelH > 0) {
            // Seuils dB convertis en positions normalisées (0.0 = bas, 1.0 = haut)
            // Gamme : -80dB à +10dB
            float stopGreen = juce::jmap(-20.0f, -80.0f, 10.0f, 0.0f, 1.0f); // ~0.66
            float stopYellow = juce::jmap(-6.0f, -80.0f, 10.0f, 0.0f, 1.0f);  // ~0.82
            
            juce::ColourGradient meterGrad;
            meterGrad.isRadial = false;
            meterGrad.point1 = { meterArea.getX(), meterArea.getBottom() };
            meterGrad.point2 = { meterArea.getX(), meterArea.getY() };
            
            juce::Colour greenCol(0xff00e676);
            juce::Colour yellowCol(0xffffab00);
            juce::Colour redCol(0xffff1744);

            meterGrad.addColour(0.0, greenCol.withAlpha(0.8f * filteredOpacity));
            meterGrad.addColour(stopGreen, greenCol.withAlpha(0.8f * filteredOpacity));
            meterGrad.addColour((stopGreen + stopYellow) / 2.0f, yellowCol.withAlpha(0.8f * filteredOpacity));
            meterGrad.addColour(stopYellow, redCol.withAlpha(0.8f * filteredOpacity));
            meterGrad.addColour(1.0, redCol.withAlpha(0.8f * filteredOpacity));
            
            g.setGradientFill(meterGrad);
            g.fillRoundedRectangle(levelRect, 2.0f);
        }

        // Bordure
        g.setColour(juce::Colours::white.withAlpha(0.2f * filteredOpacity));
        g.drawRoundedRectangle(meterArea, 3.0f, 1.0f);
    }

    // --- 6. STATS OVERLAY (TOP RIGHT) ---
    if (filteredOpacity > 0.01f) {
        g.setFont(juce::Font("JetBrains Mono", 10.0f, juce::Font::plain));
        g.setColour(juce::Colour(0xffa0a0b8).withAlpha(filteredOpacity));
        
        juce::String stats;
        stats << "Min: " << juce::String(minDb, 2) << " dB\n"
              << "Max: " << juce::String(maxDb, 2) << " dB\n"
              << "RMS: " << juce::String(currentRmsDb, 2) << " dB";
              
        float margin = 10.0f;
        auto statsArea = area.reduced(margin).removeFromTop(50).removeFromRight(120);
        g.drawMultiLineText(stats, statsArea.getX(), statsArea.getY() + 10, statsArea.getWidth());
    }
}

// --- ContentComponent Implementation ---

FilterParametersWindow::ContentComponent::ContentComponent(const juce::String& name) 
    : toolName(name), spectrumGraph(settings, name), rightPanel(*this), modeSelector(*this)
{
    setLookAndFeel(&modernLookAndFeel);
    spectrumGraph.getActiveType = [this] { 
        juce::String t = (toolName == "FILTER PRO") ? typeSelector.getText() : toolName;
        if (t == "LOW PASS") return juce::String("Low-Pass");
        if (t == "HIGH PASS") return juce::String("High-Pass");
        if (t == "NOTCH") return juce::String("Notch");
        if (t == "BAND PASS") return juce::String("Band-Pass");
        return t;
    };
    addAndMakeVisible(mainContainer); addAndMakeVisible(topBar); addAndMakeVisible(rightPanel);
    
    if (toolName == "FILTER PRO") {
        addAndMakeVisible(typeSelector);
        const char* types[] = {"Notch", "High-Pass", "Low-Pass", "Band-Pass", "Bell", "Low-Shelf", "High-Shelf"};
        for (int i=0; i<7; ++i) typeSelector.addItem(types[i], i+1);
        typeSelector.setSelectedId(5); // Bell
        typeSelector.onChange = [this] { spectrumGraph.triggerMorph(typeSelector.getText()); updateParameterVisibility(); if (auto* fpw = findParentComponentOfClass<FilterParametersWindow>()) if (fpw->onParameterChanged) fpw->onParameterChanged(); };
        
        updateParameterVisibility();
    }
    
    topBar.addAndMakeVisible(settingsButton); settingsButton.setButtonText("PARAMETERS");
    settingsButton.onClick = [this] { showSettingsMenu(); };
    
    // Debug Label
    addAndMakeVisible(debugLabel);
    debugLabel.setText("V2.0-ANIM", juce::dontSendNotification);
    debugLabel.setFont(juce::Font(10.0f));
    debugLabel.setColour(juce::Label::textColourId, juce::Colours::red);

    addAndMakeVisible(modeSelector);
    mainContainer.addAndMakeVisible(spectrumGraph);

    setWantsKeyboardFocus(true);
}

void FilterParametersWindow::ContentComponent::setRecording(Recording* newRecording)
{
    settings.sampleRate = newRecording ? (float)newRecording->sampleRate : 250.0f;
    DBG_TO_FILE("[FilterWindow] sampleRate set to: " << settings.sampleRate);
}

FilterParametersWindow::ContentComponent::~ContentComponent() 
{ 
    setLookAndFeel(nullptr);
}

void FilterParametersWindow::ContentComponent::showSettingsMenu() {}

juce::Rectangle<int> FilterParametersWindow::ContentComponent::getDraggableTitleBarBounds() const
{
    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const int dragLeft = leftPad + 3 * (dotDiameter + dotGap) + dotDiameter + 8;
    const int viewW = 40;
    const int dragRight = getWidth() - 8 - viewW;
    return juce::Rectangle<int>(dragLeft, 0, juce::jmax(0, dragRight - dragLeft), customTitleBarHeight);
}

int FilterParametersWindow::ContentComponent::getTitleBarButtonIndexAt(int x, int y) const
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
        float dx = (float)x - cx, dy = (float)y - cy;
        if (dx * dx + dy * dy <= (float)(hitRadius * hitRadius))
            return i;
    }
    return -1;
}

juce::Rectangle<int> FilterParametersWindow::ContentComponent::getViewMenuBounds() const
{
    const int viewW = 40;
    return juce::Rectangle<int>(getWidth() - 8 - viewW, 0, viewW, customTitleBarHeight);
}

void FilterParametersWindow::ContentComponent::showTitleBarViewMenu()
{
    juce::PopupMenu menu;
    juce::PopupMenu fileMenu;
    fileMenu.addItem(1, "Export...", false);
    fileMenu.addItem(2, "Close", false);
    menu.addSubMenu("File", fileMenu);
    juce::PopupMenu viewMenu;
    viewMenu.addItem(10, "Peak Meter", true, settings.showPeakMeter);
    viewMenu.addItem(11, "Animated Bars", true, settings.showAnimatedBars);
    menu.addSubMenu("View", viewMenu);
    menu.showMenuAsync(juce::PopupMenu::Options(), [this](int result) {
        if (result == 2) {
            if (auto* fpw = findParentComponentOfClass<FilterParametersWindow>())
                fpw->closeButtonPressed();
        } else if (result == 10) {
            settings.showPeakMeter = !settings.showPeakMeter;
            spectrumGraph.repaint();
        } else if (result == 11) {
            settings.showAnimatedBars = !settings.showAnimatedBars;
            spectrumGraph.repaint();
        }
    });
}

juce::StringArray FilterParametersWindow::ContentComponent::getMenuBarNames()
{
    return juce::StringArray("File", "View");
}

juce::PopupMenu FilterParametersWindow::ContentComponent::getMenuForIndex(int topLevelMenuIndex, const juce::String& menuName)
{
    juce::PopupMenu menu;
    
    if (topLevelMenuIndex == 0) // File
    {
        // Pour l'instant, le menu File est vide (peut être étendu plus tard)
        menu.addItem(1, "Export...", false);
        menu.addItem(2, "Close", false);
    }
    else if (topLevelMenuIndex == 1) // View
    {
        menu.addItem(10, "Peak Meter", true, settings.showPeakMeter);
        menu.addItem(11, "Animated Bars", true, settings.showAnimatedBars);
    }
    
    return menu;
}

void FilterParametersWindow::ContentComponent::menuItemSelected(int menuItemID, int topLevelMenuIndex)
{
    if (topLevelMenuIndex == 0) // File
    {
        if (menuItemID == 2) // Close
        {
            if (auto* fpw = findParentComponentOfClass<FilterParametersWindow>())
                fpw->closeButtonPressed();
        }
    }
    else if (topLevelMenuIndex == 1) // View
    {
        if (menuItemID == 10) // Peak Meter
        {
            settings.showPeakMeter = !settings.showPeakMeter;
            spectrumGraph.repaint();
        }
        else if (menuItemID == 11) // Animated Bars
        {
            settings.showAnimatedBars = !settings.showAnimatedBars;
            spectrumGraph.repaint();
        }
    }
}

void FilterParametersWindow::ContentComponent::updateActualSpectrum(const std::vector<float>& f, const std::vector<float>& d, const std::vector<float>& o) { 
    spectrumGraph.actualFftFreqs = f; 
    spectrumGraph.actualFftDataDb = d; 
    spectrumGraph.originalFftDataDb = o;
    spectrumGraph.repaint(); 
}

void FilterParametersWindow::ContentComponent::updateParameterVisibility() {
    // Tous les paramètres sont disponibles pour tous les filtres
    rightPanel.orderSlider.setVisible(true); 
    rightPanel.orderLabel.setVisible(true);
    
    rightPanel.qSlider.setVisible(true); 
    rightPanel.qLabel.setVisible(true);
    
    rightPanel.slopeSlider.setVisible(true); 
    rightPanel.slopeLabel.setVisible(true);
    
    resized();
}

void FilterParametersWindow::ContentComponent::toggleSpectrumMode()
{
    auto currentMode = settings.spectrumMode;
    GraphicalSettings::SpectrumMode nextMode;

    if (currentMode == GraphicalSettings::SpectrumMode::Original)
        nextMode = GraphicalSettings::SpectrumMode::Filtered;
    else
        nextMode = GraphicalSettings::SpectrumMode::Original;

    // Simulation du clic sur le bouton correspondant pour mettre à jour l'UI et les animations
    if (nextMode == GraphicalSettings::SpectrumMode::Original)
        modeSelector.originalBtn.triggerClick();
    else
        modeSelector.filteredBtn.triggerClick();
}

bool FilterParametersWindow::ContentComponent::keyPressed(const juce::KeyPress& key)
{
    if (key.getKeyCode() == juce::KeyPress::spaceKey)
    {
        toggleSpectrumMode();
        return true;
    }
    return false;
}

void FilterParametersWindow::ContentComponent::paint(juce::Graphics& g) {
    auto bounds = getLocalBounds();
    auto area = bounds.toFloat();

    // ----- Barre de titre style Notch (36px): gradient, 3 pastilles, séparateur, "EEG PROCESSOR SUITE", View -----
    auto titleBarBounds = bounds.removeFromTop(customTitleBarHeight);
    juce::ColourGradient titleGrad(juce::Colour(0xff1e1e1e), 0.0f, (float)titleBarBounds.getY(),
                                   juce::Colour(0xff141414), 0.0f, (float)titleBarBounds.getBottom(), false);
    g.setGradientFill(titleGrad);
    g.fillRect(titleBarBounds);
    g.setColour(juce::Colour(0xff111111));
    g.fillRect(titleBarBounds.getX(), titleBarBounds.getBottom() - 1, titleBarBounds.getWidth(), 1);

    const int leftPad = 14;
    const int dotDiameter = 12;
    const int dotGap = 6;
    const float glowRadius = 2.0f;
    const juce::Colour dotColours[3] = { juce::Colour(0xffff5f57), juce::Colour(0xfffebc2e), juce::Colour(0xff28c840) };
    for (int i = 0; i < 3; ++i)
    {
        float cx = (float)(leftPad + i * (dotDiameter + dotGap) + dotDiameter / 2);
        float cy = (float)titleBarBounds.getCentreY();
        g.setColour(dotColours[i].withAlpha(0.18f));
        g.fillEllipse(cx - dotDiameter * 0.5f - glowRadius, cy - dotDiameter * 0.5f - glowRadius,
                      (float)dotDiameter + 2.0f * glowRadius, (float)dotDiameter + 2.0f * glowRadius);
        g.setColour(dotColours[i]);
        g.fillEllipse(cx - dotDiameter * 0.5f, cy - dotDiameter * 0.5f, (float)dotDiameter, (float)dotDiameter);
    }
    const int sepX = leftPad + 3 * dotDiameter + 2 * dotGap + 8;
    g.setColour(juce::Colour(0xff222222));
    g.fillRect(sepX, titleBarBounds.getY() + 8, 1, customTitleBarHeight - 16);

    juce::String suiteText = "EEG PROCESSOR SUITE";
    juce::Font suiteFont(9.0f);
    g.setColour(juce::Colour(0xff333333));
    float em = suiteFont.getHeight();
    float extra = 0.3f * em;
    float tx = (float)(sepX + 10);
    g.setFont(suiteFont);
    for (juce::juce_wchar c : suiteText)
    {
        float w = suiteFont.getStringWidth(juce::String::charToString(c));
        g.drawText(juce::String::charToString(c), juce::roundToInt(tx), titleBarBounds.getY(), juce::roundToInt(w + extra), customTitleBarHeight, juce::Justification::centredLeft, true);
        tx += w + extra;
    }
    const int viewW = 40;
    int rightX = getWidth() - 8 - viewW;
    g.setFont(juce::FontOptions(9.0f));
    g.setColour(juce::Colour(0xff666666));
    g.drawText("View", rightX, titleBarBounds.getY(), viewW, customTitleBarHeight, juce::Justification::centred, true);

    // ----- Contenu sous la barre -----
    area = bounds.toFloat();
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff050505), 0, (float)bounds.getY(), juce::Colour(0xff151515), 0, area.getBottom(), false));
    g.fillRect(bounds.toFloat());

    juce::Image bg = juce::ImageCache::getFromMemory(BinaryData::back_png, BinaryData::back_pngSize);
    if (bg.isValid()) {
        float imgW = area.getWidth() * 0.4f;
        float imgH = (float)bg.getHeight() * (imgW / (float)bg.getWidth());
        g.setOpacity(0.05f);
        g.drawImageWithin(bg, (int)((area.getWidth()-imgW)/2), (int)((area.getHeight()-imgH)/2), (int)imgW, (int)imgH, juce::RectanglePlacement::centred);
    }

    juce::String activeName = (toolName == "FILTER PRO" ? typeSelector.getText() : toolName).toUpperCase();
    g.setFont(juce::FontOptions("Inter", 28.0f, juce::Font::bold));
    auto titleArea = area.removeFromTop(64);
    g.setColour(juce::Colours::black.withAlpha(0.6f));
    g.drawText(activeName, titleArea.translated(0, 2), juce::Justification::centred, true);
    g.setColour(juce::Colour(0xffe8e8f0));
    g.drawText(activeName, titleArea, juce::Justification::centred, true);

    juce::String desc;
    juce::String ct = (toolName == "FILTER PRO" ? typeSelector.getText() : toolName);
    if (ct == "Notch") desc = "Removes specific frequency with narrow bandwidth";
    else if (ct == "High-Pass") desc = "Attenuates frequencies below the cutoff point";
    else if (ct == "Low-Pass") desc = "Attenuates frequencies above the cutoff point";
    else if (ct == "Band-Pass") desc = "Allows only a specific range of frequencies";
    else if (ct == "Bell") desc = "Boosts or cuts a frequency range with a bell shape";
    else if (ct == "Low-Shelf") desc = "Boosts or cuts all frequencies below the shelf frequency";
    else if (ct == "High-Shelf") desc = "Boosts or cuts all frequencies above the shelf frequency";
    if (desc.isNotEmpty()) {
        g.setFont(juce::FontOptions("Inter", 13.0f, juce::Font::plain));
        g.setColour(juce::Colour(0xffa0a0b8).withAlpha(0.65f));
        g.drawText(desc, titleArea.translated(0, 28), juce::Justification::centred, true);
    }
}

void FilterParametersWindow::ContentComponent::mouseDown(const juce::MouseEvent& e)
{
    if (e.y >= customTitleBarHeight) return;
    int btn = getTitleBarButtonIndexAt(e.x, e.y);
    if (btn >= 0)
    {
        auto* dw = findParentComponentOfClass<juce::DocumentWindow>();
        if (dw)
        {
            if (btn == 0) dw->minimiseButtonPressed();
            else if (btn == 1) dw->maximiseButtonPressed();
            else if (btn == 2) dw->closeButtonPressed();
        }
        return;
    }
    if (getViewMenuBounds().contains(e.getPosition()))
    {
        showTitleBarViewMenu();
        return;
    }
    if (!getDraggableTitleBarBounds().contains(e.x, e.y)) return;
    windowDragStarted = true;
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw && rw->isOnDesktop())
        windowDragger.startDraggingComponent(rw, e);
}

void FilterParametersWindow::ContentComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (!windowDragStarted) return;
    auto* rw = findParentComponentOfClass<juce::ResizableWindow>();
    if (rw)
        windowDragger.dragComponent(rw, e, nullptr);
}

void FilterParametersWindow::ContentComponent::mouseUp(const juce::MouseEvent&)
{
    windowDragStarted = false;
}

void FilterParametersWindow::ContentComponent::resized() {
    auto area = getLocalBounds();

    area.removeFromTop(customTitleBarHeight);
    rightPanel.setBounds(area.removeFromRight(240).reduced(12));
    
    if (toolName == "FILTER PRO") {
        auto ctrl = area.removeFromTop(100).reduced(24, 10);
        typeSelector.setBounds(ctrl.removeFromLeft(220).withSizeKeepingCentre(220, 44));
        for (auto* child : typeSelector.getChildren())
            if (auto* label = dynamic_cast<juce::Label*>(child)) label->setBorderSize(juce::BorderSize<int>(0, 44, 0, 0));
        
        modeSelector.setBounds(ctrl.removeFromRight(260).withSizeKeepingCentre(260, 36));
    } else {
        auto titleArea = area.removeFromTop(100);
        modeSelector.setBounds(titleArea.getCentreX() - 130, titleArea.getBottom() - 40, 260, 36);
    }
    
    topBar.setBounds(area.removeFromTop(25));
    settingsButton.setBounds(topBar.getLocalBounds().removeFromLeft(100).reduced(2));
    debugLabel.setBounds(topBar.getLocalBounds().removeFromRight(100));
    mainContainer.setBounds(area.reduced(24));
    spectrumGraph.setBounds(mainContainer.getLocalBounds().removeFromTop(220));
}

// --- SpectrumModeSelector Implementation ---

FilterParametersWindow::ContentComponent::SpectrumModeSelector::SpectrumModeSelector(ContentComponent& p) : parent(p)
{
    auto setupBtn = [this](ModeButton& b, const juce::String& text, GraphicalSettings::SpectrumMode mode) {
        addAndMakeVisible(b);
        b.setButtonText(text);
        b.setRadioGroupId(123);
        b.setClickingTogglesState(true);
        b.onClick = [this, mode, &b] {
            parent.settings.spectrumMode = mode;
            originalBtn.isSelected = (&b == &originalBtn);
            filteredBtn.isSelected = (&b == &filteredBtn);
            bothBtn.isSelected = (&b == &bothBtn);
            
            // Trigger Cross-fade Animation Targets
            parent.spectrumGraph.targetOriginalOpacity = (mode == GraphicalSettings::SpectrumMode::Original || mode == GraphicalSettings::SpectrumMode::Both) ? 1.0f : 0.0f;
            parent.spectrumGraph.targetFilteredOpacity = (mode == GraphicalSettings::SpectrumMode::Filtered || mode == GraphicalSettings::SpectrumMode::Both) ? 1.0f : 0.0f;
            
            parent.spectrumGraph.repaint();
            repaint();
        };
    };

    setupBtn(originalBtn, "Original", GraphicalSettings::SpectrumMode::Original);
    setupBtn(filteredBtn, "Filtered", GraphicalSettings::SpectrumMode::Filtered);
    setupBtn(bothBtn, "Both", GraphicalSettings::SpectrumMode::Both);

    bothBtn.setToggleState(true, juce::dontSendNotification);
    bothBtn.isSelected = true;
    
    // Initial opacity state (Both)
    parent.spectrumGraph.originalOpacity = 1.0f;
    parent.spectrumGraph.filteredOpacity = 1.0f;
    parent.spectrumGraph.targetOriginalOpacity = 1.0f;
    parent.spectrumGraph.targetFilteredOpacity = 1.0f;
}

void FilterParametersWindow::ContentComponent::SpectrumModeSelector::ModeButton::paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown)
{
    auto area = getLocalBounds().toFloat().reduced(2.0f);
    
    if (isSelected) {
        // Glow effect (Box shadow)
        g.setColour(juce::Colour(0xffff6b35).withAlpha(0.3f));
        for (float i = 1.0f; i <= 3.0f; i += 1.0f)
            g.drawRoundedRectangle(area.expanded(i), 16.0f, i);

        // Active background
        g.setColour(juce::Colour(0xffff6b35));
        g.fillRoundedRectangle(area, 16.0f);
        
        g.setColour(juce::Colours::white);
    } else {
        if (isMouseOverButton) {
            g.setColour(juce::Colours::white.withAlpha(0.05f));
            g.fillRoundedRectangle(area, 16.0f);
        }
        g.setColour(juce::Colours::white.withAlpha(isMouseOverButton ? 0.9f : 0.6f));
    }
    
    // Font: Inter 11px weight 600 uppercase letter-spacing 0.5px
    // Note: weight 600 matches bold in JUCE Font options
    g.setFont(juce::FontOptions("Inter", 11.0f, juce::Font::bold));
    
    juce::String text = getButtonText().toUpperCase();
    g.drawText(text, getLocalBounds(), juce::Justification::centred);
}

void FilterParametersWindow::ContentComponent::SpectrumModeSelector::paint(juce::Graphics& g)
{
    auto area = getLocalBounds().toFloat();
    g.setColour(juce::Colour(26, 26, 38).withAlpha(0.6f));
    g.fillRoundedRectangle(area, 20.0f);
}

void FilterParametersWindow::ContentComponent::SpectrumModeSelector::resized()
{
    auto area = getLocalBounds().reduced(4);
    int gap = 2;
    int btnW = (area.getWidth() - (2 * gap)) / 3;
    
    originalBtn.setBounds(area.removeFromLeft(btnW));
    area.removeFromLeft(gap);
    filteredBtn.setBounds(area.removeFromLeft(btnW));
    area.removeFromLeft(gap);
    bothBtn.setBounds(area);
}

// --- MomentumRotarySlider Implementation ---

FilterParametersWindow::ContentComponent::MomentumRotarySlider::MomentumRotarySlider() { 
    setSliderStyle(RotaryHorizontalVerticalDrag); 
}
void FilterParametersWindow::ContentComponent::MomentumRotarySlider::mouseDoubleClick(const juce::MouseEvent& e) { 
    stopTimer(); velocity=0; flashAlpha=0.8f; startValue=getValue(); targetValue=5.0; startTime=juce::Time::getMillisecondCounterHiRes(); isResetting=true; startTimerHz(60); juce::Slider::mouseDoubleClick(e); 
}
void FilterParametersWindow::ContentComponent::MomentumRotarySlider::mouseDown(const juce::MouseEvent& e) { 
    isResetting=false; stopTimer(); velocity=0; lastValue=getValue(); lastTime=juce::Time::getMillisecondCounterHiRes(); juce::Slider::mouseDown(e); 
}
void FilterParametersWindow::ContentComponent::MomentumRotarySlider::mouseDrag(const juce::MouseEvent& e) { 
    double now=juce::Time::getMillisecondCounterHiRes(), dt=now-lastTime; 
    if (dt>0) { velocity=velocity*0.4+((getValue()-lastValue)/dt)*0.6; lastValue=getValue(); lastTime=now; } 
    juce::Slider::mouseDrag(e); 
}
void FilterParametersWindow::ContentComponent::MomentumRotarySlider::mouseUp(const juce::MouseEvent& e) { 
    juce::Slider::mouseUp(e); 
    if (std::abs(velocity)>0.0001&&!isResetting) { startTime=juce::Time::getMillisecondCounterHiRes(); startTimerHz(60); } 
}
void FilterParametersWindow::ContentComponent::MomentumRotarySlider::timerCallback() {
    double now=juce::Time::getMillisecondCounterHiRes(), elapsed=now-startTime;
    if (isResetting) { 
        flashAlpha*=0.85f; float t=juce::jlimit(0.0f,1.0f,(float)(elapsed/400.0)); 
        if (t>=1.0f) { setValue(targetValue, juce::sendNotification); if (flashAlpha<0.01f) stopTimer(); } 
        else { float b=std::sin(t*juce::MathConstants<float>::pi*2.5f)*std::exp(-t*5.0f)*(1.0f-t); setValue(targetValue+(startValue-targetValue)*(1.0f-t+b), juce::sendNotification); } 
        repaint(); 
    }
    else { velocity*=0.85; double v=getValue()+velocity*16.0; setValue(juce::jlimit(getRange().getStart(),getRange().getEnd(),v), juce::sendNotification); if (std::abs(velocity)<0.00001||elapsed>300.0f) stopTimer(); }
}
void FilterParametersWindow::ContentComponent::MomentumRotarySlider::paint(juce::Graphics& g) { 
    juce::Slider::paint(g); 
    if (flashAlpha>0.01f) { 
        auto a=getLocalBounds().toFloat().reduced(2); float r=juce::jmin(a.getWidth(),a.getHeight())/2; 
        g.setColour(juce::Colours::white.withAlpha(flashAlpha)); g.fillEllipse(a.getCentreX()-r, a.getCentreY()-r, r*2, r*2); 
    } 
}

// --- RightPanel Implementation ---

FilterParametersWindow::ContentComponent::RightPanel::RightPanel(ContentComponent& p) : parent(p) {
    auto setupL = [](juce::Label& l, const juce::String& t) { 
        l.setText(t.toUpperCase(), juce::dontSendNotification); 
        l.setFont(juce::FontOptions("Inter", 11.0f, juce::Font::bold)); 
        l.setJustificationType(juce::Justification::centred); 
        l.setColour(juce::Label::textColourId, juce::Colour(0xffa0a0b8)); 
    };
    
    addAndMakeVisible(orderLabel); setupL(orderLabel, "ORDER");
    addAndMakeVisible(orderSlider); 
    orderSlider.setSliderStyle(juce::Slider::LinearVertical); 
    orderSlider.setRange(2,12,1); 
    orderSlider.setValue(2);
    orderSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 40, 18);
    orderSlider.onValueChange = [this] { 
        parent.settings.filterOrder=(int)orderSlider.getValue(); 
        if (auto* fpw=parent.findParentComponentOfClass<FilterParametersWindow>()) 
            if (fpw->onParameterChanged) fpw->onParameterChanged(); 
        parent.spectrumGraph.repaint(); 
    };
    
    addAndMakeVisible(qLabel); setupL(qLabel, "Q FACTOR");
    addAndMakeVisible(qSlider); 
    qSlider.setRange(0.1,10,0.01); 
    qSlider.setValue(5.0);
    qSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 50, 18);
    qSlider.onValueChange = [this] { 
        parent.settings.filterQ=(float)qSlider.getValue(); 
        if (auto* fpw=parent.findParentComponentOfClass<FilterParametersWindow>()) 
            if (fpw->onParameterChanged) fpw->onParameterChanged(); 
        parent.spectrumGraph.repaint(); 
    };

    addAndMakeVisible(slopeLabel); setupL(slopeLabel, "SLOPE");
    addAndMakeVisible(slopeSlider);
    slopeSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    slopeSlider.setRange(6, 48, 1);
    slopeSlider.setValue(12);
    slopeSlider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 40, 18);
    slopeSlider.onValueChange = [this] { 
        parent.settings.filterSlope=(float)slopeSlider.getValue(); 
        if (auto* fpw=parent.findParentComponentOfClass<FilterParametersWindow>()) 
            if (fpw->onParameterChanged) fpw->onParameterChanged(); 
        parent.spectrumGraph.repaint(); 
    };
}

void FilterParametersWindow::ContentComponent::RightPanel::paint(juce::Graphics& g) { 
    auto a=getLocalBounds().toFloat(); 
    g.setColour(juce::Colour(18,18,26).withAlpha(0.85f)); g.fillRoundedRectangle(a,16); 
    g.setColour(juce::Colours::white.withAlpha(0.06f)); g.drawRoundedRectangle(a.reduced(0.5f),16,1); 
}

void FilterParametersWindow::ContentComponent::RightPanel::resized() { 
    auto a=getLocalBounds().reduced(20); 
    
    // Order (Top)
    auto o=a.removeFromTop(180); 
    orderLabel.setBounds(o.removeFromTop(20)); 
    orderSlider.setBounds(o.withSizeKeepingCentre(40, 150)); 
    
    a.removeFromTop(15); 
    
    // Q Factor (Middle)
    auto q=a.removeFromTop(100); 
    qLabel.setBounds(q.removeFromTop(20)); 
    qSlider.setBounds(q.withSizeKeepingCentre(72, 72)); 
    
    a.removeFromTop(15);

    // Slope (Bottom)
    auto s=a.removeFromTop(60);
    slopeLabel.setBounds(s.removeFromTop(20));
    slopeSlider.setBounds(s.reduced(10, 0));
}

// --- Window Implementation ---

FilterParametersWindow::FilterParametersWindow(const juce::String& name) : DocumentWindow(name, juce::Colour(0xff1B1B1E), 0) {
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0); // Une seule barre : File/View + boutons fenêtre dans le contenu
    auto* c = new ContentComponent(name);
    c->setSize(1040, (name == "FILTER PRO") ? 500 : 400);
    setContentOwned(c, true);
    setAlwaysOnTop(false);
    setResizable(true, false);
    centreWithSize(getWidth(), getHeight());

    setVisible(true);
    setWantsKeyboardFocus(false);
    toBack();
    setMinimised(false);
    auto icon = juce::ImageFileFormat::loadFrom(BinaryData::iconx_png, BinaryData::iconx_pngSize);
    if (icon.isValid()) setIcon(icon);
}
void FilterParametersWindow::closeButtonPressed() { if (onClose) onClose(); }

void FilterParametersWindow::minimiseButtonPressed()
{
    setMinimised(true);
}
