#include "BuilderWorkflowWiring.h"
#include "BuilderGraphMl.h"

namespace BuilderWorkflowWiring
{
namespace
{
bool wireModel (BuilderGraph& graph,
                const int targetId,
                const int sourceId,
                juce::StringArray& errors,
                const juce::String& label)
{
    if (targetId < 0 || sourceId < 0)
    {
        errors.add (label + ": invalid node id.");
        return false;
    }
    const auto blocked = graph.toolModelLinkBlockedReason (targetId, sourceId);
    if (blocked.isNotEmpty())
    {
        errors.add (label + ": " + blocked);
        return false;
    }
    graph.setNodeModelInput (targetId, sourceId, 0);
    return true;
}

bool wireData (BuilderGraph& graph,
               const int targetId,
               const int sourceId,
               const int sourceOutPort,
               juce::StringArray& errors,
               const juce::String& label)
{
    if (targetId < 0 || sourceId < 0)
    {
        errors.add (label + ": invalid node id.");
        return false;
    }
    const auto blocked = graph.toolMlDataLinkBlockedReason (targetId, sourceId, sourceOutPort);
    if (blocked.isNotEmpty())
    {
        errors.add (label + ": " + blocked);
        return false;
    }
    graph.setNodeMlDataInput (targetId, sourceId, sourceOutPort);
    return true;
}

bool wireTarget (BuilderGraph& graph,
                 const int targetId,
                 const int sourceId,
                 const int sourceOutPort,
                 juce::StringArray& errors,
                 const juce::String& label)
{
    if (targetId < 0 || sourceId < 0)
    {
        errors.add (label + ": invalid node id.");
        return false;
    }
    const auto blocked = graph.toolMlTargetLinkBlockedReason (targetId, sourceId, sourceOutPort);
    if (blocked.isNotEmpty())
    {
        errors.add (label + ": " + blocked);
        return false;
    }
    graph.setNodeMlTargetInput (targetId, sourceId, sourceOutPort);
    return true;
}
} // namespace

void configureDefaultSplitNode (BuilderGraph& graph, const int splitId)
{
    if (auto* splitNode = graph.findNode (splitId))
    {
        splitNode->mlTestSize = 0.2f;
        splitNode->mlShuffle = true;
        BuilderGraphMl::syncNodeState (*splitNode);
    }
}

bool wireSupervisedSplitPredictChain (BuilderGraph& graph,
                                      const int fitId,
                                      const int modelSpecId,
                                      const int splitId,
                                      const int predictId,
                                      juce::StringArray* errors)
{
    juce::StringArray local;
    auto& err = errors != nullptr ? *errors : local;
    bool ok = true;
    ok &= wireModel (graph, fitId, modelSpecId, err, "Fit MODEL IN");
    ok &= wireData (graph, fitId, splitId, 0, err, "Fit DATA IN (X tr)");
    ok &= wireTarget (graph, fitId, splitId, 0, err, "Fit TARGET IN (y tr)");
    ok &= wireModel (graph, predictId, fitId, err, "Predict MODEL IN");
    ok &= wireData (graph, predictId, splitId, 1, err, "Predict DATA IN (X te)");
    return ok;
}

bool wireSupervisedScalerSplitPredictChain (BuilderGraph& graph,
                                            const int fitId,
                                            const int modelSpecId,
                                            const int splitId,
                                            const int scalerId,
                                            const int predictId,
                                            juce::StringArray* errors)
{
    juce::StringArray local;
    auto& err = errors != nullptr ? *errors : local;
    bool ok = true;
    ok &= wireData (graph, scalerId, splitId, 0, err, "Scaler DATA IN (Split X tr)");
    ok &= wireModel (graph, fitId, modelSpecId, err, "Fit MODEL IN");
    ok &= wireData (graph, fitId, scalerId, 0, err, "Fit DATA IN (Scaler X tr)");
    ok &= wireTarget (graph, fitId, splitId, 0, err, "Fit TARGET IN (y tr)");
    ok &= wireModel (graph, predictId, fitId, err, "Predict MODEL IN");
    ok &= wireData (graph, predictId, scalerId, 1, err, "Predict DATA IN (Scaler X te)");
    return ok;
}

void wireEvalMonitorsFromSplitTruth (BuilderGraph& graph,
                                     const int predictId,
                                     const int splitId,
                                     const int cmId,
                                     const int reportId,
                                     const int rocId,
                                     const int predPort,
                                     const int truthTestPort)
{
    if (cmId >= 0)
    {
        graph.setNodeMlPredInput (cmId, predictId, predPort);
        graph.setNodeMlTargetInput (cmId, splitId, truthTestPort);
    }
    if (reportId >= 0)
    {
        graph.setNodeMlPredInput (reportId, predictId, predPort);
        graph.setNodeMlTargetInput (reportId, splitId, truthTestPort);
    }
    if (rocId >= 0)
    {
        graph.setNodeMlPredInput (rocId, predictId, predPort);
        graph.setNodeMlTargetInput (rocId, splitId, truthTestPort);
    }
}

juce::String formatWiringErrors (const juce::StringArray& errors)
{
    if (errors.isEmpty())
        return {};
    return " Wiring issues: " + errors.joinIntoString ("; ") + ".";
}
} // namespace BuilderWorkflowWiring
