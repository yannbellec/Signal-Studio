#include "BuilderGraphPsdWelch.h"
#include "BuilderParamUi.h"
#include "BuilderGraphReject.h"

namespace BuilderGraphPsdWelch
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
        "", "all", "1", "2", "A", "B", "stimulus", "target", "rest"
    };
    return presets;
}

const int kNfftSizes[] { 256, 512, 1024, 2048, 4096 };
constexpr int kNfftSizeCount = 5;

int nFftAtIndex (const int idx)
{
    return kNfftSizes[juce::jlimit (0, kNfftSizeCount - 1, idx)];
}

int nFftIndex (const int size)
{
    int best = 0;
    int bestDiff = std::abs (size - kNfftSizes[0]);
    for (int i = 1; i < kNfftSizeCount; ++i)
    {
        const int d = std::abs (size - kNfftSizes[i]);
        if (d < bestDiff)
        {
            bestDiff = d;
            best = i;
        }
    }
    return best;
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

bool isPsdWelchToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("PSD WELCH")
        || node.builtinId.equalsIgnoreCase ("PSD_WELCH")
        || node.builtinId.equalsIgnoreCase ("WELCH PSD"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("PSD Welch")
        || node.toolInstance.name.containsIgnoreCase ("Welch PSD"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("PsdWelch"))
        return true;
    return pathMatches (node, "reject/psd-welch");
}

bool isPsdWelchPlotMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("PSD WELCH MONITOR")
        || node.builtinId.equalsIgnoreCase ("PSD WELCH PLOT")
        || node.builtinId.equalsIgnoreCase ("WELCH PSD MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("PSD Welch Monitor")
        || node.toolInstance.name.containsIgnoreCase ("Welch Plot"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("PsdWelchMonitor"))
        return true;
    return pathMatches (node, "psd-welch-monitor");
}

void syncPsdWelchNodeState (BuilderGraph::Node& node)
{
    if (! isPsdWelchToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "PSD WELCH";
    node.toolInstance.name = "PSD Welch";
    node.toolInstance.filterType = "PsdWelch";
    node.toolInstance.order = 15;
    if (node.toolInstance.polyBandFreqCsv.isEmpty())
        node.toolInstance.polyBandFreqCsv = "";
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 1.0f;
    if (node.toolInstance.freqLow < 0.0f)
        node.toolInstance.freqLow = 0.0f;
    if (node.toolInstance.value <= 0.0f)
        node.toolInstance.value = 50.0f;
    if (node.toolInstance.harmonics <= 0)
        node.toolInstance.harmonics = 1024;
    if (node.toolInstance.freqHigh < 0.0f)
        node.toolInstance.freqHigh = 50.0f;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    node.toolInstance.orderLow = 0;
}

void syncPsdWelchPlotMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isPsdWelchPlotMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "PSD WELCH MONITOR";
    node.toolInstance.name = "PSD WELCH MONITOR";
    node.toolInstance.filterType = "PsdWelchMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    if (node.toolInstance.value <= 0.0f)
        node.toolInstance.value = 50.0f;
    node.toolInstance.orderLow = 0;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    node.toolInstance.zeroPhase = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isPsdWelchToolNode (node))
        return juce::var (o.get());

    o->setProperty ("eventId", eventTag (node));
    o->setProperty ("minEpochs", minEpochs (node));
    o->setProperty ("useCleanedEpochs", useCleanedEpochs (node));
    o->setProperty ("fmin", (double) fminHz (node));
    o->setProperty ("fmax", (double) fmaxHz (node));
    o->setProperty ("n_fft", nFft (node));
    o->setProperty ("n_overlap", (int) std::lround ((double) nFft (node) * overlapPercent (node) / 100.0));
    juce::ignoreUnused (graph);
    o->setProperty ("plot2d", plot2d (node));
    o->setProperty ("scaleDb", true);

    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isPsdWelchToolNode (node)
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

void setRunStatus (BuilderGraph::Node& node,
                   const int epochsBefore,
                   const int epochsAfter,
                   const juce::String& extra)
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

void setPsdWelchMonitorPath (BuilderGraph::Node& node,
                            const juce::File& jsonPath,
                            const juce::File& plotPngPath)
{
    node.rejectPsdWelchMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectPsdWelchPlotPngPath = plotPngPath.getFullPathName();
}

void clearPsdWelchMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectPsdWelchMonitorJsonPath.clear();
    node.rejectPsdWelchPlotPngPath.clear();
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
    return juce::jmax (0.0f, node.toolInstance.freqLow);
}

void stepFminHz (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.freqLow = juce::jlimit (
        0.0f, juce::jmax (0.0f, fmaxHz (node) - 0.5f), fminHz (node) + (next ? 0.5f : -0.5f));
}

float fmaxHz (const BuilderGraph::Node& node)
{
    const float v = (float) (node.toolInstance.value > 0.0 ? node.toolInstance.value : 50.0);
    return juce::jlimit (1.0f, 200.0f, v);
}

void stepFmaxHz (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.value = (double) juce::jlimit (1.0f, 200.0f, fmaxHz (node) + (next ? 2.0f : -2.0f));
}

int nFft (const BuilderGraph::Node& node)
{
    return node.toolInstance.harmonics > 0 ? node.toolInstance.harmonics : 1024;
}

void stepNFft (BuilderGraph::Node& node, const bool next)
{
    int idx = nFftIndex (nFft (node));
    idx = next ? juce::jmin (kNfftSizeCount - 1, idx + 1) : juce::jmax (0, idx - 1);
    node.toolInstance.harmonics = nFftAtIndex (idx);
}

int overlapPercent (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 90, (int) std::lround (node.toolInstance.freqHigh >= 0.0f ? node.toolInstance.freqHigh : 50.0f));
}

void stepOverlapPercent (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.freqHigh = (float) juce::jlimit (0, 90, overlapPercent (node) + (next ? 5 : -5));
}

int minEpochs (const BuilderGraph::Node& node)
{
    return juce::jmax (1, (int) std::lround (node.toolInstance.gain));
}

void stepMinEpochs (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.gain = (float) juce::jlimit (1, 500, minEpochs (node) + (next ? 1 : -1));
}

bool useCleanedEpochs (const BuilderGraph::Node& node)
{
    return node.toolInstance.linked;
}

void setUseCleanedEpochs (BuilderGraph::Node& node, const bool on)
{
    node.toolInstance.linked = on;
}

bool plot2d (const BuilderGraph::Node& node)
{
    return node.toolInstance.solo;
}

void setPlot2d (BuilderGraph::Node& node, const bool on)
{
    node.toolInstance.solo = on;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isPsdWelchPlotMonitorToolNode (node))
    {
        const bool allCh = node.toolInstance.linked;
        return {
            { paramLabel (pwMonScaleParamIndex), node.toolInstance.orderLow == 0 ? "dB" : "uV^2/Hz" },
            { paramLabel (pwMonChannelsParamIndex), allCh ? "All" : "Single" },
            { paramLabel (pwMonChannelIndexParamIndex), juce::String (juce::jmax (0, (int) std::lround (node.toolInstance.freqLow)) + 1) },
            { paramLabel (pwMonFmaxParamIndex), juce::String ((int) std::lround (node.toolInstance.value)) + " Hz" },
            { paramLabel (pwMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
            { paramLabel (pwMonMarkersParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
        };
    }

    const auto ev = eventTag (node);
    return {
        { paramLabel (pwEventParamIndex), ev.isEmpty() ? "all" : ev },
        { paramLabel (pwFminParamIndex), juce::String (fminHz (node), 1) + " Hz" },
        { paramLabel (pwFmaxParamIndex), juce::String ((int) std::lround (fmaxHz (node))) + " Hz" },
        { paramLabel (pwNfftParamIndex), juce::String (nFft (node)) },
        { paramLabel (pwOverlapParamIndex), juce::String (overlapPercent (node)) + " %" },
        { paramLabel (pwMinEpochsParamIndex), juce::String (minEpochs (node)) },
        { paramLabel (pwCleanEpochsParamIndex), useCleanedEpochs (node) ? "On" : "Off" },
        { paramLabel (pwPlot2dParamIndex), plot2d (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isPsdWelchPlotMonitorToolNode (node))
        return pwMonLastParamIndex + 1;
    if (isPsdWelchToolNode (node))
        return pwLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == pwEventParamIndex)
        return "event";
    if (paramIndex == pwFminParamIndex)
        return "fmin";
    if (paramIndex == pwFmaxParamIndex)
        return "fmax";
    if (paramIndex == pwNfftParamIndex)
        return "n_fft";
    if (paramIndex == pwOverlapParamIndex)
        return "overlap";
    if (paramIndex == pwMinEpochsParamIndex)
        return "min epochs";
    if (paramIndex == pwCleanEpochsParamIndex)
        return "clean epochs";
    if (paramIndex == pwPlot2dParamIndex)
        return "plot 2d";
    if (paramIndex == pwMonScaleParamIndex)
        return "scale";
    if (paramIndex == pwMonChannelsParamIndex)
        return "channels";
    if (paramIndex == pwMonChannelIndexParamIndex)
        return "channel";
    if (paramIndex == pwMonFmaxParamIndex)
        return "fmax";
    if (paramIndex == pwMonZoomParamIndex)
        return "zoom";
    if (paramIndex == pwMonMarkersParamIndex)
        return "50/60 Hz";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == pwCleanEpochsParamIndex || paramIndex == pwPlot2dParamIndex
           || paramIndex == pwMonMarkersParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int)
{
    return {};
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isPsdWelchToolNode (node) && ! isPsdWelchPlotMonitorToolNode (node))
        return result;

    for (int i = 0; i <= (isPsdWelchPlotMonitorToolNode (node) ? pwMonLastParamIndex : pwLastParamIndex); ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsToggle (i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isPsdWelchPlotMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case pwMonScaleParamIndex:
                node.toolInstance.orderLow = (node.toolInstance.orderLow == 0) ? 1 : 0;
                break;
            case pwMonChannelsParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case pwMonChannelIndexParamIndex:
            {
                int c = juce::jmax (0, (int) std::lround (node.toolInstance.freqLow));
                node.toolInstance.freqLow = (float) juce::jmax (0, c + (next ? 1 : -1));
                break;
            }
            case pwMonFmaxParamIndex:
                node.toolInstance.value = (double) juce::jlimit (
                    5.0f, 200.0f, (float) node.toolInstance.value + (next ? 5.0f : -5.0f));
                break;
            case pwMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            case pwMonMarkersParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            default:
                break;
        }
        syncPsdWelchPlotMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case pwEventParamIndex:
            stepEventTag (node, next);
            break;
        case pwFminParamIndex:
            stepFminHz (node, next);
            break;
        case pwFmaxParamIndex:
            stepFmaxHz (node, next);
            break;
        case pwNfftParamIndex:
            stepNFft (node, next);
            break;
        case pwOverlapParamIndex:
            stepOverlapPercent (node, next);
            break;
        case pwMinEpochsParamIndex:
            stepMinEpochs (node, next);
            break;
        case pwCleanEpochsParamIndex:
            setUseCleanedEpochs (node, next);
            break;
        case pwPlot2dParamIndex:
            setPlot2d (node, next);
            break;
        default:
            break;
    }
    syncPsdWelchNodeState (node);
}

int psdWelchPlotAreaHeight() { return 200; }

int psdWelchParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int psdWelchBodyPlotHeight (const BuilderGraph::Node& node)
{
    return psdWelchParamsPixelHeight (node) + psdWelchPlotAreaHeight();
}
} // namespace BuilderGraphPsdWelch
