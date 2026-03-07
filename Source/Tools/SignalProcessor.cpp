#include "SignalProcessor.h"
#include <complex>
#include <cmath>
#include <algorithm>

void SignalProcessor::prepareFilters(double sampleRate, const std::vector<Recording::ToolInstance>& tools, std::vector<juce::IIRFilter>& filters)
{
    filters.clear();
    for (const auto& tool : tools)
    {
        juce::IIRFilter filter;
        juce::String t = tool.filterType.toLowerCase();
        
        if (t == "low-pass" || t == "low pass")
            filter.setCoefficients(juce::IIRCoefficients::makeLowPass(sampleRate, tool.value));
        else if (t == "high-pass" || t == "high pass")
            filter.setCoefficients(juce::IIRCoefficients::makeHighPass(sampleRate, tool.value));
        else if (t == "notch")
            filter.setCoefficients(juce::IIRCoefficients::makeNotchFilter(sampleRate, tool.value, (double)tool.q));
        else if (t == "band-pass" || t == "band pass")
            filter.setCoefficients(juce::IIRCoefficients::makeBandPass(sampleRate, tool.value, (double)tool.q));
        else if (t == "bell")
            filter.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else if (t == "low-shelf")
            filter.setCoefficients(juce::IIRCoefficients::makeLowShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else if (t == "high-shelf")
            filter.setCoefficients(juce::IIRCoefficients::makeHighShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
        else
            continue;
            
        filters.push_back(filter);
    }
}

float SignalProcessor::processSample(float sample, double sampleRate, const std::vector<Recording::ToolInstance>& tools, std::vector<juce::IIRFilter>& filters)
{
    float val = sample;
    for (auto& filter : filters)
    {
        val = filter.processSingleSampleRaw(val);
    }
    return val;
}

std::vector<float> SignalProcessor::processChannel(const std::vector<float>& inputSamples, double sampleRate, const std::vector<Recording::ToolInstance>& tools)
{
    std::vector<float> outputSamples = inputSamples;

    // Solo : pour BAND B1 et BAND B2, si au moins une bande a solo, n'appliquer que les bandes en solo
    bool hasB1Solo = false, hasB2Solo = false;
    for (const auto& t : tools)
    {
        juce::String n = t.name.toUpperCase();
        if (n == "BAND B1" && t.solo) hasB1Solo = true;
        if (n == "BAND B2" && t.solo) hasB2Solo = true;
    }

    // Traiter chaque tool dans l'ordre dans lequel il a été ajouté à la pipeline
    for (const auto& tool : tools)
    {
        juce::String toolName = tool.name.toUpperCase();

        // BAND B1 / BAND B2 : bande EEG (freqLow, freqHigh), bypass = order == 0, solo, mix, orderLow/orderHigh (rolloff asymétrique), zeroPhase
        // order est uniquement le flag bypass (0 = désactivé, non‑zéro = activé). L'ordre de filtre effectif est orderLow (HP) et orderHigh (LP).
        if (toolName == "BAND B1" || toolName == "BAND B2")
        {
            if ((toolName == "BAND B1" && hasB1Solo && !tool.solo) || (toolName == "BAND B2" && hasB2Solo && !tool.solo))
                continue;
            if (tool.order == 0 || tool.freqLow <= 0.0f || tool.freqHigh <= tool.freqLow)
                continue;

            const int orderLow = std::max(1, juce::jlimit(1, 8, tool.orderLow));
            const int orderHigh = std::max(1, juce::jlimit(1, 8, tool.orderHigh));
            const double freqLow = (double)tool.freqLow;
            const double freqHigh = (double)tool.freqHigh;
            juce::IIRCoefficients hpCoeffs = juce::IIRCoefficients::makeHighPass(sampleRate, freqLow);
            juce::IIRCoefficients lpCoeffs = juce::IIRCoefficients::makeLowPass(sampleRate, freqHigh);

            const float mixPct = (float)juce::jlimit(0.0, 100.0, (double)tool.mix);
            const float wetGain = mixPct * 0.01f;
            const float dryGain = 1.0f - wetGain;
            const bool zeroPhase = tool.zeroPhase;

            std::vector<float> dry(outputSamples);
            std::vector<float> wet(outputSamples);

            auto runHpCascade = [&](std::vector<float>& buf) {
                for (int s = 0; s < orderLow; ++s)
                {
                    juce::IIRFilter f;
                    f.setCoefficients(hpCoeffs);
                    f.reset();
                    for (size_t i = 0; i < buf.size(); ++i)
                        buf[i] = f.processSingleSampleRaw(buf[i]);
                }
            };
            auto runLpCascade = [&](std::vector<float>& buf) {
                for (int s = 0; s < orderHigh; ++s)
                {
                    juce::IIRFilter f;
                    f.setCoefficients(lpCoeffs);
                    f.reset();
                    for (size_t i = 0; i < buf.size(); ++i)
                        buf[i] = f.processSingleSampleRaw(buf[i]);
                }
            };

            if (!zeroPhase)
            {
                runHpCascade(wet);
                runLpCascade(wet);
            }
            else
            {
                runHpCascade(wet);
                runLpCascade(wet);
                std::reverse(wet.begin(), wet.end());
                runHpCascade(wet);
                runLpCascade(wet);
                std::reverse(wet.begin(), wet.end());
            }

            for (size_t i = 0; i < outputSamples.size(); ++i)
                outputSamples[i] = dry[i] * dryGain + wet[i] * wetGain;
            continue;
        }
        // FILTER PRO et autres filtres
        if (toolName == "FILTER PRO" || toolName == "LOW PASS" || toolName == "HIGH PASS" || toolName == "NOTCH")
        {
            if (toolName == "NOTCH")
            {
                // Input gain = préampli indépendant du filtre : s'applique même en bypass.
                double inputGainDb = (double)juce::jlimit(-12.0f, 12.0f, tool.inputGain);
                if (inputGainDb != 0.0)
                {
                    double linearGain = std::pow(10.0, inputGainDb / 20.0);
                    for (auto& s : outputSamples)
                        s = (float)((double)s * linearGain);
                }
                // Bypass = seulement la chaîne notch désactivée ; input/output gain restent actifs.
                if (tool.order != 0)
                {
                    double freqHz = (tool.value > 0) ? tool.value : 50.0;
                    double q = (tool.q > 0.01) ? (double)tool.q : 30.0;
                    int numHarmonics = (tool.harmonics >= 1 && tool.harmonics <= 10) ? tool.harmonics : 1;
                    double gainDb = (double)juce::jlimit(-24.0f, 0.0f, tool.gain);
                    double depth = 1.0 + gainDb / 24.0;
                    depth = juce::jlimit(0.0, 1.0, depth);
                    std::vector<float> drySamples = outputSamples;
                    for (int h = 1; h <= numHarmonics; ++h)
                    {
                        double notchFreq = freqHz * (double)h;
                        juce::IIRFilter filter;
                        filter.setCoefficients(juce::IIRCoefficients::makeNotchFilter(sampleRate, notchFreq, q));
                        for (auto& sample : outputSamples)
                            sample = filter.processSingleSampleRaw(sample);
                    }
                    if (depth < 1.0 && drySamples.size() == outputSamples.size())
                    {
                        for (size_t i = 0; i < outputSamples.size(); ++i)
                            outputSamples[i] = (float)((1.0 - depth) * (double)drySamples[i] + depth * (double)outputSamples[i]);
                    }
                }
                // Output gain = indépendant du filtre, s'applique toujours (après notch ou après bypass).
                double outputGainDb = (double)juce::jlimit(-12.0f, 12.0f, tool.outputGain);
                if (outputGainDb != 0.0)
                {
                    double linearGain = std::pow(10.0, outputGainDb / 20.0);
                    for (auto& s : outputSamples)
                        s = (float)((double)s * linearGain);
                }
                continue;
            }

            juce::IIRFilter filter;
            juce::String filterType = (toolName == "FILTER PRO") ? tool.filterType.toLowerCase() : toolName.toLowerCase();
            
            if (filterType == "low-pass" || filterType == "low pass")
                filter.setCoefficients(juce::IIRCoefficients::makeLowPass(sampleRate, tool.value));
            else if (filterType == "high-pass" || filterType == "high pass")
                filter.setCoefficients(juce::IIRCoefficients::makeHighPass(sampleRate, tool.value));
            else if (filterType == "notch")
                filter.setCoefficients(juce::IIRCoefficients::makeNotchFilter(sampleRate, tool.value, (double)tool.q));
            else if (filterType == "band-pass" || filterType == "band pass")
                filter.setCoefficients(juce::IIRCoefficients::makeBandPass(sampleRate, tool.value, (double)tool.q));
            else if (filterType == "bell")
                filter.setCoefficients(juce::IIRCoefficients::makePeakFilter(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
            else if (filterType == "low-shelf")
                filter.setCoefficients(juce::IIRCoefficients::makeLowShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
            else if (filterType == "high-shelf")
                filter.setCoefficients(juce::IIRCoefficients::makeHighShelf(sampleRate, tool.value, (double)tool.q, std::pow(10.0, (double)tool.gain / 20.0)));
            else
                continue; // Type de filtre non reconnu, on passe au tool suivant
            
            // Appliquer le filtre à tous les échantillons
            for (auto& sample : outputSamples)
            {
                sample = filter.processSingleSampleRaw(sample);
            }
        }
        // SIGNAL PROCESSOR - traitement indépendant
        else if (toolName == "SIGNAL PROCESSOR")
        {
            // Fenêtre vide pour l'instant - pas de traitement appliqué
            // Le signal passe tel quel
        }
        // Ajouter d'autres types de tools ici si nécessaire
    }

    return outputSamples;
}

std::vector<float> SignalProcessor::calculateFFT(const std::vector<float>& samples, double sampleRate, int fftSize)
{
    if (samples.empty()) return {};

    int n = 1;
    while (n < fftSize && n < (int)samples.size()) n <<= 1;
    
    std::vector<std::complex<float>> data(n);
    for (int i = 0; i < n; ++i) {
        float window = 0.54f - 0.46f * std::cos(2.0f * juce::MathConstants<float>::pi * i / (n - 1));
        data[i] = std::complex<float>(samples[i] * window, 0.0f);
    }

    performFFT(data);

    int numFreqs = n / 2;
    std::vector<float> spectrum(numFreqs);
    for (int i = 0; i < numFreqs; ++i) {
        float mag = std::abs(data[i]);
        spectrum[i] = 10.0f * std::log10(mag * mag + 1e-10f);
    }

    return spectrum;
}

std::vector< std::complex<float> > SignalProcessor::calculateFFTComplex(const std::vector<float>& samples, int fftSize)
{
    if (samples.empty()) return {};

    int n = 1;
    while (n < fftSize && n < (int)samples.size()) n <<= 1;

    std::vector< std::complex<float> > data(n);
    for (int i = 0; i < n; ++i) {
        float window = 0.54f - 0.46f * std::cos(2.0f * juce::MathConstants<float>::pi * i / (n - 1));
        data[i] = std::complex<float>(samples[i] * window, 0.0f);
    }

    performFFT(data);

    int numFreqs = n / 2;
    std::vector< std::complex<float> > spectrum(numFreqs);
    for (int i = 0; i < numFreqs; ++i)
        spectrum[i] = data[i];

    return spectrum;
}

void SignalProcessor::performFFT(std::vector<std::complex<float>>& data)
{
    int n = (int)data.size();
    if (n <= 1) return;

    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) std::swap(data[i], data[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        float ang = 2.0f * juce::MathConstants<float>::pi / len;
        std::complex<float> wlen(std::cos(ang), -std::sin(ang));
        for (int i = 0; i < n; i += len) {
            std::complex<float> w(1);
            for (int j = 0; j < len / 2; j++) {
                std::complex<float> u = data[i + j];
                std::complex<float> v = data[i + j + len / 2] * w;
                data[i + j] = u + v;
                data[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
}
