#include "BuilderParamUi.h"
#include "BuilderGraphResample.h"

namespace BuilderGraphResample
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

const float kTargetSfPresets[] = { 64.0f, 128.0f, 250.0f, 500.0f, 1000.0f, 2000.0f };
constexpr int kTargetSfPresetCount = 6;

int presetIndexForSf (const float sf)
{
    int best = 2;
    float bestDiff = std::abs (sf - kTargetSfPresets[2]);
    for (int i = 0; i < kTargetSfPresetCount; ++i)
    {
        const float d = std::abs (sf - kTargetSfPresets[i]);
        if (d < bestDiff)
        {
            bestDiff = d;
            best = i;
        }
    }
    return best;
}
} // namespace

bool isResampleToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("RESAMPLE")
        || node.builtinId.equalsIgnoreCase ("RESAMPLING")
        || node.builtinId.equalsIgnoreCase ("RE-SAMPLE"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Resampl"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("Resample"))
        return true;
    return pathMatches (node, "reject/resample");
}

bool isResampleSummaryMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("RESAMPLE MONITOR")
        || node.builtinId.equalsIgnoreCase ("RESAMPLING MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Resample")
        && node.toolInstance.name.containsIgnoreCase ("Monitor"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("ResampleMonitor"))
        return true;
    return pathMatches (node, "resample-monitor");
}

void syncResampleNodeState (BuilderGraph::Node& node)
{
    if (! isResampleToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "RESAMPLE";
    node.toolInstance.name = "Resampling";
    node.toolInstance.filterType = "Resample";
    node.toolInstance.order = 12;
    if (node.toolInstance.value <= 0.0)
        node.toolInstance.value = 250.0;
    if (node.toolInstance.orderLow < 0 || node.toolInstance.orderLow > 2)
        node.toolInstance.orderLow = 0;
    node.toolInstance.linked = true;
    node.toolInstance.solo = true;
    node.toolInstance.zeroPhase = true;
}

void syncResampleSummaryMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isResampleSummaryMonitorToolNode (node))
        return;
    if (node.builtinId.isEmpty())
        node.builtinId = "RESAMPLE MONITOR";
    node.toolInstance.name = "RESAMPLE MONITOR";
    node.toolInstance.filterType = "ResampleMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    if (node.toolInstance.gain < 50.0f)
        node.toolInstance.gain = 100.0f;
    node.toolInstance.zeroPhase = true;
    node.toolInstance.linked = true;
}

juce::var buildParamsJson (const BuilderGraph::Node& node, const BuilderGraph*)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (! isResampleToolNode (node))
        return juce::var (o.get());

    static const char* modes[] = { "auto", "raw", "epochs" };
    const int modeIdx = juce::jlimit (0, 2, inputMode (node));

    o->setProperty ("targetSfHz", (double) targetSfHz (node));
    o->setProperty ("inputMode", modes[modeIdx]);
    o->setProperty ("resampleEpochs", resampleEpochs (node));
    o->setProperty ("npad", npadMode (node) == 1 ? "zero" : "auto");
    o->setProperty ("skipIfNear", skipIfNear (node));
    o->setProperty ("plotSummary", plotSummary (node));
    return juce::var (o.get());
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isResampleToolNode (node)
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

void setRunStatus (BuilderGraph::Node& node, const int samplesBefore, const int samplesAfter, const juce::String& extra)
{
    node.rejectEpochsBefore = samplesBefore;
    node.rejectEpochsAfter = samplesAfter;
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

void setResampleMonitorPath (BuilderGraph::Node& node,
                             const juce::File& jsonPath,
                             const juce::File& summaryPngPath)
{
    node.rejectResampleMonitorJsonPath = jsonPath.getFullPathName();
    node.rejectResampleSummaryPngPath = summaryPngPath.getFullPathName();
}

void clearResampleMonitorPaths (BuilderGraph::Node& node)
{
    node.rejectResampleMonitorJsonPath.clear();
    node.rejectResampleSummaryPngPath.clear();
}

float targetSfHz (const BuilderGraph::Node& node)
{
    const float v = (float) (node.toolInstance.value > 0.0 ? node.toolInstance.value : 250.0);
    return juce::jlimit (1.0f, 2000.0f, v);
}

void stepTargetSfHz (BuilderGraph::Node& node, const bool next)
{
    int idx = presetIndexForSf (targetSfHz (node));
    idx = next ? (idx + 1) % kTargetSfPresetCount : (idx + kTargetSfPresetCount - 1) % kTargetSfPresetCount;
    node.toolInstance.value = (double) kTargetSfPresets[idx];
}

int inputMode (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, 2, node.toolInstance.orderLow);
}

void stepInputMode (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.orderLow = next ? (inputMode (node) + 1) % 3 : (inputMode (node) + 2) % 3;
}

bool resampleEpochs (const BuilderGraph::Node& node) { return node.toolInstance.linked; }
void setResampleEpochs (BuilderGraph::Node& node, const bool on) { node.toolInstance.linked = on; }

int npadMode (const BuilderGraph::Node& node)
{
    return node.toolInstance.order <= 0 ? 0 : 1;
}

void stepNpadMode (BuilderGraph::Node& node, const bool next)
{
    node.toolInstance.order = next ? 1 : 0;
}

bool skipIfNear (const BuilderGraph::Node& node) { return node.toolInstance.solo; }
void setSkipIfNear (BuilderGraph::Node& node, const bool on) { node.toolInstance.solo = on; }

bool plotSummary (const BuilderGraph::Node& node) { return node.toolInstance.zeroPhase; }
void setPlotSummary (BuilderGraph::Node& node, const bool on) { node.toolInstance.zeroPhase = on; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (isResampleSummaryMonitorToolNode (node))
    {
        return {
            { paramLabel (rsMonPreferPngParamIndex), node.toolInstance.zeroPhase ? "On" : "Off" },
            { paramLabel (rsMonStatsOverlayParamIndex), node.toolInstance.linked ? "On" : "Off" },
            { paramLabel (rsMonZoomParamIndex), juce::String (juce::jmax (50, (int) std::lround (node.toolInstance.gain))) + "%" },
        };
    }

    static const char* modes[] = { "auto", "raw", "epochs" };
    const int mi = inputMode (node);
    return {
        { paramLabel (rsTargetSfParamIndex), juce::String ((int) std::lround (targetSfHz (node))) + " Hz" },
        { paramLabel (rsInputModeParamIndex), modes[mi] },
        { paramLabel (rsResampleEpochsParamIndex), resampleEpochs (node) ? "On" : "Off" },
        { paramLabel (rsNpadParamIndex), npadMode (node) == 0 ? "auto" : "zero" },
        { paramLabel (rsSkipNearParamIndex), skipIfNear (node) ? "On" : "Off" },
        { paramLabel (rsPlotSummaryParamIndex), plotSummary (node) ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    if (isResampleSummaryMonitorToolNode (node))
        return rsMonLastParamIndex + 1;
    if (isResampleToolNode (node))
        return rsLastParamIndex + 1;
    return 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == rsTargetSfParamIndex)
        return "target sf";
    if (paramIndex == rsInputModeParamIndex)
        return "input";
    if (paramIndex == rsResampleEpochsParamIndex)
        return "epochs";
    if (paramIndex == rsNpadParamIndex)
        return "npad";
    if (paramIndex == rsSkipNearParamIndex)
        return "skip near";
    if (paramIndex == rsPlotSummaryParamIndex)
        return "summary plot";
    if (paramIndex == rsMonPreferPngParamIndex)
        return "use png";
    if (paramIndex == rsMonStatsOverlayParamIndex)
        return "stats";
    if (paramIndex == rsMonZoomParamIndex)
        return "zoom";
    return {};
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex == rsResampleEpochsParamIndex || paramIndex == rsSkipNearParamIndex
           || paramIndex == rsPlotSummaryParamIndex || paramIndex == rsMonPreferPngParamIndex
           || paramIndex == rsMonStatsOverlayParamIndex;
}

bool paramIsDropdown (const int paramIndex)
{
    return paramIndex == rsInputModeParamIndex || paramIndex == rsNpadParamIndex;
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node&, int) { return {}; }

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed)
        return result;
    if (! isResampleToolNode (node) && ! isResampleSummaryMonitorToolNode (node))
        return result;

    const int last = isResampleSummaryMonitorToolNode (node) ? rsMonLastParamIndex : rsLastParamIndex;
    for (int i = 0; i <= last; ++i)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p,
                                                      paramIsDropdown (i) || paramIsToggle (i)))
            return result;
    }
    return result;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (isResampleSummaryMonitorToolNode (node))
    {
        switch (paramIndex)
        {
            case rsMonPreferPngParamIndex:
                node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
                break;
            case rsMonStatsOverlayParamIndex:
                node.toolInstance.linked = ! node.toolInstance.linked;
                break;
            case rsMonZoomParamIndex:
            {
                int z = juce::jmax (50, (int) std::lround (node.toolInstance.gain));
                z = juce::jlimit (50, 400, z + (next ? 10 : -10));
                node.toolInstance.gain = (float) z;
                break;
            }
            default:
                break;
        }
        syncResampleSummaryMonitorNodeState (node);
        return;
    }

    switch (paramIndex)
    {
        case rsTargetSfParamIndex: stepTargetSfHz (node, next); break;
        case rsInputModeParamIndex: stepInputMode (node, next); break;
        case rsResampleEpochsParamIndex: setResampleEpochs (node, next); break;
        case rsNpadParamIndex: stepNpadMode (node, next); break;
        case rsSkipNearParamIndex: setSkipIfNear (node, next); break;
        case rsPlotSummaryParamIndex: setPlotSummary (node, next); break;
        default: break;
    }
    syncResampleNodeState (node);
}

int resamplePlotAreaHeight() { return 200; }

int resampleParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount (node); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int resampleBodyPlotHeight (const BuilderGraph::Node& node)
{
    return resampleParamsPixelHeight (node) + resamplePlotAreaHeight();
}
} // namespace BuilderGraphResample
