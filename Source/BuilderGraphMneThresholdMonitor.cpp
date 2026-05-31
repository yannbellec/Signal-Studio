#include "BuilderParamUi.h"
#include "BuilderGraphMneThresholdMonitor.h"
#include "BuilderGraphReject.h"
#include "BuilderStrings.h"

bool BuilderGraphMneThresholdMonitor::isMneThresholdMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("MNE THRESHOLD VIEW")
        || node.builtinId.equalsIgnoreCase ("THRESHOLD RAW VIEW")
        || node.builtinId.equalsIgnoreCase ("BAD RAW MONITOR"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("THRESHOLD VIEW")
        || node.toolInstance.name.containsIgnoreCase ("BAD RAW")
        || node.toolInstance.name.containsIgnoreCase ("RAW VIEWER"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("mne-threshold-monitor")
        || node.sbuilderPath.containsIgnoreCase ("threshold-raw"))
        return true;
    return false;
}

int BuilderGraphMneThresholdMonitor::mneThresholdMonitorPlotAreaHeight() { return 176; }

int BuilderGraphMneThresholdMonitor::mneThresholdMonitorParamRowCount() { return thLastParamIndex + 1; }

int BuilderGraphMneThresholdMonitor::mneThresholdMonitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < mneThresholdMonitorParamRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int BuilderGraphMneThresholdMonitor::mneThresholdMonitorBodyPlotHeight (const BuilderGraph::Node& node)
{
    return mneThresholdMonitorParamsPixelHeight (node) + mneThresholdMonitorPlotAreaHeight();
}

void BuilderGraphMneThresholdMonitor::syncMneThresholdMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isMneThresholdMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "MNE THRESHOLD VIEW";
    node.toolInstance.name = "MNE THRESHOLD VIEW";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "MneThresholdMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    node.toolInstance.orderLow = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.orderLow));
    node.toolInstance.gain = (float) juce::jmax (0, (int) std::lround (node.toolInstance.gain));
    node.toolInstance.harmonics = (float) juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
}

BuilderMneThresholdMonitorRenderer::RenderOptions BuilderGraphMneThresholdMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node,
    const BuilderGraph* graph,
    const BuilderThresholdMonitorData& data)
{
    BuilderMneThresholdMonitorRenderer::RenderOptions o;
    o.inspectMode = (BuilderMneThresholdMonitorRenderer::InspectMode) juce::jlimit (
        0, 2, (int) std::lround (node.toolInstance.orderLow));
    o.epochIndex = juce::jmax (0, (int) std::lround (node.toolInstance.gain));
    o.channelIndex = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
    o.tminSec = data.tminSec;
    o.tmaxSec = data.tmaxSec;

    if (graph != nullptr && node.viewInputFromNodeId >= 0)
    {
        int upstreamId = node.viewInputFromNodeId;
        for (int hop = 0; hop < 24; ++hop)
        {
            const auto* src = graph->findNode (upstreamId);
            if (src == nullptr)
                break;
            if (BuilderGraphReject::isEpochingToolNode (*src))
            {
                o.tminSec = src->rejectEpochTmin;
                o.tmaxSec = src->rejectEpochTmax;
                break;
            }
            if (src->inputFromNodeId < 0)
                break;
            upstreamId = src->inputFromNodeId;
        }
    }

    const int nEp = (int) data.epochOnsetsSec.size();
    if (nEp > 0)
        o.epochIndex = juce::jlimit (0, nEp - 1, o.epochIndex);

    if (graph != nullptr && node.viewInputFromNodeId >= 0)
    {
        if (const auto* src = graph->findNode (node.viewInputFromNodeId))
        {
            if (BuilderGraphReject::isMneThresholdRejectToolNode (*src))
            {
                o.peakRejectUv = BuilderGraphReject::peakEegUv (*src);
                o.flatRejectUv = BuilderGraphReject::flatEegUv (*src);
            }
        }
        const int eegId = graph->findEegNodeIdUpstream (node.viewInputFromNodeId);
        if (eegId >= 0)
            if (const auto* eeg = graph->findNode (eegId))
                if (eeg->recordingIndex >= 0)
                    o.channelIndex = juce::jlimit (0, 127, o.channelIndex);
    }
    return o;
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphMneThresholdMonitor::paramsRows (
    const BuilderGraph::Node& node,
    const BuilderThresholdMonitorData* data)
{
    static const char* views[] = { "Continuous", "Epoch", "Channel" };
    const int viewIdx = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.orderLow));
    const int ep = juce::jmax (0, (int) std::lround (node.toolInstance.gain));
    const int ch = juce::jmax (0, (int) std::lround (node.toolInstance.harmonics));
    juce::String epVal = juce::String (ep + 1);
    if (data != nullptr && ! data->epochOnsetsSec.empty())
        epVal += " / " + juce::String (data->epochOnsetsSec.size());
    juce::String chVal = juce::String (ch + 1);
    return {
        { paramLabel (thViewParamIndex), views[viewIdx] },
        { paramLabel (thEpochParamIndex), epVal },
        { paramLabel (thChannelParamIndex), chVal },
    };
}

juce::String BuilderGraphMneThresholdMonitor::paramLabel (int paramIndex)
{
    static const char* labels[] = { "View", "Epoch", "Channel" };
    return labels[juce::jlimit (0, thLastParamIndex, paramIndex)];
}

bool BuilderGraphMneThresholdMonitor::paramIsToggle (int) { return false; }

bool BuilderGraphMneThresholdMonitor::paramIsDropdown (int paramIndex)
{
    return paramIndex == thViewParamIndex;
}

juce::Rectangle<int> BuilderGraphMneThresholdMonitor::toggleBounds (const BuilderGraph::Node&, int)
{
    return {};
}

BuilderGraph::NotchParamHitResult BuilderGraphMneThresholdMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                                 juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isMneThresholdMonitorToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= thLastParamIndex; ++paramIndex)
    {
        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, paramIsDropdown (paramIndex)))

            return result;
    }
    return result;
}

void BuilderGraphMneThresholdMonitor::stepParam (BuilderGraph::Node& node,
                                                 const int paramIndex,
                                                 const bool next,
                                                 const BuilderThresholdMonitorData* data)
{
    const int nEp = data != nullptr ? (int) data->epochOnsetsSec.size() : 9999;
    const int maxCh = 63;

    switch (paramIndex)
    {
        case thViewParamIndex:
            break;
        case thEpochParamIndex:
            node.toolInstance.gain = (float) juce::jlimit (0, juce::jmax (0, nEp - 1),
                                                            (int) std::lround (node.toolInstance.gain)
                                                                + (next ? 1 : -1));
            break;
        case thChannelParamIndex:
            node.toolInstance.harmonics = (float) juce::jlimit (
                0, maxCh, (int) std::lround (node.toolInstance.harmonics) + (next ? 1 : -1));
            break;
        default:
            break;
    }
    syncMneThresholdMonitorNodeState (node);
}

void BuilderGraphMneThresholdMonitor::setInspectViewByIndex (BuilderGraph::Node& node, const int viewIndex)
{
    node.toolInstance.orderLow = (float) juce::jlimit (0, 2, viewIndex);
    syncMneThresholdMonitorNodeState (node);
}
