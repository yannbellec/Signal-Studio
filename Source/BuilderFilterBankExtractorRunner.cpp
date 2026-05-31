#include "BuilderFilterBankExtractorRunner.h"
#include "BuilderGraphFilterBankExtractor.h"
#include "BuilderGraphMl.h"
#include "BuilderMlRunner.h"
#include "BuilderRejectRunner.h"
#include "SignalStudioPython.h"

namespace
{
bool runPython (const juce::File& workDir, juce::String& err)
{
    const auto script = BuilderMlRunner::resolveMlScript();
    const auto python = SignalStudioPython::resolveInterpreter();
    if (! script.existsAsFile() || ! python.existsAsFile())
    {
        err = "ml_pipeline_run.py or Python missing.";
        return false;
    }
    juce::StringArray args;
    args.add (python.getFullPathName());
    args.add (script.getFullPathName());
    args.add (workDir.getFullPathName());
    juce::ChildProcess proc;
    if (! proc.start (args) || ! proc.waitForProcessToFinish (300000))
    {
        proc.kill();
        err = "Filter Bank Extractor timed out.";
        return false;
    }
    const auto parsed = juce::JSON::parse (workDir.getChildFile ("result.json"));
    if (parsed.isObject() && ! (bool) parsed.getProperty ("ok", false))
    {
        err = parsed.getProperty ("error", "Filter bank failed").toString();
        return false;
    }
    return proc.getExitCode() == 0;
}
} // namespace

bool BuilderFilterBankExtractorRunner::runExtractor (const BuilderGraph& graph,
                                                     BuilderGraph::Node& node,
                                                     const int recordingIndex,
                                                     juce::String& errorOut)
{
    const auto pipelineDir = BuilderRejectRunner::createPipelineWorkDir (juce::jmax (0, recordingIndex));
    const auto workDir = pipelineDir.getChildFile ("filter_bank_" + juce::String (node.id));
    workDir.deleteRecursively();
    workDir.createDirectory();

    juce::DynamicObject::Ptr meta (new juce::DynamicObject());
    meta->setProperty ("step", "filter_bank_extractor");
    static const char* kDesign[] = { "butterworth", "chebyshev", "fir" };
    juce::DynamicObject::Ptr p (new juce::DynamicObject());
    p->setProperty ("bands_text", node.fbBandsText);
    p->setProperty ("filter_design", kDesign[juce::jlimit (0, 2, node.fbFilterDesign)]);
    p->setProperty ("filter_order", node.fbFilterOrder);
    meta->setProperty ("params", juce::var (p.get()));

    const auto epochsDir = BuilderGraphMl::resolveEpochsDirForNode (graph, node.id, pipelineDir);
    if (epochsDir.isDirectory() && BuilderRejectRunner::hasEpochsBundle (epochsDir))
        meta->setProperty ("epochs_dir", epochsDir.getFullPathName());

    if (node.mlDataInputFromNodeId >= 0)
    {
        const auto up = BuilderMlRunner::manifestForNode (graph, node.mlDataInputFromNodeId);
        if (up.existsAsFile())
            meta->setProperty ("upstream_manifest", up.getFullPathName());
    }

    if (! meta->hasProperty ("epochs_dir") && ! meta->hasProperty ("upstream_manifest"))
    {
        errorOut = "Connect DATA IN (Epochs Tensorizer) or Epoching upstream.";
        return false;
    }

    workDir.getChildFile ("meta.json").replaceWithText (juce::JSON::toString (juce::var (meta.get()), true));

    if (! runPython (workDir, errorOut))
        return false;

    node.mlArtifactPath = workDir.getChildFile ("artifact_manifest.json").getFullPathName();
    return true;
}
