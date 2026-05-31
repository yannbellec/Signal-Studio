// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderCardGuide.h"
#include "BuilderGraphLeakageAuditor.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphRiemannManifold.h"
#include <unordered_map>

namespace BuilderCardGuide
{
namespace
{
juce::String slugify (juce::String s)
{
    s = s.trim().toLowerCase();
    s = s.replaceCharacter ('_', '-');
    for (;;)
    {
        const int sp = s.indexOfChar (' ');
        if (sp < 0)
            break;
        s = s.replaceSection (sp, 1, "-");
    }
    while (s.contains ("--"))
        s = s.replace ("--", "-");
    return s;
}

juce::String keyFromFilterType (const juce::String& filterType)
{
    static const std::unordered_map<std::string, const char*> kMap {
        { "functionalconnectivity", "functional-connectivity" },
        { "functionalconnectivitymonitor", "functional-connectivity-matrix" },
        { "eventread", "read-events" },
        { "eventmapper", "event-mapper" },
        { "latencieshifter", "latency-shifter" },
        { "behaviorallinker", "behavioral-linker" },
        { "exportdata", "export-data" },
        { "exportmonitor", "export-monitor" },
        { "manualinterpolation", "manual-interpolation" },
        { "basicstatsttest", "basic-stats-ttest" },
        { "svmclassifier", "svm" },
        { "riemannclassifier", "riemannian-classifier" },
        { "mlcovarianceestimator", "covariance-estimator" },
        { "riemannmanifoldmonitor", "riemannian-manifold-viewer" },
        { "svmtrain", "svm-train" },
        { "mlepochsvectorizer", "epochs-vectorizer" },
        { "mllabelextractor", "label-extractor" },
        { "mlstandardscaler", "standard-scaler" },
        { "mlbandpowerextractor", "bandpower-extractor" },
        { "mltraintestsplit", "train-test-split" },
        { "mlleakageauditor", "leakage-auditor" },
        { "mlmodelfit", "model-fit" },
        { "mlmodelpredict", "model-predict" },
        { "confusionmatrixmonitor", "confusion-matrix-monitor" },
        { "classificationreportmonitor", "classification-report-monitor" },
        { "rocaucmonitor", "roc-auc-monitor" },
    };
    const auto norm = filterType.trim().toLowerCase().removeCharacters (" _-").toStdString();
    const auto it = kMap.find (norm);
    return it != kMap.end() ? juce::String (it->second) : juce::String();
}

juce::String keyFromSbuilderPath (const juce::String& path)
{
    const auto name = juce::File (path).getFileNameWithoutExtension();
    if (name.isNotEmpty())
        return slugify (name);
    return {};
}

/** One inspector guide per ML/SVM card (never a shared workflow-only key). */
juce::String guideKeyForMlOrSvmNode (const BuilderGraph::Node& node)
{
    if (BuilderGraphSvm::isSvmTrainToolNode (node))
        return "svm-train";
    if (BuilderGraphSvm::isSvmToolNode (node))
        return "svm";
    if (BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        return "riemannian-classifier";
    if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return "riemannian-manifold-viewer";

    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return "leakage-auditor";

    switch (BuilderGraphMl::cardKind (node))
    {
        case BuilderGraphMl::CardKind::epochsVectorizer:  return "epochs-vectorizer";
        case BuilderGraphMl::CardKind::labelExtractor:    return "label-extractor";
        case BuilderGraphMl::CardKind::standardScaler:    return "standard-scaler";
        case BuilderGraphMl::CardKind::bandpowerExtractor: return "bandpower-extractor";
        case BuilderGraphMl::CardKind::covarianceEstimator: return "covariance-estimator";
        case BuilderGraphMl::CardKind::trainTestSplit:    return "train-test-split";
        case BuilderGraphMl::CardKind::modelFit:          return "model-fit";
        case BuilderGraphMl::CardKind::modelPredict:      return "model-predict";
        default: break;
    }

    const auto fromFilter = keyFromFilterType (node.toolInstance.filterType);
    if (fromFilter.isNotEmpty())
        return fromFilter;

    return keyFromSbuilderPath (node.sbuilderPath);
}

juce::File executableGuidesRoot()
{
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
#if JUCE_MAC
    const auto bundle = exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/BuilderCardGuides");
    if (bundle.isDirectory())
        return bundle;
#endif
    const auto sibling = exe.getParentDirectory().getChildFile ("Resources/BuilderCardGuides");
    if (sibling.isDirectory())
        return sibling;
    return {};
}

juce::File devGuidesRoot()
{
    const auto cwd = juce::File::getCurrentWorkingDirectory();
    const juce::File candidates[] = {
        cwd.getChildFile ("Resources/BuilderCardGuides"),
        cwd.getChildFile ("../Resources/BuilderCardGuides"),
        cwd.getChildFile ("../../Resources/BuilderCardGuides"),
    };
    for (const auto& c : candidates)
        if (c.isDirectory())
            return c;
    return {};
}
} // namespace

juce::File guidesRootDirectory()
{
    if (const auto exeRoot = executableGuidesRoot(); exeRoot.isDirectory())
        return exeRoot;
    return devGuidesRoot();
}

juce::String guideKeyForNode (const BuilderGraph::Node& node)
{
    if (node.kind == BuilderGraph::NodeKind::eeg)
        return "eeg-source";
    if (node.kind == BuilderGraph::NodeKind::dataset)
        return "dataset-source";

    if (BuilderGraphMl::isMlPipelineNode (node) || BuilderGraphSvm::isSvmToolNode (node)
        || BuilderGraphSvm::isSvmTrainToolNode (node))
    {
        const auto mlKey = guideKeyForMlOrSvmNode (node);
        if (mlKey.isNotEmpty())
            return mlKey;
    }

    const auto fromPath = keyFromSbuilderPath (node.sbuilderPath);
    if (fromPath.isNotEmpty())
        return fromPath;

    if (node.builtinId.isNotEmpty())
        return slugify (node.builtinId);

    const auto fromFilter = keyFromFilterType (node.toolInstance.filterType);
    if (fromFilter.isNotEmpty())
        return fromFilter;

    return slugify (node.toolInstance.name.isNotEmpty() ? node.toolInstance.name : node.title);
}

juce::String loadGuideMarkdown (const BuilderGraph::Node& node)
{
    const auto root = guidesRootDirectory();
    const auto key = guideKeyForNode (node);

    if (root.isDirectory())
    {
        const auto specific = root.getChildFile (key + ".md");
        if (specific.existsAsFile())
            return specific.loadFileAsString();

        const auto generic = root.getChildFile ("generic-tool.md");
        if (generic.existsAsFile())
            return generic.loadFileAsString();
    }

    return {};
}
} // namespace BuilderCardGuide
