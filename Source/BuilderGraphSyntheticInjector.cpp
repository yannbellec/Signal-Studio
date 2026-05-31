#include "BuilderGraphSyntheticInjector.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphSyntheticInjector
{
namespace
{
constexpr int kTrialCount = 0;
constexpr int kRatio = 1;
constexpr int kBalance = 2;
constexpr int kLast = 2;
} // namespace

bool isSyntheticInjectorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SYNTHETIC DATA INJECTOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlSyntheticInjector"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Synthetic Data"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("synthetic-injector");
}

bool acceptsGeneratorModelInput (const BuilderGraph::Node& node) { return isSyntheticInjectorToolNode (node); }
bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isSyntheticInjectorToolNode (node); }
bool canEmitMlDataOut (const BuilderGraph::Node& node) { return isSyntheticInjectorToolNode (node); }
int mlDataOutPortCount (const BuilderGraph::Node&) { return 2; }

juce::String mlDataOutPortLabel (const int portIndex)
{
    return portIndex == 0 ? "AUGMENTED" : "SYNTHETIC";
}

void syncSyntheticInjectorNodeState (BuilderGraph::Node& node)
{
    if (! isSyntheticInjectorToolNode (node))
        return;
    node.builtinId = "SYNTHETIC DATA INJECTOR";
    node.toolInstance.name = "Synthetic Data Injector";
    node.toolInstance.filterType = "DlSyntheticInjector";
    node.genTargetTrialCount = juce::jmax (100, node.genTargetTrialCount);
    node.genSyntheticRealRatio = juce::jlimit (0.0f, 10.0f, node.genSyntheticRealRatio);
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isSyntheticInjectorToolNode (node))
        return {};
    return {
        { paramLabel (kTrialCount), juce::String (node.genTargetTrialCount) },
        { paramLabel (kRatio), juce::String (node.genSyntheticRealRatio, 1) + ":1" },
        { paramLabel (kBalance), node.genClassBalancing ? "On" : "Off" },
    };
}

int paramRowCount (const BuilderGraph::Node& node) { return isSyntheticInjectorToolNode (node) ? kLast + 1 : 0; }

juce::String paramLabel (const int i)
{
    if (i == kTrialCount) return "Target Trial Count";
    if (i == kRatio) return "Synthetic-to-Real Ratio";
    if (i == kBalance) return "Class Balancing";
    return {};
}

bool paramIsToggle (const int i) { return i == kBalance; }
bool paramSliderEnabled (const int i) { return i == kRatio; }
bool paramIsTextField (const int i) { return i == kTrialCount; }

float sliderNormalised (const BuilderGraph::Node& node, const int i)
{
    if (i == kRatio) return node.genSyntheticRealRatio / 10.0f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int i, const float t)
{
    if (i == kRatio) node.genSyntheticRealRatio = juce::jlimit (0.0f, 10.0f, t * 10.0f);
    node.genAugmentedManifestPath.clear();
    node.genSyntheticManifestPath.clear();
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (paramIndex == kBalance)
        node.genClassBalancing = ! node.genClassBalancing;
    else if (paramIndex == kTrialCount)
        node.genTargetTrialCount = next ? node.genTargetTrialCount + 500 : juce::jmax (100, node.genTargetTrialCount - 500);
    node.genAugmentedManifestPath.clear();
    node.genSyntheticManifestPath.clear();
    juce::ignoreUnused (next);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isSyntheticInjectorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLast; ++i)
    {
        if (paramIsToggle (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
        if (paramSliderEnabled (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (paramIsTextField (i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::stepperNext;
            return hit;
        }
    }
    return hit;
}

juce::Point<int> generatorModelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 2, 2, recording));
}
juce::Point<int> realDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, BuilderGraphMlPorts::computeBand (node, 2, 2, recording));
}
juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, const int portIndex, const Recording* recording)
{
    return BuilderGraphMlPorts::rightPortAtRow (node, juce::jlimit (0, 1, portIndex), BuilderGraphMlPorts::computeBand (node, 1, 2, recording));
}
} // namespace BuilderGraphSyntheticInjector
