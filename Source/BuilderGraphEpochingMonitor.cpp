#include "BuilderParamUi.h"
#include "BuilderGraphEpochingMonitor.h"
#include "BuilderGraphReject.h"
#include "BuilderStrings.h"

namespace
{
bool windowLinkedFromEpoching (const BuilderGraph::Node& node, const BuilderGraph* graph)
{
    if (graph == nullptr || node.viewInputFromNodeId < 0)
        return false;
    const auto* src = graph->findNode (node.viewInputFromNodeId);
    return src != nullptr && BuilderGraphReject::isEpochingToolNode (*src);
}
} // namespace

bool BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EPOCHS IMAGE")
        || node.builtinId.equalsIgnoreCase ("EPOCHS IMAGE MONITOR")
        || node.builtinId.equalsIgnoreCase ("EPOCHING MONITOR"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("EPOCHS IMAGE")
        || node.toolInstance.name.containsIgnoreCase ("EPOCHING MONITOR")
        || node.toolInstance.name.containsIgnoreCase ("IMAGE DES EPOQUES"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("epochs-image")
        || node.sbuilderPath.containsIgnoreCase ("epoching-monitor"))
        return true;
    return false;
}

int BuilderGraphEpochingMonitor::epochingMonitorParamRowCount() { return eiLastParamIndex + 1; }

int BuilderGraphEpochingMonitor::epochingMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < epochingMonitorParamRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

void BuilderGraphEpochingMonitor::syncEpochingMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isEpochingMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "EPOCHS IMAGE";
    node.toolInstance.name = "EPOCHS IMAGE";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "EpochingMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;

    if (node.toolInstance.freqLow > 0.0f)
        node.toolInstance.freqLow = -200.0f;
    if (node.toolInstance.freqHigh < 50.0f)
        node.toolInstance.freqHigh = 800.0f;
    if (node.toolInstance.value > 0.0)
        node.toolInstance.value = -200.0;
    if (node.toolInstance.q > 0.0f)
        node.toolInstance.q = 0.0f;
    node.toolInstance.orderLow = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
}

BuilderEpochsImageRenderer::RenderOptions BuilderGraphEpochingMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node,
    const BuilderGraph* graph)
{
    BuilderEpochsImageRenderer::RenderOptions o;
    o.tPreMs = node.toolInstance.freqLow <= 0.0f ? node.toolInstance.freqLow : -200.0f;
    o.tPostMs = node.toolInstance.freqHigh > 0.0f ? node.toolInstance.freqHigh : 800.0f;
    o.baselineStartMs = (float) (node.toolInstance.value <= 0.0 ? node.toolInstance.value : -200.0);
    o.baselineEndMs = node.toolInstance.q <= 0.0f ? node.toolInstance.q : 0.0f;
    o.applyBaseline = true;
    o.allChannels = ! node.toolInstance.linked;
    o.channelIndex = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
    o.colormapIndex = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
    o.symmetricScale = node.toolInstance.solo;
    o.sortTrialsIndex = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.gain));
    o.showMeanRow = node.toolInstance.zeroPhase;
    o.minTrials = 1;

    if (graph != nullptr && node.viewInputFromNodeId >= 0)
    {
        const auto* src = graph->findNode (node.viewInputFromNodeId);
        if (src != nullptr && BuilderGraphReject::isEpochingToolNode (*src))
        {
            o.tPreMs = src->rejectEpochTmin * 1000.0f;
            o.tPostMs = src->rejectEpochTmax * 1000.0f;
            o.applyBaseline = src->rejectEpochBaselineOn;
            o.baselineStartMs = src->rejectEpochBaselineBmin * 1000.0f;
            o.baselineEndMs = src->rejectEpochBaselineBmax * 1000.0f;
        }
    }

    return o;
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphEpochingMonitor::paramsRows (
    const BuilderGraph::Node& node,
    const BuilderGraph* graph)
{
    const auto o = renderOptionsForNode (node, graph);
    const bool linked = windowLinkedFromEpoching (node, graph);
    static const char* cmap[] = { "Red-Blue", "Jet" };
    static const char* sort[] = { "Order", "By peak" };

    juce::String windowVal = juce::String ((int) std::lround (o.tPreMs)) + " .. "
                             + juce::String ((int) std::lround (o.tPostMs)) + " ms";
    if (linked)
        windowVal += " (Epoching)";

    return {
        { paramLabel (eiWindowParamIndex), windowVal },
        { paramLabel (eiChannelsParamIndex), o.allChannels ? "All" : "Single" },
        { paramLabel (eiChannelIndexParamIndex), juce::String (o.channelIndex + 1) },
        { paramLabel (eiColormapParamIndex), cmap[o.colormapIndex] },
        { paramLabel (eiScaleParamIndex), o.symmetricScale ? "Symmetric" : "Full" },
        { paramLabel (eiSortParamIndex), sort[o.sortTrialsIndex] },
        { paramLabel (eiMeanRowParamIndex),
          o.showMeanRow ? BuilderStrings::trialMapOn() : BuilderStrings::trialMapOff() },
    };
}

juce::String BuilderGraphEpochingMonitor::paramLabel (int paramIndex)
{
    static const char* labels[] = {
        "Window", "Channels", "Channel", "Colormap", "Scale", "Sort", "Mean row"
    };
    return labels[juce::jlimit (0, eiLastParamIndex, paramIndex)];
}

bool BuilderGraphEpochingMonitor::paramIsToggle (int paramIndex)
{
    return paramIndex == eiMeanRowParamIndex;
}

bool BuilderGraphEpochingMonitor::paramIsDropdown (int paramIndex)
{
    return paramIndex == eiChannelsParamIndex || paramIndex == eiColormapParamIndex
           || paramIndex == eiScaleParamIndex || paramIndex == eiSortParamIndex;
}

juce::Rectangle<int> BuilderGraphEpochingMonitor::toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult BuilderGraphEpochingMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                             juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isEpochingMonitorToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= eiLastParamIndex; ++paramIndex)
    {
        if (paramIsToggle (paramIndex))
        {
            if (toggleBounds (node, paramIndex).contains (p))
            {
                result.paramIndex = paramIndex;
                result.kind = BuilderGraph::NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, paramIsDropdown (paramIndex)))


            return result;
    }
    return result;
}

void BuilderGraphEpochingMonitor::stepParam (BuilderGraph::Node& node, int paramIndex, bool next)
{
    switch (paramIndex)
    {
        case eiWindowParamIndex:
            if (next)
            {
                node.toolInstance.freqLow = juce::jmin (0.0f, node.toolInstance.freqLow + 50.0f);
                node.toolInstance.freqHigh = node.toolInstance.freqHigh + 50.0f;
            }
            else
            {
                node.toolInstance.freqLow = node.toolInstance.freqLow - 50.0f;
                node.toolInstance.freqHigh = juce::jmax (node.toolInstance.freqLow + 100.0f,
                                                         node.toolInstance.freqHigh - 50.0f);
            }
            break;
        case eiChannelsParamIndex:
            node.toolInstance.linked = ! node.toolInstance.linked;
            break;
        case eiChannelIndexParamIndex:
            node.toolInstance.harmonics = (float) juce::jmax (0, (int) std::lround (node.toolInstance.harmonics)
                                                                    + (next ? 1 : -1));
            break;
        case eiColormapParamIndex:
            node.toolInstance.orderLow = (float) (((int) std::lround (node.toolInstance.orderLow) + (next ? 1 : 3)) % 2);
            break;
        case eiScaleParamIndex:
            node.toolInstance.solo = ! node.toolInstance.solo;
            break;
        case eiSortParamIndex:
            node.toolInstance.gain = (float) (((int) std::lround (node.toolInstance.gain) + (next ? 1 : 3)) % 2);
            break;
        case eiMeanRowParamIndex:
            node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
            break;
        default:
            break;
    }
    syncEpochingMonitorNodeState (node);
}
