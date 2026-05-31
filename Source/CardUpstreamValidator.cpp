#include "CardUpstreamValidator.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphSnn.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphTransferLearning.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphSyntheticInjector.h"

namespace CardUpstreamValidator
{
namespace
{
bool epochsImplicitInput (const CardManifest& manifest)
{
    const auto ports = manifest.portsObject();
    if (ports.isObject())
        return (bool) ports.getProperty ("epochs_implicit", false);
    return false;
}

juce::File artifactForNode (const BuilderGraph::Node& node)
{
    if (node.mlArtifactPath.isNotEmpty())
        return juce::File (node.mlArtifactPath);
    return {};
}

juce::File dataManifest (const BuilderGraph& graph, const int nodeId, const int port)
{
    if (const auto* n = graph.findNode (nodeId))
    {
        if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*n))
        {
            if (port == 0 && n->daSourceManifestPath.isNotEmpty())
                return juce::File (n->daSourceManifestPath);
            if (port == 1 && n->daTargetManifestPath.isNotEmpty())
                return juce::File (n->daTargetManifestPath);
        }
        if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*n))
        {
            if (port == 0 && n->genAugmentedManifestPath.isNotEmpty())
                return juce::File (n->genAugmentedManifestPath);
            if (port == 1 && n->genSyntheticManifestPath.isNotEmpty())
                return juce::File (n->genSyntheticManifestPath);
        }
    }
    return artifactForNode (*graph.findNode (nodeId));
}

juce::File resolveModelManifest (const BuilderGraph& graph, const int modelNodeId, const juce::File& workDir)
{
    juce::File m = artifactForNode (*graph.findNode (modelNodeId));
    if (m.existsAsFile())
        return m;

    const auto* src = graph.findNode (modelNodeId);
    if (src == nullptr)
        return {};

    if (BuilderGraphSvm::isSvmToolNode (*src) && src->svmModelSpecJsonPath.isNotEmpty())
        return juce::File (src->svmModelSpecJsonPath);
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (*src) && src->riemannModelSpecJsonPath.isNotEmpty())
        return juce::File (src->riemannModelSpecJsonPath);
    if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*src) && src->fbcspModelSpecJsonPath.isNotEmpty())
        return juce::File (src->fbcspModelSpecJsonPath);
    if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*src) && src->xdawnClassifierSpecJsonPath.isNotEmpty())
        return juce::File (src->xdawnClassifierSpecJsonPath);
    if (src->aeModelSpecJsonPath.isNotEmpty())
        return juce::File (src->aeModelSpecJsonPath);
    if (src->snnModelSpecJsonPath.isNotEmpty())
        return juce::File (src->snnModelSpecJsonPath);
    if (src->eegNetModelSpecJsonPath.isNotEmpty())
        return juce::File (src->eegNetModelSpecJsonPath);

    juce::ignoreUnused (workDir);
    return {};
}

bool isOptionalInputPort (const CardManifest& manifest,
                          const juce::String& portKey,
                          const BuilderGraph& graph,
                          const BuilderGraph::Node& node)
{
    if (portKey == "data_in" && manifest.legacyStep == "neural_net_predict")
    {
        if (node.mlSpikesInputFromNodeId >= 0)
            return true;
        if (node.modelInputFromNodeId >= 0)
        {
            if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            {
                if (BuilderGraphSnn::isSnnArchitectureToolNode (*src))
                    return true;
                if (src->snnModelSpecJsonPath.isNotEmpty())
                    return true;
            }
        }
    }
    if (portKey == "spikes_in")
    {
        if (node.modelInputFromNodeId < 0)
            return true;
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            return ! BuilderGraphSnn::isSnnArchitectureToolNode (*src);
        return true;
    }
    if (portKey == "graph_in")
    {
        if (node.modelInputFromNodeId < 0)
            return true;
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            return ! BuilderGraphGnn::isGnnArchitectureToolNode (*src);
        return true;
    }
    if (portKey == "domain_target_data_in")
    {
        if (node.modelInputFromNodeId < 0)
            return true;
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            return ! BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (*src);
        return true;
    }
    if (portKey == "synthetic_data_in" || portKey == "hist_in")
        return true;
    if (portKey == "pred_in" || portKey == "truth_in")
        return true;
    juce::ignoreUnused (manifest);
    return false;
}

juce::String hintForMissingPort (const CardManifest& manifest, const juce::String& portKey)
{
    const auto name = manifest.displayName.isNotEmpty() ? manifest.displayName : manifest.id;
    const auto step = manifest.legacyStep;

    if (portKey == "data_in")
    {
        if (step == "model_predict" || step == "neural_net_predict")
            return name + ": connect DATA IN (X test from Standard Scaler or Train/Test Split port X te).";
        if (step == "model_fit" || step == "neural_net_fit")
            return name + ": connect DATA IN (X train from Split or Scaler).";
        if (step == "standard_scaler")
            return name + ": connect DATA IN (X train from Train/Test Split).";
        if (step == "train_test_split")
            return name + ": connect DATA IN (features from Bandpower / Tensorizer / etc.).";
        return name + ": DATA IN not connected.";
    }
    if (portKey == "target_in")
    {
        if (step == "train_test_split")
            return name + ": connect TARGET IN (Label Extractor TARGET OUT).";
        if (step == "model_fit" || step == "neural_net_fit")
            return name + ": connect TARGET IN (y train from Train/Test Split).";
        return name + ": TARGET IN not connected.";
    }
    if (portKey == "model_in")
        return name + ": connect MODEL IN (classifier spec or Model Fit / Neural Net Fit MODEL OUT).";
    if (portKey == "test_data_in")
        return name + ": connect TEST DATA IN (X test from Split or Scaler).";
    return name + ": required input port '" + portKey + "' not connected.";
}

juce::String validatePortConnection (const CardManifest& manifest,
                                     const juce::String& portKey,
                                     const int connNodeId,
                                     const BuilderGraph& graph,
                                     const BuilderGraph::Node& node,
                                     const juce::File& workDir,
                                     const std::function<juce::File()>& resolveManifest)
{
    if (! manifest.portEnabled (portKey))
        return {};
    if (epochsImplicitInput (manifest) && portKey == "data_in")
        return {};
    if (isOptionalInputPort (manifest, portKey, graph, node))
        return {};

    if (connNodeId < 0)
        return hintForMissingPort (manifest, portKey);

    const auto m = resolveManifest();
    if (! m.existsAsFile())
    {
        const auto name = manifest.displayName.isNotEmpty() ? manifest.displayName : manifest.id;
        return name + ": upstream on '" + portKey + "' not executed yet — run upstream cards first.";
    }
    juce::ignoreUnused (workDir);
    return {};
}

juce::String validateConnections (const BuilderGraph& graph,
                                  const BuilderGraph::Node& node,
                                  const CardManifest& manifest,
                                  const juce::File& workDir)
{
    if (! manifest.isPython())
        return {};

    juce::String err;
    err = validatePortConnection (manifest, "data_in", node.mlDataInputFromNodeId, graph, node, workDir,
                                    [&]
                                    {
                                        if (node.mlDataInputFromNodeId < 0)
                                            return juce::File {};
                                        return dataManifest (graph, node.mlDataInputFromNodeId, node.mlDataInputSourceOutPort);
                                    });
    if (err.isNotEmpty())
        return err;

    err = validatePortConnection (manifest, "test_data_in", node.mlTestDataInputFromNodeId, graph, node, workDir,
                                  [&] { return dataManifest (graph, node.mlTestDataInputFromNodeId, node.mlTestDataInputSourceOutPort); });
    if (err.isNotEmpty())
        return err;

    err = validatePortConnection (manifest, "target_in", node.mlTargetInputFromNodeId, graph, node, workDir,
                                    [&]
                                    {
                                        if (const auto* up = graph.findNode (node.mlTargetInputFromNodeId))
                                            return artifactForNode (*up);
                                        return juce::File {};
                                    });
    if (err.isNotEmpty())
        return err;

    err = validatePortConnection (manifest, "model_in", node.modelInputFromNodeId, graph, node, workDir,
                                  [&] { return resolveModelManifest (graph, node.modelInputFromNodeId, workDir); });
    if (err.isNotEmpty())
        return err;

    err = validatePortConnection (manifest, "spikes_in", node.mlSpikesInputFromNodeId, graph, node, workDir,
                                    [&] { return artifactForNode (*graph.findNode (node.mlSpikesInputFromNodeId)); });
    if (err.isNotEmpty())
        return err;

    err = validatePortConnection (manifest, "graph_in", node.mlGraphInputFromNodeId, graph, node, workDir,
                                    [&] { return artifactForNode (*graph.findNode (node.mlGraphInputFromNodeId)); });
    if (err.isNotEmpty())
        return err;

    err = validatePortConnection (manifest, "domain_target_data_in", node.mlDomainTargetDataInputFromNodeId, graph, node, workDir,
                                    [&]
                                    {
                                        return dataManifest (graph,
                                                             node.mlDomainTargetDataInputFromNodeId,
                                                             node.mlDomainTargetDataInputSourceOutPort);
                                    });
    if (err.isNotEmpty())
        return err;

    return {};
}

juce::String classLabelFromParams (const juce::var& params, const int index)
{
    if (! params.isObject())
        return {};
    const auto classes = params.getProperty ("classes", juce::var());
    if (classes.isArray() && classes.size() > index)
        return classes[index].toString().trim();
    if (index == 0)
        return params.getProperty ("class0", params.getProperty ("requested_class0", juce::String())).toString().trim();
    return params.getProperty ("class1", params.getProperty ("requested_class1", juce::String())).toString().trim();
}

juce::String validateBinaryClassParams (const CardManifest& manifest, const juce::var& params)
{
    static const juce::StringArray steps { "label_extractor", "bandpower_extractor", "covariance_estimator",
                                             "epochs_vectorizer", "epochs_tensorizer" };
    if (! steps.contains (manifest.legacyStep))
        return {};

    const bool autoFromFile = (bool) params.getProperty ("auto_classes_from_file", false);
    const bool userAuto = (bool) params.getProperty ("user_auto_classes_enabled", false);
    if (autoFromFile || userAuto)
        return {};

    const auto c0 = classLabelFromParams (params, 0);
    const auto c1 = classLabelFromParams (params, 1);
    if (c0.isEmpty() || c1.isEmpty())
    {
        return manifest.displayName + ": Class 0 and Class 1 are required (or enable Auto from file on Label Extractor).";
    }
    return {};
}

juce::String validateParams (const CardManifest& manifest, const juce::var& params)
{
    if (const auto err = validateBinaryClassParams (manifest, params); err.isNotEmpty())
        return err;
    return {};
}
} // namespace

juce::String validateBeforeRun (const BuilderGraph& graph,
                                const BuilderGraph::Node& node,
                                const CardManifest& manifest,
                                const juce::File& workDir,
                                const juce::var& mergedParams)
{
    if (const auto connErr = validateConnections (graph, node, manifest, workDir); connErr.isNotEmpty())
        return connErr;
    if (const auto paramErr = validateParams (manifest, mergedParams); paramErr.isNotEmpty())
        return paramErr;
    return {};
}

} // namespace CardUpstreamValidator
