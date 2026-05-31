#include "BuilderMlModelInspectorRunner.h"
#include "BuilderGraphMlModelInspector.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphMl.h"
#include "BuilderMlRunner.h"
#include "BuilderDlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
juce::File writeSyntheticManifest (const juce::File& workDir,
                                   const juce::String& fileName,
                                   const juce::var& manifestObj)
{
    const auto out = workDir.getChildFile (fileName);
    out.replaceWithText (juce::JSON::toString (manifestObj, true));
    return out;
}

juce::File resolveModelManifestForInspector (const BuilderGraph& graph,
                                             const int sourceNodeId,
                                             const juce::File& workDir)
{
    if (sourceNodeId < 0)
        return {};

    juce::File m = BuilderDlRunner::resolveModelManifestForUpstream (graph, sourceNodeId, workDir);
    if (m.existsAsFile())
        return m;

    m = BuilderMlRunner::manifestForNode (graph, sourceNodeId);
    if (m.existsAsFile())
        return m;

    const auto* src = graph.findNode (sourceNodeId);
    if (src == nullptr)
        return {};

    if (BuilderGraphRiemann::isRiemannClassifierToolNode (*src) && src->riemannModelSpecJsonPath.isNotEmpty())
    {
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", src->riemannModelTrained);
        man->setProperty ("model_spec", src->riemannModelSpecJsonPath);
        const auto specDir = juce::File (src->riemannModelSpecJsonPath).getParentDirectory();
        const auto trained = specDir.getChildFile ("model_trained.joblib");
        if (trained.existsAsFile())
            man->setProperty ("model", trained.getFullPathName());
        return writeSyntheticManifest (workDir, "riemann_inspector_upstream.json", juce::var (man.get()));
    }

    if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*src)
        && src->fbcspModelSpecJsonPath.isNotEmpty())
    {
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", src->fbcspModelTrained);
        man->setProperty ("backend", "fbcsp");
        man->setProperty ("model_spec", src->fbcspModelSpecJsonPath);
        const auto specDir = juce::File (src->fbcspModelSpecJsonPath).getParentDirectory();
        const auto trained = specDir.getChildFile ("model_trained.joblib");
        if (trained.existsAsFile())
            man->setProperty ("model", trained.getFullPathName());
        return writeSyntheticManifest (workDir, "fbcsp_inspector_upstream.json", juce::var (man.get()));
    }

    if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*src)
        && src->xdawnClassifierSpecJsonPath.isNotEmpty())
    {
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("backend", "blda");
        man->setProperty ("model_spec", src->xdawnClassifierSpecJsonPath);
        return writeSyntheticManifest (workDir, "xdawn_inspector_upstream.json", juce::var (man.get()));
    }

    if (BuilderGraphSvm::isSvmToolNode (*src) && src->svmModelSpecJsonPath.isNotEmpty())
    {
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", src->svmModelTrained);
        man->setProperty ("model_spec", src->svmModelSpecJsonPath);
        if (src->svmTrainedModelPath.isNotEmpty())
            man->setProperty ("model", src->svmTrainedModelPath);
        const auto specDir = juce::File (src->svmModelSpecJsonPath).getParentDirectory();
        const auto untrained = specDir.getChildFile ("model_untrained.joblib");
        if (untrained.existsAsFile())
            man->setProperty ("model", untrained.getFullPathName());
        return writeSyntheticManifest (workDir, "svm_inspector_upstream.json", juce::var (man.get()));
    }

    return {};
}

bool runPython (const juce::File& script, const juce::File& workDir, juce::String& errorOut)
{
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        errorOut = "ml_model_inspector_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        errorOut = "Failed to start model inspector script.";
        return false;
    }
    if (! proc.waitForProcessToFinish (180000))
    {
        proc.kill();
        errorOut = "Model inspector timed out.";
        return false;
    }
    const auto out = proc.readAllProcessOutput();
    if (out.trim().isNotEmpty())
        workDir.getChildFile ("process_output.txt").replaceWithText (out);

    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
        {
            errorOut = parsed.getProperty ("error", "Inspector failed").toString();
            const auto trace = parsed.getProperty ("trace", "").toString().trim();
            if (trace.isNotEmpty())
                errorOut << "\n" << trace;
            return false;
        }
    }
    if (proc.getExitCode() != 0)
    {
        if (errorOut.isEmpty())
            errorOut = "ml_model_inspector_run.py failed (exit " + juce::String (proc.getExitCode()) + ").";
        if (out.trim().isNotEmpty() && ! errorOut.contains (out.trim()))
            errorOut << "\n" << out.trim();
        return false;
    }
    return true;
}
} // namespace

juce::File BuilderMlModelInspectorRunner::resolveScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_ML_MODEL_INSPECTOR_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    const juce::File fromProject =
        juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/ml_model_inspector_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/ml_model_inspector_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

bool BuilderMlModelInspectorRunner::runMonitor (const BuilderGraph& graph,
                                                BuilderGraph::Node& node,
                                                const int recordingIndex,
                                                juce::String& errorOut)
{
    if (node.modelInputFromNodeId < 0)
    {
        errorOut = "Connect MODEL IN (classifier, architecture, or trained Model Fit).";
        return false;
    }

    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("ml_inspector_node_" + juce::String (node.id));
    workDir.deleteRecursively();
    workDir.createDirectory();

    const juce::File modelMan =
        resolveModelManifestForInspector (graph, node.modelInputFromNodeId, workDir);
    if (! modelMan.existsAsFile())
    {
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
        {
            errorOut = "MODEL upstream not ready for \""
                       + (src->toolInstance.name.isNotEmpty() ? src->toolInstance.name : src->builtinId)
                       + "\". Run the classifier / Model Fit card first.";
        }
        else
            errorOut = "MODEL upstream not ready.";
        return false;
    }

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("model_manifest", modelMan.getFullPathName());

    if (node.mlDataInputFromNodeId >= 0)
    {
        const auto dataMan = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
        if (dataMan.existsAsFile())
            meta->setProperty ("data_manifest", dataMan.getFullPathName());
    }
    if (node.mlGraphInputFromNodeId >= 0)
    {
        const auto graphMan = BuilderMlRunner::manifestForNode (graph, node.mlGraphInputFromNodeId);
        if (graphMan.existsAsFile())
            meta->setProperty ("graph_manifest", graphMan.getFullPathName());
    }

    juce::DynamicObject::Ptr params (new juce::DynamicObject());
    params->setProperty ("target_depth", node.mlInspectorDepth);
    params->setProperty ("feature_index", node.mlInspectorFeature);
    params->setProperty ("sparsity_pct", (double) node.mlInspectorSparsityPct);
    params->setProperty ("message_passing", node.gnnPulseAnimation);
    meta->setProperty ("params", juce::var (params.get()));
    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    if (! runPython (resolveScript(), workDir, errorOut))
        return false;

    const auto jsonOut = workDir.getChildFile ("ml_model_inspector.json");
    if (! jsonOut.existsAsFile())
    {
        errorOut = "ml_model_inspector.json missing after script run.";
        return false;
    }

    const auto persistJson =
        pipelineDir.getChildFile ("ml_inspector_node_" + juce::String (node.id) + ".json");
    if (persistJson.existsAsFile())
        persistJson.deleteFile();
    jsonOut.copyFileTo (persistJson);
    node.viewerInspectJsonPath = persistJson.getFullPathName();
    node.viewerInspectLastError.clear();

    const auto parsed = juce::JSON::parse (jsonOut);
    if (parsed.isObject())
    {
        node.mlInspectorDepthMax = juce::jmax (1, (int) parsed.getProperty ("depth_max", 1));
        node.mlInspectorFeatureMax = juce::jmax (1, (int) parsed.getProperty ("feature_max", 1));
        node.mlInspectorDepthSliderEnabled = node.mlInspectorDepthMax > 1;
        node.mlInspectorDepth = juce::jlimit (1, node.mlInspectorDepthMax, node.mlInspectorDepth);
        node.mlInspectorFeature = juce::jlimit (1, node.mlInspectorFeatureMax, node.mlInspectorFeature);
        node.mlInspectorGnnMode = parsed.getProperty ("mode", "").toString().equalsIgnoreCase ("gnn");
        node.mlInspectorFeatureGatEnabled = (bool) parsed.getProperty ("feature_gat_enabled", false);
        if (! (bool) parsed.getProperty ("valid", true))
        {
            const auto msg = parsed.getProperty ("message", "Inspector produced no visualizable data.").toString();
            errorOut = msg;
            node.viewerInspectLastError = msg;
            return false;
        }
    }
    return true;
}
