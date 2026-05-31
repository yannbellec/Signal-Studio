#include "StatsWindow.h"
#include "SignalProcessorColours.h"
#include "SignalProcessorLayout.h"
#include "ModernLookAndFeel.h"
#include "SignalProcessor.h"
#include <complex>
#include <cmath>

//==============================================================================
StatsWindow::ContentComponent::ContentComponent(const juce::String& name, Recording* initialRecording)
    : toolName(name),
      currentRecording(initialRecording),
      tabs(juce::TabbedButtonBar::TabsAtTop),
      statisticsTab(this),
      powerTab(this),
      complexityTab(this),
      deltaPowerBox("Delta Power (0.5-4 Hz)",
                    "Delta band power (0.5-4 Hz) represents deep sleep activity.\n\n"
                    "Calculation: Power = integral of Power Spectral Density (PSD) over 0.5-4 Hz\n"
                    "PSD = |FFT(signal)|² / (N * fftSize)\n"
                    "where FFT is the Fast Fourier Transform, N is the number of channels, and fftSize is the FFT size.\n\n"
                    "Units: µV² (microvolts squared) if the signal is in µV.\n\n"
                    "Delta waves are associated with:\n"
                    "- Deep sleep (stage 3-4)\n"
                    "- Unconsciousness\n"
                    "- Healing and regeneration\n\n"
                    "Statistics are updated in real-time when filters are applied.",
                    juce::String::fromUTF8("µV²"),
                    juce::Colour(0xFFAADFED), // Delta : #AADFED
                    true), // showRelativePower
      thetaPowerBox("Theta Power (4-8 Hz)",
                    "Theta band power (4-8 Hz) represents drowsiness and meditation states.\n\n"
                    "Calculation: Power = integral of Power Spectral Density (PSD) over 4-8 Hz\n"
                    "PSD = |FFT(signal)|² / (N * fftSize)\n"
                    "where FFT is the Fast Fourier Transform, N is the number of channels, and fftSize is the FFT size.\n\n"
                    "Units: µV² (microvolts squared) if the signal is in µV.\n\n"
                    "Theta waves are associated with:\n"
                    "- Drowsiness\n"
                    "- Meditation\n"
                    "- Deep relaxation\n"
                    "- REM sleep\n\n"
                    "Statistics are updated in real-time when filters are applied.",
                    juce::String::fromUTF8("µV²"),
                    juce::Colour(0xFFCFE6B8), // Theta : #CFE6B8
                    true), // showRelativePower
      alphaPowerBox("Alpha Power (8-13 Hz)",
                    "Alpha band power (8-13 Hz) represents relaxed, eyes-closed states.\n\n"
                    "Calculation: Power = integral of Power Spectral Density (PSD) over 8-13 Hz\n"
                    "PSD = |FFT(signal)|² / (N * fftSize)\n"
                    "where FFT is the Fast Fourier Transform, N is the number of channels, and fftSize is the FFT size.\n\n"
                    "Units: µV² (microvolts squared) if the signal is in µV.\n\n"
                    "Alpha waves are associated with:\n"
                    "- Relaxed wakefulness\n"
                    "- Eyes closed\n"
                    "- Meditation\n"
                    "- Reduced mental activity\n\n"
                    "Statistics are updated in real-time when filters are applied.",
                    juce::String::fromUTF8("µV²"),
                    juce::Colour(0xFFFBF7BA), // Alpha : #FBF7BA
                    true), // showRelativePower
      betaPowerBox("Beta Power (13-30 Hz)",
                   "Beta band power (13-30 Hz) represents active concentration and wakefulness.\n\n"
                   "Calculation: Power = integral of Power Spectral Density (PSD) over 13-30 Hz\n"
                   "PSD = |FFT(signal)|² / (N * fftSize)\n"
                   "where FFT is the Fast Fourier Transform, N is the number of channels, and fftSize is the FFT size.\n\n"
                   "Units: µV² (microvolts squared) if the signal is in µV.\n\n"
                   "Beta waves are associated with:\n"
                   "- Active concentration\n"
                   "- Alert wakefulness\n"
                   "- Problem solving\n"
                   "- Focused mental activity\n\n"
                   "Statistics are updated in real-time when filters are applied.",
                   juce::String::fromUTF8("µV²"),
                   juce::Colour(0xFFFFD7A6), // Beta : #FFD7A6
                   true), // showRelativePower
      gammaPowerBox("Gamma Power (>30 Hz)",
                    "Gamma band power (>30 Hz) represents high-level cognitive processing.\n\n"
                    "Calculation: Power = integral of Power Spectral Density (PSD) over 30+ Hz\n"
                    "PSD = |FFT(signal)|² / (N * fftSize)\n"
                    "where FFT is the Fast Fourier Transform, N is the number of channels, and fftSize is the FFT size.\n\n"
                    "Units: µV² (microvolts squared) if the signal is in µV.\n\n"
                    "Gamma waves are associated with:\n"
                    "- High-level cognitive processing\n"
                    "- Binding of different brain regions\n"
                    "- Consciousness\n"
                    "- Perception and awareness\n\n"
                    "Statistics are updated in real-time when filters are applied.",
                    juce::String::fromUTF8("µV²"),
                    juce::Colour(0xFFF8ACAE), // Gamma : #F8ACAE
                    true), // showRelativePower
      thetaBetaRatioBox("Theta/Beta Ratio",
                        "Theta/Beta ratio is commonly used in clinical EEG analysis, particularly for ADHD assessment.\n\n"
                        "Calculation: Ratio = Theta Power / Beta Power\n"
                        "where Theta Power is the power in 4-8 Hz band and Beta Power is the power in 13-30 Hz band.\n\n"
                        "Clinical significance:\n"
                        "- Higher ratios (>2.0) may indicate attention difficulties\n"
                        "- Used as a biomarker for ADHD in some studies\n"
                        "- Normal range typically varies by age and individual\n\n"
                        "Statistics are updated in real-time when filters are applied.",
                        ""), // Sans unité
      alphaThetaRatioBox("Alpha/Theta Ratio",
                         "Alpha/Theta ratio represents the balance between relaxed wakefulness and drowsiness.\n\n"
                         "Calculation: Ratio = Alpha Power / Theta Power\n"
                         "where Alpha Power is the power in 8-13 Hz band and Theta Power is the power in 4-8 Hz band.\n\n"
                         "Clinical significance:\n"
                         "- Higher ratios indicate more relaxed, alert states\n"
                         "- Lower ratios may indicate drowsiness or sleepiness\n"
                         "- Used in meditation and relaxation studies\n\n"
                         "Statistics are updated in real-time when filters are applied.",
                         ""), // Sans unité
      betaAlphaRatioBox("Beta/Alpha Ratio",
                        "Beta/Alpha ratio indicates the balance between active concentration and relaxed states.\n\n"
                        "Calculation: Ratio = Beta Power / Alpha Power\n"
                        "where Beta Power is the power in 13-30 Hz band and Alpha Power is the power in 8-13 Hz band.\n\n"
                        "Clinical significance:\n"
                        "- Higher ratios indicate active concentration and alertness\n"
                        "- Lower ratios indicate relaxed, eyes-closed states\n"
                        "- Used in cognitive load assessment\n\n"
                        "Statistics are updated in real-time when filters are applied.",
                        ""), // Sans unité
      alphaBetaRatioBox("Alpha/Beta Ratio",
                        "Alpha/Beta ratio represents the balance between relaxed and active mental states.\n\n"
                        "Calculation: Ratio = Alpha Power / Beta Power\n"
                        "where Alpha Power is the power in 8-13 Hz band and Beta Power is the power in 13-30 Hz band.\n\n"
                        "Clinical significance:\n"
                        "- Higher ratios indicate relaxed, meditative states\n"
                        "- Lower ratios indicate active concentration\n"
                        "- Used in stress and relaxation monitoring\n\n"
                        "Statistics are updated in real-time when filters are applied.",
                        ""), // Sans unité
      deltaThetaRatioBox("Delta/Theta Ratio",
                         "Delta/Theta ratio indicates the balance between deep sleep and light sleep/drowsiness.\n\n"
                         "Calculation: Ratio = Delta Power / Theta Power\n"
                         "where Delta Power is the power in 0.5-4 Hz band and Theta Power is the power in 4-8 Hz band.\n\n"
                         "Clinical significance:\n"
                         "- Higher ratios indicate deeper sleep stages\n"
                         "- Lower ratios may indicate lighter sleep or drowsiness\n"
                         "- Used in sleep stage analysis\n\n"
                         "Statistics are updated in real-time when filters are applied.",
                         ""), // Sans unité
      peakFrequencyBox("Peak Frequency",
                       "Peak Frequency (Dominant Frequency) is the frequency in Hz that has the highest spectral power (the largest peak in the FFT).\n\n"
                       "Calculation: Peak Frequency = argmax_f(PSD(f))\n"
                       "where PSD(f) is the Power Spectral Density at frequency f.\n\n"
                       "Clinical significance:\n"
                       "- Indicates the dominant oscillatory activity in the signal\n"
                       "- Useful for identifying the primary frequency component\n"
                       "- Can help characterize the overall state of the brain\n\n"
                       "Statistics are updated in real-time when filters are applied.",
                       juce::String::fromUTF8("Hz")),
      medianFrequencyBox("Median Frequency",
                        "Median Frequency is the frequency that divides the power spectrum into two halves of equal energy.\n\n"
                        "Calculation: Median Frequency = f_median where sum(PSD(f < f_median)) = sum(PSD(f >= f_median))\n"
                        "where PSD(f) is the Power Spectral Density at frequency f.\n\n"
                        "Clinical significance:\n"
                        "- Represents the frequency below which 50% of the total power is contained\n"
                        "- Useful for characterizing the overall frequency distribution\n"
                        "- Can indicate shifts in spectral content\n\n"
                        "Statistics are updated in real-time when filters are applied.",
                        juce::String::fromUTF8("Hz")),
      sef90Box("SEF90 (Spectral Edge Frequency 90%)",
               "Spectral Edge Frequency at 90% (SEF90) is the frequency below which 90% of the total power is contained.\n\n"
               "Calculation: SEF90 = f_90 where sum(PSD(f < f_90)) = 0.90 * total_power\n"
               "where PSD(f) is the Power Spectral Density at frequency f.\n\n"
               "Clinical significance:\n"
               "- Very commonly used in anesthesia monitoring\n"
               "- Indicates the upper frequency limit containing most of the signal energy\n"
               "- Higher SEF90 values indicate more high-frequency content\n"
               "- Used to assess depth of anesthesia\n\n"
               "Statistics are updated in real-time when filters are applied.",
               juce::String::fromUTF8("Hz")),
      sef95Box("SEF95 (Spectral Edge Frequency 95%)",
               "Spectral Edge Frequency at 95% (SEF95) is the frequency below which 95% of the total power is contained.\n\n"
               "Calculation: SEF95 = f_95 where sum(PSD(f < f_95)) = 0.95 * total_power\n"
               "where PSD(f) is the Power Spectral Density at frequency f.\n\n"
               "Clinical significance:\n"
               "- Very commonly used in anesthesia monitoring\n"
               "- Indicates the upper frequency limit containing most of the signal energy\n"
               "- Higher SEF95 values indicate more high-frequency content\n"
               "- Used to assess depth of anesthesia\n\n"
               "Statistics are updated in real-time when filters are applied.",
               juce::String::fromUTF8("Hz")),
      shannonEntropyBox("Shannon Entropy",
                        "Shannon Entropy measures the amount of information or uncertainty in the amplitude distribution of the signal.\n\n"
                        "Calculation: H = -sum(p_i * log2(p_i))\n"
                        "where p_i is the probability of amplitude value i occurring in the signal.\n\n"
                        "Clinical significance:\n"
                        "- Low entropy indicates predictable, regular signals\n"
                        "- High entropy indicates unpredictable, complex signals\n"
                        "- Useful for sleep analysis, seizure detection, and mental fatigue assessment\n"
                        "- Ideal for analyzing the brain as a complex dynamic system\n\n"
                        "Click the calculate button to compute this value.",
                        "", juce::Colours::transparentBlack, false, true), // Sans unité, avec bouton
      spectralEntropyBox("Spectral Entropy",
                         "Spectral Entropy applies Shannon entropy concept to the frequency spectrum to see if energy is concentrated on one frequency (low entropy) or distributed like white noise (high entropy).\n\n"
                         "Calculation: H_spectral = -sum(P_i * log2(P_i))\n"
                         "where P_i is the normalized power spectral density at frequency bin i.\n\n"
                         "Clinical significance:\n"
                         "- Low spectral entropy: energy concentrated on specific frequencies (more organized)\n"
                         "- High spectral entropy: energy distributed across frequencies (more random, like noise)\n"
                         "- Useful for characterizing signal regularity in frequency domain\n"
                         "- Applied in sleep analysis and neurological monitoring\n\n"
                         "Click the calculate button to compute this value.",
                         "", juce::Colours::transparentBlack, false, true), // Sans unité, avec bouton
      sampleEntropyBox("Sample Entropy (SampEn)",
                       "Sample Entropy (SampEn) measures the predictability or regularity of the signal over time.\n\n"
                       "Calculation: SampEn(m, r, N) = -ln(A^m(r) / B^m(r))\n"
                       "where m is the embedding dimension, r is the tolerance, A^m(r) is the number of template matches of length m+1, and B^m(r) is the number of template matches of length m.\n\n"
                       "Clinical significance:\n"
                       "- Lower values indicate more regular, predictable signals\n"
                       "- Higher values indicate more irregular, complex signals\n"
                       "- More robust than Approximate Entropy (less dependent on data length)\n"
                       "- Used in sleep analysis, seizure detection, and mental fatigue assessment\n\n"
                       "Click the calculate button to compute this value (this calculation may take a few seconds).",
                       "", juce::Colours::transparentBlack, false, true), // Sans unité, avec bouton
      approximateEntropyBox("Approximate Entropy (ApEn)",
                            "Approximate Entropy (ApEn) measures the predictability or regularity of the signal over time.\n\n"
                            "Calculation: ApEn(m, r, N) = phi^m(r) - phi^(m+1)(r)\n"
                            "where m is the embedding dimension, r is the tolerance, and phi^m(r) is the average logarithm of the conditional probability.\n\n"
                            "Clinical significance:\n"
                            "- Lower values indicate more regular, predictable signals\n"
                            "- Higher values indicate more irregular, complex signals\n"
                            "- Used in sleep analysis, seizure detection, and mental fatigue assessment\n"
                            "- Sensitive to data length (Sample Entropy is preferred for short signals)\n\n"
                            "Click the calculate button to compute this value (this calculation may take a few seconds).",
                            "", juce::Colours::transparentBlack, false, true), // Sans unité, avec bouton
      katzFractalDimensionBox("Katz Fractal Dimension",
                              "Katz Fractal Dimension measures the complexity of the waveform shape in the time domain.\n\n"
                              "Calculation: D = log10(n) / (log10(n) + log10(d/L))\n"
                              "where n is the number of steps, d is the maximum distance, and L is the total length of the curve.\n\n"
                              "Clinical significance:\n"
                              "- Measures the geometric complexity of the signal\n"
                              "- Values typically range from 1 (simple line) to 2 (complex curve filling the plane)\n"
                              "- Higher values indicate more complex, irregular waveforms\n"
                              "- Useful for characterizing signal morphology in neurological analysis\n\n"
                              "Click the calculate button to compute this value.",
                              "", juce::Colours::transparentBlack, false, true), // Sans unité, avec bouton
      higuchiFractalDimensionBox("Higuchi Fractal Dimension",
                                 "Higuchi Fractal Dimension measures the complexity of the waveform shape in the time domain using a different approach than Katz.\n\n"
                                 "Calculation: D = 2 - (slope of log(L(k)) vs log(1/k))\n"
                                 "where L(k) is the average length of the curve for different scales k.\n\n"
                                 "Clinical significance:\n"
                                 "- Measures the geometric complexity of the signal\n"
                                 "- Values typically range from 1 (simple line) to 2 (complex curve filling the plane)\n"
                                 "- Higher values indicate more complex, irregular waveforms\n"
                                 "- More robust than Katz method for noisy signals\n"
                                 "- Useful for characterizing signal morphology in neurological analysis\n\n"
                                 "Click the calculate button to compute this value.",
                                 "", juce::Colours::transparentBlack, false, true), // Sans unité, avec bouton
      meanBox("Mean",
              "The mean represents the average value of the signal amplitude.\n\n"
              "Calculation: Mean = (sum(|amplitude_i|)) / N\n"
              "where N is the total number of samples across all channels.\n\n"
              "This statistic provides an indication of the average level of the EEG signal.\n\n"
              "Statistics are updated in real-time when filters are applied."),
      stdDevBox("Standard Deviation",
                "The standard deviation measures the dispersion of amplitudes around the mean.\n\n"
                "Calculation: sigma = sqrt(sum((|amplitude_i| - mean)^2) / N)\n"
                "where mean is the average and N is the total number of samples.\n\n"
                "A high standard deviation indicates high variability in signal amplitudes.\n\n"
                "Statistics are updated in real-time when filters are applied."),
      varianceBox("Variance",
                 "Variance measures the dispersion of amplitudes around the mean.\n\n"
                 "Calculation: Var = sum((|amplitude_i| - mean)^2) / N\n"
                 "where mean is the average and N is the total number of samples.\n\n"
                 "Variance is the square of the standard deviation. It provides a measure of signal variability.\n\n"
                 "Statistics are updated in real-time when filters are applied.",
                 juce::String::fromUTF8("µV²")),
      peakToPeakBox("Peak-to-Peak Amplitude",
                    "Peak-to-peak amplitude represents the difference between the maximum and minimum signal values.\n\n"
                    "Calculation: Pk-Pk = max(amplitude_i) - min(amplitude_i)\n"
                    "where max and min are respectively the maximum and minimum values across all channels.\n\n"
                    "This statistic provides an indication of the total amplitude range of the EEG signal.\n\n"
                    "Statistics are updated in real-time when filters are applied."),
      rmsBox("RMS (Root Mean Square)",
             "RMS (Root Mean Square) represents the square root of the mean of the squares of the signal.\n\n"
             "Calculation: RMS = sqrt(sum(amplitude_i^2) / N)\n"
             "where N is the total number of samples across all channels.\n\n"
             "RMS provides a measure of the effective amplitude of the signal, useful for power calculations.\n\n"
             "Statistics are updated in real-time when filters are applied."),
      skewnessBox("Skewness",
                  "Skewness measures the asymmetry of the amplitude distribution.\n\n"
                  "Calculation: Skewness = (N / ((N-1)(N-2))) * sum(((amplitude_i - mean) / sigma)^3)\n"
                  "where N is the total number of samples, mean is the average, and sigma is the standard deviation.\n\n"
                  "A positive skewness indicates a distribution with a longer tail on the right side.\n"
                  "A negative skewness indicates a distribution with a longer tail on the left side.\n"
                  "A skewness close to zero indicates a symmetric distribution.\n\n"
                  "Statistics are updated in real-time when filters are applied.",
                  ""), // Sans unité
      kurtosisBox("Kurtosis",
                  "Kurtosis measures the sharpness (tails) of the amplitude distribution.\n\n"
                  "Calculation: Kurtosis = (N(N+1) / ((N-1)(N-2)(N-3))) * sum(((amplitude_i - mean) / sigma)^4) - 3((N-1)^2 / ((N-2)(N-3)))\n"
                  "where N is the total number of samples, mean is the average, and sigma is the standard deviation.\n\n"
                  "A high kurtosis indicates heavy tails and a sharp peak (leptokurtic).\n"
                  "A low kurtosis indicates light tails and a flat peak (platykurtic).\n"
                  "A kurtosis close to zero indicates a normal distribution (mesokurtic).\n\n"
                  "Statistics are updated in real-time when filters are applied.",
                  ""), // Sans unité
      zeroCrossingRateBox("Zero-Crossing Rate",
                          "Zero-Crossing Rate represents the number of times the signal crosses the zero axis.\n\n"
                          "Calculation: ZCR = (1 / (2*N)) * sum(|sign(amplitude_i) - sign(amplitude_{i-1})|)\n"
                          "where N is the total number of samples and sign() returns the sign of the value.\n\n"
                          "A high ZCR indicates a high-frequency signal.\n"
                          "A low ZCR indicates a low-frequency signal.\n"
                          "ZCR is useful for characterizing signal frequency content without Fourier transform.\n\n"
                          "Statistics are updated in real-time when filters are applied.",
                          "Hz"), // Hz ou sans unité
      hjorthActivityBox("Hjorth Activity",
                        "Hjorth Activity is the variance of the signal.\n\n"
                        "Calculation: Activity = Var(signal) = sum((amplitude_i - mean)^2) / N\n"
                        "where N is the total number of samples and mean is the average.\n\n"
                        "Activity represents the signal power and is historically very useful in EEG analysis.\n"
                        "It provides a measure of signal variability without requiring Fourier transform.\n\n"
                        "Statistics are updated in real-time when filters are applied.",
                        juce::String::fromUTF8("µV²")),
      hjorthMobilityBox("Hjorth Mobility",
                        "Hjorth Mobility represents the mean frequency (related to the standard deviation of the first derivative).\n\n"
                        "Calculation: Mobility = sqrt(Var(dsignal/dt) / Var(signal))\n"
                        "where Var() is the variance and dsignal/dt is the first derivative of the signal.\n\n"
                        "Mobility is proportional to the mean frequency of the signal.\n"
                        "A higher mobility indicates a higher frequency content.\n"
                        "This parameter is historically very useful in EEG analysis.\n\n"
                        "Statistics are updated in real-time when filters are applied.",
                        ""), // Sans unité (ou Hz selon définition)
      hjorthComplexityBox("Hjorth Complexity",
                          "Hjorth Complexity represents the frequency change (indicates how much the signal resembles a pure sine wave).\n\n"
                          "Calculation: Complexity = sqrt(Var(d^2signal/dt^2) / Var(dsignal/dt)) / Mobility\n"
                          "where Var() is the variance, dsignal/dt is the first derivative, and d^2signal/dt^2 is the second derivative.\n\n"
                          "Complexity measures the deviation from a pure sine wave.\n"
                          "A complexity close to 1 indicates a signal similar to a sine wave.\n"
                          "A higher complexity indicates a more complex signal with multiple frequency components.\n"
                          "This parameter is historically very useful in EEG analysis.\n\n"
                          "Statistics are updated in real-time when filters are applied.",
                          "") // Sans unité
{
    // Ajouter les StatBox au StatisticsTab au lieu du ContentComponent
    statisticsTab.addAndMakeVisible(meanBox);
    statisticsTab.addAndMakeVisible(stdDevBox);
    statisticsTab.addAndMakeVisible(varianceBox);
    statisticsTab.addAndMakeVisible(peakToPeakBox);
    statisticsTab.addAndMakeVisible(rmsBox);
    statisticsTab.addAndMakeVisible(skewnessBox);
    statisticsTab.addAndMakeVisible(kurtosisBox);
    statisticsTab.addAndMakeVisible(zeroCrossingRateBox);
    statisticsTab.addAndMakeVisible(hjorthActivityBox);
    statisticsTab.addAndMakeVisible(hjorthMobilityBox);
    statisticsTab.addAndMakeVisible(hjorthComplexityBox);
    
    // Ajouter les StatBox pour l'analyse de puissance au PowerSubTab
    powerTab.powerSubTab.addAndMakeVisible(deltaPowerBox);
    powerTab.powerSubTab.addAndMakeVisible(thetaPowerBox);
    powerTab.powerSubTab.addAndMakeVisible(alphaPowerBox);
    powerTab.powerSubTab.addAndMakeVisible(betaPowerBox);
    powerTab.powerSubTab.addAndMakeVisible(gammaPowerBox);
    
    // Ajouter les StatBox pour les ratios au RatioSubTab
    powerTab.ratioSubTab.parentComponent = this;
    
    // Configurer les couleurs de bandes pour chaque ratio
    thetaBetaRatioBox.setRatioBands(juce::Colour(0xFFCFE6B8), juce::Colour(0xFFFFD7A6)); // Theta / Beta
    alphaThetaRatioBox.setRatioBands(juce::Colour(0xFFFBF7BA), juce::Colour(0xFFCFE6B8)); // Alpha / Theta
    betaAlphaRatioBox.setRatioBands(juce::Colour(0xFFFFD7A6), juce::Colour(0xFFFBF7BA)); // Beta / Alpha
    alphaBetaRatioBox.setRatioBands(juce::Colour(0xFFFBF7BA), juce::Colour(0xFFFFD7A6)); // Alpha / Beta
    deltaThetaRatioBox.setRatioBands(juce::Colour(0xFFAADFED), juce::Colour(0xFFCFE6B8)); // Delta / Theta
    
    powerTab.ratioSubTab.addAndMakeVisible(thetaBetaRatioBox);
    powerTab.ratioSubTab.addAndMakeVisible(alphaThetaRatioBox);
    powerTab.ratioSubTab.addAndMakeVisible(betaAlphaRatioBox);
    powerTab.ratioSubTab.addAndMakeVisible(alphaBetaRatioBox);
    powerTab.ratioSubTab.addAndMakeVisible(deltaThetaRatioBox);
    
    // Ajouter les StatBox pour les fréquences spectrales au FrequenciesSubTab
    powerTab.frequenciesSubTab.parentComponent = this;
    powerTab.frequenciesSubTab.addAndMakeVisible(peakFrequencyBox);
    powerTab.frequenciesSubTab.addAndMakeVisible(medianFrequencyBox);
    powerTab.frequenciesSubTab.addAndMakeVisible(sef90Box);
    powerTab.frequenciesSubTab.addAndMakeVisible(sef95Box);
    
    // Configurer les sous-onglets dans PowerTab
    powerTab.subTabs.setLookAndFeel(&powerTab.subTabsLookAndFeel);
    powerTab.subTabs.addTab("Power", SignalProcessorColours::panels(), &powerTab.powerSubTab, true);
    powerTab.subTabs.addTab("Ratio", SignalProcessorColours::panels(), &powerTab.ratioSubTab, true);
    powerTab.subTabs.addTab("Frequencies", SignalProcessorColours::panels(), &powerTab.frequenciesSubTab, true);
    powerTab.addAndMakeVisible(powerTab.subTabs);
    
    // Ajouter les StatBox au ComplexityTab
    complexityTab.parentComponent = this;
    complexityTab.addAndMakeVisible(shannonEntropyBox);
    complexityTab.addAndMakeVisible(spectralEntropyBox);
    complexityTab.addAndMakeVisible(sampleEntropyBox);
    complexityTab.addAndMakeVisible(approximateEntropyBox);
    complexityTab.addAndMakeVisible(katzFractalDimensionBox);
    complexityTab.addAndMakeVisible(higuchiFractalDimensionBox);
    
    // Configurer les callbacks pour les boutons de calcul avec barre de progression globale
    shannonEntropyBox.setOnCalculate([this]() {
        shannonEntropyBox.setCalculating(true);
        isGlobalCalculating_ = true;
        globalProgress_ = 0.0f;
        resized(); // Réajuster pour laisser place à la barre
        repaint();
        juce::MessageManager::callAsync([this]() {
            globalProgress_ = 0.3f;
            repaint();
        });
        float value = calculateShannonEntropy();
        juce::MessageManager::callAsync([this, value]() {
            globalProgress_ = 1.0f;
            repaint();
            if (!std::isnan(value) && !std::isinf(value))
                shannonEntropyBox.setValue(value);
            shannonEntropyBox.setCalculating(false);
            isGlobalCalculating_ = false;
            globalProgress_ = 0.0f;
            resized();
            repaint();
        });
    });
    
    spectralEntropyBox.setOnCalculate([this]() {
        spectralEntropyBox.setCalculating(true);
        isGlobalCalculating_ = true;
        globalProgress_ = 0.0f;
        resized();
        repaint();
        juce::MessageManager::callAsync([this]() {
            globalProgress_ = 0.3f;
            repaint();
        });
        float value = calculateSpectralEntropy();
        juce::MessageManager::callAsync([this, value]() {
            globalProgress_ = 1.0f;
            repaint();
            if (!std::isnan(value) && !std::isinf(value))
                spectralEntropyBox.setValue(value);
            spectralEntropyBox.setCalculating(false);
            isGlobalCalculating_ = false;
            globalProgress_ = 0.0f;
            resized();
            repaint();
        });
    });
    
    sampleEntropyBox.setOnCalculate([this]() {
        sampleEntropyBox.setCalculating(true);
        isGlobalCalculating_ = true;
        globalProgress_ = 0.0f;
        resized();
        repaint();

        if (workerThread_.joinable())
            workerThread_.join();

        juce::Component::SafePointer<ContentComponent> safe(this);
        workerThread_ = std::thread([safe]() {
            for (int i = 0; i <= 20; ++i)
            {
                juce::MessageManager::callAsync([safe, i]() {
                    if (safe == nullptr) return;
                    safe->globalProgress_ = i / 20.0f;
                    safe->repaint();
                });
                juce::Thread::sleep(100);
            }
            if (safe == nullptr) return;
            float value = safe->calculateSampleEntropy(2, 0.2f);
            juce::MessageManager::callAsync([safe, value]() {
                if (safe == nullptr) return;
                safe->globalProgress_ = 1.0f;
                safe->repaint();
                if (!std::isnan(value) && !std::isinf(value))
                    safe->sampleEntropyBox.setValue(value);
                safe->sampleEntropyBox.setCalculating(false);
                safe->isGlobalCalculating_ = false;
                safe->globalProgress_ = 0.0f;
                safe->resized();
                safe->repaint();
            });
        });
    });
    
    approximateEntropyBox.setOnCalculate([this]() {
        approximateEntropyBox.setCalculating(true);
        isGlobalCalculating_ = true;
        globalProgress_ = 0.0f;
        resized();
        repaint();

        if (workerThread_.joinable())
            workerThread_.join();

        juce::Component::SafePointer<ContentComponent> safe(this);
        workerThread_ = std::thread([safe]() {
            for (int i = 0; i <= 20; ++i)
            {
                juce::MessageManager::callAsync([safe, i]() {
                    if (safe == nullptr) return;
                    safe->globalProgress_ = i / 20.0f;
                    safe->repaint();
                });
                juce::Thread::sleep(100);
            }
            if (safe == nullptr) return;
            float value = safe->calculateApproximateEntropy(2, 0.2f);
            juce::MessageManager::callAsync([safe, value]() {
                if (safe == nullptr) return;
                safe->globalProgress_ = 1.0f;
                safe->repaint();
                if (!std::isnan(value) && !std::isinf(value))
                    safe->approximateEntropyBox.setValue(value);
                safe->approximateEntropyBox.setCalculating(false);
                safe->isGlobalCalculating_ = false;
                safe->globalProgress_ = 0.0f;
                safe->resized();
                safe->repaint();
            });
        });
    });
    
    katzFractalDimensionBox.setOnCalculate([this]() {
        katzFractalDimensionBox.setCalculating(true);
        isGlobalCalculating_ = true;
        globalProgress_ = 0.0f;
        resized();
        repaint();
        juce::MessageManager::callAsync([this]() {
            globalProgress_ = 0.5f;
            repaint();
        });
        float value = calculateKatzFractalDimension();
        juce::MessageManager::callAsync([this, value]() {
            globalProgress_ = 1.0f;
            repaint();
            if (!std::isnan(value) && !std::isinf(value))
                katzFractalDimensionBox.setValue(value);
            katzFractalDimensionBox.setCalculating(false);
            isGlobalCalculating_ = false;
            globalProgress_ = 0.0f;
            resized();
            repaint();
        });
    });
    
    higuchiFractalDimensionBox.setOnCalculate([this]() {
        higuchiFractalDimensionBox.setCalculating(true);
        isGlobalCalculating_ = true;
        globalProgress_ = 0.0f;
        resized();
        repaint();
        juce::MessageManager::callAsync([this]() {
            globalProgress_ = 0.5f;
            repaint();
        });
        float value = calculateHiguchiFractalDimension(5);
        juce::MessageManager::callAsync([this, value]() {
            globalProgress_ = 1.0f;
            repaint();
            if (!std::isnan(value) && !std::isinf(value))
                higuchiFractalDimensionBox.setValue(value);
            higuchiFractalDimensionBox.setCalculating(false);
            isGlobalCalculating_ = false;
            globalProgress_ = 0.0f;
            resized();
            repaint();
        });
    });
    
    // Configurer les onglets principaux avec un look moderne
    setLookAndFeel(&modernLookAndFeel);
    tabs.addTab("Statistics", SignalProcessorColours::panels(), &statisticsTab, true);
    tabs.addTab("Analyse Spectrale", SignalProcessorColours::panels(), &powerTab, true);
    tabs.addTab("Complexity & Entropy", SignalProcessorColours::panels(), &complexityTab, true);
    tabs.setTabBarDepth(SignalProcessorLayout::getStandardHeight(SignalProcessorLayout::ControlSizeType::Medium) + 4);
    tabs.setIndent(0);
    tabs.setOutline(0);
    addAndMakeVisible(tabs);
    
    // Activer le timer pour mettre à jour les statistiques en temps réel
    startTimerHz(10); // 10 Hz pour des mises à jour fluides sans surcharger le CPU
    updateBackgroundSnapshot();
    // Désactiver les textures de bruit et film grain pour améliorer les performances
    // generateNoiseTexture();
    // generateFilmGrainTexture();
    filmGrainPhase = 0.0f;
    
    // Calculer et afficher les statistiques initiales
    if (currentRecording)
    {
        float mean = calculateMeanAmplitude();
        float stdDev = calculateStandardDeviation();
        float variance = calculateVariance();
        float peakToPeak = calculatePeakToPeak();
        float rms = calculateRMS();
        float skewness = calculateSkewness();
        float kurtosis = calculateKurtosis();
        float zcr = calculateZeroCrossingRate();
        float hjorthActivity = calculateHjorthActivity();
        float hjorthMobility = calculateHjorthMobility();
        float hjorthComplexity = calculateHjorthComplexity();
        meanBox.setValue(mean);
        stdDevBox.setValue(stdDev);
        varianceBox.setValue(variance);
        peakToPeakBox.setValue(peakToPeak);
        rmsBox.setValue(rms);
        skewnessBox.setValue(skewness);
        kurtosisBox.setValue(kurtosis);
        zeroCrossingRateBox.setValue(zcr);
        hjorthActivityBox.setValue(hjorthActivity);
        hjorthMobilityBox.setValue(hjorthMobility);
        hjorthComplexityBox.setValue(hjorthComplexity);
    }
}

StatsWindow::ContentComponent::~ContentComponent()
{
    if (workerThread_.joinable())
        workerThread_.join();

    setLookAndFeel(nullptr);
    stopTimer();
}

void StatsWindow::ContentComponent::paint(juce::Graphics& g)
{
    // Fond simple sans snapshot pour améliorer les performances
    g.setColour(SignalProcessorColours::background());
    g.fillAll();

    auto bounds = getLocalBounds().toFloat();
    g.setColour(SignalProcessorColours::secondaryWithAlpha(100));
    g.drawRoundedRectangle(bounds.reduced(1), 4.0f, 1.0f);
    
    // Barre de progression globale très fine en bas de la fenêtre
    if (isGlobalCalculating_)
    {
        auto progressBarArea = bounds.removeFromBottom(2.0f); // Très fine bande de 2 pixels
        
        // Fond de la barre (gris sombre du background)
        juce::Colour bgColour = SignalProcessorColours::background().darker(0.1f);
        g.setColour(bgColour.withAlpha(0.8f));
        g.fillRect(progressBarArea);
        
        // Barre de progression (gris moins sombre avec opacité variable)
        if (globalProgress_ > 0.0f)
        {
            auto progressBar = progressBarArea.removeFromLeft(progressBarArea.getWidth() * globalProgress_);
            juce::Colour progressColour = bgColour.brighter(0.3f);
            float alpha = 0.4f + (globalProgress_ * 0.4f); // Opacité entre 0.4 et 0.8 selon la progression
            g.setColour(progressColour.withAlpha(alpha));
            g.fillRect(progressBar);
        }
        else
        {
            // Animation si progression inconnue
            static float animPhase = 0.0f;
            animPhase += 0.03f;
            if (animPhase > juce::MathConstants<float>::twoPi)
                animPhase = 0.0f;
            
            float animWidth = 0.2f + 0.3f * std::sin(animPhase);
            auto animBar = progressBarArea.removeFromLeft(progressBarArea.getWidth() * animWidth);
            juce::Colour progressColour = bgColour.brighter(0.3f);
            float alpha = 0.3f + 0.2f * std::sin(animPhase * 2.0f);
            g.setColour(progressColour.withAlpha(alpha));
            g.fillRect(animBar);
        }
    }
}

void StatsWindow::ContentComponent::resized()
{
    // Positionner les onglets pour occuper tout l'espace
    tabs.setBounds(getLocalBounds());
}

void StatsWindow::ContentComponent::timerCallback()
{
    // Forcer le repaint si un calcul est en cours pour animer la barre de progression
    if (isGlobalCalculating_)
    {
        repaint(); // Repaint pour animer la barre si progression == 0
    }
    
    // Mettre à jour les statistiques en temps réel
    // Utilise currentRecording->channels qui contient le signal filtré
    if (currentRecording && !currentRecording->channels.empty())
    {
        float mean = calculateMeanAmplitude();
        float stdDev = calculateStandardDeviation();
        float variance = calculateVariance();
        float peakToPeak = calculatePeakToPeak();
        float rms = calculateRMS();
        float skewness = calculateSkewness();
        float kurtosis = calculateKurtosis();
        float zcr = calculateZeroCrossingRate();
        float hjorthActivity = calculateHjorthActivity();
        float hjorthMobility = calculateHjorthMobility();
        float hjorthComplexity = calculateHjorthComplexity();
        
        meanBox.setValue(mean);
        stdDevBox.setValue(stdDev);
        varianceBox.setValue(variance);
        peakToPeakBox.setValue(peakToPeak);
        rmsBox.setValue(rms);
        skewnessBox.setValue(skewness);
        kurtosisBox.setValue(kurtosis);
        zeroCrossingRateBox.setValue(zcr);
        hjorthActivityBox.setValue(hjorthActivity);
        hjorthMobilityBox.setValue(hjorthMobility);
        hjorthComplexityBox.setValue(hjorthComplexity);
        
        // Calculer et afficher les puissances spectrales
        float deltaPower = calculateDeltaPower();
        float thetaPower = calculateThetaPower();
        float alphaPower = calculateAlphaPower();
        float betaPower = calculateBetaPower();
        float gammaPower = calculateGammaPower();
        
        // Calculer la puissance totale pour la puissance relative
        float totalPower = deltaPower + thetaPower + alphaPower + betaPower + gammaPower;
        
        // Mettre à jour les valeurs absolues
        deltaPowerBox.setValue(deltaPower);
        thetaPowerBox.setValue(thetaPower);
        alphaPowerBox.setValue(alphaPower);
        betaPowerBox.setValue(betaPower);
        gammaPowerBox.setValue(gammaPower);
        
        // Mettre à jour les puissances relatives
        if (totalPower > 0.0f)
        {
            deltaPowerBox.setRelativePower(deltaPower / totalPower);
            thetaPowerBox.setRelativePower(thetaPower / totalPower);
            alphaPowerBox.setRelativePower(alphaPower / totalPower);
            betaPowerBox.setRelativePower(betaPower / totalPower);
            gammaPowerBox.setRelativePower(gammaPower / totalPower);
        }
        else
        {
            deltaPowerBox.setRelativePower(0.0f);
            thetaPowerBox.setRelativePower(0.0f);
            alphaPowerBox.setRelativePower(0.0f);
            betaPowerBox.setRelativePower(0.0f);
            gammaPowerBox.setRelativePower(0.0f);
            
            // Mettre à jour les ratios à zéro
            thetaBetaRatioBox.setValue(0.0f);
            alphaThetaRatioBox.setValue(0.0f);
            betaAlphaRatioBox.setValue(0.0f);
            alphaBetaRatioBox.setValue(0.0f);
            deltaThetaRatioBox.setValue(0.0f);
        }
        
        // Calculer et mettre à jour les ratios de bandes
        // Utiliser les puissances déjà calculées ci-dessus
        // Theta/Beta ratio (TDAH)
        float thetaBetaRatio = (betaPower > 0.0f) ? (thetaPower / betaPower) : 0.0f;
        thetaBetaRatioBox.setValue(thetaBetaRatio);
        
        // Alpha/Theta ratio
        float alphaThetaRatio = (thetaPower > 0.0f) ? (alphaPower / thetaPower) : 0.0f;
        alphaThetaRatioBox.setValue(alphaThetaRatio);
        
        // Beta/Alpha ratio
        float betaAlphaRatio = (alphaPower > 0.0f) ? (betaPower / alphaPower) : 0.0f;
        betaAlphaRatioBox.setValue(betaAlphaRatio);
        
        // Alpha/Beta ratio
        float alphaBetaRatio = (betaPower > 0.0f) ? (alphaPower / betaPower) : 0.0f;
        alphaBetaRatioBox.setValue(alphaBetaRatio);
        
        // Delta/Theta ratio
        float deltaThetaRatio = (thetaPower > 0.0f) ? (deltaPower / thetaPower) : 0.0f;
        deltaThetaRatioBox.setValue(deltaThetaRatio);
        
        // Calculer et mettre à jour les fréquences spectrales
        float peakFreq = calculatePeakFrequency();
        float medianFreq = calculateMedianFrequency();
        float sef90 = calculateSpectralEdgeFrequency(0.90f);
        float sef95 = calculateSpectralEdgeFrequency(0.95f);
        
            peakFrequencyBox.setValue(peakFreq);
            medianFrequencyBox.setValue(medianFreq);
            sef90Box.setValue(sef90);
            sef95Box.setValue(sef95);
            
        // Les mesures de complexité et d'entropie sont maintenant calculées uniquement sur demande via les boutons
        // Plus de calculs automatiques pour éviter de ralentir le logiciel
    }
    else
    {
        meanBox.setValue(0.0f);
        stdDevBox.setValue(0.0f);
        varianceBox.setValue(0.0f);
        peakToPeakBox.setValue(0.0f);
        rmsBox.setValue(0.0f);
        skewnessBox.setValue(0.0f);
        kurtosisBox.setValue(0.0f);
        zeroCrossingRateBox.setValue(0.0f);
        hjorthActivityBox.setValue(0.0f);
        hjorthMobilityBox.setValue(0.0f);
        hjorthComplexityBox.setValue(0.0f);
        deltaPowerBox.setValue(0.0f);
        thetaPowerBox.setValue(0.0f);
        alphaPowerBox.setValue(0.0f);
        betaPowerBox.setValue(0.0f);
        gammaPowerBox.setValue(0.0f);
        thetaBetaRatioBox.setValue(0.0f);
        alphaThetaRatioBox.setValue(0.0f);
        betaAlphaRatioBox.setValue(0.0f);
        alphaBetaRatioBox.setValue(0.0f);
        deltaThetaRatioBox.setValue(0.0f);
    }
}

void StatsWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    // Calculer et mettre à jour toutes les statistiques
    if (currentRecording)
    {
        float mean = calculateMeanAmplitude();
        float stdDev = calculateStandardDeviation();
        float variance = calculateVariance();
        float peakToPeak = calculatePeakToPeak();
        float rms = calculateRMS();
        float skewness = calculateSkewness();
        float kurtosis = calculateKurtosis();
        float zcr = calculateZeroCrossingRate();
        float hjorthActivity = calculateHjorthActivity();
        float hjorthMobility = calculateHjorthMobility();
        float hjorthComplexity = calculateHjorthComplexity();
        
        meanBox.setValue(mean);
        stdDevBox.setValue(stdDev);
        varianceBox.setValue(variance);
        peakToPeakBox.setValue(peakToPeak);
        rmsBox.setValue(rms);
        skewnessBox.setValue(skewness);
        kurtosisBox.setValue(kurtosis);
        zeroCrossingRateBox.setValue(zcr);
        hjorthActivityBox.setValue(hjorthActivity);
        hjorthMobilityBox.setValue(hjorthMobility);
        hjorthComplexityBox.setValue(hjorthComplexity);
        
        // Calculer les puissances spectrales seulement toutes les 5 frames (2 Hz au lieu de 10 Hz)
        // et seulement si l'onglet Spectral Analysis est visible
        spectralUpdateCounter++;
        if (spectralUpdateCounter >= 5 && tabs.getCurrentTabIndex() == 1) // Onglet 1 = Spectral Analysis
        {
            spectralUpdateCounter = 0;
            float deltaPower = calculateDeltaPower();
            float thetaPower = calculateThetaPower();
            float alphaPower = calculateAlphaPower();
            float betaPower = calculateBetaPower();
            float gammaPower = calculateGammaPower();
            
            // Calculer la puissance totale pour la puissance relative
            float totalPower = deltaPower + thetaPower + alphaPower + betaPower + gammaPower;
            
            // Mettre à jour les valeurs absolues
            deltaPowerBox.setValue(deltaPower);
            thetaPowerBox.setValue(thetaPower);
            alphaPowerBox.setValue(alphaPower);
            betaPowerBox.setValue(betaPower);
            gammaPowerBox.setValue(gammaPower);
            
            // Mettre à jour les puissances relatives
            if (totalPower > 0.0f)
            {
                deltaPowerBox.setRelativePower(deltaPower / totalPower);
                thetaPowerBox.setRelativePower(thetaPower / totalPower);
                alphaPowerBox.setRelativePower(alphaPower / totalPower);
                betaPowerBox.setRelativePower(betaPower / totalPower);
                gammaPowerBox.setRelativePower(gammaPower / totalPower);
            }
            else
            {
                deltaPowerBox.setRelativePower(0.0f);
                thetaPowerBox.setRelativePower(0.0f);
                alphaPowerBox.setRelativePower(0.0f);
                betaPowerBox.setRelativePower(0.0f);
                gammaPowerBox.setRelativePower(0.0f);
            }
            
            // Calculer et mettre à jour les ratios de bandes
            // Theta/Beta ratio (TDAH)
            float thetaBetaRatio = (betaPower > 0.0f) ? (thetaPower / betaPower) : 0.0f;
            thetaBetaRatioBox.setValue(thetaBetaRatio);
            
            // Alpha/Theta ratio
            float alphaThetaRatio = (thetaPower > 0.0f) ? (alphaPower / thetaPower) : 0.0f;
            alphaThetaRatioBox.setValue(alphaThetaRatio);
            
            // Beta/Alpha ratio
            float betaAlphaRatio = (alphaPower > 0.0f) ? (betaPower / alphaPower) : 0.0f;
            betaAlphaRatioBox.setValue(betaAlphaRatio);
            
            // Alpha/Beta ratio
            float alphaBetaRatio = (betaPower > 0.0f) ? (alphaPower / betaPower) : 0.0f;
            alphaBetaRatioBox.setValue(alphaBetaRatio);
            
            // Delta/Theta ratio
            float deltaThetaRatio = (thetaPower > 0.0f) ? (deltaPower / thetaPower) : 0.0f;
            deltaThetaRatioBox.setValue(deltaThetaRatio);
            
            // Calculer et mettre à jour les fréquences spectrales
            float peakFreq = calculatePeakFrequency();
            float medianFreq = calculateMedianFrequency();
            float sef90 = calculateSpectralEdgeFrequency(0.90f);
            float sef95 = calculateSpectralEdgeFrequency(0.95f);
            
            peakFrequencyBox.setValue(peakFreq);
            medianFrequencyBox.setValue(medianFreq);
            sef90Box.setValue(sef90);
            sef95Box.setValue(sef95);
        }
    }
    else
    {
        meanBox.setValue(0.0f);
        stdDevBox.setValue(0.0f);
        varianceBox.setValue(0.0f);
        peakToPeakBox.setValue(0.0f);
        rmsBox.setValue(0.0f);
        skewnessBox.setValue(0.0f);
        kurtosisBox.setValue(0.0f);
        zeroCrossingRateBox.setValue(0.0f);
        hjorthActivityBox.setValue(0.0f);
        hjorthMobilityBox.setValue(0.0f);
        hjorthComplexityBox.setValue(0.0f);
        deltaPowerBox.setValue(0.0f);
        thetaPowerBox.setValue(0.0f);
        alphaPowerBox.setValue(0.0f);
        betaPowerBox.setValue(0.0f);
        gammaPowerBox.setValue(0.0f);
    }
    repaint();
}

void StatsWindow::ContentComponent::updateBackgroundSnapshot()
{
    if (getWidth() == 0 || getHeight() == 0) return;

    backgroundSnapshot = juce::Image(juce::Image::RGB, getWidth(), getHeight(), true);
    juce::Graphics g (backgroundSnapshot);

    g.setColour(SignalProcessorColours::background());
    g.fillAll();

    needsSnapshotUpdate = false;
}

void StatsWindow::ContentComponent::generateNoiseTexture()
{
    if (getWidth() == 0 || getHeight() == 0) return;

    // Optimisation : générer une texture plus petite et la redimensionner
    int textureWidth = juce::jmin(getWidth(), 512);
    int textureHeight = juce::jmin(getHeight(), 512);
    
    noiseTexture = juce::Image(juce::Image::ARGB, textureWidth, textureHeight, true);
    juce::Graphics g (noiseTexture);
    juce::Random random;

    for (int y = 0; y < textureHeight; ++y)
    {
        for (int x = 0; x < textureWidth; ++x)
        {
            float noise = random.nextFloat() * 0.1f;
            juce::Colour noiseColour = juce::Colour::fromFloatRGBA(noise, noise, noise, 0.015f);
            noiseTexture.setPixelAt(x, y, noiseColour);
        }
    }
}

void StatsWindow::ContentComponent::generateFilmGrainTexture()
{
    if (getWidth() == 0 || getHeight() == 0) return;

    // Optimisation : générer une texture plus petite et la redimensionner
    int textureWidth = juce::jmin(getWidth(), 512);
    int textureHeight = juce::jmin(getHeight(), 512);
    
    filmGrainTexture = juce::Image(juce::Image::ARGB, textureWidth, textureHeight, true);
    juce::Graphics g (filmGrainTexture);
    juce::Random random;

    for (int y = 0; y < textureHeight; ++y)
    {
        for (int x = 0; x < textureWidth; ++x)
        {
            float noiseValue = random.nextFloat();
            juce::Colour grainColour = juce::Colour::fromFloatRGBA(noiseValue, noiseValue, noiseValue, 0.01f);
            filmGrainTexture.setPixelAt(x, y, grainColour);
        }
    }
}

//==============================================================================
StatsWindow::StatsWindow(const juce::String& name, Recording* initialRecording)
    : juce::DocumentWindow("Statss", juce::Colour(0xff1B1B1E), juce::DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(false);
    auto* content = new ContentComponent(name, initialRecording);
    setContentOwned(content, true);
    content->setRecording(initialRecording);
    setResizable(true, true);
    // Ajuster la taille pour afficher 10 statistiques en 2 colonnes
    setSize(SignalProcessorLayout::snapToGrid(800.0f), SignalProcessorLayout::snapToGrid(650.0f));
    centreWithSize(getWidth(), getHeight());
    
    setVisible(true);
    // Ensure window doesn't minimize when another window is opened
    setAlwaysOnTop(false);
    // Don't bring to front automatically - allows multiple windows to stay open
    setWantsKeyboardFocus(false);
    // Don't minimize other windows when this one is shown - keep it in background
    toBack();
    setMinimised(false);
}

StatsWindow::~StatsWindow() = default;

void StatsWindow::closeButtonPressed()
{
    if (onClose) onClose();
}

void StatsWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

//==============================================================================
// StatBox Implementation
//==============================================================================

StatsWindow::ContentComponent::StatBox::StatBox(const juce::String& label, const juce::String& tooltipText, const juce::String& unit, 
                                                 const juce::Colour& bandCol, bool showRelPower, bool showCalcButton)
    : statLabel(label), tooltip(tooltipText), unitString(unit), bandColour(bandCol), 
      ratioBand1Colour(juce::Colours::transparentBlack), ratioBand2Colour(juce::Colours::transparentBlack),
      showRelativePower(showRelPower), isRatio(false), showCalculateButton(showCalcButton), isCalculating_(false)
{
}

void StatsWindow::ContentComponent::StatBox::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(2.0f);
    auto originalBounds = bounds; // Sauvegarder pour la bordure
    
    // Fond de la box
    if (isRatio && ratioBand1Colour != juce::Colours::transparentBlack && ratioBand2Colour != juce::Colours::transparentBlack)
    {
        // Pour les ratios : diviser le fond en deux selon la valeur du ratio
        float ratio = currentValue;
        if (ratio > 0.0f && !std::isinf(ratio) && !std::isnan(ratio))
        {
            // Normaliser le ratio pour la division (max ratio = 10 pour l'affichage)
            float normalizedRatio = juce::jlimit(0.0f, 1.0f, ratio / 10.0f);
            float dividerX = bounds.getWidth() * normalizedRatio;
            
            // Partie gauche : première bande
            auto leftBounds = bounds.removeFromLeft(dividerX);
            g.setColour(ratioBand1Colour);
            g.fillRoundedRectangle(leftBounds, 6.0f);
            
            // Partie droite : deuxième bande
            g.setColour(ratioBand2Colour);
            g.fillRoundedRectangle(bounds, 6.0f);
        }
        else
        {
            // Si ratio invalide, utiliser la couleur par défaut
            g.setColour(SignalProcessorColours::panels());
            g.fillRoundedRectangle(bounds, 6.0f);
        }
    }
    else
    {
        // Fond normal ou avec couleur de bande pour showRelativePower
        auto bgColour = SignalProcessorColours::panels();
        
        // Si showRelativePower est activé, utiliser la couleur de bande comme fond
        if (showRelativePower && bandColour != juce::Colours::transparentBlack)
        {
            bgColour = bandColour;
            if (isHovered)
                bgColour = bgColour.brighter(0.1f);
        }
        else if (isHovered)
        {
            bgColour = bgColour.brighter(0.1f);
        }
        
        g.setColour(bgColour);
        g.fillRoundedRectangle(bounds, 6.0f);
    }
    
    // Bordure (plus subtile si showRelativePower est activé)
    if (showRelativePower && bandColour != juce::Colours::transparentBlack && !isRatio)
    {
        // Bordure plus subtile pour les boxes de puissance spectrale
        g.setColour(bandColour.darker(0.2f).withAlpha(0.3f));
        g.drawRoundedRectangle(originalBounds, 6.0f, 1.0f);
    }
    else if (isRatio)
    {
        // Bordure subtile pour les ratios
        g.setColour(SignalProcessorColours::secondaryWithAlpha(100));
        g.drawRoundedRectangle(originalBounds, 6.0f, 1.0f);
    }
    else if (bandColour != juce::Colours::transparentBlack)
    {
        g.setColour(bandColour.withAlpha(0.6f));
        g.drawRoundedRectangle(originalBounds, 6.0f, 2.0f);
    }
    else
    {
        g.setColour(SignalProcessorColours::secondaryWithAlpha(150));
        g.drawRoundedRectangle(originalBounds, 6.0f, 1.5f);
    }
    
    // Réinitialiser bounds pour le reste du code
    bounds = originalBounds;
    
    // Déterminer la couleur du texte en fonction du fond
    juce::Colour textColour = juce::Colours::white;
    if (showRelativePower && bandColour != juce::Colours::transparentBlack)
    {
        // Pour les boxes de puissance spectrale : texte de la même couleur que le fond mais plus sombre
        textColour = bandColour.darker(0.7f);
    }
    else if (isRatio && ratioBand1Colour != juce::Colours::transparentBlack && ratioBand2Colour != juce::Colours::transparentBlack)
    {
        // Pour les ratios : utiliser une couleur sombre basée sur la moyenne des deux couleurs
        juce::Colour avgColour = ratioBand1Colour.interpolatedWith(ratioBand2Colour, 0.5f);
        textColour = avgColour.darker(0.7f);
    }
    
    // Bande supérieure élégante pour le label
    auto labelArea = bounds.removeFromTop(32.0f);
    
    // Fond de la bande supérieure avec un léger dégradé
    juce::ColourGradient labelGradient;
    if (showRelativePower && bandColour != juce::Colours::transparentBlack)
    {
        labelGradient = juce::ColourGradient(bandColour.darker(0.3f), 0, 0,
                                            bandColour.darker(0.1f), 0, labelArea.getHeight(), false);
    }
    else if (isRatio && ratioBand1Colour != juce::Colours::transparentBlack && ratioBand2Colour != juce::Colours::transparentBlack)
    {
        juce::Colour avgColour = ratioBand1Colour.interpolatedWith(ratioBand2Colour, 0.5f);
        labelGradient = juce::ColourGradient(avgColour.darker(0.3f), 0, 0,
                                            avgColour.darker(0.1f), 0, labelArea.getHeight(), false);
    }
    else
    {
        labelGradient = juce::ColourGradient(SignalProcessorColours::panels().darker(0.2f), 0, 0,
                                            SignalProcessorColours::panels(), 0, labelArea.getHeight(), false);
    }
    g.setGradientFill(labelGradient);
    g.fillRoundedRectangle(labelArea, 6.0f);
    
    // Bordure subtile en bas de la bande
    g.setColour(textColour.withAlpha(0.2f));
    g.drawLine(labelArea.getX(), labelArea.getBottom(), labelArea.getRight(), labelArea.getBottom(), 1.0f);
    
    // Label centré, en gras et élégant
    auto textArea = labelArea.reduced(8.0f, 0.0f);
    g.setColour(textColour);
    g.setFont(juce::Font(13.0f, juce::Font::bold)); // Police plus grande et en gras
    g.drawText(statLabel, textArea, juce::Justification::centred, true);
    
    // Icône info positionnée à droite dans la bande
    infoIconBounds = labelArea.removeFromRight(28.0f).reduced(4.0f);
    drawInfoIcon(g, infoIconBounds);
    
    // Bouton de calcul si activé
    if (showCalculateButton)
    {
        calculateButtonBounds = labelArea.removeFromRight(60.0f).reduced(2.0f);
        drawCalculateButton(g, calculateButtonBounds);
    }
    
    // Si on doit afficher la puissance relative, diviser la zone en deux
    if (showRelativePower)
    {
        // Ligne de séparation verticale
        float dividerX = bounds.getWidth() * 0.45f; // 45% pour la partie gauche
        g.setColour(textColour.withAlpha(0.3f));
        g.drawLine(bounds.getX() + dividerX, bounds.getY(), 
                   bounds.getX() + dividerX, bounds.getBottom(), 1.0f);
        
        // Partie gauche : Puissance Relative
        auto leftArea = bounds.removeFromLeft(dividerX).reduced(5.0f);
        g.setColour(textColour.withAlpha(0.8f));
        g.setFont(11.0f);
        g.drawText("Relative Power", leftArea.removeFromTop(16.0f), juce::Justification::centred, true);
        
        // Valeur de puissance relative en pourcentage
        g.setColour(textColour);
        g.setFont(20.0f);
        juce::String relativeText = juce::String(relativePowerValue * 100.0f, 1) + "%";
        g.drawText(relativeText, leftArea, juce::Justification::centred, true);
        
        // Partie droite : Puissance absolue
        bounds.removeFromLeft(5.0f); // Espace après la ligne
        g.setColour(textColour.withAlpha(0.8f));
        g.setFont(11.0f);
        auto rightLabelArea = bounds.removeFromTop(16.0f);
        g.drawText("Absolute Power", rightLabelArea, juce::Justification::centred, true);
    }
    
    // Valeur (absolue ou seule valeur si pas de puissance relative)
    g.setColour(textColour);
    g.setFont(24.0f);
    juce::String valueText;
    if (currentValue == 0.0f && tooltip.isNotEmpty() && !isCalculating_)
        valueText = "N/A";
    else if (isCalculating_)
        valueText = "Calculating...";
    else
    {
        // Formater la valeur avec un nombre approprié de décimales
        juce::String formattedValue;
        if (currentValue >= 1000.0f)
            formattedValue = juce::String(currentValue, 1);
        else if (currentValue >= 100.0f)
            formattedValue = juce::String(currentValue, 2);
        else
            formattedValue = juce::String(currentValue, 3);
        
        // Ne pas afficher d'espace si l'unité est vide
        if (unitString.isEmpty())
            valueText = formattedValue;
        else
            valueText = formattedValue + " " + unitString;
    }
    g.drawText(valueText, bounds, juce::Justification::centred, true);
}

void StatsWindow::ContentComponent::StatBox::drawInfoIcon(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    // Déterminer la couleur de l'icône en fonction du fond
    juce::Colour iconColour = SignalProcessorColours::cyan();
    if (showRelativePower && bandColour != juce::Colours::transparentBlack)
    {
        // Pour les boxes de puissance spectrale : utiliser la couleur de fond mais plus sombre
        iconColour = bandColour.darker(0.5f);
    }
    else if (isRatio && ratioBand1Colour != juce::Colours::transparentBlack && ratioBand2Colour != juce::Colours::transparentBlack)
    {
        // Pour les ratios : utiliser une couleur sombre basée sur la moyenne des deux couleurs
        juce::Colour avgColour = ratioBand1Colour.interpolatedWith(ratioBand2Colour, 0.5f);
        iconColour = avgColour.darker(0.5f);
    }
    
    float alpha = isInfoIconHovered ? 0.9f : (isHovered ? 0.7f : 0.5f);
    g.setColour(iconColour.withAlpha(alpha));
    
    // Dessiner un cercle avec "i"
    auto center = bounds.getCentre();
    float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.4f;
    
    // Cercle
    g.drawEllipse(center.x - radius, center.y - radius, radius * 2.0f, radius * 2.0f, 1.5f);
    
    // Lettre "i"
    g.setFont(juce::Font(radius * 1.5f).boldened());
    g.drawText("i", bounds, juce::Justification::centred, true);
}

void StatsWindow::ContentComponent::StatBox::drawCalculateButton(juce::Graphics& g, juce::Rectangle<float> bounds)
{
    // Couleur du bouton selon l'état
    juce::Colour buttonColour;
    if (isCalculating_)
    {
        buttonColour = juce::Colours::orange.withAlpha(0.8f);
    }
    else if (bounds.contains(getMouseXYRelative().toFloat()))
    {
        buttonColour = SignalProcessorColours::cyan().withAlpha(0.9f);
    }
    else
    {
        buttonColour = SignalProcessorColours::cyan().withAlpha(0.7f);
    }
    
    // Fond du bouton
    g.setColour(buttonColour);
    g.fillRoundedRectangle(bounds, 4.0f);
    
    // Bordure
    g.setColour(buttonColour.brighter(0.2f));
    g.drawRoundedRectangle(bounds, 4.0f, 1.0f);
    
    // Texte du bouton
    g.setColour(juce::Colours::white);
    g.setFont(juce::Font(10.0f, juce::Font::bold));
    if (isCalculating_)
        g.drawText("...", bounds, juce::Justification::centred, true);
    else
        g.drawText("Calc", bounds, juce::Justification::centred, true);
}

void StatsWindow::ContentComponent::StatBox::resized()
{
}

void StatsWindow::ContentComponent::StatBox::mouseEnter(const juce::MouseEvent&)
{
    isHovered = true;
    repaint();
}

void StatsWindow::ContentComponent::StatBox::mouseExit(const juce::MouseEvent&)
{
    isHovered = false;
    isInfoIconHovered = false;
    hideTooltip();
    repaint();
}

void StatsWindow::ContentComponent::StatBox::mouseMove(const juce::MouseEvent& e)
{
    bool wasInfoHovered = isInfoIconHovered;
    isInfoIconHovered = infoIconBounds.contains(e.position);
    
    if (isInfoIconHovered && !wasInfoHovered)
    {
        showTooltip();
    }
    else if (!isInfoIconHovered && wasInfoHovered)
    {
        hideTooltip();
    }
    
    repaint();
}

void StatsWindow::ContentComponent::StatBox::mouseDown(const juce::MouseEvent& e)
{
    // Si le bouton de calcul est cliqué
    if (showCalculateButton && calculateButtonBounds.contains(e.position) && onCalculateCallback && !isCalculating_)
    {
        onCalculateCallback();
    }
}

void StatsWindow::ContentComponent::StatBox::showTooltip()
{
    if (tooltip.isEmpty())
        return;
        
    hideTooltip();
    
    auto* parent = getParentComponent();
    if (parent == nullptr)
        return;
    
    // Create a custom component for beautiful formula display
    auto formulaComponent = std::make_unique<FormulaTooltipComponent>(tooltip);
    
    // Calculate size needed - reduced size for better UX
    juce::Font normalFont(11.5f);
    juce::Font formulaFont(12.5f); // Slightly larger for formulas
    int maxWidth = 350; // Reduced max width
    int padding = 12; // Reduced padding
    int lineSpacing = 4;
    
    juce::StringArray lines;
    lines.addTokens(tooltip, "\n", "");
    
    int totalHeight = padding * 2;
    int maxLineWidth = 0;
    
    for (const auto& line : lines)
    {
        if (line.trim().isNotEmpty())
        {
            bool isFormula = line.contains("=") || line.contains("sqrt") || line.contains("sum") || 
                            line.contains("Calculation:") || line.contains("max") || line.contains("min") ||
                            line.contains("^") || line.contains("sigma");
            juce::Font& font = isFormula ? formulaFont : normalFont;
            
            // Calculate width with word wrapping consideration
            int lineWidth = font.getStringWidth(line);
            
            // If line is too long, calculate wrapped width
            if (lineWidth > maxWidth - padding * 2)
            {
                // Estimate wrapped width (rough calculation)
                int estimatedLines = (lineWidth / (maxWidth - padding * 2)) + 1;
                lineWidth = maxWidth - padding * 2; // Use max width for wrapped lines
                totalHeight += (estimatedLines - 1) * (isFormula ? 24 : 18);
            }
            
            maxLineWidth = juce::jmax(maxLineWidth, lineWidth);
            totalHeight += (isFormula ? 22 : 18) + lineSpacing;
        }
        else
        {
            totalHeight += 10; // Spacing for empty lines
        }
    }
    
    // Ensure minimum width and add extra padding to prevent truncation
    int finalWidth = juce::jmax(250, juce::jmin(maxWidth, maxLineWidth + padding * 2 + 10));
    int finalHeight = juce::jmax(80, totalHeight + 5); // Reduced height margin
    formulaComponent->setSize(finalWidth, finalHeight);
    
    auto bounds = getBounds();
    
    // Create and launch the CallOutBox
    auto callout = std::make_unique<juce::CallOutBox>(*formulaComponent, bounds, parent);
    formulaComponent.release(); // CallOutBox takes ownership
    
    juce::CallOutBox::launchAsynchronously(std::move(callout), bounds, parent);
}

void StatsWindow::ContentComponent::StatBox::hideTooltip()
{
    if (tooltipCallout != nullptr)
    {
        tooltipCallout->dismiss();
        tooltipCallout.reset();
    }
}

void StatsWindow::ContentComponent::StatBox::setValue(float newValue)
{
    if (currentValue != newValue)
    {
        currentValue = newValue;
        repaint();
    }
}

void StatsWindow::ContentComponent::StatBox::setRelativePower(float relativePower)
{
    if (relativePowerValue != relativePower)
    {
        relativePowerValue = juce::jlimit(0.0f, 1.0f, relativePower);
        repaint();
    }
}

void StatsWindow::ContentComponent::StatBox::setRatioBands(const juce::Colour& band1Colour, const juce::Colour& band2Colour)
{
    ratioBand1Colour = band1Colour;
    ratioBand2Colour = band2Colour;
    isRatio = true;
    repaint();
}

float StatsWindow::ContentComponent::calculateMeanAmplitude() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double totalSum = 0.0;
    int totalSamples = 0;
    
    // Parcourir tous les canaux
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
            
        // Calculer la somme des valeurs absolues (amplitude)
        for (float sample : channel.samples)
        {
            totalSum += std::abs(sample);
            totalSamples++;
        }
    }
    
    if (totalSamples == 0)
        return 0.0f;
    
    return static_cast<float>(totalSum / totalSamples);
}

float StatsWindow::ContentComponent::calculateVariance() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // D'abord calculer la moyenne
    float mean = calculateMeanAmplitude();
    if (mean == 0.0f)
        return 0.0f;
    
    double sumSquaredDeviations = 0.0;
    int totalSamples = 0;
    
    // Parcourir tous les canaux
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
            
        // Calculer la somme des carrés des écarts à la moyenne
        for (float sample : channel.samples)
        {
            float amplitude = std::abs(sample);
            float deviation = amplitude - mean;
            sumSquaredDeviations += deviation * deviation;
            totalSamples++;
        }
    }
    
    if (totalSamples == 0)
        return 0.0f;
    
    return static_cast<float>(sumSquaredDeviations / totalSamples);
}

float StatsWindow::ContentComponent::calculateStandardDeviation() const
{
    float variance = calculateVariance();
    return std::sqrt(variance);
}

float StatsWindow::ContentComponent::calculatePeakToPeak() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    float maxAmplitude = std::numeric_limits<float>::lowest();
    float minAmplitude = std::numeric_limits<float>::max();
    bool hasSamples = false;
    
    // Parcourir tous les canaux pour trouver les valeurs max et min
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
            
        for (float sample : channel.samples)
        {
            float amplitude = std::abs(sample);
            maxAmplitude = juce::jmax(maxAmplitude, amplitude);
            minAmplitude = juce::jmin(minAmplitude, amplitude);
            hasSamples = true;
        }
    }
    
    if (!hasSamples)
        return 0.0f;
    
    return maxAmplitude - minAmplitude;
}

float StatsWindow::ContentComponent::calculateRMS() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double sumOfSquares = 0.0;
    int totalSamples = 0;
    
    // Parcourir tous les canaux
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
            
        // Calculer la somme des carrés des amplitudes
        for (float sample : channel.samples)
        {
            float amplitude = std::abs(sample);
            sumOfSquares += amplitude * amplitude;
            totalSamples++;
        }
    }
    
    if (totalSamples == 0)
        return 0.0f;
    
    // RMS = sqrt(mean of squares)
    double meanOfSquares = sumOfSquares / totalSamples;
    return static_cast<float>(std::sqrt(meanOfSquares));
}

float StatsWindow::ContentComponent::calculateSkewness() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // D'abord calculer la moyenne et l'écart-type
    float mean = calculateMeanAmplitude();
    float stdDev = calculateStandardDeviation();
    
    if (stdDev == 0.0f || mean == 0.0f)
        return 0.0f;
    
    double sumCubedDeviations = 0.0;
    int totalSamples = 0;
    
    // Parcourir tous les canaux
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
            
        // Calculer la somme des cubes des écarts normalisés
        for (float sample : channel.samples)
        {
            float amplitude = std::abs(sample);
            float normalizedDeviation = (amplitude - mean) / stdDev;
            sumCubedDeviations += normalizedDeviation * normalizedDeviation * normalizedDeviation;
            totalSamples++;
        }
    }
    
    if (totalSamples < 3)
        return 0.0f;
    
    // Formule de skewness : (N / ((N-1)(N-2))) * sum(((x_i - mean) / stdDev)^3)
    double n = static_cast<double>(totalSamples);
    double coefficient = n / ((n - 1.0) * (n - 2.0));
    double skewness = coefficient * sumCubedDeviations;
    
    return static_cast<float>(skewness);
}

float StatsWindow::ContentComponent::calculateKurtosis() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // D'abord calculer la moyenne et l'écart-type
    float mean = calculateMeanAmplitude();
    float stdDev = calculateStandardDeviation();
    
    if (stdDev == 0.0f || mean == 0.0f)
        return 0.0f;
    
    double sumFourthPowerDeviations = 0.0;
    int totalSamples = 0;
    
    // Parcourir tous les canaux
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
            
        // Calculer la somme des puissances quatrièmes des écarts normalisés
        for (float sample : channel.samples)
        {
            float amplitude = std::abs(sample);
            float normalizedDeviation = (amplitude - mean) / stdDev;
            double deviationSquared = normalizedDeviation * normalizedDeviation;
            sumFourthPowerDeviations += deviationSquared * deviationSquared;
            totalSamples++;
        }
    }
    
    if (totalSamples < 4)
        return 0.0f;
    
    // Formule de kurtosis : (N(N+1) / ((N-1)(N-2)(N-3))) * sum(((x_i - mean) / stdDev)^4) - 3((N-1)^2 / ((N-2)(N-3)))
    double n = static_cast<double>(totalSamples);
    double coefficient1 = (n * (n + 1.0)) / ((n - 1.0) * (n - 2.0) * (n - 3.0));
    double coefficient2 = 3.0 * ((n - 1.0) * (n - 1.0)) / ((n - 2.0) * (n - 3.0));
    double kurtosis = coefficient1 * sumFourthPowerDeviations - coefficient2;
    
    return static_cast<float>(kurtosis);
}

float StatsWindow::ContentComponent::calculateZeroCrossingRate() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    int zeroCrossings = 0;
    int totalSamples = 0;
    
    // Parcourir tous les canaux
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.size() < 2)
            continue;
            
        // Compter les passages par zéro
        for (size_t i = 1; i < channel.samples.size(); ++i)
        {
            float prev = channel.samples[i - 1];
            float curr = channel.samples[i];
            
            // Un passage par zéro se produit si les signes sont différents
            if ((prev >= 0.0f && curr < 0.0f) || (prev < 0.0f && curr >= 0.0f))
            {
                zeroCrossings++;
            }
            totalSamples++;
        }
    }
    
    if (totalSamples == 0)
        return 0.0f;
    
    // ZCR = nombre de passages par zéro / (2 * nombre d'échantillons)
    return static_cast<float>(zeroCrossings) / (2.0f * static_cast<float>(totalSamples));
}

float StatsWindow::ContentComponent::calculateHjorthActivity() const
{
    // Hjorth Activity est simplement la variance
    return calculateVariance();
}

float StatsWindow::ContentComponent::calculateHjorthMobility() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // Calculer la variance du signal
    float signalVariance = calculateVariance();
    if (signalVariance == 0.0f)
        return 0.0f;
    
    // Calculer la variance de la dérivée première
    double sumDerivativeSquared = 0.0;
    int totalDerivativeSamples = 0;
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.size() < 2)
            continue;
            
        // Calculer la dérivée première (différence entre échantillons consécutifs)
        for (size_t i = 1; i < channel.samples.size(); ++i)
        {
            float derivative = channel.samples[i] - channel.samples[i - 1];
            sumDerivativeSquared += derivative * derivative;
            totalDerivativeSamples++;
        }
    }
    
    if (totalDerivativeSamples == 0)
        return 0.0f;
    
    float derivativeVariance = static_cast<float>(sumDerivativeSquared / static_cast<double>(totalDerivativeSamples));
    
    // Mobility = sqrt(Var(dsignal/dt) / Var(signal))
    if (derivativeVariance <= 0.0f)
        return 0.0f;
    
    return std::sqrt(derivativeVariance / signalVariance);
}

float StatsWindow::ContentComponent::calculateHjorthComplexity() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // Calculer la mobilité d'abord
    float mobility = calculateHjorthMobility();
    if (mobility == 0.0f)
        return 0.0f;
    
    // Calculer la variance de la dérivée première
    double sumDerivativeSquared = 0.0;
    int totalDerivativeSamples = 0;
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.size() < 2)
            continue;
            
        for (size_t i = 1; i < channel.samples.size(); ++i)
        {
            float derivative = channel.samples[i] - channel.samples[i - 1];
            sumDerivativeSquared += derivative * derivative;
            totalDerivativeSamples++;
        }
    }
    
    if (totalDerivativeSamples == 0)
        return 0.0f;
    
    float derivativeVariance = static_cast<float>(sumDerivativeSquared / static_cast<double>(totalDerivativeSamples));
    
    // Calculer la variance de la dérivée seconde
    double sumSecondDerivativeSquared = 0.0;
    int totalSecondDerivativeSamples = 0;
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.size() < 3)
            continue;
            
        // Calculer la dérivée seconde (différence de la dérivée première)
        for (size_t i = 2; i < channel.samples.size(); ++i)
        {
            float firstDeriv1 = channel.samples[i - 1] - channel.samples[i - 2];
            float firstDeriv2 = channel.samples[i] - channel.samples[i - 1];
            float secondDerivative = firstDeriv2 - firstDeriv1;
            sumSecondDerivativeSquared += secondDerivative * secondDerivative;
            totalSecondDerivativeSamples++;
        }
    }
    
    if (totalSecondDerivativeSamples == 0 || derivativeVariance <= 0.0f)
        return 0.0f;
    
    float secondDerivativeVariance = static_cast<float>(sumSecondDerivativeSquared / static_cast<double>(totalSecondDerivativeSamples));
    
    // Complexity = sqrt(Var(d^2signal/dt^2) / Var(dsignal/dt)) / Mobility
    if (secondDerivativeVariance <= 0.0f)
        return 0.0f;
    
    float complexity = std::sqrt(secondDerivativeVariance / derivativeVariance) / mobility;
    
    return complexity;
}

//==============================================================================
// Spectral Power Calculations
//==============================================================================

float StatsWindow::ContentComponent::calculateBandPower(float lowFreq, float highFreq) const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double sampleRate = currentRecording->sampleRate;
    if (sampleRate <= 0.0)
        return 0.0f;
    
    // Calculer un hash simple du signal pour le cache
    size_t signalHash = 0;
    int sampleCount = 0;
    const int maxSamplesForHash = 100; // Limiter pour la performance
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
        int samplesToCheck = juce::jmin(maxSamplesForHash, (int)channel.samples.size());
        for (int i = 0; i < samplesToCheck; ++i)
        {
            signalHash ^= std::hash<float>{}(channel.samples[i]) + 0x9e3779b9 + (signalHash << 6) + (signalHash >> 2);
        }
        signalHash ^= std::hash<int>{}((int)channel.samples.size());
        sampleCount++;
    }
    signalHash ^= std::hash<int>{}(sampleCount);
    
    // Vérifier le cache
    bool needsRecalculation = (cachedPowerSpectrum.empty() || 
                                cachedSignalHash != signalHash || 
                                cachedSampleRate != sampleRate);
    
    std::vector<float> avgPowerSpectrum;
    
    if (needsRecalculation)
    {
        // Calculer la FFT pour chaque canal et moyenner la densité spectrale de puissance
        int fftSize = 2048; // Réduit de 4096 à 2048 pour améliorer les performances
        int numChannels = 0;
        
        for (const auto& channel : currentRecording->channels)
        {
            if (channel.samples.empty())
                continue;
            
            // Limiter le nombre d'échantillons utilisés pour la FFT (prendre les derniers échantillons)
            int maxSamples = juce::jmin(fftSize * 2, (int)channel.samples.size());
            int startSample = (int)channel.samples.size() - maxSamples;
            if (startSample < 0) startSample = 0;
            
            // Calculer la FFT directement (nous avons besoin de la puissance linéaire, pas dB)
            int n = 1;
            while (n < fftSize && n < maxSamples) n <<= 1;
            
            std::vector<std::complex<float>> fftData(n);
            for (int i = 0; i < n && (startSample + i) < (int)channel.samples.size(); ++i)
            {
                // Fenêtre de Hamming pour réduire les fuites spectrales
                float window = 0.54f - 0.46f * std::cos(2.0f * juce::MathConstants<float>::pi * i / (n - 1));
                fftData[i] = std::complex<float>(channel.samples[startSample + i] * window, 0.0f);
            }
            for (int i = (int)channel.samples.size() - startSample; i < n; ++i)
            {
                fftData[i] = std::complex<float>(0.0f, 0.0f);
            }
            
            // Effectuer la FFT (copie de l'algorithme de SignalProcessor)
            int fftN = (int)fftData.size();
            if (fftN > 1)
            {
                // Bit-reversal
                for (int i = 1, j = 0; i < fftN; i++)
                {
                    int bit = fftN >> 1;
                    for (; j & bit; bit >>= 1) j ^= bit;
                    j ^= bit;
                    if (i < j) std::swap(fftData[i], fftData[j]);
                }
                
                // FFT
                for (int len = 2; len <= fftN; len <<= 1)
                {
                    float ang = 2.0f * juce::MathConstants<float>::pi / len;
                    std::complex<float> wlen(std::cos(ang), -std::sin(ang));
                    for (int i = 0; i < fftN; i += len)
                    {
                        std::complex<float> w(1);
                        for (int j = 0; j < len / 2; j++)
                        {
                            std::complex<float> u = fftData[i + j];
                            std::complex<float> v = fftData[i + j + len / 2] * w;
                            fftData[i + j] = u + v;
                            fftData[i + j + len / 2] = u - v;
                            w *= wlen;
                        }
                    }
                }
            }
            
            // Calculer la densité spectrale de puissance |FFT|²
            int numFreqs = fftN / 2;
            if (avgPowerSpectrum.empty())
            {
                avgPowerSpectrum.resize(numFreqs, 0.0f);
            }
            
            // Ajouter la puissance de ce canal
            for (int i = 0; i < numFreqs && i < (int)avgPowerSpectrum.size(); ++i)
            {
                float magnitude = std::abs(fftData[i]);
                float power = magnitude * magnitude; // |FFT|²
                avgPowerSpectrum[i] += power;
            }
            numChannels++;
        }
        
        if (avgPowerSpectrum.empty() || numChannels == 0)
            return 0.0f;
        
        // Moyenner sur tous les canaux et normaliser
        // La normalisation correcte pour la PSD est : |FFT|² / (fftSize * numChannels)
        // Cela donne des unités en µV²/Hz si le signal est en µV
        for (auto& power : avgPowerSpectrum)
        {
            power /= static_cast<float>(numChannels * fftSize);
        }
        
        // Mettre à jour le cache
        cachedPowerSpectrum = avgPowerSpectrum;
        cachedSignalHash = signalHash;
        cachedSampleRate = sampleRate;
    }
    else
    {
        // Utiliser le cache
        avgPowerSpectrum = cachedPowerSpectrum;
    }
    
    // Calculer les indices de fréquence correspondants
    int fftSize = 2048; // Même taille que celle utilisée pour le calcul
    float freqResolution = static_cast<float>(sampleRate) / static_cast<float>(fftSize);
    int lowIndex = static_cast<int>(lowFreq / freqResolution);
    int highIndex = static_cast<int>(highFreq / freqResolution);
    
    // Limiter les indices à la taille du spectre
    lowIndex = juce::jlimit(0, static_cast<int>(avgPowerSpectrum.size()) - 1, lowIndex);
    highIndex = juce::jlimit(0, static_cast<int>(avgPowerSpectrum.size()) - 1, highIndex);
    
    if (lowIndex >= highIndex)
        return 0.0f;
    
    // Intégrer la puissance sur la bande de fréquence (aire sous la courbe)
    float totalPower = 0.0f;
    for (int i = lowIndex; i <= highIndex; ++i)
    {
        totalPower += avgPowerSpectrum[i] * freqResolution; // Intégration par rectangles
    }
    
    return totalPower;
}

float StatsWindow::ContentComponent::calculateDeltaPower() const
{
    return calculateBandPower(0.5f, 4.0f);
}

float StatsWindow::ContentComponent::calculateThetaPower() const
{
    return calculateBandPower(4.0f, 8.0f);
}

float StatsWindow::ContentComponent::calculateAlphaPower() const
{
    return calculateBandPower(8.0f, 13.0f);
}

float StatsWindow::ContentComponent::calculateBetaPower() const
{
    return calculateBandPower(13.0f, 30.0f);
}

float StatsWindow::ContentComponent::calculateGammaPower() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double sampleRate = currentRecording->sampleRate;
    if (sampleRate <= 0.0)
        return 0.0f;
    
    // Pour Gamma, on calcule de 30 Hz jusqu'à la fréquence de Nyquist (sampleRate/2)
    float nyquistFreq = static_cast<float>(sampleRate) / 2.0f;
    
    // Si la fréquence de Nyquist est inférieure à 30 Hz, retourner 0
    if (nyquistFreq <= 30.0f)
        return 0.0f;
    
    return calculateBandPower(30.0f, nyquistFreq);
}

float StatsWindow::ContentComponent::calculatePeakFrequency() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double sampleRate = currentRecording->sampleRate;
    if (sampleRate <= 0.0)
        return 0.0f;
    
    // Utiliser le cache FFT si disponible
    if (cachedPowerSpectrum.empty() || cachedSignalHash == 0)
    {
        // Calculer le spectre de puissance
        calculateBandPower(0.5f, static_cast<float>(sampleRate) / 2.0f);
    }
    
    if (cachedPowerSpectrum.empty())
        return 0.0f;
    
    // Trouver l'index avec la puissance maximale
    int maxIndex = 0;
    float maxPower = cachedPowerSpectrum[0];
    for (size_t i = 1; i < cachedPowerSpectrum.size(); ++i)
    {
        if (cachedPowerSpectrum[i] > maxPower)
        {
            maxPower = cachedPowerSpectrum[i];
            maxIndex = static_cast<int>(i);
        }
    }
    
    // Convertir l'index en fréquence
    float nyquistFreq = static_cast<float>(sampleRate) / 2.0f;
    float frequencyResolution = nyquistFreq / static_cast<float>(cachedPowerSpectrum.size());
    return static_cast<float>(maxIndex) * frequencyResolution;
}

float StatsWindow::ContentComponent::calculateMedianFrequency() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double sampleRate = currentRecording->sampleRate;
    if (sampleRate <= 0.0)
        return 0.0f;
    
    // Utiliser le cache FFT si disponible
    if (cachedPowerSpectrum.empty() || cachedSignalHash == 0)
    {
        // Calculer le spectre de puissance
        calculateBandPower(0.5f, static_cast<float>(sampleRate) / 2.0f);
    }
    
    if (cachedPowerSpectrum.empty())
        return 0.0f;
    
    // Calculer la puissance totale
    float totalPower = 0.0f;
    for (float power : cachedPowerSpectrum)
    {
        totalPower += power;
    }
    
    if (totalPower == 0.0f)
        return 0.0f;
    
    // Trouver la fréquence médiane (50% de la puissance totale)
    float cumulativePower = 0.0f;
    float targetPower = totalPower * 0.5f;
    
    float nyquistFreq = static_cast<float>(sampleRate) / 2.0f;
    float frequencyResolution = nyquistFreq / static_cast<float>(cachedPowerSpectrum.size());
    
    for (size_t i = 0; i < cachedPowerSpectrum.size(); ++i)
    {
        cumulativePower += cachedPowerSpectrum[i];
        if (cumulativePower >= targetPower)
        {
            return static_cast<float>(i) * frequencyResolution;
        }
    }
    
    // Si on n'a pas trouvé, retourner la fréquence maximale
    return nyquistFreq;
}

float StatsWindow::ContentComponent::calculateSpectralEdgeFrequency(float percentile) const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double sampleRate = currentRecording->sampleRate;
    if (sampleRate <= 0.0)
        return 0.0f;
    
    // Utiliser le cache FFT si disponible
    if (cachedPowerSpectrum.empty() || cachedSignalHash == 0)
    {
        // Calculer le spectre de puissance
        calculateBandPower(0.5f, static_cast<float>(sampleRate) / 2.0f);
    }
    
    if (cachedPowerSpectrum.empty())
        return 0.0f;
    
    // Calculer la puissance totale
    float totalPower = 0.0f;
    for (float power : cachedPowerSpectrum)
    {
        totalPower += power;
    }
    
    if (totalPower == 0.0f)
        return 0.0f;
    
    // Trouver la fréquence au percentile spécifié
    float cumulativePower = 0.0f;
    float targetPower = totalPower * percentile;
    
    float nyquistFreq = static_cast<float>(sampleRate) / 2.0f;
    float frequencyResolution = nyquistFreq / static_cast<float>(cachedPowerSpectrum.size());
    
    for (size_t i = 0; i < cachedPowerSpectrum.size(); ++i)
    {
        cumulativePower += cachedPowerSpectrum[i];
        if (cumulativePower >= targetPower)
        {
            return static_cast<float>(i) * frequencyResolution;
        }
    }
    
    // Si on n'a pas trouvé, retourner la fréquence maximale
    return nyquistFreq;
}

float StatsWindow::ContentComponent::calculateShannonEntropy() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // Créer un histogramme des amplitudes
    const int numBins = 256;
    std::vector<int> histogram(numBins, 0);
    int totalSamples = 0;
    
    // Trouver la plage d'amplitudes
    float minAmp = std::numeric_limits<float>::max();
    float maxAmp = std::numeric_limits<float>::lowest();
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
        for (float sample : channel.samples)
        {
            float amp = std::abs(sample);
            minAmp = std::min(minAmp, amp);
            maxAmp = std::max(maxAmp, amp);
        }
    }
    
    if (maxAmp <= minAmp)
        return 0.0f;
    
    // Remplir l'histogramme
    float binWidth = (maxAmp - minAmp) / numBins;
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
        for (float sample : channel.samples)
        {
            float amp = std::abs(sample);
            int bin = static_cast<int>((amp - minAmp) / binWidth);
            bin = juce::jlimit(0, numBins - 1, bin);
            histogram[bin]++;
            totalSamples++;
        }
    }
    
    if (totalSamples == 0)
        return 0.0f;
    
    // Calculer l'entropie de Shannon
    double entropy = 0.0;
    for (int count : histogram)
    {
        if (count > 0)
        {
            double probability = static_cast<double>(count) / totalSamples;
            entropy -= probability * std::log2(probability);
        }
    }
    
    return static_cast<float>(entropy);
}

float StatsWindow::ContentComponent::calculateSpectralEntropy() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    double sampleRate = currentRecording->sampleRate;
    if (sampleRate <= 0.0)
        return 0.0f;
    
    // Utiliser le cache FFT si disponible
    if (cachedPowerSpectrum.empty() || cachedSignalHash == 0)
    {
        calculateBandPower(0.5f, static_cast<float>(sampleRate) / 2.0f);
    }
    
    if (cachedPowerSpectrum.empty())
        return 0.0f;
    
    // Calculer la puissance totale
    float totalPower = 0.0f;
    for (float power : cachedPowerSpectrum)
    {
        totalPower += power;
    }
    
    if (totalPower == 0.0f)
        return 0.0f;
    
    // Normaliser le spectre de puissance pour obtenir des probabilités
    double entropy = 0.0;
    for (float power : cachedPowerSpectrum)
    {
        if (power > 0.0f)
        {
            double probability = static_cast<double>(power) / totalPower;
            entropy -= probability * std::log2(probability);
        }
    }
    
    return static_cast<float>(entropy);
}

float StatsWindow::ContentComponent::calculateSampleEntropy(int m, float r) const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // Limiter la taille des données pour éviter les calculs trop longs (max 1000 échantillons)
    const size_t maxSamples = 1000;
    
    // Collecter les échantillons (seulement les derniers si trop nombreux)
    std::vector<float> data;
    size_t totalSamples = 0;
    
    // Compter d'abord le total
    for (const auto& channel : currentRecording->channels)
    {
        if (!channel.samples.empty())
            totalSamples += channel.samples.size();
    }
    
    // Déterminer l'offset pour prendre seulement les derniers échantillons
    size_t offset = (totalSamples > maxSamples) ? (totalSamples - maxSamples) : 0;
    size_t currentOffset = 0;
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
        
        for (size_t i = 0; i < channel.samples.size(); ++i)
        {
            if (currentOffset >= offset)
            {
                data.push_back(channel.samples[i]);
                if (data.size() >= maxSamples)
                    break;
            }
            currentOffset++;
        }
        if (data.size() >= maxSamples)
            break;
    }
    
    if (data.size() < static_cast<size_t>(m + 1) * 10)
        return 0.0f;
    
    // Calculer l'écart-type pour normaliser r
    float mean = 0.0f;
    for (float val : data)
        mean += val;
    mean /= static_cast<float>(data.size());
    
    float stdDev = 0.0f;
    for (float val : data)
        stdDev += (val - mean) * (val - mean);
    stdDev = std::sqrt(stdDev / static_cast<float>(data.size()));
    
    if (stdDev == 0.0f)
        return 0.0f;
    
    float tolerance = r * stdDev;
    
    if (tolerance <= 0.0f || std::isnan(tolerance) || std::isinf(tolerance))
        return 0.0f;
    
    // Limiter le nombre de comparaisons pour éviter les calculs trop longs
    const size_t maxComparisons = 200; // Limiter à 200 comparaisons max
    size_t dataSize = data.size();
    size_t step = 1;
    
    // Si trop de données, prendre seulement un échantillon
    if (dataSize > maxComparisons)
    {
        step = dataSize / maxComparisons;
        dataSize = maxComparisons * step;
    }
    
    // Compter les matches de longueur m et m+1
    int matchesM = 0;
    int matchesM1 = 0;
    int comparisons = 0;
    
    for (size_t i = 0; i < dataSize - m && comparisons < static_cast<int>(maxComparisons); i += step)
    {
        for (size_t j = i + step; j < dataSize - m && comparisons < static_cast<int>(maxComparisons); j += step)
        {
            comparisons++;
            
            // Vérifier match de longueur m
            bool matchM = true;
            for (int k = 0; k < m; ++k)
            {
                if (i + k >= data.size() || j + k >= data.size())
                {
                    matchM = false;
                    break;
                }
                if (std::abs(data[i + k] - data[j + k]) > tolerance)
                {
                    matchM = false;
                    break;
                }
            }
            
            if (matchM)
            {
                matchesM++;
                // Vérifier match de longueur m+1
                if (i + m < data.size() && j + m < data.size() &&
                    std::abs(data[i + m] - data[j + m]) <= tolerance)
                {
                    matchesM1++;
                }
            }
        }
    }
    
    if (matchesM == 0 || comparisons == 0)
        return 0.0f;
    
    double ratio = static_cast<double>(matchesM1) / matchesM;
    if (ratio <= 0.0 || std::isnan(ratio) || std::isinf(ratio))
        return 0.0f;
    
    double result = -std::log(ratio);
    if (std::isnan(result) || std::isinf(result))
        return 0.0f;
    
    return static_cast<float>(result);
}

float StatsWindow::ContentComponent::calculateApproximateEntropy(int m, float r) const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // Limiter la taille des données pour éviter les calculs trop longs (max 500 échantillons)
    const size_t maxSamples = 500;
    
    // Collecter les échantillons (seulement les derniers si trop nombreux)
    std::vector<float> data;
    size_t totalSamples = 0;
    
    // Compter d'abord le total
    for (const auto& channel : currentRecording->channels)
    {
        if (!channel.samples.empty())
            totalSamples += channel.samples.size();
    }
    
    // Déterminer l'offset pour prendre seulement les derniers échantillons
    size_t offset = (totalSamples > maxSamples) ? (totalSamples - maxSamples) : 0;
    size_t currentOffset = 0;
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
        
        for (size_t i = 0; i < channel.samples.size(); ++i)
        {
            if (currentOffset >= offset)
            {
                data.push_back(channel.samples[i]);
                if (data.size() >= maxSamples)
                    break;
            }
            currentOffset++;
        }
        if (data.size() >= maxSamples)
            break;
    }
    
    if (data.size() < static_cast<size_t>(m + 1) * 10)
        return 0.0f;
    
    // Calculer l'écart-type pour normaliser r
    float mean = 0.0f;
    for (float val : data)
        mean += val;
    mean /= static_cast<float>(data.size());
    
    float stdDev = 0.0f;
    for (float val : data)
        stdDev += (val - mean) * (val - mean);
    stdDev = std::sqrt(stdDev / static_cast<float>(data.size()));
    
    if (stdDev == 0.0f)
        return 0.0f;
    
    float tolerance = r * stdDev;
    
    if (tolerance <= 0.0f || std::isnan(tolerance) || std::isinf(tolerance))
        return 0.0f;
    
    // Limiter le nombre de comparaisons pour éviter les calculs trop longs
    const size_t maxDataSize = 200; // Limiter à 200 échantillons pour ApEn
    size_t dataSize = data.size();
    if (dataSize > maxDataSize)
        dataSize = maxDataSize;
    
    // Fonction pour calculer phi^m(r)
    auto calculatePhi = [&](int dim) -> double
    {
        if (dataSize < static_cast<size_t>(dim))
            return 0.0;
        
        std::vector<double> C(dataSize - dim + 1, 0.0);
        
        for (size_t i = 0; i < dataSize - dim + 1; ++i)
        {
            int matches = 0;
            for (size_t j = 0; j < dataSize - dim + 1; ++j)
            {
                bool match = true;
                for (int k = 0; k < dim; ++k)
                {
                    if (i + k >= data.size() || j + k >= data.size())
                    {
                        match = false;
                        break;
                    }
                    if (std::abs(data[i + k] - data[j + k]) > tolerance)
                    {
                        match = false;
                        break;
                    }
                }
                if (match)
                    matches++;
            }
            if (matches > 0 && (dataSize - dim + 1) > 0)
                C[i] = static_cast<double>(matches) / (dataSize - dim + 1);
        }
        
        double phi = 0.0;
        int validCount = 0;
        for (double c : C)
        {
            if (c > 0.0)
            {
                phi += std::log(c);
                validCount++;
            }
        }
        
        if (validCount == 0 || (dataSize - dim + 1) == 0)
            return 0.0;
        
        return phi / (dataSize - dim + 1);
    };
    
    double phiM = calculatePhi(m);
    double phiM1 = calculatePhi(m + 1);
    
    if (std::isnan(phiM) || std::isinf(phiM) || std::isnan(phiM1) || std::isinf(phiM1))
        return 0.0f;
    
    double result = phiM - phiM1;
    if (std::isnan(result) || std::isinf(result))
        return 0.0f;
    
    return static_cast<float>(result);
}

float StatsWindow::ContentComponent::calculateKatzFractalDimension() const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // Limiter la taille des données (max 2000 échantillons)
    const size_t maxSamples = 2000;
    
    // Collecter les échantillons (seulement les derniers si trop nombreux)
    std::vector<float> data;
    size_t totalSamples = 0;
    
    // Compter d'abord le total
    for (const auto& channel : currentRecording->channels)
    {
        if (!channel.samples.empty())
            totalSamples += channel.samples.size();
    }
    
    // Déterminer l'offset pour prendre seulement les derniers échantillons
    size_t offset = (totalSamples > maxSamples) ? (totalSamples - maxSamples) : 0;
    size_t currentOffset = 0;
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
        
        for (size_t i = 0; i < channel.samples.size(); ++i)
        {
            if (currentOffset >= offset)
            {
                data.push_back(channel.samples[i]);
                if (data.size() >= maxSamples)
                    break;
            }
            currentOffset++;
        }
        if (data.size() >= maxSamples)
            break;
    }
    
    if (data.size() < 2)
        return 0.0f;
    
    // Calculer la distance maximale et la longueur totale
    float maxDist = 0.0f;
    float totalLength = 0.0f;
    
    for (size_t i = 1; i < data.size(); ++i)
    {
        float dist = std::abs(data[i] - data[i - 1]);
        totalLength += dist;
        maxDist = std::max(maxDist, std::abs(data[i] - data[0]));
    }
    
    if (totalLength == 0.0f || maxDist == 0.0f)
        return 0.0f;
    
    int n = static_cast<int>(data.size());
    double ratio = static_cast<double>(totalLength) / maxDist;
    
    if (ratio <= 0.0)
        return 0.0f;
    
    double dimension = std::log10(static_cast<double>(n)) / (std::log10(static_cast<double>(n)) + std::log10(ratio));
    
    return static_cast<float>(dimension);
}

float StatsWindow::ContentComponent::calculateHiguchiFractalDimension(int kMax) const
{
    if (!currentRecording || currentRecording->channels.empty())
        return 0.0f;
    
    // Limiter la taille des données (max 1000 échantillons)
    const size_t maxSamples = 1000;
    
    // Collecter les échantillons (seulement les derniers si trop nombreux)
    std::vector<float> data;
    size_t totalSamples = 0;
    
    // Compter d'abord le total
    for (const auto& channel : currentRecording->channels)
    {
        if (!channel.samples.empty())
            totalSamples += channel.samples.size();
    }
    
    // Déterminer l'offset pour prendre seulement les derniers échantillons
    size_t offset = (totalSamples > maxSamples) ? (totalSamples - maxSamples) : 0;
    size_t currentOffset = 0;
    
    for (const auto& channel : currentRecording->channels)
    {
        if (channel.samples.empty())
            continue;
        
        for (size_t i = 0; i < channel.samples.size(); ++i)
        {
            if (currentOffset >= offset)
            {
                data.push_back(channel.samples[i]);
                if (data.size() >= maxSamples)
                    break;
            }
            currentOffset++;
        }
        if (data.size() >= maxSamples)
            break;
    }
    
    if (data.size() < static_cast<size_t>(kMax) * 2)
        return 0.0f;
    
    int N = static_cast<int>(data.size());
    kMax = juce::jmin(kMax, N / 4); // Limiter kMax
    
    std::vector<double> Lk(kMax, 0.0);
    
    for (int k = 1; k <= kMax; ++k)
    {
        double sumL = 0.0;
        
        for (int m = 1; m <= k; ++m)
        {
            double Lmk = 0.0;
            int maxI = (N - m) / k;
            
            for (int i = 1; i <= maxI; ++i)
            {
                int idx1 = m + (i - 1) * k;
                int idx2 = m + i * k;
                if (idx1 < N && idx2 < N)
                {
                    Lmk += std::abs(data[idx2] - data[idx1]);
                }
            }
            
            if (maxI > 0)
            {
                Lmk = Lmk * (static_cast<double>(N - 1) / (maxI * k)) / k;
                sumL += Lmk;
            }
        }
        
        if (k > 0)
            Lk[k - 1] = sumL / k;
    }
    
    // Calculer la pente de log(L(k)) vs log(1/k) en utilisant une régression linéaire
    double sumX = 0.0, sumY = 0.0, sumXY = 0.0, sumX2 = 0.0;
    int count = 0;
    
    for (int k = 1; k <= kMax; ++k)
    {
        if (Lk[k - 1] > 0.0)
        {
            double x = std::log(1.0 / k);
            double y = std::log(Lk[k - 1]);
            sumX += x;
            sumY += y;
            sumXY += x * y;
            sumX2 += x * x;
            count++;
        }
    }
    
    if (count < 2)
        return 0.0f;
    
    double slope = (count * sumXY - sumX * sumY) / (count * sumX2 - sumX * sumX);
    double dimension = 2.0 - slope;
    
    return static_cast<float>(dimension);
}

//==============================================================================
// StatisticsTab Implementation
//==============================================================================

StatsWindow::ContentComponent::StatisticsTab::StatisticsTab(ContentComponent* parent)
    : parentComponent(parent)
{
}

void StatsWindow::ContentComponent::StatisticsTab::paint(juce::Graphics& g)
{
    // Fond simple
    g.setColour(SignalProcessorColours::background());
    g.fillAll();
}

void StatsWindow::ContentComponent::StatisticsTab::resized()
{
    if (parentComponent == nullptr)
        return;
        
    // Positionner les boxes de statistiques en 2 colonnes
    auto area = getLocalBounds().reduced(15);
    const int boxHeight = 85;
    const int spacing = 8;
    const int columnSpacing = 10;
    
    // Calculer la largeur de chaque colonne (moitié moins l'espace entre colonnes)
    int columnWidth = (area.getWidth() - columnSpacing) / 2;
    
    // Colonne gauche (5 statistiques)
    auto leftColumn = area.removeFromLeft(columnWidth);
    parentComponent->meanBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->stdDevBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->varianceBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->skewnessBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->kurtosisBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    
    // Espace entre colonnes
    area.removeFromLeft(columnSpacing);
    
    // Colonne droite (5 statistiques)
    auto rightColumn = area;
    parentComponent->peakToPeakBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->rmsBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->zeroCrossingRateBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->hjorthActivityBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->hjorthMobilityBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->hjorthComplexityBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
}

//==============================================================================
// ComplexityTab Implementation
//==============================================================================

StatsWindow::ContentComponent::ComplexityTab::ComplexityTab(ContentComponent* parent)
    : parentComponent(parent)
{
}

void StatsWindow::ContentComponent::ComplexityTab::paint(juce::Graphics& g)
{
    // Fond simple
    g.setColour(SignalProcessorColours::background());
    g.fillAll();
}

void StatsWindow::ContentComponent::ComplexityTab::resized()
{
    if (parentComponent == nullptr)
        return;
        
    // Positionner les boxes de complexité et d'entropie en 2 colonnes
    auto area = getLocalBounds().reduced(15);
    const int boxHeight = 100;
    const int spacing = 10;
    const int columnSpacing = 10;
    
    // Calculer la largeur de chaque colonne
    int columnWidth = (area.getWidth() - columnSpacing) / 2;
    
    // Colonne gauche (3 mesures)
    auto leftColumn = area.removeFromLeft(columnWidth);
    if (parentComponent)
    {
        parentComponent->shannonEntropyBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
        leftColumn.removeFromTop(spacing);
        parentComponent->spectralEntropyBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
        leftColumn.removeFromTop(spacing);
        parentComponent->sampleEntropyBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
        
        // Espace entre colonnes
        area.removeFromLeft(columnSpacing);
        
        // Colonne droite (3 mesures)
        auto rightColumn = area;
        parentComponent->approximateEntropyBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
        rightColumn.removeFromTop(spacing);
        parentComponent->katzFractalDimensionBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
        rightColumn.removeFromTop(spacing);
        parentComponent->higuchiFractalDimensionBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    }
}

//==============================================================================
// AnalysisTab Implementation
//==============================================================================

//==============================================================================
// PowerTab Implementation
//==============================================================================

StatsWindow::ContentComponent::PowerTab::PowerTab(ContentComponent* parent)
    : parentComponent(parent),
      subTabs(juce::TabbedButtonBar::TabsAtTop),
      powerSubTab(parent),
      ratioSubTab(),
      frequenciesSubTab()
{
}

void StatsWindow::ContentComponent::PowerTab::paint(juce::Graphics& g)
{
    // Fond simple
    g.setColour(SignalProcessorColours::background());
    g.fillAll();
}

void StatsWindow::ContentComponent::PowerTab::resized()
{
    // Positionner les sous-onglets
    subTabs.setBounds(getLocalBounds());
}

//==============================================================================
// PowerSubTab Implementation
//==============================================================================

StatsWindow::ContentComponent::PowerTab::PowerSubTab::PowerSubTab(ContentComponent* parent)
    : parentComponent(parent)
{
}

void StatsWindow::ContentComponent::PowerTab::PowerSubTab::paint(juce::Graphics& g)
{
    // Fond simple
    g.setColour(SignalProcessorColours::background());
    g.fillAll();
}

void StatsWindow::ContentComponent::PowerTab::PowerSubTab::resized()
{
    if (parentComponent == nullptr)
        return;
        
    // Positionner les boxes de puissance spectrale en 2 colonnes
    auto area = getLocalBounds().reduced(15);
    const int boxHeight = 100;
    const int spacing = 10;
    const int columnSpacing = 10;
    
    // Calculer la largeur de chaque colonne
    int columnWidth = (area.getWidth() - columnSpacing) / 2;
    
    // Colonne gauche (3 bandes)
    auto leftColumn = area.removeFromLeft(columnWidth);
    parentComponent->deltaPowerBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->thetaPowerBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->alphaPowerBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    
    // Espace entre colonnes
    area.removeFromLeft(columnSpacing);
    
    // Colonne droite (2 bandes)
    auto rightColumn = area;
    parentComponent->betaPowerBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->gammaPowerBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
}

//==============================================================================
// RatioSubTab Implementation
//==============================================================================

StatsWindow::ContentComponent::PowerTab::RatioSubTab::RatioSubTab()
{
}

void StatsWindow::ContentComponent::PowerTab::RatioSubTab::paint(juce::Graphics& g)
{
    // Fond simple
    g.setColour(SignalProcessorColours::background());
    g.fillAll();
}

void StatsWindow::ContentComponent::PowerTab::RatioSubTab::resized()
{
    if (parentComponent == nullptr)
        return;
        
    // Positionner les boxes de ratios en 2 colonnes
    auto area = getLocalBounds().reduced(15);
    const int boxHeight = 100;
    const int spacing = 10;
    const int columnSpacing = 10;
    
    // Calculer la largeur de chaque colonne
    int columnWidth = (area.getWidth() - columnSpacing) / 2;
    
    // Colonne gauche (3 ratios)
    auto leftColumn = area.removeFromLeft(columnWidth);
    parentComponent->thetaBetaRatioBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->alphaThetaRatioBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->betaAlphaRatioBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    
    // Espace entre colonnes
    area.removeFromLeft(columnSpacing);
    
    // Colonne droite (2 ratios)
    auto rightColumn = area;
    parentComponent->alphaBetaRatioBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->deltaThetaRatioBox.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
}

//==============================================================================
// FrequenciesSubTab Implementation
//==============================================================================

StatsWindow::ContentComponent::PowerTab::FrequenciesSubTab::FrequenciesSubTab()
{
}

void StatsWindow::ContentComponent::PowerTab::FrequenciesSubTab::paint(juce::Graphics& g)
{
    // Fond simple
    g.setColour(SignalProcessorColours::background());
    g.fillAll();
}

void StatsWindow::ContentComponent::PowerTab::FrequenciesSubTab::resized()
{
    if (parentComponent == nullptr)
        return;
        
    // Positionner les boxes de fréquences spectrales en 2 colonnes
    auto area = getLocalBounds().reduced(15);
    const int boxHeight = 100;
    const int spacing = 10;
    const int columnSpacing = 10;
    
    // Calculer la largeur de chaque colonne
    int columnWidth = (area.getWidth() - columnSpacing) / 2;
    
    // Colonne gauche (2 fréquences)
    auto leftColumn = area.removeFromLeft(columnWidth);
    parentComponent->peakFrequencyBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    leftColumn.removeFromTop(spacing);
    parentComponent->medianFrequencyBox.setBounds(leftColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    
    // Espace entre colonnes
    area.removeFromLeft(columnSpacing);
    
    // Colonne droite (2 fréquences)
    auto rightColumn = area;
    parentComponent->sef90Box.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
    rightColumn.removeFromTop(spacing);
    parentComponent->sef95Box.setBounds(rightColumn.removeFromTop(boxHeight).reduced(0, spacing / 2));
}

//==============================================================================
// FormulaTooltipComponent Implementation
//==============================================================================

StatsWindow::ContentComponent::StatBox::FormulaTooltipComponent::FormulaTooltipComponent(const juce::String& text)
    : tooltipText(text)
{
    setOpaque(true);
}

void StatsWindow::ContentComponent::StatBox::FormulaTooltipComponent::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(1.0f);
    
    // Background with gradient
    juce::ColourGradient gradient(SignalProcessorColours::panels().darker(0.4f), 0, 0,
                                   SignalProcessorColours::panels().darker(0.2f), 0, (float)getHeight(), false);
    g.setGradientFill(gradient);
    g.fillRoundedRectangle(bounds, 6.0f);
    
    // Border with cyan accent
    g.setColour(SignalProcessorColours::cyan().withAlpha(0.6f));
    g.drawRoundedRectangle(bounds, 6.0f, 2.0f);
    
    // Inner glow effect
    g.setColour(SignalProcessorColours::cyan().withAlpha(0.1f));
    g.drawRoundedRectangle(bounds.reduced(1.0f), 5.0f, 1.0f);
    
    // Draw text with beautiful formatting
    juce::StringArray lines;
    lines.addTokens(tooltipText, "\n", "");
    
    float y = 16.0f;
    float x = 16.0f;
    float width = getWidth() - 32.0f;
    
    juce::Font normalFont(11.5f);
    juce::Font formulaFont(12.5f); // Larger for formulas
    formulaFont.setExtraKerningFactor(0.1f); // Better spacing for math symbols
    
    for (const auto& line : lines)
    {
        if (line.trim().isNotEmpty())
        {
            bool isFormula = line.contains("=") || line.contains("sqrt") || line.contains("sum") || 
                            line.contains("Calculation:") || line.contains("max") || line.contains("min") ||
                            line.contains("^") || line.contains("sigma");
            
            if (isFormula)
            {
                // Draw formula with special formatting - allow word wrapping
                drawFormula(g, line, x, y, width);
                // Calculate actual height needed for wrapped text
                int lineHeight = formulaFont.getHeight();
                int wrappedLines = 1;
                float lineWidth = formulaFont.getStringWidth(line);
                if (lineWidth > width)
                {
                    wrappedLines = (int)std::ceil(lineWidth / width) + 1;
                }
                y += lineHeight * wrappedLines + 4.0f;
            }
            else
            {
                // Regular text with word wrapping - use AttributedString for proper wrapping
                juce::AttributedString attrString;
                attrString.append(line, normalFont, juce::Colours::white.withAlpha(0.85f));
                attrString.setJustification(juce::Justification::topLeft);
                attrString.setWordWrap(juce::AttributedString::WordWrap::byWord);
                
                // Draw with proper word wrapping
                attrString.draw(g, juce::Rectangle<float>(x, y, width, 200.0f));
                
                // Calculate actual height needed
                int lineHeight = normalFont.getHeight();
                float lineWidth = normalFont.getStringWidth(line);
                int wrappedLines = 1;
                if (lineWidth > width)
                {
                    wrappedLines = (int)std::ceil(lineWidth / width) + 1;
                }
                y += lineHeight * wrappedLines + 4.0f;
            }
        }
        else
        {
            y += 8.0f; // Empty line spacing
        }
    }
}

void StatsWindow::ContentComponent::StatBox::FormulaTooltipComponent::drawFormula(juce::Graphics& g, const juce::String& formula, float x, float y, float width)
{
    juce::Font formulaFont(12.5f);
    formulaFont.setExtraKerningFactor(0.1f);
    
    // Check if it's a "Calculation:" label
    if (formula.contains("Calculation:"))
    {
        // Use AttributedString to prevent truncation
        juce::AttributedString attrString;
        attrString.append(formula, formulaFont.boldened(), SignalProcessorColours::cyan().withAlpha(0.9f));
        attrString.setJustification(juce::Justification::topLeft);
        attrString.setWordWrap(juce::AttributedString::WordWrap::byWord);
        attrString.draw(g, juce::Rectangle<float>(x, y, width, 100.0f));
        return;
    }
    
    // Parse and draw formula with highlighted parts
    juce::String remaining = formula;
    float currentX = x;
    
    // Draw "=" in cyan
    int equalsPos = remaining.indexOf("=");
    if (equalsPos > 0)
    {
        // Text before "="
        juce::String beforeEquals = remaining.substring(0, equalsPos).trim();
        g.setColour(juce::Colours::white.withAlpha(0.9f));
        g.setFont(formulaFont);
        g.drawText(beforeEquals, currentX, y, width, 20.0f, juce::Justification::topLeft, true);
        currentX += formulaFont.getStringWidth(beforeEquals);
        
        // "=" symbol in cyan and bold
        g.setColour(SignalProcessorColours::cyan().withAlpha(1.0f));
        g.setFont(formulaFont.boldened());
        g.drawText(" = ", currentX, y, width, 20.0f, juce::Justification::topLeft, true);
        currentX += formulaFont.getStringWidth(" = ");
        
        // Formula after "="
        juce::String afterEquals = remaining.substring(equalsPos + 1).trim();
        
        // Use AttributedString for better control over formatting
        juce::AttributedString attrString;
        attrString.setJustification(juce::Justification::topLeft);
        attrString.setWordWrap(juce::AttributedString::WordWrap::byWord);
        
        // Parse the formula and highlight math functions
        juce::String formulaText = afterEquals;
        while (formulaText.isNotEmpty())
        {
            // Check for math functions
            if (formulaText.startsWith("sqrt"))
            {
                attrString.append("sqrt", formulaFont.boldened(), SignalProcessorColours::cyan().withAlpha(0.95f));
                formulaText = formulaText.substring(4);
            }
            else if (formulaText.startsWith("sum"))
            {
                attrString.append("sum", formulaFont.boldened(), SignalProcessorColours::cyan().withAlpha(0.95f));
                formulaText = formulaText.substring(3);
            }
            else if (formulaText.startsWith("sigma"))
            {
                attrString.append("sigma", formulaFont.boldened(), SignalProcessorColours::cyan().withAlpha(0.95f));
                formulaText = formulaText.substring(5);
            }
            else if (formulaText.startsWith("^"))
            {
                attrString.append("^", formulaFont.boldened(), SignalProcessorColours::cyan().withAlpha(0.95f));
                formulaText = formulaText.substring(1);
            }
            else if (formulaText.startsWith("(") || formulaText.startsWith(")"))
            {
                attrString.append(formulaText.substring(0, 1), formulaFont.boldened(), SignalProcessorColours::cyan().withAlpha(0.95f));
                formulaText = formulaText.substring(1);
            }
            else
            {
                // Find next special character or end
                int nextSpecial = formulaText.length();
                for (int i = 0; i < formulaText.length(); ++i)
                {
                    juce::juce_wchar c = formulaText[i];
                    if (c == '^' || c == '(' || c == ')' || 
                        formulaText.substring(i).startsWith("sqrt") ||
                        formulaText.substring(i).startsWith("sum") ||
                        formulaText.substring(i).startsWith("sigma"))
                    {
                        nextSpecial = i;
                        break;
                    }
                }
                
                juce::String textPart = formulaText.substring(0, nextSpecial);
                attrString.append(textPart, formulaFont, juce::Colours::white.withAlpha(0.9f));
                formulaText = formulaText.substring(nextSpecial);
            }
        }
        
        // Draw with word wrapping enabled and sufficient height
        attrString.setWordWrap(juce::AttributedString::WordWrap::byWord);
        attrString.draw(g, juce::Rectangle<float>(currentX, y, width - (currentX - x), 200.0f));
    }
    else
    {
        // No "=", draw entire formula with AttributedString to prevent truncation
        juce::AttributedString attrString;
        attrString.append(formula, formulaFont.boldened(), SignalProcessorColours::cyan().withAlpha(0.95f));
        attrString.setJustification(juce::Justification::topLeft);
        attrString.setWordWrap(juce::AttributedString::WordWrap::byWord);
        attrString.draw(g, juce::Rectangle<float>(x, y, width, 100.0f));
    }
}

