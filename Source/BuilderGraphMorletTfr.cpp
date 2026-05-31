#include "BuilderGraphMorletTfr.h"
#include "BuilderParamUi.h"
#include "BuilderGraphReject.h"

namespace BuilderGraphMorletTfr
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const juce::StringArray& eventTagPresets()
{
    static const juce::StringArray presets {
        "", "all", "target", "standard", "1", "2", "stimulus", "cue"
    };
    return presets;
}

juce::String stepTagInList (const juce::String& tag, const bool next)
{
    const auto& presets = eventTagPresets();
    int idx = presets.indexOf (tag, true);
    if (idx < 0)
        idx = 0;
    idx = next ? (idx + 1) % presets.size() : (idx + presets.size() - 1) % presets.size();
    return presets[idx];
}
} // namespace

bool isMorletTfrToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("MORLET TFR")
        || node.builtinId.equalsIgnoreCase ("MORLET_TFR")
        || node.builtinId.equalsIgnoreCase ("TFR MORLET"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Morlet")
        && (node.toolInstance.name.containsIgnoreCase ("TFR")
            || node.toolInstance.name.containsIgnoreCase ("Spectrogram")))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MorletTfr"))
        return true;
    return pathMatches (node, "reject/morlet-tfr");
}

bool isMorletTfrHeatmapMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("MORLET TFR MONITOR")
        || node.builtinId.equalsIgnoreCase ("MORLET HEATMAP")
        || node.builtinId.equalsIgnoreCase ("TFR HEATMAP"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Morlet")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MorletTfrMonitor"))
        return true;
    return pathMatches (node, "morlet-tfr-monitor");
}

void syncMorletTfrNodeState (BuilderGraph::Node& node)
{
    if (! isMorletTfrToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "MORLET TFR";
    node.toolInstance.name = "Morlet TFR";
    node.toolInstance.filterType = "MorletTfr";
    node.toolInstance.order = 16;
    if (node.toolInstance.freqLow < 0.5f)
        node.toolInstance.freqLow = 4.0f;
    if (node.toolInstance.value <= 0.0f)
        node.toolInstance.value = 40.0f;
    if (node.toolInstance.harmonics < 4)
        node.toolInstance.harmonics = 20;
    if (node.toolInstance.freqHigh < 1.0f)
        node.toolInstance.freqHigh = 7.0f;
    if (node.rejectAutoRejectCv < 1)
        node.rejectAutoRejectCv = 1;
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 1.0f;
    node.toolInstance.linked = true;
    node.toolInstance.zeroPhase = true;
    node.rejectModeIndex = 1;
    node.rejectInterpolate = false;
}

void syncMorletTfrHeatmapMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isMorletTfrHeatmapMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "MORLET TFR MONITOR";
    node.toolInstance.name = "MORLET TFR MONITOR";
    node.toolInstance.filterType = "MorletTfrMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.zeroPhase = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isMorletTfrToolNode (node))
        return juce::var (o.get());

    o->setProperty ("eventId", eventTag (node));
    o->setProperty ("minEpochs", minEpochs (node));
    o->setProperty ("useCleanedEpochs", useCleanedEpochs (node));
    o->setProperty ("fmin", (double) fminHz (node));
    o->setProperty ("fmax", (double) fmaxHz (node));
    o->setProperty ("nFreqs", nFreqs (node));
    o->setProperty ("nCycles", (double) nCycles (node));
    o->setProperty ("nCyclesMode", nCyclesMode (node) == 1 ? "adaptive" : "fixed");
    o->setProperty ("decim", decim (node));
    o->setProperty ("averageEpochs", averageEpochs (node));
    o->setProperty ("useFft", useFft (node));
    o->setProperty ("zeroMean", zeroMean (node));
    o->setProperty ("plotHeatmap", plotHeatmap (node));
    o->setProperty ("channelIndex", -1);
    juce::ignoreUnused (graph);
    o->setProperty ("colormap", "viridis");

    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isMorletTfrToolNode (node)
           && (node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    if (node.rejectLastMessage.isNotEmpty())
        return node.rejectLastMessage;
    return {};
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    const int h = statusBannerHeight (node);
    if (h <= 0)
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), h };
}

void setRunStatus (BuilderGraph::Node& node, const int epochsBefore, const int epochsAfter, const juce::String& extra)
{
    node.rejectEpochsBefore = epochsBefore;
    node.rejectEpochsAfter = epochsAfter;
    node.rejectLastError.clear();
    node.rejectLastMessage = extra;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError = error;
    node.rejectLastMessage.clear();
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectEpochsBefore = -1;
    node.rejectEpochsAfter = -1;
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
}

void setMorletTfrMonitorPath (BuilderGraph::Node& node,
                              const juce::File& jsonPath,
                              const juce::File& heatmapPngPath)
{
    node.rejectMorletTfrMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectMorletTfrHeatmapPngPath = heatmapPngPath.getFullPathName();
}

void clearMorletTfrMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectMorletTfrMonitorJsonPath.clear();
    node.rejectMorletTfrHeatmapPngPath.clear();
}

juce::String eventTag (const BuilderGraph::Node& node)
{
    return node.toolInstance.polyBandFreqCsv.trim();
}

void stepEventTag (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.polyBandFreqCsv = stepTagInList (eventTag (node), next);
}

float fminHz (const BuilderGraph::Node& node)
{
    return juce::jmax (0.5f, node.toolInstance.freqLow);
}

void stepFminHz (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.freqLow = juce::jlimit (
        0.5f, juce::jmax (1.0f, fmaxHz (node) - 1.0f), fminHz (node) + (next ? 1.0f : -1.0f));
}

float fmaxHz (const BuilderGraph::Node& node)
{
    const float v = (float) (node.toolInstance.value > 0.0 ? node.toolInstance.value : 40.0);
    return juce::jlimit (2.0f, 120.0f, v);
}

void stepFmaxHz (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.value = (double) juce::jlimit (2.0f, 120.0f, fmaxHz (node) + (next ? 2.0f : -2.0f));
}

int nFreqs (const BuilderGraph::Node& node)
{
    return juce::jlimit (4, 80, node.toolInstance.harmonics > 0 ? node.toolInstance.harmonics : 20);
}

void stepNFreqs (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.harmonics = juce::jlimit (4, 80, nFreqs (node) + (next ? 2 : -2));
}

float nCycles (const BuilderGraph::Node& node)
{
    return juce::jlimit (1.0f, 20.0f, node.toolInstance.freqHigh > 0.0f ? node.toolInstance.freqHigh : 7.0f);
}

void stepNCycles (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.freqHigh = juce::jlimit (1.0f, 20.0f, nCycles (node) + (next ? 0.5f : -0.5f));
}

int nCyclesMode (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 1, node.toolInstance.order);
}

void stepNCyclesMode (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.order = next ? 1 : 0;
}

int decim (const BuilderGraph::Node& node)
{
    return juce::jlimit (1, 20, node.rejectAutoRejectCv > 0 ? node.rejectAutoRejectCv : 1);
}

void stepDecim (BuilderGraph::Node& node, const bool next)
{
    node.rejectAutoRejectCv = juce::jlimit (1, 20, decim (node) + (next ? 1 : -1));
}

int minEpochs (const BuilderGraph::Node& node)
{
    return juce::jmax (1, (int) std::lround (node.toolInstance.gain));
}

void stepMinEpochs (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.gain = (float) juce::jlimit (1, 500, minEpochs (node) + (next ? 1 : -1));
}

bool useCleanedEpochs (const BuilderGraph::Node& node) { return node.toolInstance.linked; }
void setUseCleanedEpochs (BuilderGraph::Node& node, const bool on) { node.toolInstance.linked = on; }
bool averageEpochs (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setAverageEpochs (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }
bool useFft (const BuilderGraph::Node& node) { return node.rejectModeIndex != 0; }
void setUseFft (BuilderGraph::Node& node, const bool on) { node.rejectModeIndex = on ? 1 : 0; }
bool zeroMean (const BuilderGraph::Node& node) { return node.rejectInterpolate; }
void setZeroMean (BuilderGraph::Node& node, const bool on) { node.rejectInterpolate = on; }
bool plotHeatmap (const BuilderGraph::Node& node) { return node.toolInstance.solo; }
void setPlotHeatmap (BuilderGraph::Node& node, const bool on) { node.toolInstance.solo = on; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isMorletTfrHeatmapMonitorToolNode (node))
    {
        static const char* cmap[] = { "viridis", "jet", "magma" };
        const int ci = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.freqLow));
        return {
            { paramLabel (mtMonColormapParamIndex), cmap[ci] },
            { paramLabel (mtMonTimeZeroParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (mtMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    const auto ev = eventTag (node);
    return {
        { paramLabel (mtEventParamIndex), ev.isEmpty() ? "all" : ev },
        { paramLabel (mtFminParamIndex), juce::String (fminHz (node), 1) + " Hz" },
        { paramLabel (mtFmaxParamIndex), juce::String ((int) std::lround (fmaxHz (node))) + " Hz" },
        { paramLabel (mtNFreqsParamIndex), juce::String (nFreqs (node)) },
        { paramLabel (mtNCyclesParamIndex), juce::String (nCycles (node), 1) },
        { paramLabel (mtCyclesModeParamIndex), nCyclesMode (node) == 1 ? "f/2" : "fixed" },
        { paramLabel (mtDecimParamIndex), juce::String (decim (node)) },
        { paramLabel (mtMinEpochsParamIndex), juce::String (minEpochs (node)) },
        { paramLabel (mtCleanEpochsParamIndex), useCleanedEpochs (node) ? "On" : "Off" },
        { paramLabel (mtAvgEpochsParamIndex), averageEpochs (node) ? "On" : "Off" },
        { paramLabel (mtUseFftParamIndex), useFft (node) ? "On" : "Off" },
        { paramLabel (mtZeroMeanParamIndex), zeroMean (node) ? "On" : "Off" },
        { paramLabel (mtPlotHeatmapParamIndex), plotHeatmap (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isMorletTfrHeatmapMonitorToolNode (node))
        return mtMonLastParamIndex + 1;
    if (isMorletTfrToolNode (node))
        return mtLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == mtEventParamIndex)
        return "event";
    if (paramIndex == mtFminParamIndex)
        return "fmin";
    if (paramIndex == mtFmaxParamIndex)
        return "fmax";
    if (paramIndex == mtNFreqsParamIndex)
        return "n_freqs";
    if (paramIndex == mtNCyclesParamIndex)
        return "n_cycles";
    if (paramIndex == mtCyclesModeParamIndex)
        return "cycles";
    if (paramIndex == mtDecimParamIndex)
        return "decim";
    if (paramIndex == mtMinEpochsParamIndex)
        return "min epochs";
    if (paramIndex == mtCleanEpochsParamIndex)
        return "clean epochs";
    if (paramIndex == mtAvgEpochsParamIndex)
        return "avg epochs";
    if (paramIndex == mtUseFftParamIndex)
        return "use_fft";
    if (paramIndex == mtZeroMeanParamIndex)
        return "zero_mean";
    if (paramIndex == mtPlotHeatmapParamIndex)
        return "heatmap";
    if (paramIndex == mtMonColormapParamIndex)
        return "colormap";
    if (paramIndex == mtMonTimeZeroParamIndex)
        return "t=0";
    if (paramIndex == mtMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == mtCleanEpochsParamIndex || paramIndex == mtAvgEpochsParamIndex
           || paramIndex == mtUseFftParamIndex || paramIndex == mtZeroMeanParamIndex
           || paramIndex == mtPlotHeatmapParamIndex || paramIndex == mtMonTimeZeroParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == mtCyclesModeParamIndex || paramIndex == mtMonColormapParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isMorletTfrToolNode (node) && ! isMorletTfrHeatmapMonitorToolNode (node))
        return result;

    for (int i = 0; i <= (isMorletTfrHeatmapMonitorToolNode (node) ? mtMonLastParamIndex : mtLastParamIndex); ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p,
                                                      paramIsDropdown (i) || paramIsToggle (i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isMorletTfrHeatmapMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case mtMonColormapParamIndex:
            {
                int c = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.freqLow));
                c = next ? (c + 1) % 3 : (c + 2) % 3;
                node.toolInstance.freqLow = (float) c;
                break;
            }
            case mtMonTimeZeroParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case mtMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncMorletTfrHeatmapMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case mtEventParamIndex: stepEventTag (node, next); break;
        case mtFminParamIndex: stepFminHz (node, next); break;
        case mtFmaxParamIndex: stepFmaxHz (node, next); break;
        case mtNFreqsParamIndex: stepNFreqs (node, next); break;
        case mtNCyclesParamIndex: stepNCycles (node, next); break;
        case mtCyclesModeParamIndex: stepNCyclesMode (node, next); break;
        case mtDecimParamIndex: stepDecim (node, next); break;
        case mtMinEpochsParamIndex: stepMinEpochs (node, next); break;
        case mtCleanEpochsParamIndex: setUseCleanedEpochs (node, next); break;
        case mtAvgEpochsParamIndex: setAverageEpochs (node, next); break;
        case mtUseFftParamIndex: setUseFft (node, next); break;
        case mtZeroMeanParamIndex: setZeroMean (node, next); break;
        case mtPlotHeatmapParamIndex: setPlotHeatmap (node, next); break;
        default: break;
    }
    syncMorletTfrNodeState (node);
}

int morletTfrPlotAreaHeight() { return 200; }

int morletTfrParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int morletTfrBodyPlotHeight (const BuilderGraph::Node& node)
{
    return morletTfrParamsPixelHeight (node) + morletTfrPlotAreaHeight();
}
} // namespace BuilderGraphMorletTfr
