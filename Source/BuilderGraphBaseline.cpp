#include "BuilderParamUi.h"
#include "BuilderGraphBaseline.h"
#include "BuilderGraphReject.h"

namespace BuilderGraphBaseline
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}
} // namespace

bool isBaselineCorrectionToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("BASELINE CORRECTION")
        || node.builtinId.equalsIgnoreCase ("BASELINE_CORRECTION")
        || node.builtinId.equalsIgnoreCase ("BASELINE NORMALIZATION"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Baseline")
        && ! node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("BaselineCorrection"))
        return true;
    return pathMatches (node, "reject/baseline-correction");
}

bool isBaselineCorrectionSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("BASELINE CORRECTION MONITOR")
        || node.builtinId.equalsIgnoreCase ("BASELINE MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Baseline")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("BaselineCorrectionMonitor"))
        return true;
    return pathMatches (node, "baseline-correction-monitor");
}

void syncBaselineCorrectionNodeState (BuilderGraph::Node& node)
{
    if (! isBaselineCorrectionToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "BASELINE CORRECTION";
    node.toolInstance.name = "Baseline Correction";
    node.toolInstance.filterType = "BaselineCorrection";
    node.toolInstance.order = 12;
    if (node.toolInstance.value > 0.0)
        node.toolInstance.value = -0.2;
    if (node.toolInstance.q > 0.0f)
        node.toolInstance.q = 0.0f;
    if (node.toolInstance.gain < 1.0f)
        node.toolInstance.gain = 1.0f;
    node.toolInstance.linked = true;
    node.toolInstance.zeroPhase = true;
}

void syncBaselineCorrectionSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isBaselineCorrectionSummaryMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "BASELINE CORRECTION MONITOR";
    node.toolInstance.name = "BASELINE CORRECTION MONITOR";
    node.toolInstance.filterType = "BaselineCorrectionMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.zeroPhase = true;
    node.toolInstance.linked = true;
}

void resolveEpochSpan (const BuilderGraph::Node& node, const BuilderGraph* graph, float& outTmin, float& outTmax)
{
    outTmin = -0.2f;
    outTmax = 0.8f;
    if (graph == nullptr)
        return;

    int walkId = node.inputFromNodeId;
    for (int hop = 0; hop < 32; ++hop)
    {
        const auto* n = graph->findNode (walkId);
        if (n == nullptr)
            break;
        if (BuilderGraphReject::isEpochingToolNode (*n))
        {
            outTmin = BuilderGraphReject::epochTmin (*n);
            outTmax = BuilderGraphReject::epochTmax (*n);
            return;
        }
        if (n->inputFromNodeId < 0)
            break;
        walkId = n->inputFromNodeId;
    }
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isBaselineCorrectionToolNode (node))
        return juce::var (o.get());

    o->setProperty ("baselineBmin", (double) baselineBmin (node));
    o->setProperty ("baselineBmax", (double) baselineBmax (node));
    o->setProperty ("previewChannelIndex", previewChannelIndex (node));
    o->setProperty ("useCleanedEpochs", useCleanedEpochs (node));
    o->setProperty ("plotSummary", plotSummary (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isBaselineCorrectionToolNode (node)
           && (node.rejectEpochsBefore >= 0 || node.rejectLastError.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    return node.rejectLastMessage;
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

void setBaselineCorrectionMonitorPath (BuilderGraph::Node& node,
                                       const juce::File& jsonPath,
                                       const juce::File& summaryPngPath)
{
    node.rejectBaselineCorrectionMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectBaselineCorrectionSummaryPngPath = summaryPngPath.getFullPathName();
}

void clearBaselineCorrectionMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectBaselineCorrectionMonitorJsonPath.clear();
    node.rejectBaselineCorrectionSummaryPngPath.clear();
}

float baselineBmin (const BuilderGraph::Node& node)
{
    const float v = (float) (node.toolInstance.value <= 0.0 ? node.toolInstance.value : -0.2);
    return v;
}

float baselineBmax (const BuilderGraph::Node& node)
{
    return node.toolInstance.q <= 0.0f ? node.toolInstance.q : 0.0f;
}

void stepBaselineBmin (BuilderGraph::Node& node, const bool next, const float epochTmin, const float epochTmax)
{
    const float hi = juce::jmin (0.0f, baselineBmax (node) - 0.01f);
    const float v = juce::jlimit (epochTmin, hi, baselineBmin (node) + (next ? 0.05f : -0.05f));
    node.toolInstance.value = (double) v;
    juce::ignoreUnused (epochTmax);
}

void stepBaselineBmax (BuilderGraph::Node& node, const bool next, const float epochTmin, const float)
{
    const float lo = baselineBmin (node) + 0.01f;
    const float v = juce::jlimit (lo, 0.0f, baselineBmax (node) + (next ? 0.01f : -0.01f));
    node.toolInstance.q = v;
    juce::ignoreUnused (epochTmin);
}

int previewChannelIndex (const BuilderGraph::Node& node)
{
    return juce::jmax (0, (int) std::lround (node.toolInstance.gain) - 1);
}

void stepPreviewChannel (BuilderGraph::Node& node, const bool next, const int maxChannels)
{
    const int maxIdx = juce::jmax (0, maxChannels - 1);
    int idx = previewChannelIndex (node) + (next ? 1 : -1);
    idx = juce::jlimit (0, maxIdx, idx);
    node.toolInstance.gain = (float) (idx + 1);
}

bool useCleanedEpochs (const BuilderGraph::Node& node) { return node.toolInstance.linked; }
void setUseCleanedEpochs (BuilderGraph::Node& node, const bool on) { node.toolInstance.linked = on; }
bool plotSummary (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setPlotSummary (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isBaselineCorrectionSummaryMonitorToolNode (node))
    {
        return {
            { paramLabel (blMonPreferPngParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (blMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (blMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    return {
        { paramLabel (blTminParamIndex), juce::String (baselineBmin (node), 2) + " s" },
        { paramLabel (blTmaxParamIndex), juce::String (baselineBmax (node), 2) + " s" },
        { paramLabel (blPreviewChParamIndex), juce::String (previewChannelIndex (node) + 1) },
        { paramLabel (blUseCleanedParamIndex), useCleanedEpochs (node) ? "On" : "Off" },
        { paramLabel (blPlotSummaryParamIndex), plotSummary (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isBaselineCorrectionSummaryMonitorToolNode (node))
        return blMonLastParamIndex + 1;
    if (isBaselineCorrectionToolNode (node))
        return blLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == blTminParamIndex)
        return "T_min";
    if (paramIndex == blTmaxParamIndex)
        return "T_max";
    if (paramIndex == blPreviewChParamIndex)
        return "preview ch";
    if (paramIndex == blUseCleanedParamIndex)
        return "cleaned epochs";
    if (paramIndex == blPlotSummaryParamIndex)
        return "summary plot";
    if (paramIndex == blMonPreferPngParamIndex)
        return "use png";
    if (paramIndex == blMonStatsOverlayParamIndex)
        return "stats";
    if (paramIndex == blMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == blUseCleanedParamIndex || paramIndex == blPlotSummaryParamIndex
           || paramIndex == blMonPreferPngParamIndex || paramIndex == blMonStatsOverlayParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isBaselineCorrectionToolNode (node) && ! isBaselineCorrectionSummaryMonitorToolNode (node))
        return result;

    const int last = isBaselineCorrectionSummaryMonitorToolNode (node) ? blMonLastParamIndex : blLastParamIndex;
    for (int i = 0; i <= last; ++i)
    {
        if (! BuilderGraph::paramControlBounds (node, i).contains (p))
            continue;
        result.paramIndex = i;
        if (paramIsToggle (i))
            result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        else if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, false))
            return result;
        return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next, const BuilderGraph* graph)
{
    if (isBaselineCorrectionSummaryMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case blMonPreferPngParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case blMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case blMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncBaselineCorrectionSummaryMonitorNodeState (node);
        return;
    }

    float epTmin = -0.2f;
    float epTmax = 0.8f;
    resolveEpochSpan (node, graph, epTmin, epTmax);

    switch (paramIndex)
    {
        case blTminParamIndex:
            stepBaselineBmin (node, next, epTmin, epTmax);
            break;
        case blTmaxParamIndex:
            stepBaselineBmax (node, next, epTmin, epTmax);
            break;
        case blPreviewChParamIndex:
            stepPreviewChannel (node, next, 64);
            break;
        case blUseCleanedParamIndex:
            setUseCleanedEpochs (node, ! useCleanedEpochs (node));
            break;
        case blPlotSummaryParamIndex:
            setPlotSummary (node, ! plotSummary (node));
            break;
        default:
            break;
    }
    syncBaselineCorrectionNodeState (node);
}

int baselineCorrectionPlotAreaHeight() { return 200; }

int baselineCorrectionParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int baselineCorrectionBodyPlotHeight (const BuilderGraph::Node& node)
{
    return baselineCorrectionParamsPixelHeight (node) + baselineCorrectionPlotAreaHeight();
}
} // namespace BuilderGraphBaseline
