#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphDomainSplitter
{
namespace
{
constexpr int kTargetSubjectIndex = 0;
constexpr int kTargetLabelRatioIndex = 1;
constexpr int kLastParamIndex = 1;
constexpr int kMaxSubjects = 12;
} // namespace

bool isDomainSplitterToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("DOMAIN SPLITTER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlDomainSplitter"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Domain Splitter"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("domain-splitter");
}

bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isDomainSplitterToolNode (node); }
bool canEmitMlDataOut (const BuilderGraph::Node& node) { return isDomainSplitterToolNode (node); }
int mlDataOutPortCount (const BuilderGraph::Node&) { return 2; }

juce::String mlDataOutPortLabel (const int portIndex)
{
    return portIndex == 0 ? "SOURCE" : "TARGET";
}

void syncDomainSplitterNodeState (BuilderGraph::Node& node)
{
    if (! isDomainSplitterToolNode (node))
        return;
    node.builtinId = "DOMAIN SPLITTER";
    node.toolInstance.name = "Domain Splitter";
    node.toolInstance.filterType = "DlDomainSplitter";
    node.daTargetSubjectIndex = juce::jlimit (0, kMaxSubjects - 1, node.daTargetSubjectIndex);
    node.daTargetLabelRatio = juce::jlimit (0.0f, 1.0f, node.daTargetLabelRatio);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isDomainSplitterToolNode (node))
        return {};
    return {
        { paramLabel (kTargetSubjectIndex), "Subject " + juce::String (node.daTargetSubjectIndex) },
        { paramLabel (kTargetLabelRatioIndex),
          juce::String ((int) std::lround (node.daTargetLabelRatio * 100.0f)) + "%" },
    };
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isDomainSplitterToolNode (node) ? kLastParamIndex + 1 : 0;
}

juce::String paramLabel (const int paramIndex)
{
    if (paramIndex == kTargetSubjectIndex)
        return "Target Subject ID";
    if (paramIndex == kTargetLabelRatioIndex)
        return "Target Label Ratio";
    return {};
}

bool paramIsCycle (const int paramIndex) { return paramIndex == kTargetSubjectIndex; }
bool paramSliderEnabled (const int paramIndex) { return paramIndex == kTargetLabelRatioIndex; }

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == kTargetLabelRatioIndex)
        return node.daTargetLabelRatio;
    return 0.0f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (paramIndex == kTargetLabelRatioIndex)
        node.daTargetLabelRatio = juce::jlimit (0.0f, 1.0f, t);
    node.daSourceManifestPath.clear();
    node.daTargetManifestPath.clear();
    node.mlArtifactPath.clear();
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kTargetSubjectIndex)
        node.daTargetSubjectIndex = next ? (node.daTargetSubjectIndex + 1) % kMaxSubjects
                                         : (node.daTargetSubjectIndex + kMaxSubjects - 1) % kMaxSubjects;
    node.daSourceManifestPath.clear();
    node.daTargetManifestPath.clear();
    node.mlArtifactPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isDomainSplitterToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLastParamIndex; ++i)
    {
        if (paramSliderEnabled (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (paramIsCycle (i) && BuilderParamUi::tryAssignParamControlHit (hit, node, i, p, true))
            return hit;
    }
    return hit;
}

juce::Point<int> dataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 1, 2, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}

juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, const int portIndex, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 1, 2, recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, juce::jlimit (0, 1, portIndex), band);
}

juce::String linkBlockedReasonData (const BuilderGraph& graph, const int targetId, const int sourceId, const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDataInput (*target))
        return "Target has no DATA IN.";
    if (! BuilderGraphDl::canEmitMlDataOut (*src) && ! canEmitMlDataOut (*src))
        return "Source has no DATA OUT.";
    if (sourceOutPort < 0 || sourceOutPort >= 1)
        return "Tensorizer DATA OUT is port 0.";
    juce::ignoreUnused (sourceOutPort);
    return {};
}
} // namespace BuilderGraphDomainSplitter
