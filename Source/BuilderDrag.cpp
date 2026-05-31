#include "BuilderDrag.h"

namespace
{
juce::String encodeField (juce::String s)
{
    return s.replaceCharacter ('|', '/');
}

juce::String decodeField (juce::String s)
{
    return s.replaceCharacter ('/', '|');
}
} // namespace

juce::String BuilderDrag::makeEegPayload (int recordingIndex, const juce::String& title)
{
    return kEegPrefix + juce::String (recordingIndex) + "|" + encodeField (title);
}

juce::String BuilderDrag::makeDatasetPayload (int folderId, const juce::String& title)
{
    return kDatasetPrefix + juce::String (folderId) + "|" + encodeField (title);
}

juce::String BuilderDrag::makeToolPayload (const juce::String& builtinId,
                                           const juce::String& title,
                                           const juce::String& sbuilderPath)
{
    return juce::String (kToolPrefix) + encodeField (builtinId) + "|" + encodeField (title) + "|"
         + encodeField (sbuilderPath);
}

juce::String BuilderDrag::makeCardPayload (const juce::String& cardId, const juce::String& title)
{
    return juce::String (kCardPrefix) + encodeField (cardId) + "|" + encodeField (title);
}

juce::String BuilderDrag::makeLibraryFolderPayload (const juce::String& categoryPath, const juce::String& title)
{
    return juce::String (kLibraryFolderPrefix) + encodeField (categoryPath) + "|" + encodeField (title);
}

juce::String BuilderDrag::makeLibraryToolPayload (const juce::String& filePath, const juce::String& title)
{
    return juce::String (kLibraryToolPrefix) + encodeField (filePath) + "|" + encodeField (title);
}

bool BuilderDrag::parseEegPayload (const juce::String& text, int& recordingIndex, juce::String& title)
{
    if (! text.startsWith (kEegPrefix))
        return false;
    auto rest = text.fromFirstOccurrenceOf ("|", false, false);
    recordingIndex = rest.upToFirstOccurrenceOf ("|", false, false).getIntValue();
    title = decodeField (rest.fromFirstOccurrenceOf ("|", false, false));
    return recordingIndex >= 0;
}

bool BuilderDrag::parseDatasetPayload (const juce::String& text, int& folderId, juce::String& title)
{
    if (! text.startsWith (kDatasetPrefix))
        return false;
    auto rest = text.fromFirstOccurrenceOf ("|", false, false);
    folderId = rest.upToFirstOccurrenceOf ("|", false, false).getIntValue();
    title = decodeField (rest.fromFirstOccurrenceOf ("|", false, false));
    return folderId >= 0;
}

bool BuilderDrag::parseToolPayload (const juce::String& text,
                                    juce::String& builtinId,
                                    juce::String& title,
                                    juce::String& sbuilderPath)
{
    if (! text.startsWith (kToolPrefix))
        return false;
    auto rest = text.fromFirstOccurrenceOf ("|", false, false);
    builtinId = decodeField (rest.upToFirstOccurrenceOf ("|", false, false));
    rest = rest.fromFirstOccurrenceOf ("|", false, false);
    title = decodeField (rest.upToFirstOccurrenceOf ("|", false, false));
    sbuilderPath = decodeField (rest.fromFirstOccurrenceOf ("|", false, false));
    return builtinId.isNotEmpty();
}

bool BuilderDrag::parseCardPayload (const juce::String& text, juce::String& cardId, juce::String& title)
{
    if (! text.startsWith (kCardPrefix))
        return false;
    auto rest = text.fromFirstOccurrenceOf ("|", false, false);
    cardId = decodeField (rest.upToFirstOccurrenceOf ("|", false, false));
    title = decodeField (rest.fromFirstOccurrenceOf ("|", false, false));
    return cardId.isNotEmpty();
}

bool BuilderDrag::parseLibraryFolderPayload (const juce::String& text,
                                             juce::String& categoryPath,
                                             juce::String& title)
{
    if (! text.startsWith (kLibraryFolderPrefix))
        return false;
    auto rest = text.fromFirstOccurrenceOf ("|", false, false);
    categoryPath = decodeField (rest.upToFirstOccurrenceOf ("|", false, false));
    title = decodeField (rest.fromFirstOccurrenceOf ("|", false, false));
    return true;
}

bool BuilderDrag::parseLibraryToolPayload (const juce::String& text,
                                           juce::String& filePath,
                                           juce::String& title)
{
    if (! text.startsWith (kLibraryToolPrefix))
        return false;
    auto rest = text.fromFirstOccurrenceOf ("|", false, false);
    filePath = decodeField (rest.upToFirstOccurrenceOf ("|", false, false));
    title = decodeField (rest.fromFirstOccurrenceOf ("|", false, false));
    return filePath.isNotEmpty();
}

bool BuilderDrag::loadToolDefaultsFromSbuilder (const juce::File& file,
                                                juce::String& builtinId,
                                                juce::String& displayName,
                                                Recording::ToolInstance& defaults)
{
    if (! file.existsAsFile())
        return false;
    juce::var parsed;
    if (! juce::JSON::parse (file.loadFileAsString(), parsed).wasOk())
        return false;
    builtinId = parsed.getProperty ("builtinId", juce::String()).toString();
    displayName = parsed.getProperty ("displayName", file.getFileNameWithoutExtension()).toString();
    if (auto* def = parsed.getProperty ("defaults", juce::var()).getDynamicObject())
    {
        defaults.name = builtinId;
        defaults.value = (double) def->getProperty ("value");
        defaults.filterType = def->getProperty ("filterType").toString();
        if (defaults.filterType.isEmpty())
            defaults.filterType = "Low-Pass";
        defaults.order = (int) def->getProperty ("order");
        if (defaults.order <= 0)
            defaults.order = 2;
        if (def->hasProperty ("orderLow"))
            defaults.orderLow = (int) def->getProperty ("orderLow");
        else if (defaults.filterType.equalsIgnoreCase ("MlLabelExtractor")
                 || builtinId.equalsIgnoreCase ("LABEL EXTRACTOR"))
            defaults.orderLow = 0;
        if (def->hasProperty ("gain"))
            defaults.gain = (float) (double) def->getProperty ("gain");
        defaults.q = (float) def->getProperty ("q");
        if (defaults.q <= 0.0f)
            defaults.q = 0.707f;
        const bool isCar = builtinId.equalsIgnoreCase ("CAR")
                           || builtinId.equalsIgnoreCase ("COMMON AVERAGE REFERENCE");
        const bool isCsd = builtinId.equalsIgnoreCase ("CSD")
                           || builtinId.equalsIgnoreCase ("SPLINE LAPLACIAN")
                           || builtinId.equalsIgnoreCase ("SURFACE LAPLACIAN");
        const bool isCsp = builtinId.equalsIgnoreCase ("CSP")
                           || builtinId.equalsIgnoreCase ("COMMON SPATIAL PATTERN");
        const bool isTopoMonitor = builtinId.equalsIgnoreCase ("TOPO MONITOR")
                                   || builtinId.equalsIgnoreCase ("TOPO_MONITOR");
        const bool isSpectrogramMonitor = builtinId.equalsIgnoreCase ("SPECTROGRAM MONITOR")
                                          || builtinId.equalsIgnoreCase ("SPECTROGRAM_MONITOR")
                                          || builtinId.equalsIgnoreCase ("ERSP MONITOR");
        const bool isScatterMonitor = builtinId.equalsIgnoreCase ("SCATTER MONITOR")
                                      || builtinId.equalsIgnoreCase ("SCATTER_MONITOR")
                                      || builtinId.equalsIgnoreCase ("POINT CLOUD MONITOR");
        const bool isPsdMonitor = builtinId.equalsIgnoreCase ("PSD MONITOR")
                                  || builtinId.equalsIgnoreCase ("PSD_MONITOR")
                                  || builtinId.containsIgnoreCase ("POWER SPECTRAL");
        const bool isErpMonitor = builtinId.equalsIgnoreCase ("ERP MONITOR")
                                  || builtinId.equalsIgnoreCase ("ERP_MONITOR")
                                  || builtinId.containsIgnoreCase ("EVOKED")
                                  || builtinId.containsIgnoreCase ("POTENTIEL");
        const bool isTrialMapMonitor = builtinId.equalsIgnoreCase ("TRIAL MAP")
                                       || builtinId.equalsIgnoreCase ("TRIAL_MAP")
                                       || builtinId.equalsIgnoreCase ("ERP IMAGE")
                                       || builtinId.containsIgnoreCase ("CARTE DES ESSAIS");
        const bool isEpochsImageMonitor = builtinId.equalsIgnoreCase ("EPOCHS IMAGE")
                                          || builtinId.equalsIgnoreCase ("EPOCHS IMAGE MONITOR")
                                          || builtinId.equalsIgnoreCase ("EPOCHING MONITOR");
        const bool isRejectLogMonitor = builtinId.equalsIgnoreCase ("REJECT LOG")
                                        || builtinId.equalsIgnoreCase ("REJECT LOG MATRIX")
                                        || builtinId.equalsIgnoreCase ("AUTOREJECT LOG");
        const bool isMneThresholdViewMonitor = builtinId.equalsIgnoreCase ("MNE THRESHOLD VIEW")
                                               || builtinId.equalsIgnoreCase ("THRESHOLD RAW VIEW")
                                               || builtinId.equalsIgnoreCase ("BAD RAW MONITOR");
        const bool isMonitor = builtinId.equalsIgnoreCase ("MONITOR")
                               || builtinId.equalsIgnoreCase ("VIEWER");
        if (def->hasProperty ("includeExcludedInMean"))
            defaults.harmonics = (int) def->getProperty ("includeExcludedInMean");
        else if (def->hasProperty ("bandMask"))
            defaults.harmonics = (int) def->getProperty ("bandMask");
        else if (def->hasProperty ("bandPreset"))
            defaults.harmonics = (int) def->getProperty ("bandPreset");
        else
            defaults.harmonics = (int) def->getProperty ("harmonics");

        if (def->hasProperty ("freqLow"))
            defaults.freqLow = (float) def->getProperty ("freqLow");

        const bool isBandPass = builtinId.equalsIgnoreCase ("BAND PASS");
        const bool isPolyBandPass = builtinId.equalsIgnoreCase ("POLY BAND PASS");
        if (! isBandPass && ! isPolyBandPass && ! isCar && ! isCsd && ! isCsp && ! isTopoMonitor
            && ! isSpectrogramMonitor && ! isScatterMonitor && ! isPsdMonitor && ! isErpMonitor
            && ! isTrialMapMonitor && ! isEpochsImageMonitor && ! isRejectLogMonitor
            && ! isMneThresholdViewMonitor && ! isMonitor
            && defaults.harmonics <= 0)
            defaults.harmonics = 1;
        if (isBandPass && defaults.harmonics < 0)
            defaults.harmonics = 0;

        if (def->hasProperty ("combineMode"))
            defaults.value = (double) def->getProperty ("combineMode");
        else if (def->hasProperty ("bandwidth"))
            defaults.value = 0.0;
        if (def->hasProperty ("polyBandFreqCsv"))
            defaults.polyBandFreqCsv = def->getProperty ("polyBandFreqCsv").toString();
        if (def->hasProperty ("filterArchitecture"))
            defaults.filterDesign = def->getProperty ("filterArchitecture").toString();
        else
            defaults.filterDesign = def->getProperty ("filterDesign").toString();
        if (defaults.filterDesign.isEmpty())
            defaults.filterDesign = "BUT";
        if (def->hasProperty ("zeroPhase"))
            defaults.zeroPhase = (bool) def->getProperty ("zeroPhase");
        else if (builtinId.equalsIgnoreCase ("HIGH PASS") || builtinId.equalsIgnoreCase ("LOW PASS")
                 || builtinId.equalsIgnoreCase ("BAND PASS")
                 || builtinId.equalsIgnoreCase ("POLY BAND PASS"))
            defaults.zeroPhase = true;
        if (isBandPass && def->hasProperty ("freqHigh"))
            defaults.freqHigh = (float) def->getProperty ("freqHigh");
        else if (def->hasProperty ("transitionBandwidth"))
            defaults.freqHigh = (float) def->getProperty ("transitionBandwidth");
        else if (def->hasProperty ("freqHigh"))
            defaults.freqHigh = (float) def->getProperty ("freqHigh");
    }
    else
    {
        defaults.name = builtinId;
    }
    return builtinId.isNotEmpty();
}
