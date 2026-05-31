#include "BuilderGraphDomainAlignmentMonitor.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderDomainAlignmentRunner.h"
#include "BuilderParamUi.h"

namespace BuilderGraphDomainAlignmentMonitor
{
namespace
{
constexpr int kModelLink = 0;
constexpr int kSourceLink = 1;
constexpr int kTargetLink = 2;
constexpr int kProjection = 3;
constexpr int kColorize = 4;
constexpr int kLast = 4;

const char* kProjections[] = { "PCA", "UMAP", "t-SNE" };
constexpr int kProjCount = 3;
} // namespace

bool isDomainAlignmentMonitorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("DOMAIN ALIGNMENT MONITOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlDomainAlignmentMonitor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Domain Alignment"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("domain-alignment");
}

bool acceptsModelInput (const BuilderGraph::Node& node) { return isDomainAlignmentMonitorToolNode (node); }
bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isDomainAlignmentMonitorToolNode (node); }
bool acceptsMlDomainTargetDataInput (const BuilderGraph::Node& node) { return isDomainAlignmentMonitorToolNode (node); }

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording*)
{
    return isDomainAlignmentMonitorToolNode (node) ? BuilderGraphMlPorts::stripHeightForRowCount (3) : 0;
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 3, 0, recording));
}
juce::Point<int> sourceDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, BuilderGraphMlPorts::computeBand (node, 3, 0, recording));
}
juce::Point<int> targetDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 2, BuilderGraphMlPorts::computeBand (node, 3, 0, recording));
}

int plotAreaHeight() { return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx; }
int paramRowCount() { return kLast + 1; }

int paramsPixelHeight (const BuilderGraph::Node& node)
{
    int h = 0;
    for (int i = 0; i < paramRowCount(); ++i)
        h += BuilderGraph::paramRowHeightAtIndex (node, i);
    return h;
}

int bodyPlotHeight (const BuilderGraph::Node& node) { return paramsPixelHeight (node) + plotAreaHeight(); }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isDomainAlignmentMonitorToolNode (node))
        return {};
    return {
        { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
        { "SOURCE", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
        { "TARGET", node.mlDomainTargetDataInputFromNodeId >= 0 ? "Linked" : "-" },
        { "Projection", kProjections[juce::jlimit (0, kProjCount - 1, node.daProjectionMethod)] },
        { "Colorize By", node.daColorizeByDomain ? "Patient / Domain" : "Class / Intention" },
    };
}

bool paramIsLinkStatus (const BuilderGraph::Node&, const int i)
{
    return i == kModelLink || i == kSourceLink || i == kTargetLink;
}
bool paramIsCycle (const int i) { return i == kProjection; }
bool paramIsToggle (const int i) { return i == kColorize; }

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kProjection)
        node.daProjectionMethod = next ? (node.daProjectionMethod + 1) % kProjCount
                                       : (node.daProjectionMethod + kProjCount - 1) % kProjCount;
    else if (paramIndex == kColorize)
        node.daColorizeByDomain = ! node.daColorizeByDomain;
    node.daAlignmentMonitorJsonPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isDomainAlignmentMonitorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
        if (paramIsToggle (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

void syncNodeState (BuilderGraph::Node& node)
{
    if (! isDomainAlignmentMonitorToolNode (node))
        return;
    node.builtinId = "DOMAIN ALIGNMENT MONITOR";
    node.toolInstance.name = "Domain Alignment Monitor";
    node.toolInstance.filterType = "DlDomainAlignmentMonitor";
}

juce::File monitorJsonFile (const BuilderGraph::Node& node)
{
    if (node.daAlignmentMonitorJsonPath.isNotEmpty())
        return juce::File (node.daAlignmentMonitorJsonPath);
    return {};
}

bool ensurePlotArtifacts (const BuilderGraph& graph, BuilderGraph::Node& node, const int recordingIndex, juce::String& errorOut)
{
    return BuilderDomainAlignmentRunner::runMonitor (graph, node, recordingIndex, errorOut);
}
} // namespace BuilderGraphDomainAlignmentMonitor
