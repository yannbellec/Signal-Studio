#include "BuilderGraphPersistence.h"
#include "BuilderGraphMl.h"
#include "BuilderToolLibrary.h"
#include "CardGraphSync.h"

namespace BuilderGraphPersistence
{
namespace
{
juce::String kindToString (BuilderGraph::NodeKind kind)
{
    switch (kind)
    {
        case BuilderGraph::NodeKind::dataset: return "dataset";
        case BuilderGraph::NodeKind::tool:    return "tool";
        default:                              return "eeg";
    }
}

BuilderGraph::NodeKind kindFromString (const juce::String& s)
{
    if (s.equalsIgnoreCase ("dataset"))
        return BuilderGraph::NodeKind::dataset;
    if (s.equalsIgnoreCase ("tool"))
        return BuilderGraph::NodeKind::tool;
    return BuilderGraph::NodeKind::eeg;
}

juce::String relativeSbuilderPath (const juce::String& path)
{
    if (path.isEmpty())
        return {};
    const juce::File f (path);
    const auto libRoot = BuilderToolLibrary::getDefaultRootDirectory();
    if (f.isAChildOf (libRoot))
        return libRoot.getRelativePathFrom (f);
    return path;
}

juce::String absoluteSbuilderPath (const juce::String& stored)
{
    if (stored.isEmpty())
        return {};
    const juce::File asPath (stored);
    if (juce::File::isAbsolutePath (stored) && asPath.existsAsFile())
        return stored;
    const auto libRoot = BuilderToolLibrary::getDefaultRootDirectory();
    const auto resolved = libRoot.getChildFile (stored);
    if (resolved.existsAsFile())
        return resolved.getFullPathName();
    return stored;
}

void setIfConnected (juce::DynamicObject& o, const char* key, int nodeId)
{
    if (nodeId >= 0)
        o.setProperty (key, nodeId);
}

void setIfNonZeroPort (juce::DynamicObject& o, const char* key, int port)
{
    if (port > 0)
        o.setProperty (key, port);
}

int readConnectedId (const juce::var& obj, const char* key, const int defaultValue = -2)
{
    if (! obj.hasProperty (key))
        return defaultValue;
    return (int) obj.getProperty (key, defaultValue);
}

juce::Point<int> readPosition (const juce::var& obj)
{
    const auto pos = obj.getProperty ("position", juce::var());
    if (pos.isArray() && pos.size() >= 2)
        return { (int) pos[0], (int) pos[1] };
    if (pos.isObject())
        return { (int) pos.getProperty ("x", 0), (int) pos.getProperty ("y", 0) };
    return {};
}

juce::String readParamsJson (const juce::var& obj)
{
    const auto v = obj.getProperty ("paramsJson", juce::var());
    if (v.isString())
        return v.toString();
    if (v.isObject() || v.isArray())
        return juce::JSON::toString (v, false);
    return {};
}

juce::DynamicObject::Ptr toolInstanceToObject (const Recording::ToolInstance& tool)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (tool.name.isNotEmpty())
        o->setProperty ("name", tool.name);
    if (tool.filterType.isNotEmpty())
        o->setProperty ("filterType", tool.filterType);
    if (tool.filterDesign.isNotEmpty())
        o->setProperty ("filterDesign", tool.filterDesign);
    if (tool.order != 0)
        o->setProperty ("order", tool.order);
    if (tool.orderLow != 0)
        o->setProperty ("orderLow", tool.orderLow);
    if (tool.q != 0.0f)
        o->setProperty ("q", tool.q);
    if (tool.value != 0.0)
        o->setProperty ("value", tool.value);
    if (tool.zeroPhase)
        o->setProperty ("zeroPhase", true);
    return o;
}

void applyToolInstanceFromObject (const juce::var& v, Recording::ToolInstance& tool)
{
    if (! v.isObject())
        return;
    tool.name = v.getProperty ("name", tool.name).toString();
    tool.filterType = v.getProperty ("filterType", tool.filterType).toString();
    tool.filterDesign = v.getProperty ("filterDesign", tool.filterDesign).toString();
    tool.order = (int) v.getProperty ("order", tool.order);
    tool.orderLow = (int) v.getProperty ("orderLow", tool.orderLow);
    tool.q = (float) (double) v.getProperty ("q", (double) tool.q);
    tool.value = (double) v.getProperty ("value", tool.value);
    tool.zeroPhase = (bool) v.getProperty ("zeroPhase", tool.zeroPhase);
}

juce::var nodeToVar (const BuilderGraph::Node& node)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    o->setProperty ("id", node.id);
    o->setProperty ("kind", kindToString (node.kind));
    if (node.title.isNotEmpty())
        o->setProperty ("title", node.title);
    o->setProperty ("position", juce::var (juce::Array<juce::var> { node.position.x, node.position.y }));

    if (node.kind == BuilderGraph::NodeKind::eeg)
        o->setProperty ("recordingIndex", node.recordingIndex);
    else if (node.kind == BuilderGraph::NodeKind::dataset)
    {
        o->setProperty ("datasetFolderId", node.datasetFolderId);
        if (node.datasetProcessingMode != 0)
            o->setProperty ("datasetProcessingMode", node.datasetProcessingMode);
    }
    else
    {
        if (node.builtinId.isNotEmpty())
            o->setProperty ("builtinId", node.builtinId);
        if (node.cardId.isNotEmpty())
            o->setProperty ("cardId", node.cardId);
        const auto params = node.paramsJson.trim();
        if (params.isNotEmpty() && params != "{}")
            o->setProperty ("paramsJson", params);
        const auto relPath = relativeSbuilderPath (node.sbuilderPath);
        if (relPath.isNotEmpty())
            o->setProperty ("sbuilderPath", relPath);

        const auto toolObj = toolInstanceToObject (node.toolInstance);
        if (toolObj->getProperties().size() > 0)
            o->setProperty ("toolInstance", juce::var (toolObj.get()));

        setIfConnected (*o, "inputFromNodeId", node.inputFromNodeId);
        setIfConnected (*o, "secondInputFromNodeId", node.secondInputFromNodeId);
        setIfConnected (*o, "viewInputFromNodeId", node.viewInputFromNodeId);
        setIfConnected (*o, "modelInputFromNodeId", node.modelInputFromNodeId);
        setIfNonZeroPort (*o, "modelInputSourceOutPort", node.modelInputSourceOutPort);
        setIfConnected (*o, "mlEpochingSourceNodeId", node.mlEpochingSourceNodeId);
        setIfConnected (*o, "mlDataInputFromNodeId", node.mlDataInputFromNodeId);
        setIfNonZeroPort (*o, "mlDataInputSourceOutPort", node.mlDataInputSourceOutPort);
        setIfConnected (*o, "mlTestDataInputFromNodeId", node.mlTestDataInputFromNodeId);
        setIfNonZeroPort (*o, "mlTestDataInputSourceOutPort", node.mlTestDataInputSourceOutPort);
        setIfConnected (*o, "mlTargetInputFromNodeId", node.mlTargetInputFromNodeId);
        setIfNonZeroPort (*o, "mlTargetInputSourceOutPort", node.mlTargetInputSourceOutPort);
        setIfConnected (*o, "mlPredInputFromNodeId", node.mlPredInputFromNodeId);
        setIfNonZeroPort (*o, "mlPredInputSourceOutPort", node.mlPredInputSourceOutPort);
        setIfConnected (*o, "mlHistoryInputFromNodeId", node.mlHistoryInputFromNodeId);
        setIfNonZeroPort (*o, "mlHistoryInputSourceOutPort", node.mlHistoryInputSourceOutPort);
        setIfConnected (*o, "mlGraphInputFromNodeId", node.mlGraphInputFromNodeId);
        setIfNonZeroPort (*o, "mlGraphInputSourceOutPort", node.mlGraphInputSourceOutPort);
        setIfConnected (*o, "mlSpikesInputFromNodeId", node.mlSpikesInputFromNodeId);
        setIfNonZeroPort (*o, "mlSpikesInputSourceOutPort", node.mlSpikesInputSourceOutPort);
        setIfConnected (*o, "mlDomainTargetDataInputFromNodeId", node.mlDomainTargetDataInputFromNodeId);
        setIfNonZeroPort (*o, "mlDomainTargetDataInputSourceOutPort", node.mlDomainTargetDataInputSourceOutPort);
        setIfConnected (*o, "mlSyntheticDataInputFromNodeId", node.mlSyntheticDataInputFromNodeId);
        setIfNonZeroPort (*o, "mlSyntheticDataInputSourceOutPort", node.mlSyntheticDataInputSourceOutPort);

        if (! node.mlClassLabels.isEmpty())
        {
            juce::Array<juce::var> labels;
            for (const auto& lbl : node.mlClassLabels)
                labels.add (lbl);
            o->setProperty ("mlClassLabels", labels);
        }
        if (node.mlTestSize != 0.2f)
            o->setProperty ("mlTestSize", node.mlTestSize);
        if (! node.mlShuffle)
            o->setProperty ("mlShuffle", false);
        if (node.mlAutoClassFromFile)
            o->setProperty ("mlAutoClassFromFile", true);
        if (node.mlClassLabelsUserEdited)
            o->setProperty ("mlClassLabelsUserEdited", true);
        if (node.mlCovarianceEstimator != 1)
            o->setProperty ("mlCovarianceEstimator", node.mlCovarianceEstimator);
        if (node.mlCovarianceFilterBank)
            o->setProperty ("mlCovarianceFilterBank", true);
        if (node.mlGammaIndex != 0)
            o->setProperty ("mlGammaIndex", node.mlGammaIndex);
    }

    if (node.collapsed)
        o->setProperty ("collapsed", true);
    if (node.bypassed)
        o->setProperty ("bypassed", true);
    if (node.customAccentArgb != 0)
        o->setProperty ("customAccentArgb", (int) node.customAccentArgb);
    if (node.customCardBgArgb != 0)
        o->setProperty ("customCardBgArgb", (int) node.customCardBgArgb);

    return juce::var (o.get());
}

BuilderGraph::Node nodeFromVar (const juce::var& obj, juce::String& errorOut)
{
    BuilderGraph::Node node;
    if (! obj.isObject())
    {
        errorOut = "Graph node entry is not an object.";
        return node;
    }

    node.id = (int) obj.getProperty ("id", 0);
    node.kind = kindFromString (obj.getProperty ("kind", "eeg").toString());
    node.title = obj.getProperty ("title", juce::String()).toString();
    node.position = readPosition (obj);

    if (node.kind == BuilderGraph::NodeKind::eeg)
    {
        node.recordingIndex = (int) obj.getProperty ("recordingIndex", 0);
        return node;
    }

    if (node.kind == BuilderGraph::NodeKind::dataset)
    {
        node.datasetFolderId = (int) obj.getProperty ("datasetFolderId", -1);
        node.datasetProcessingMode = (int) obj.getProperty ("datasetProcessingMode", 0);
        return node;
    }

    node.builtinId = obj.getProperty ("builtinId", juce::String()).toString();
    node.cardId = obj.getProperty ("cardId", juce::String()).toString();
    node.paramsJson = readParamsJson (obj);
    if (node.paramsJson.isEmpty())
        node.paramsJson = "{}";
    node.sbuilderPath = absoluteSbuilderPath (obj.getProperty ("sbuilderPath", juce::String()).toString());
    applyToolInstanceFromObject (obj.getProperty ("toolInstance", juce::var()), node.toolInstance);

    node.inputFromNodeId = readConnectedId (obj, "inputFromNodeId");
    node.secondInputFromNodeId = readConnectedId (obj, "secondInputFromNodeId");
    node.viewInputFromNodeId = readConnectedId (obj, "viewInputFromNodeId");
    node.modelInputFromNodeId = readConnectedId (obj, "modelInputFromNodeId");
    node.modelInputSourceOutPort = (int) obj.getProperty ("modelInputSourceOutPort", 0);
    node.mlEpochingSourceNodeId = readConnectedId (obj, "mlEpochingSourceNodeId");
    node.mlDataInputFromNodeId = readConnectedId (obj, "mlDataInputFromNodeId");
    node.mlDataInputSourceOutPort = (int) obj.getProperty ("mlDataInputSourceOutPort", 0);
    node.mlTestDataInputFromNodeId = readConnectedId (obj, "mlTestDataInputFromNodeId");
    node.mlTestDataInputSourceOutPort = (int) obj.getProperty ("mlTestDataInputSourceOutPort", 0);
    node.mlTargetInputFromNodeId = readConnectedId (obj, "mlTargetInputFromNodeId");
    node.mlTargetInputSourceOutPort = (int) obj.getProperty ("mlTargetInputSourceOutPort", 0);
    node.mlPredInputFromNodeId = readConnectedId (obj, "mlPredInputFromNodeId");
    node.mlPredInputSourceOutPort = (int) obj.getProperty ("mlPredInputSourceOutPort", 0);
    node.mlHistoryInputFromNodeId = readConnectedId (obj, "mlHistoryInputFromNodeId");
    node.mlHistoryInputSourceOutPort = (int) obj.getProperty ("mlHistoryInputSourceOutPort", 0);
    node.mlGraphInputFromNodeId = readConnectedId (obj, "mlGraphInputFromNodeId");
    node.mlGraphInputSourceOutPort = (int) obj.getProperty ("mlGraphInputSourceOutPort", 0);
    node.mlSpikesInputFromNodeId = readConnectedId (obj, "mlSpikesInputFromNodeId");
    node.mlSpikesInputSourceOutPort = (int) obj.getProperty ("mlSpikesInputSourceOutPort", 0);
    node.mlDomainTargetDataInputFromNodeId = readConnectedId (obj, "mlDomainTargetDataInputFromNodeId");
    node.mlDomainTargetDataInputSourceOutPort = (int) obj.getProperty ("mlDomainTargetDataInputSourceOutPort", 0);
    node.mlSyntheticDataInputFromNodeId = readConnectedId (obj, "mlSyntheticDataInputFromNodeId");
    node.mlSyntheticDataInputSourceOutPort = (int) obj.getProperty ("mlSyntheticDataInputSourceOutPort", 0);

    if (const auto labels = obj.getProperty ("mlClassLabels", juce::var()); labels.isArray())
    {
        node.mlClassLabels.clear();
        for (int i = 0; i < labels.size(); ++i)
            node.mlClassLabels.add (labels[i].toString());
    }
    node.mlTestSize = (float) (double) obj.getProperty ("mlTestSize", (double) node.mlTestSize);
    node.mlShuffle = (bool) obj.getProperty ("mlShuffle", node.mlShuffle);
    node.mlAutoClassFromFile = (bool) obj.getProperty ("mlAutoClassFromFile", node.mlAutoClassFromFile);
    node.mlClassLabelsUserEdited = (bool) obj.getProperty ("mlClassLabelsUserEdited", node.mlClassLabelsUserEdited);
    node.mlCovarianceEstimator = (int) obj.getProperty ("mlCovarianceEstimator", node.mlCovarianceEstimator);
    node.mlCovarianceFilterBank = (bool) obj.getProperty ("mlCovarianceFilterBank", node.mlCovarianceFilterBank);
    node.mlGammaIndex = (int) obj.getProperty ("mlGammaIndex", node.mlGammaIndex);

    node.collapsed = (bool) obj.getProperty ("collapsed", false);
    node.bypassed = (bool) obj.getProperty ("bypassed", false);
    node.customAccentArgb = (juce::uint32) (int) obj.getProperty ("customAccentArgb", 0);
    node.customCardBgArgb = (juce::uint32) (int) obj.getProperty ("customCardBgArgb", 0);
    return node;
}
} // namespace

juce::var graphToVar (const BuilderGraph& graph, const DocumentMeta& meta)
{
    juce::DynamicObject::Ptr root (new juce::DynamicObject());
    root->setProperty ("format", kFormatId);
    root->setProperty ("version", kFormatVersion);
    if (meta.name.isNotEmpty())
        root->setProperty ("name", meta.name);
    if (meta.description.isNotEmpty())
        root->setProperty ("description", meta.description);
    if (meta.recordingIndex >= 0)
        root->setProperty ("recordingIndex", meta.recordingIndex);

    juce::Array<juce::var> nodes;
    for (const auto& node : graph.getNodes())
        nodes.add (nodeToVar (node));
    root->setProperty ("nodes", nodes);
    return juce::var (root.get());
}

bool graphFromVar (BuilderGraph& graph, const juce::var& root, juce::String& errorOut, DocumentMeta* metaOut)
{
    if (! root.isObject())
    {
        errorOut = "Invalid graph file (not a JSON object).";
        return false;
    }

    const auto format = root.getProperty ("format", juce::String()).toString();
    if (format.isNotEmpty() && format != kFormatId)
    {
        errorOut = "Unsupported graph format: " + format;
        return false;
    }

    const int version = (int) root.getProperty ("version", 1);
    if (version != kFormatVersion)
    {
        errorOut = "Unsupported graph version: " + juce::String (version);
        return false;
    }

    if (metaOut != nullptr)
    {
        metaOut->name = root.getProperty ("name", juce::String()).toString();
        metaOut->description = root.getProperty ("description", juce::String()).toString();
        metaOut->recordingIndex = (int) root.getProperty ("recordingIndex", 0);
    }

    const auto nodesVar = root.getProperty ("nodes", juce::var());
    if (! nodesVar.isArray() || nodesVar.size() == 0)
    {
        errorOut = "Graph file has no nodes.";
        return false;
    }

    std::vector<BuilderGraph::Node> nodes;
    nodes.reserve ((size_t) nodesVar.size());
    int maxId = 0;
    for (int i = 0; i < nodesVar.size(); ++i)
    {
        auto node = nodeFromVar (nodesVar[i], errorOut);
        if (errorOut.isNotEmpty())
            return false;
        if (node.id <= 0)
        {
            errorOut = "Graph node has invalid id.";
            return false;
        }
        maxId = juce::jmax (maxId, node.id);
        nodes.push_back (std::move (node));
    }

    BuilderGraph::Snapshot snapshot;
    snapshot.nodes = std::move (nodes);
    snapshot.nextNodeId = maxId + 1;
    graph.restore (snapshot);
    CardGraphSync::syncAllNodes (graph);
    return true;
}

bool saveToFile (const BuilderGraph& graph, const juce::File& file, juce::String& errorOut, const DocumentMeta& meta)
{
    if (graph.getNodes().empty())
    {
        errorOut = "Cannot save an empty graph.";
        return false;
    }

    const auto json = juce::JSON::toString (graphToVar (graph, meta), true);
    if (! file.getParentDirectory().createDirectory())
    {
        errorOut = "Could not create folder for graph file.";
        return false;
    }
    if (! file.replaceWithText (json))
    {
        errorOut = "Could not write graph file.";
        return false;
    }
    return true;
}

bool loadFromFile (BuilderGraph& graph, const juce::File& file, juce::String& errorOut, DocumentMeta* metaOut)
{
    if (! file.existsAsFile())
    {
        errorOut = "Graph file not found.";
        return false;
    }

    juce::var parsed;
    const auto err = juce::JSON::parse (file.loadFileAsString(), parsed);
    if (err.failed())
    {
        errorOut = "Invalid JSON: " + err.getErrorMessage();
        return false;
    }

    return graphFromVar (graph, parsed, errorOut, metaOut);
}
} // namespace BuilderGraphPersistence
