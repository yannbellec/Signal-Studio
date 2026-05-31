#include "BuilderGraphAutoRejectMonitor.h"
#include "BuilderStrings.h"

bool BuilderGraphAutoRejectMonitor::isAutoRejectLogMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("REJECT LOG")
        || node.builtinId.equalsIgnoreCase ("REJECT LOG MATRIX")
        || node.builtinId.equalsIgnoreCase ("AUTOREJECT LOG"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("REJECT LOG")
        || node.toolInstance.name.containsIgnoreCase ("MATRICE REJET"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("reject-log")
        || node.sbuilderPath.containsIgnoreCase ("autoreject-log"))
        return true;
    return false;
}

int BuilderGraphAutoRejectMonitor::autoRejectLogParamRowCount() { return rlLastParamIndex + 1; }

int BuilderGraphAutoRejectMonitor::autoRejectLogParamsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < autoRejectLogParamRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

void BuilderGraphAutoRejectMonitor::syncAutoRejectLogMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isAutoRejectLogMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "REJECT LOG";
    node.toolInstance.name = "REJECT LOG";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "AutoRejectLogMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
    node.toolInstance.zeroPhase = true;
}

BuilderRejectLogRenderer::RenderOptions BuilderGraphAutoRejectMonitor::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderRejectLogRenderer::RenderOptions o;
    o.showChannelNames = node.toolInstance.zeroPhase;
    return o;
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphAutoRejectMonitor::paramsRows (
    const BuilderGraph::Node& node)
{
    const auto o = renderOptionsForNode (node);
    return {
        { paramLabel (rlNamesParamIndex),
          o.showChannelNames ? BuilderStrings::trialMapOn() : BuilderStrings::trialMapOff() },
    };
}

juce::String BuilderGraphAutoRejectMonitor::paramLabel (int paramIndex)
{
    static const char* labels[] = { "Ch names" };
    return labels[juce::jlimit (0, rlLastParamIndex, paramIndex)];
}

bool BuilderGraphAutoRejectMonitor::paramIsToggle (int paramIndex)
{
    return paramIndex == rlNamesParamIndex;
}

bool BuilderGraphAutoRejectMonitor::paramIsDropdown (int paramIndex)
{
    juce::ignoreUnused (paramIndex);
    return false;
}

juce::Rectangle<int> BuilderGraphAutoRejectMonitor::toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult BuilderGraphAutoRejectMonitor::findParamHit (const BuilderGraph::Node& node,
                                                                               juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isAutoRejectLogMonitorToolNode (node) || node.collapsed)
        return result;

    if (paramIsToggle (rlNamesParamIndex) && toggleBounds (node, rlNamesParamIndex).contains (p))
    {
        result.paramIndex = rlNamesParamIndex;
        result.kind = BuilderGraph::NotchParamHitKind::toggle;
    }
    return result;
}

void BuilderGraphAutoRejectMonitor::stepParam (BuilderGraph::Node& node, int paramIndex, bool next)
{
    juce::ignoreUnused (next);
    if (paramIndex == rlNamesParamIndex)
        node.toolInstance.zeroPhase = ! node.toolInstance.zeroPhase;
    syncAutoRejectLogMonitorNodeState (node);
}
