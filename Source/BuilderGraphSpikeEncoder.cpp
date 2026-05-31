#include "BuilderGraphSpikeEncoder.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphSpikeEncoder
{
namespace
{
constexpr int kEncodingIndex = 0;
constexpr int kTimeStepIndex = 1;
constexpr int kThresholdIndex = 2;
constexpr int kLastIndex = 2;

const char* kEncodings[] = { "Rate Coding", "Delta Modulation", "Latency Coding" };
constexpr int kEncodingCount = 3;
const char* kEncodingKeys[] = { "rate", "delta", "latency" };
const float kTimeStepsMs[] = { 0.5f, 1.0f, 2.0f, 4.0f };
constexpr int kTimeStepCount = 4;
} // namespace

float timeStepMsFromIndex (const int index)
{
    return kTimeStepsMs[juce::jlimit (0, kTimeStepCount - 1, index)];
}

bool isSpikeEncoderToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("SPIKE ENCODER"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("DlSpikeEncoder"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Spike Encoder"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("spike-encoder");
}

bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isSpikeEncoderToolNode (node); }
bool canEmitMlSpikesOut (const BuilderGraph::Node& node) { return isSpikeEncoderToolNode (node); }

void syncSpikeEncoderNodeState (BuilderGraph::Node& node)
{
    if (! isSpikeEncoderToolNode (node))
        return;
    node.builtinId = "SPIKE ENCODER";
    node.toolInstance.name = "Spike Encoder";
    node.toolInstance.filterType = "DlSpikeEncoder";
    node.snnEncodingMethod = juce::jlimit (0, kEncodingCount - 1, node.snnEncodingMethod);
    node.snnTimeStepIndex = juce::jlimit (0, kTimeStepCount - 1, node.snnTimeStepIndex);
    node.snnFiringThreshold = juce::jlimit (0.05f, 2.0f, node.snnFiringThreshold);
}

int paramRowCount (const BuilderGraph::Node& node) { return isSpikeEncoderToolNode (node) ? kLastIndex + 1 : 0; }

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isSpikeEncoderToolNode (node))
        return {};
    return {
        { paramLabel (kEncodingIndex), kEncodings[juce::jlimit (0, kEncodingCount - 1, node.snnEncodingMethod)] },
        { paramLabel (kTimeStepIndex), juce::String (timeStepMsFromIndex (node.snnTimeStepIndex), 1) + " ms" },
        { paramLabel (kThresholdIndex), juce::String (node.snnFiringThreshold, 2) },
    };
}

juce::String paramLabel (const int i)
{
    if (i == kEncodingIndex)
        return "Encoding Method";
    if (i == kTimeStepIndex)
        return "Time Step";
    if (i == kThresholdIndex)
        return "Firing Threshold";
    return {};
}

bool paramIsCycle (const int i) { return i == kEncodingIndex; }
bool paramSliderEnabled (const int i) { return i == kTimeStepIndex || i == kThresholdIndex; }

float sliderNormalised (const BuilderGraph::Node& node, const int i)
{
    if (i == kTimeStepIndex)
        return (float) node.snnTimeStepIndex / (float) juce::jmax (1, kTimeStepCount - 1);
    if (i == kThresholdIndex)
        return (node.snnFiringThreshold - 0.05f) / 1.95f;
    return 0.5f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int i, const float t)
{
    if (i == kTimeStepIndex)
        node.snnTimeStepIndex = (int) std::lround (juce::jlimit (0.0f, 1.0f, t) * (float) (kTimeStepCount - 1));
    else if (i == kThresholdIndex)
        node.snnFiringThreshold = 0.05f + juce::jlimit (0.0f, 1.0f, t) * 1.95f;
    node.snnSpikesManifestPath.clear();
}

void stepParam (BuilderGraph::Node& node, const int i, const bool next)
{
    if (i == kEncodingIndex)
        node.snnEncodingMethod = next ? (node.snnEncodingMethod + 1) % kEncodingCount
                                      : (node.snnEncodingMethod + kEncodingCount - 1) % kEncodingCount;
    node.snnSpikesManifestPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isSpikeEncoderToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLastIndex; ++i)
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
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, BuilderGraphMlPorts::computeBand (node, 1, 1, recording));
}

juce::Point<int> spikesOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, 1, 1, recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 0, band);
}

juce::String encodingKeyForNode (const BuilderGraph::Node& node)
{
    return kEncodingKeys[juce::jlimit (0, kEncodingCount - 1, node.snnEncodingMethod)];
}

juce::String linkBlockedReasonData (const BuilderGraph& graph, const int targetId, const int sourceId,
                                    const int sourceOutPort)
{
    juce::ignoreUnused (graph, sourceOutPort);
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDataInput (*target))
        return "Target has no DATA IN.";
    if (BuilderGraphDl::cardKind (*src) != BuilderGraphDl::CardKind::epochsTensorizer)
        return "Spike Encoder DATA IN expects Epochs Tensorizer.";
    return {};
}
} // namespace BuilderGraphSpikeEncoder
