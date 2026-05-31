#include "BuilderDlRunner.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderGraphSnn.h"
#include "BuilderGraphTransferLearning.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphReject.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "CardRunner.h"
#include "CardUpstreamValidator.h"
#include "CardRegistry.h"
#include "SignalStudioPython.h"
#include <set>

namespace
{
juce::String formatDlPythonFailure (const juce::File& workDir, const int exitCode, const juce::String& processOut)
{
    juce::String pyError;
    const auto resultFile = workDir.getChildFile ("result.json");
    if (resultFile.existsAsFile())
    {
        const auto parsed = juce::JSON::parse (resultFile);
        if (parsed.isObject())
            pyError = parsed.getProperty ("error", "").toString().trim();
    }
    juce::String msg = pyError.isNotEmpty() ? pyError : processOut.trim();
    if (msg.isEmpty())
        msg = "dl_pipeline_run.py failed (exit " + juce::String (exitCode) + ")";
    return msg;
}

bool runPythonWithPoll (const juce::File& workDir,
                        const juce::File& historyFile,
                        juce::String& err,
                        const std::function<void()>& onHistoryUpdated,
                        const std::function<bool()>& shouldStop,
                        const int timeoutMs)
{
    const auto script = BuilderDlRunner::resolveDlScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "DL Python script or interpreter missing.";
        return false;
    }

    SignalStudioPython::ensureDeterministicPythonHashSeed();

    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());

    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        err = "Failed to start dl_pipeline_run.py.";
        return false;
    }

    const int pollMs = 400;
    int waited = 0;
    while (proc.isRunning())
    {
        if (historyFile.existsAsFile() && onHistoryUpdated)
            onHistoryUpdated();

        if (shouldStop && shouldStop())
        {
            workDir.getChildFile ("stop.flag").create();
            juce::Thread::sleep (200);
        }

        juce::Thread::sleep (pollMs);
        waited += pollMs;
        if (waited > timeoutMs)
        {
            proc.kill();
            err = "dl_pipeline_run.py timed out.";
            return false;
        }
    }

    if (onHistoryUpdated)
        onHistoryUpdated();

    const int code = proc.getExitCode();
    const auto out = proc.readAllProcessOutput();
    if (out.trim().isNotEmpty())
        workDir.getChildFile ("process_output.txt").replaceWithText (out);
    if (code != 0)
    {
        err = formatDlPythonFailure (workDir, code, out);
        return false;
    }
    return true;
}

juce::String readDlProcessLogFile (const juce::File& workDir)
{
    const auto outFile = workDir.getChildFile ("process_output.txt");
    if (outFile.existsAsFile())
        return outFile.loadFileAsString();
    return {};
}

juce::File manifestPathFromNode (const BuilderGraph::Node& node)
{
    if (node.mlArtifactPath.isNotEmpty())
        return juce::File (node.mlArtifactPath);
    return {};
}

juce::String upstreamModelLabel (const BuilderGraph& graph, const int nodeId)
{
    if (const auto* n = graph.findNode (nodeId))
    {
        if (n->toolInstance.name.isNotEmpty())
            return n->toolInstance.name;
        if (n->builtinId.isNotEmpty())
            return n->builtinId;
    }
    return "node " + juce::String (nodeId);
}

juce::File resolveModelManifestForUpstreamImpl (const BuilderGraph& graph,
                                                const int sourceId,
                                                const juce::File& consumerWorkDir)
{
    if (sourceId < 0)
        return {};

    juce::File m = BuilderMlRunner::manifestForNode (graph, sourceId);
    if (m.existsAsFile())
        return m;

    const auto* src = graph.findNode (sourceId);
    if (src == nullptr)
        return {};

    if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (*src))
    {
        if (src->genModelSpecJsonPath.isEmpty())
            return {};
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("generative", true);
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", src->genModelSpecJsonPath);
        if (src->mlArtifactPath.isNotEmpty())
            man->setProperty ("model", src->mlArtifactPath);
        m = consumerWorkDir.getChildFile ("gen_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphGnn::isGnnArchitectureToolNode (*src))
    {
        if (src->gnnModelSpecJsonPath.isEmpty())
            return {};
        const auto specFile = juce::File (src->gnnModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("gnn_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (*src))
    {
        if (src->daModelSpecJsonPath.isEmpty())
            return {};
        const auto specFile = juce::File (src->daModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        man->setProperty ("domain_adaptation", true);
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("da_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphSnn::isSnnArchitectureToolNode (*src))
    {
        if (src->snnModelSpecJsonPath.isEmpty())
            return {};
        const auto specFile = juce::File (src->snnModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        man->setProperty ("snn", true);
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("snn_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*src))
    {
        if (src->aeModelSpecJsonPath.isEmpty())
            return {};
        const auto specFile = juce::File (src->aeModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        man->setProperty ("unsupervised", true);
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("ae_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphEegNet::isEegNetToolNode (*src))
    {
        if (src->eegNetModelSpecJsonPath.isEmpty())
            return {};

        const auto specFile = juce::File (src->eegNetModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("eegnet_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (*src))
    {
        if (src->deepConvNetModelSpecJsonPath.isEmpty())
            return {};

        const auto specFile = juce::File (src->deepConvNetModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("deepconvnet_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (*src))
    {
        if (src->shallowConvNetModelSpecJsonPath.isEmpty())
            return {};

        const auto specFile = juce::File (src->shallowConvNetModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("shallowconvnet_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphEegTcNet::isEegTcNetToolNode (*src))
    {
        if (src->eegTcNetModelSpecJsonPath.isEmpty())
            return {};

        const auto specFile = juce::File (src->eegTcNetModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
        {
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            {
                pt = f;
                break;
            }
        }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("eeg_tcnet_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphEegConformer::isEegConformerToolNode (*src))
    {
        if (src->eegConformerModelSpecJsonPath.isEmpty())
            return {};

        const auto specFile = juce::File (src->eegConformerModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            { pt = f; break; }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("eeg_conformer_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphTSCeption::isTSCeptionToolNode (*src))
    {
        if (src->tscModelSpecJsonPath.isEmpty())
            return {};

        const auto specFile = juce::File (src->tscModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            { pt = f; break; }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("tsception_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphEegTransformer::isEegTransformerToolNode (*src))
    {
        if (src->eegTransformerModelSpecJsonPath.isEmpty())
            return {};

        const auto specFile = juce::File (src->eegTransformerModelSpecJsonPath);
        const auto specDir = specFile.getParentDirectory();
        juce::File pt = specDir.getChildFile ("model_untrained.pt");
        if (! pt.existsAsFile())
            for (const auto& f : specDir.findChildFiles (juce::File::findFiles, false, "*.pt"))
            { pt = f; break; }
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", specFile.getFullPathName());
        if (pt.existsAsFile())
            man->setProperty ("model", pt.getFullPathName());
        m = consumerWorkDir.getChildFile ("eeg_transformer_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    if (BuilderGraphSvm::isSvmToolNode (*src) && src->svmModelSpecJsonPath.isNotEmpty())
    {
        juce::DynamicObject::Ptr man (new juce::DynamicObject());
        man->setProperty ("kind", "model");
        man->setProperty ("trained", false);
        man->setProperty ("model_spec", src->svmModelSpecJsonPath);
        m = consumerWorkDir.getChildFile ("svm_upstream_manifest.json");
        m.replaceWithText (juce::JSON::toString (juce::var (man.get()), true));
        return m;
    }

    return {};
}
} // namespace

namespace BuilderDlRunner
{
juce::File resolveDlScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_DL_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    const juce::File fromProject = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/dl_pipeline_run.py");
    if (fromProject.existsAsFile())
        return fromProject;
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC || JUCE_IOS
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/dl_pipeline_run.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    return {};
}

juce::File workDirForDlNode (const juce::File& pipelineWorkDir, const int nodeId)
{
    auto d = pipelineWorkDir.getChildFile ("dl_node_" + juce::String (nodeId));
    d.createDirectory();
    return d;
}

juce::File manifestForNode (const BuilderGraph& graph, const int nodeId)
{
    if (const auto* n = graph.findNode (nodeId))
        return manifestPathFromNode (*n);
    return BuilderMlRunner::manifestForNode (graph, nodeId);
}

juce::File manifestForDataPort (const BuilderGraph& graph, const int nodeId, const int port)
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
    if (const auto* n = graph.findNode (nodeId))
        return manifestPathFromNode (*n);
    return {};
}

juce::File resolveModelManifestForUpstream (const BuilderGraph& graph,
                                            const int sourceId,
                                            const juce::File& consumerWorkDir)
{
    return resolveModelManifestForUpstreamImpl (graph, sourceId, consumerWorkDir);
}

std::vector<int> orderedDlNodeIds (const BuilderGraph& graph)
{
    std::vector<int> ids;
    for (const auto& n : graph.getNodes())
        if (BuilderGraphDl::isDlRunnableStepNode (n) && ! n.bypassed)
            ids.push_back (n.id);

    std::vector<int> order;
    std::vector<int> state (ids.size(), 0);
    auto idxOf = [&] (const int id) -> int
    {
        for (size_t i = 0; i < ids.size(); ++i)
            if (ids[i] == id)
                return (int) i;
        return -1;
    };

    auto deps = [&] (const BuilderGraph::Node& n) -> std::vector<int>
    {
        std::vector<int> d;
        if (n.mlDataInputFromNodeId >= 0)
            d.push_back (n.mlDataInputFromNodeId);
        if (n.mlDomainTargetDataInputFromNodeId >= 0)
            d.push_back (n.mlDomainTargetDataInputFromNodeId);
        if (n.mlTargetInputFromNodeId >= 0)
            d.push_back (n.mlTargetInputFromNodeId);
        if (n.modelInputFromNodeId >= 0)
            d.push_back (n.modelInputFromNodeId);
        if (n.mlEpochingSourceNodeId >= 0)
            d.push_back (n.mlEpochingSourceNodeId);
        return d;
    };

    for (;;)
    {
        bool progressed = false;
        for (size_t i = 0; i < ids.size(); ++i)
        {
            if (state[i] == 2)
                continue;
            const auto* n = graph.findNode (ids[i]);
            if (n == nullptr)
                continue;
            bool ready = true;
            for (const int dep : deps (*n))
            {
                const int di = idxOf (dep);
                if (di >= 0 && state[(size_t) di] != 2)
                {
                    ready = false;
                    break;
                }
            }
            if (! ready)
                continue;
            if (state[i] == 0)
            {
                state[i] = 1;
                order.push_back (ids[i]);
                state[i] = 2;
                progressed = true;
            }
        }
        if (! progressed)
            break;
    }
    for (size_t i = 0; i < ids.size(); ++i)
        if (state[i] != 2)
            order.push_back (ids[i]);
    return order;
}

RunResult runDlNode (const BuilderGraph& graph,
                     BuilderGraph& graphMut,
                     const BuilderGraph::Node& node,
                     const juce::File& pipelineWorkDir,
                     const std::function<void()>& onHistoryUpdated,
                     const std::function<bool()>& shouldStop)
{
    RunResult r;
    const auto step = BuilderGraphDl::pythonStepName (node);
    if (step.isEmpty())
    {
        r.error = "Unknown DL card.";
        return r;
    }

    const auto workDir = workDirForDlNode (pipelineWorkDir, node.id);
    workDir.deleteRecursively();
    workDir.createDirectory();

    auto& cardReg = CardRegistry::instance();
    if (! cardReg.isLoaded())
        cardReg.reload();
    const CardManifest* cardMan = cardReg.resolveForNode (node);
    if (cardMan == nullptr || ! cardMan->isValid() || ! cardMan->isPython())
    {
        r.error = "Unknown DL card or missing manifest.";
        return r;
    }

    const auto epochsDir = BuilderGraphMl::resolveEpochsDirForNode (graph, node.id, pipelineWorkDir);
    if (BuilderGraphDl::acceptsEpochsInput (node))
    {
        if (! epochsDir.isDirectory() || ! BuilderRejectRunner::hasEpochsBundle (epochsDir))
        {
            r.error = "Connect Epoching upstream and Run pipeline to create an epochs bundle.";
            return r;
        }
    }

    if (node.mlDataInputFromNodeId >= 0)
    {
        const auto m = BuilderDlRunner::manifestForDataPort (graph, node.mlDataInputFromNodeId, node.mlDataInputSourceOutPort);
        if (! m.existsAsFile())
        {
            r.error = "DATA upstream not executed yet.";
            return r;
        }
    }

    const bool isDaFit = BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetFit
                         && node.modelInputFromNodeId >= 0
                         && [&]
    {
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            return BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (*src);
        return false;
    }();

    if (node.mlDomainTargetDataInputFromNodeId >= 0)
    {
        const auto m = manifestForDataPort (
            graph, node.mlDomainTargetDataInputFromNodeId, node.mlDomainTargetDataInputSourceOutPort);
        if (! m.existsAsFile())
        {
            r.error = "TARGET DATA upstream not executed yet — run Domain Splitter first.";
            return r;
        }
    }
    else if (isDaFit)
    {
        r.error = "TARGET DATA IN not connected — wire Domain Splitter port 1 to Fit.";
        return r;
    }

    const bool isAeFit = BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetFit
                         && node.modelInputFromNodeId >= 0
                         && [&]
    {
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            return BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*src)
                   || src->aeModelSpecJsonPath.isNotEmpty();
        return false;
    }();

    const bool isSnnFit = BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetFit
                          && node.modelInputFromNodeId >= 0
                          && [&]
    {
        if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            return BuilderGraphSnn::isSnnArchitectureToolNode (*src);
        return false;
    }();

    if (node.mlSpikesInputFromNodeId >= 0)
    {
        const auto sm = manifestForNode (graph, node.mlSpikesInputFromNodeId);
        if (! sm.existsAsFile())
        {
            r.error = "SPIKES upstream not executed yet — run Spike Encoder first.";
            return r;
        }
    }
    else if (isSnnFit)
    {
        r.error = "SPIKES IN not connected — wire Spike Encoder SPIKES OUT to Fit.";
        return r;
    }

    if (node.mlTargetInputFromNodeId >= 0)
    {
        const auto m = manifestForNode (graph, node.mlTargetInputFromNodeId);
        if (! m.existsAsFile())
        {
            r.error = "TARGET upstream not executed yet.";
            return r;
        }
    }
    else if (BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetFit && ! isAeFit && ! isSnnFit && ! isDaFit)
    {
        r.error = "TARGET IN not connected — supervised Fit requires labels (optional for Autoencoder).";
        return r;
    }
    else if (isDaFit && node.mlTargetInputFromNodeId < 0)
    {
        r.error = "TARGET IN not connected — Transfer Learning Fit needs source-domain labels.";
        return r;
    }
    else if (isSnnFit && node.mlTargetInputFromNodeId < 0)
    {
        r.error = "TARGET IN not connected — SNN Fit requires labels from Train/Test Split.";
        return r;
    }

    if (node.modelInputFromNodeId >= 0)
    {
        const juce::File m = resolveModelManifestForUpstreamImpl (graph, node.modelInputFromNodeId, workDir);
        if (! m.existsAsFile())
        {
            const auto* src = graph.findNode (node.modelInputFromNodeId);
            const auto label = upstreamModelLabel (graph, node.modelInputFromNodeId);
            if (src == nullptr)
                r.error = "MODEL IN points to missing node " + juce::String (node.modelInputFromNodeId) + ".";
            else if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*src))
                r.error = "Autoencoder Architecture has no spec yet — Run pipeline after Epoching + Tensorizer.";
            else if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (*src))
                r.error = "Transfer Learning Architecture has no spec yet — Run after Tensorizer + Domain Splitter.";
            else if (BuilderGraphSnn::isSnnArchitectureToolNode (*src))
                r.error = "SNN Architecture has no spec yet — Run pipeline after Epoching + Tensorizer + Spike Encoder.";
            else if (BuilderGraphEegNet::isEegNetToolNode (*src))
                r.error = "EEGNet has no model spec yet — see [EEGNet] line above (PyTorch install or Run order).";
            else if (BuilderGraphDl::cardKind (*src) == BuilderGraphDl::CardKind::neuralNetFit)
                r.error = "Neural Net Fit must run successfully before Predict (check Fit card error).";
            else
                r.error = "MODEL upstream '" + label + "' not ready.";
            return r;
        }
    }

    if (node.mlGraphInputFromNodeId >= 0)
    {
        const auto gm = manifestForNode (graph, node.mlGraphInputFromNodeId);
        if (! gm.existsAsFile())
        {
            r.error = "GRAPH upstream not executed yet — run Graph Adjacency Builder first.";
            return r;
        }
    }
    else if (BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetFit)
    {
        if (const auto* modelSrc = graph.findNode (node.modelInputFromNodeId);
            modelSrc != nullptr && BuilderGraphGnn::isGnnArchitectureToolNode (*modelSrc))
        {
            r.error = "GNN Fit requires GRAPH IN — wire Graph Adjacency Builder GRAPH OUT.";
            return r;
        }
    }

    if (node.modelInputFromNodeId < 0
        && (BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetFit
            || BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetPredict))
    {
        r.error = "MODEL IN not connected — wire architecture MODEL OUT to Fit, then Fit MODEL OUT to Predict.";
        return r;
    }

    if (BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::neuralNetPredict)
    {
        const bool snnPredict = node.modelInputFromNodeId >= 0
                                && [&]
        {
            if (const auto* src = graph.findNode (node.modelInputFromNodeId))
            {
                if (BuilderGraphSnn::isSnnArchitectureToolNode (*src))
                    return true;
                if (src->snnModelSpecJsonPath.isNotEmpty())
                    return true;
                const auto man = manifestForNode (graph, node.modelInputFromNodeId);
                if (man.existsAsFile())
                {
                    const auto parsed = juce::JSON::parse (man);
                    if (parsed.isObject() && (bool) parsed.getProperty ("snn", false))
                        return true;
                }
            }
            return false;
        }();
        if (snnPredict)
        {
            if (node.mlSpikesInputFromNodeId < 0)
            {
                r.error = "SPIKES IN not connected — wire test spikes to Predict.";
                return r;
            }
        }
        else if (node.mlDataInputFromNodeId < 0)
        {
            r.error = "DATA IN not connected — wire Train/Test Split X_te (port 1) to Predict DATA IN.";
            return r;
        }
    }

    const juce::var params = CardRunner::buildParamsForNode (graph, node);
    if (const auto valErr = CardUpstreamValidator::validateBeforeRun (graph, node, *cardMan, workDir, params);
        valErr.isNotEmpty())
    {
        r.error = valErr;
        return r;
    }
    CardRunner::writeCardIoJson (graph, node, workDir, pipelineWorkDir, *cardMan, params);

    const auto historyFile = workDir.getChildFile ("history.json");
    const int timeout = step == "neural_net_fit" ? 3600000 : 600000;
    juce::String pyErr;
    if (! runPythonWithPoll (workDir, historyFile, pyErr, onHistoryUpdated, shouldStop, timeout))
    {
        r.error = pyErr;
        r.processLog = readDlProcessLogFile (workDir);
        return r;
    }

    r.processLog = readDlProcessLogFile (workDir);

    const auto resultFile = workDir.getChildFile ("result.json");
    const auto parsed = juce::JSON::parse (resultFile);
    if (! parsed.isObject() || ! (bool) parsed.getProperty ("ok", false))
    {
        r.error = parsed.getProperty ("error", "DL step failed").toString();
        if (r.processLog.isEmpty())
            r.processLog = readDlProcessLogFile (workDir);
        return r;
    }

    r.ok = true;
    r.summary = parsed.getProperty ("summary", "").toString();
    r.warning = parsed.getProperty ("warning", "").toString();
    r.resolvedClass0 = parsed.getProperty ("class0", "").toString();
    r.resolvedClass1 = parsed.getProperty ("class1", "").toString();
    r.nSamples = (int) parsed.getProperty ("n_samples", -1);
    r.nFeatures = (int) parsed.getProperty ("n_features", -1);
    const auto manifestStr = parsed.getProperty ("manifest", "").toString();
    r.manifestPath = manifestStr.isNotEmpty() ? juce::File (manifestStr) : workDir.getChildFile ("artifact_manifest.json");
    const auto histStr = parsed.getProperty ("history_path", "").toString();
    if (histStr.isNotEmpty())
        r.historyPath = juce::File (histStr);
    else if (historyFile.existsAsFile())
        r.historyPath = historyFile;

    if (r.historyPath.existsAsFile())
    {
        if (auto* n = graphMut.findNode (node.id))
            BuilderGraphDl::setHistoryJsonPath (*n, r.historyPath);
        for (auto& other : graphMut.getNodes())
        {
            if (other.mlHistoryInputFromNodeId == node.id)
            {
                if (auto* mon = graphMut.findNode (other.id))
                    mon->dlHistoryJsonPath = r.historyPath.getFullPathName();
            }
        }
    }

    return r;
}

bool ensureEpochsBundlesForDlGraph (BuilderGraph& graph,
                                    const std::function<const Recording* (int recordingIndex)>& recordingAt,
                                    juce::String& errorOut)
{
    return BuilderMlRunner::ensureEpochsBundlesForGraph (graph, recordingAt, errorOut);
}
} // namespace BuilderDlRunner
