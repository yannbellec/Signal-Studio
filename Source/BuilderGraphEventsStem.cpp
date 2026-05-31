#include "BuilderGraphEventsStem.h"

bool BuilderGraphEventsStem::isEventsStemMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("EVENTS STEM MONITOR")
        || node.builtinId.equalsIgnoreCase ("EVENTS_STEM_MONITOR")
        || node.builtinId.equalsIgnoreCase ("STEM PLOT")
        || node.builtinId.equalsIgnoreCase ("EVENT STEM"))
        return true;
    if (node.toolInstance.name.equalsIgnoreCase ("EVENTS STEM MONITOR")
        || node.toolInstance.name.containsIgnoreCase ("STEM PLOT")
        || node.toolInstance.name.containsIgnoreCase ("STEM MONITOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("EventsStemMonitor"))
        return true;
    if (node.sbuilderPath.containsIgnoreCase ("events-stem")
        || node.sbuilderPath.containsIgnoreCase ("stem-monitor")
        || node.sbuilderPath.containsIgnoreCase ("viewers/events/"))
        return true;
    return false;
}

BuilderEventsStemRenderer::RenderOptions BuilderGraphEventsStem::renderOptionsForNode (
    const BuilderGraph::Node& node)
{
    BuilderEventsStemRenderer::RenderOptions opts;
    opts.showEventLabels = node.toolInstance.solo;
    return opts;
}

void BuilderGraphEventsStem::syncEventsStemMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isEventsStemMonitorToolNode (node))
        return;

    if (node.builtinId.isEmpty())
        node.builtinId = "EVENTS STEM MONITOR";
    node.toolInstance.name = "EVENTS STEM MONITOR";
    if (node.toolInstance.filterType.isEmpty())
        node.toolInstance.filterType = "EventsStemMonitor";
    if (node.toolInstance.order <= 0)
        node.toolInstance.order = 1;
}
