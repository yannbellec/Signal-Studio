#include "BuilderGraphMl.h"
#include "BuilderCardRenderer.h"
#include "CardParamStore.h"
#include "BuilderGraphLeakageAuditor.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphFcInspect.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphRiemannManifold.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderRejectRunner.h"
#include "BuilderGraphReject.h"
#include "BuilderParamUi.h"
#include "CardRegistry.h"
#include <algorithm>
#include <set>
#include <vector>

namespace BuilderGraphMl
{
juce::StringArray loadEventLabelsFromEpochsMeta (const juce::File& epochsDir);

namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

constexpr juce::uint32 kDataWireArgb = 0xff40c8e8;
constexpr juce::uint32 kTargetWireArgb = 0xffd060c8;
constexpr int kMaxMlClassLabels = 8;
constexpr int kMinMlClassLabels = 2;
constexpr int kLabelExtractorRemoveButtonSize = 16;
constexpr int kLabelExtractorRemoveButtonMargin = 4;
constexpr int kLabelExtractorRemoveButtonGap = 6;
constexpr int kLabelExtractorCutoffModeCount = 3;
constexpr int kLabelExtractorDefaultCutoffMode = 0;

const char* kLabelExtractorCutoffModes[] = { "Drop other", "Map to 0", "Map to 1" };

const CardManifest* resolvedManifest (const BuilderGraph::Node& node)
{
    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();
    return reg.resolveForNode (node);
}

bool manifestIsMlPipeline (const CardManifest* manifest)
{
    return manifest != nullptr && manifest->runPhase == "ml_pipeline";
}

bool nodeEmitsDataMatrix (const BuilderGraph::Node& node)
{
    if (const auto* manifest = resolvedManifest (node))
        return manifest->artifactKindForPort ("data_out") == "data_matrix";
    const auto k = BuilderGraphMl::cardKind (node);
    return k == BuilderGraphMl::CardKind::epochsVectorizer || k == BuilderGraphMl::CardKind::bandpowerExtractor
           || k == BuilderGraphMl::CardKind::covarianceEstimator;
}
} // namespace

bool emitsDataMatrixFeatures (const BuilderGraph::Node& node)
{
    return nodeEmitsDataMatrix (node);
}

constexpr int kLabelExtractorAutoParamIndex = 0;

bool labelExtractorUsesAutoClasses (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::labelExtractor && node.mlAutoClassFromFile;
}

int labelExtractorManualClassRowCount (const BuilderGraph::Node& node)
{
    BuilderGraph::Node mutableNode (node);
    ensureMlClassLabels (mutableNode);
    return juce::jmax (2, mutableNode.mlClassLabels.size());
}

int labelExtractorClassRowCount (const BuilderGraph::Node& node)
{
    return labelExtractorManualClassRowCount (node);
}

int labelExtractorAddParamIndex (const BuilderGraph::Node& node)
{
    juce::ignoreUnused (node);
    return kLabelExtractorAutoParamIndex + 1 + labelExtractorManualClassRowCount (node);
}

int labelExtractorCutoffParamIndex (const BuilderGraph::Node& node)
{
    juce::ignoreUnused (node);
    return labelExtractorAddParamIndex (node) + 1;
}

int labelExtractorClassIndexForParam (const BuilderGraph::Node& node, const int paramIndex)
{
    if (cardKind (node) != CardKind::labelExtractor)
        return -1;
    const int classParam = paramIndex - (kLabelExtractorAutoParamIndex + 1);
    if (classParam < 0 || classParam >= labelExtractorManualClassRowCount (node))
        return -1;
    return classParam;
}

namespace
{

int labelExtractorCutoffModeIndex (const BuilderGraph::Node& node)
{
    return juce::jlimit (0, kLabelExtractorCutoffModeCount - 1, node.toolInstance.orderLow);
}

juce::String labelExtractorCutoffModeLabel (const int index)
{
    const int i = juce::jlimit (0, kLabelExtractorCutoffModeCount - 1, index);
    return kLabelExtractorCutoffModes[(size_t) i];
}

void syncMlClassLabelsToLegacyFieldsImpl (BuilderGraph::Node& node)
{
    node.mlClass0Label = node.mlClassLabels.size() > 0 ? node.mlClassLabels[0] : juce::String();
    node.mlClass1Label = node.mlClassLabels.size() > 1 ? node.mlClassLabels[1] : juce::String();
}

juce::Array<juce::var> binaryClassLabelsJsonArray (BuilderGraph::Node& node)
{
    ensureMlClassLabels (node);
    juce::Array<juce::var> arr;
    for (int i = 0; i < kMinMlClassLabels; ++i)
        arr.add (node.mlClassLabels[i]);
    return arr;
}

CardKind kindFromFilter (const juce::String& ft)
{
    if (ft.equalsIgnoreCase ("MlEpochsVectorizer"))
        return CardKind::epochsVectorizer;
    if (ft.equalsIgnoreCase ("MlLabelExtractor"))
        return CardKind::labelExtractor;
    if (ft.equalsIgnoreCase ("MlStandardScaler"))
        return CardKind::standardScaler;
    if (ft.equalsIgnoreCase ("MlBandpowerExtractor"))
        return CardKind::bandpowerExtractor;
    if (ft.equalsIgnoreCase ("MlCovarianceEstimator"))
        return CardKind::covarianceEstimator;
    if (ft.equalsIgnoreCase ("MlTrainTestSplit"))
        return CardKind::trainTestSplit;
    if (ft.equalsIgnoreCase ("MlModelFit"))
        return CardKind::modelFit;
    if (ft.equalsIgnoreCase ("MlModelPredict"))
        return CardKind::modelPredict;
    return CardKind::none;
}

CardKind kindFromBuiltin (const juce::String& id)
{
    const auto u = id.toUpperCase();
    if (u == "EPOCHS VECTORIZER" || u == "EPOCHS_VECTORIZER")
        return CardKind::epochsVectorizer;
    if (u == "LABEL EXTRACTOR" || u == "LABEL_EXTRACTOR")
        return CardKind::labelExtractor;
    if (u == "STANDARD SCALER" || u == "STANDARD_SCALER")
        return CardKind::standardScaler;
    if (u == "BANDPOWER EXTRACTOR" || u == "BANDPOWER_EXTRACTOR")
        return CardKind::bandpowerExtractor;
    if (u == "COVARIANCE ESTIMATOR" || u == "COVARIANCE_ESTIMATOR")
        return CardKind::covarianceEstimator;
    if (u == "TRAIN TEST SPLIT" || u == "TRAIN_TEST_SPLIT")
        return CardKind::trainTestSplit;
    if (u == "MODEL FIT" || u == "MODEL_FIT")
        return CardKind::modelFit;
    if (u == "MODEL PREDICT" || u == "MODEL_PREDICT")
        return CardKind::modelPredict;
    return CardKind::none;
}

int countLeftMlInputPorts (const BuilderGraph::Node& node)
{
    int n = 0;
    if (acceptsModelInput (node))
        ++n;
    if (acceptsMlDataInput (node))
        ++n;
    if (acceptsMlTargetInput (node))
        ++n;
    return n;
}

int rightMlOutputSlotCount (const BuilderGraph::Node& node)
{
    int slots = mlDataOutPortCount (node) + mlTargetOutPortCount (node);
    if (canEmitModelOut (node))
        ++slots;
    return juce::jmax (slots, 1);
}

juce::Point<int> rightMlOutputPortPosition (const BuilderGraph::Node& node, const int slotIndex, const Recording* recording)
{
    const int leftN = countLeftMlInputPorts (node);
    const int rightN = rightMlOutputSlotCount (node);
    const auto band = BuilderGraphMlPorts::computeBand (node, leftN, rightN, recording);
    const int row = BuilderGraphMlPorts::rightRowForOutputSlot (slotIndex, band.rowCount);
    return BuilderGraphMlPorts::rightPortAtRow (node, row, band);
}

juce::Point<int> leftMlInputPortPosition (const BuilderGraph::Node& node, int slotIndex, const Recording* recording)
{
    const int leftN = countLeftMlInputPorts (node);
    const int rightN = rightMlOutputSlotCount (node);
    const auto band = BuilderGraphMlPorts::computeBand (node, leftN, rightN, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, slotIndex, band);
}

int leftMlInputSlotForModel (const BuilderGraph::Node& node)
{
    if (! acceptsModelInput (node))
        return -1;
    return 0;
}

int leftMlInputSlotForData (const BuilderGraph::Node& node)
{
    if (! acceptsMlDataInput (node))
        return -1;
    int slot = 0;
    if (acceptsModelInput (node))
        ++slot;
    return slot;
}

int leftMlInputSlotForTarget (const BuilderGraph::Node& node)
{
    if (! acceptsMlTargetInput (node))
        return -1;
    int slot = 0;
    if (acceptsModelInput (node))
        ++slot;
    if (acceptsMlDataInput (node))
        ++slot;
    return slot;
}
} // namespace

void applyLabelExtractorCreationDefaults (Recording::ToolInstance& tool)
{
    if (tool.filterType.equalsIgnoreCase ("MlLabelExtractor")
        || tool.name.equalsIgnoreCase ("Label Extractor"))
    {
        tool.orderLow = kLabelExtractorDefaultCutoffMode;
    }
}

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (BuilderGraphSvm::isSvmToolNode (node) || BuilderGraphEegNet::isEegNetToolNode (node)
        || BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        return 34;
    if (BuilderGraphDl::isDlPipelineNode (node))
        return BuilderGraphDl::mlPortStripHeight (node, recording);
    if (! isMlPipelineNode (node))
        return 0;

    const int leftN = countLeftMlInputPorts (node);
    const int rightSlots = rightMlOutputSlotCount (node);
    return BuilderGraphMlPorts::stripHeightForRowCount (juce::jmax (leftN, rightSlots, 1));
}

bool usesMlStylePortLayout (const BuilderGraph::Node& node)
{
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return true;
    return isMlPipelineNode (node) || BuilderGraphSvm::isSvmToolNode (node)
           || BuilderGraphRiemann::isRiemannClassifierToolNode (node)
           || BuilderGraphDl::usesDlStylePortLayout (node)
           || BuilderGraphViewerInspect::isDualPortInspectMonitor (node)
           || BuilderGraphFcInspect::isDualPortFcMatrixMonitor (node)
           || BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node);
}

bool usesStandardPipelineOutPort (const BuilderGraph::Node& node)
{
    if (usesMlStylePortLayout (node))
        return false;
    if (BuilderGraphSvm::isSvmTrainToolNode (node))
        return false;
    return true;
}

namespace
{
CardKind cardKindFromManifest (const CardManifest* manifest)
{
    if (manifest == nullptr)
        return CardKind::none;
    auto k = kindFromFilter (manifest->legacyFilterType);
    if (k != CardKind::none)
        return k;
    if (manifest->legacyStep.equalsIgnoreCase ("label_extractor"))
        return CardKind::labelExtractor;
    return CardKind::none;
}

void hydrateLabelExtractorFromParamsJson (BuilderGraph::Node& node)
{
    const auto* manifest = resolvedManifest (node);
    if (manifest == nullptr)
        return;

    const auto params = CardParamStore::mergedParamsObject (node, *manifest);

    if (! node.mlClassLabelsUserEdited)
    {
        const auto classes = params.getProperty ("classes", juce::var());
        if (classes.isArray() && classes.size() > 0)
        {
            node.mlClassLabels.clear();
            for (int i = 0; i < classes.size(); ++i)
            {
                const auto lbl = classes[i].toString().trim();
                if (lbl.isNotEmpty())
                    node.mlClassLabels.add (lbl);
            }
            ensureMlClassLabels (node);
            syncMlClassLabelsToLegacyFieldsImpl (node);
        }
    }

    const auto cutoff = params.getProperty ("cutoff_mode", juce::String()).toString().trim();
    if (cutoff.isNotEmpty())
    {
        for (int i = 0; i < kLabelExtractorCutoffModeCount; ++i)
        {
            if (cutoff.equalsIgnoreCase (kLabelExtractorCutoffModes[(size_t) i]))
            {
                node.toolInstance.orderLow = i;
                break;
            }
        }
    }

    const auto autoFromFile = params.getProperty ("auto_classes_from_file", juce::var());
    if (! autoFromFile.isVoid() && ! autoFromFile.isUndefined())
        node.mlAutoClassFromFile = (bool) autoFromFile;
}
} // namespace

CardKind cardKind (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return CardKind::none;

    auto k = kindFromFilter (node.toolInstance.filterType);
    if (k != CardKind::none)
        return k;
    k = kindFromBuiltin (node.builtinId);
    if (k != CardKind::none)
        return k;
    if (pathMatches (node, "epochs-vectorizer"))
        return CardKind::epochsVectorizer;
    if (pathMatches (node, "label-extractor"))
        return CardKind::labelExtractor;
    if (pathMatches (node, "standard-scaler"))
        return CardKind::standardScaler;
    if (pathMatches (node, "bandpower-extractor"))
        return CardKind::bandpowerExtractor;
    if (pathMatches (node, "covariance-estimator"))
        return CardKind::covarianceEstimator;
    if (pathMatches (node, "train-test-split"))
        return CardKind::trainTestSplit;
    if (pathMatches (node, "model-fit"))
        return CardKind::modelFit;
    if (pathMatches (node, "model-predict"))
        return CardKind::modelPredict;
    return cardKindFromManifest (resolvedManifest (node));
}

bool isMlPipelineNode (const BuilderGraph::Node& node)
{
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return true;
    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
        return true;
    if (const auto* manifest = resolvedManifest (node))
        return manifestIsMlPipeline (manifest);
    return cardKind (node) != CardKind::none;
}

void syncScalerSplitUpstreamFromConnections (BuilderGraph& graph)
{
    for (const auto& node : graph.getNodes())
    {
        if (cardKind (node) != CardKind::standardScaler)
            continue;
        auto* n = graph.findNode (node.id);
        if (n == nullptr)
            continue;
        if (n->mlDataInputFromNodeId < 0)
        {
            n->mlScalerSplitUpstream = false;
            continue;
        }
        const auto* src = graph.findNode (n->mlDataInputFromNodeId);
        n->mlScalerSplitUpstream = src != nullptr && cardKind (*src) == CardKind::trainTestSplit;
    }
}

void syncNodeState (BuilderGraph::Node& node)
{
    const auto k = cardKind (node);
    if (k == CardKind::none)
        return;

    switch (k)
    {
        case CardKind::epochsVectorizer:
            node.builtinId = "EPOCHS VECTORIZER";
            node.toolInstance.name = "Epochs Vectorizer";
            node.toolInstance.filterType = "MlEpochsVectorizer";
            break;
        case CardKind::labelExtractor:
            node.builtinId = "LABEL EXTRACTOR";
            node.toolInstance.name = "Label Extractor";
            node.toolInstance.filterType = "MlLabelExtractor";
            hydrateLabelExtractorFromParamsJson (node);
            ensureMlClassLabels (node);
            node.toolInstance.orderLow = juce::jlimit (0, kLabelExtractorCutoffModeCount - 1, node.toolInstance.orderLow);
            break;
        case CardKind::standardScaler:
            node.builtinId = "STANDARD SCALER";
            node.toolInstance.name = "Standard Scaler";
            node.toolInstance.filterType = "MlStandardScaler";
            break;
        case CardKind::bandpowerExtractor:
            node.builtinId = "BANDPOWER EXTRACTOR";
            node.toolInstance.name = "Bandpower Extractor";
            node.toolInstance.filterType = "MlBandpowerExtractor";
            break;
        case CardKind::covarianceEstimator:
            node.builtinId = "COVARIANCE ESTIMATOR";
            node.toolInstance.name = "Covariance Estimator";
            node.toolInstance.filterType = "MlCovarianceEstimator";
            break;
        case CardKind::trainTestSplit:
            node.builtinId = "TRAIN TEST SPLIT";
            node.toolInstance.name = "Train / Test Split";
            node.toolInstance.filterType = "MlTrainTestSplit";
            node.mlTestSize = juce::jlimit (0.05f, 0.5f, node.mlTestSize);
            break;
        case CardKind::modelFit:
            node.builtinId = "MODEL FIT";
            node.toolInstance.name = "Model Fit";
            node.toolInstance.filterType = "MlModelFit";
            break;
        case CardKind::modelPredict:
            node.builtinId = "MODEL PREDICT";
            node.toolInstance.name = "Model Predict";
            node.toolInstance.filterType = "MlModelPredict";
            break;
        default:
            break;
    }
}

bool acceptsEpochsInput (const BuilderGraph::Node& node)
{
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return true;
    if (const auto* manifest = resolvedManifest (node))
    {
        if (manifest->requiresEpochsBundle || manifest->portEnabled ("epochs_implicit"))
            return true;
    }
    const auto k = cardKind (node);
    return k == CardKind::epochsVectorizer || k == CardKind::labelExtractor || k == CardKind::bandpowerExtractor
           || k == CardKind::covarianceEstimator;
}

bool acceptsMlDataInput (const BuilderGraph::Node& node)
{
    if (const auto* manifest = resolvedManifest (node))
    {
        if (manifest->portEnabled ("data_in"))
            return true;
    }
    const auto k = cardKind (node);
    return k == CardKind::standardScaler || k == CardKind::trainTestSplit
           || k == CardKind::modelFit || k == CardKind::modelPredict;
}

bool acceptsMlTargetInput (const BuilderGraph::Node& node)
{
    if (const auto* manifest = resolvedManifest (node))
    {
        if (manifest->portEnabled ("target_in"))
            return true;
    }
    const auto k = cardKind (node);
    return k == CardKind::trainTestSplit || k == CardKind::modelFit;
}

bool acceptsModelInput (const BuilderGraph::Node& node)
{
    if (const auto* manifest = resolvedManifest (node))
    {
        if (manifest->portEnabled ("model_in"))
            return true;
    }
    return cardKind (node) == CardKind::modelFit || cardKind (node) == CardKind::modelPredict
           || BuilderGraphSvm::isSvmTrainToolNode (node);
}

bool canEmitMlDataOut (const BuilderGraph::Node& node)
{
    if (const auto* manifest = resolvedManifest (node))
    {
        if (manifest->portEnabled ("data_out"))
            return true;
    }
    const auto k = cardKind (node);
    return k == CardKind::epochsVectorizer || k == CardKind::standardScaler
           || k == CardKind::bandpowerExtractor || k == CardKind::covarianceEstimator
           || k == CardKind::trainTestSplit;
}

bool canEmitMlTargetOut (const BuilderGraph::Node& node)
{
    if (const auto* manifest = resolvedManifest (node))
    {
        if (manifest->portEnabled ("target_out"))
            return true;
    }
    const auto k = cardKind (node);
    return k == CardKind::labelExtractor || k == CardKind::trainTestSplit
           || k == CardKind::modelPredict;
}

bool canEmitModelOut (const BuilderGraph::Node& node)
{
    const auto k = cardKind (node);
    return k == CardKind::modelFit
           || BuilderGraphSvm::emitsUntrainedModel (node)
           || BuilderGraphRiemann::emitsUntrainedModel (node)
           || BuilderGraphFbcspClassifier::emitsUntrainedModel (node)
           || BuilderGraphXdawnClassifier::emitsUntrainedModel (node)
           || (BuilderGraphSvm::isSvmToolNode (node) && node.svmModelTrained)
           || (BuilderGraphRiemann::isRiemannClassifierToolNode (node)
               && node.riemannModelSpecJsonPath.isNotEmpty());
}

int mlDataOutPortCount (const BuilderGraph::Node& node)
{
    // Split and split-fed scaler expose X tr / X te before manifest defaults (scaler card.json lists one DATA label).
    if (cardKind (node) == CardKind::trainTestSplit)
        return 2;
    if (cardKind (node) == CardKind::standardScaler && node.mlScalerSplitUpstream)
        return 2;
    if (const auto* manifest = resolvedManifest (node))
    {
        const int manifestPorts = manifest->dataOutPortCount();
        if (manifestPorts > 0)
            return manifestPorts;
    }
    if (canEmitMlDataOut (node))
        return 1;
    return 0;
}

int mlTargetOutPortCount (const BuilderGraph::Node& node)
{
    if (cardKind (node) == CardKind::trainTestSplit)
        return 2;
    if (canEmitMlTargetOut (node))
        return 1;
    return 0;
}

juce::String mlDataOutPortLabel (const BuilderGraph::Node& node, const int portIndex)
{
    if (cardKind (node) == CardKind::trainTestSplit)
        return portIndex == 0 ? "X tr" : "X te";
    if (cardKind (node) == CardKind::standardScaler && node.mlScalerSplitUpstream)
        return portIndex == 0 ? "X tr" : "X te";
    return "DATA";
}

juce::String mlTargetOutPortLabel (const BuilderGraph::Node& node, const int portIndex)
{
    if (cardKind (node) == CardKind::trainTestSplit)
        return portIndex == 0 ? "y tr" : "y te";
    if (cardKind (node) == CardKind::modelPredict)
        return "PRED";
    return "TGT";
}

void ensureMlClassLabels (BuilderGraph::Node& node)
{
    if (cardKind (node) != CardKind::labelExtractor)
        return;

    if (node.mlClassLabels.isEmpty())
    {
        if (node.mlClass0Label.isNotEmpty() || node.mlClass1Label.isNotEmpty())
        {
            if (node.mlClass0Label.isNotEmpty())
                node.mlClassLabels.add (node.mlClass0Label);
            else
                node.mlClassLabels.add ("1");
            if (node.mlClass1Label.isNotEmpty())
                node.mlClassLabels.add (node.mlClass1Label);
        }
        else
        {
            node.mlClassLabels.add ("1");
            node.mlClassLabels.add ("2");
        }
    }

    while (node.mlClassLabels.size() < kMinMlClassLabels)
    {
        const int idx = node.mlClassLabels.size();
        if (idx == 0)
            node.mlClassLabels.add (node.mlClass0Label.isNotEmpty() ? node.mlClass0Label : juce::String ("1"));
        else if (idx == 1)
            node.mlClassLabels.add (node.mlClass1Label.isNotEmpty() ? node.mlClass1Label : juce::String ("2"));
        else
            node.mlClassLabels.add (juce::String (idx + 1));
    }

    syncMlClassLabelsToLegacyFieldsImpl (node);
}

void syncMlClassLabelsToLegacyFields (BuilderGraph::Node& node)
{
    syncMlClassLabelsToLegacyFieldsImpl (node);
}

void syncMlClassLabelsToParamsJson (BuilderGraph::Node& node)
{
    if (cardKind (node) != CardKind::labelExtractor)
        return;

    const auto* manifest = resolvedManifest (node);
    if (manifest == nullptr)
        return;

    ensureMlClassLabels (node);

    juce::DynamicObject::Ptr stored (new juce::DynamicObject());
    if (node.paramsJson.isNotEmpty() && node.paramsJson != "{}")
    {
        const auto parsed = juce::JSON::parse (node.paramsJson);
        if (parsed.isObject())
            if (auto* obj = parsed.getDynamicObject())
                for (const auto& prop : obj->getProperties())
                    stored->setProperty (prop.name, prop.value);
    }

    juce::Array<juce::var> classesArr;
    for (const auto& lbl : node.mlClassLabels)
        classesArr.add (lbl);
    stored->setProperty ("classes", classesArr);
    stored->setProperty ("auto_classes_from_file", node.mlAutoClassFromFile);
    stored->setProperty ("cutoff_mode", labelExtractorCutoffModeLabel (labelExtractorCutoffModeIndex (node)));
    node.paramsJson = juce::JSON::toString (juce::var (stored.get()), false);
}

bool addLabelExtractorClass (BuilderGraph::Node& node)
{
    if (cardKind (node) != CardKind::labelExtractor)
        return false;

    ensureMlClassLabels (node);
    if (node.mlClassLabels.size() >= kMaxMlClassLabels)
        return false;

    node.mlAutoClassFromFile = false;
    node.mlClassLabelsUserEdited = true;

    juce::StringArray choices;
    if (node.mlEventLabelsJson.isNotEmpty())
    {
        const auto parsed = juce::JSON::parse (node.mlEventLabelsJson);
        if (parsed.isArray())
            for (int i = 0; i < parsed.size(); ++i)
                choices.add (parsed[i].toString());
    }
    if (choices.isEmpty())
        choices = { "1", "2", "3", "4", "Standard", "Target", "stimulus", "response" };

    for (const auto& c : choices)
    {
        if (! node.mlClassLabels.contains (c))
        {
            node.mlClassLabels.add (c);
            syncMlClassLabelsToLegacyFieldsImpl (node);
            return true;
        }
    }

    node.mlClassLabels.add (juce::String (node.mlClassLabels.size() + 1));
    syncMlClassLabelsToLegacyFieldsImpl (node);
    return true;
}

bool canRemoveLabelExtractorClass (const BuilderGraph::Node& node, const int paramIndex)
{
    if (cardKind (node) != CardKind::labelExtractor)
        return false;

    BuilderGraph::Node mutableNode (node);
    ensureMlClassLabels (mutableNode);
    const int classIdx = labelExtractorClassIndexForParam (node, paramIndex);
    return classIdx >= 0 && mutableNode.mlClassLabels.size() > kMinMlClassLabels;
}

bool removeLabelExtractorClass (BuilderGraph::Node& node, const int paramIndex)
{
    if (! canRemoveLabelExtractorClass (node, paramIndex))
        return false;

    const int classIdx = labelExtractorClassIndexForParam (node, paramIndex);
    if (classIdx < 0)
        return false;

    ensureMlClassLabels (node);
    if (classIdx >= node.mlClassLabels.size())
        return false;

    node.mlClassLabels.remove (classIdx);
    node.mlAutoClassFromFile = false;
    node.mlClassLabelsUserEdited = true;
    syncMlClassLabelsToLegacyFieldsImpl (node);
    syncNodeState (node);
    return true;
}

juce::Rectangle<int> labelExtractorClassRemoveButtonBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! canRemoveLabelExtractorClass (node, paramIndex))
        return {};

    const auto row = BuilderGraph::paramRowBounds (node, paramIndex);
    const int d = kLabelExtractorRemoveButtonSize;
    return { row.getRight() - d - kLabelExtractorRemoveButtonMargin,
             row.getCentreY() - d / 2,
             d,
             d };
}

juce::Rectangle<int> labelExtractorClassTextBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto row = BuilderGraph::paramRowBounds (node, paramIndex);
    const auto label = BuilderGraph::paramLabelBounds (node, paramIndex);
    constexpr int labelControlGap = 8;
    const int x = label.getRight() + labelControlGap;
    int right = row.getRight();
    if (canRemoveLabelExtractorClass (node, paramIndex))
    {
        const auto btn = labelExtractorClassRemoveButtonBounds (node, paramIndex);
        right = btn.getX() - kLabelExtractorRemoveButtonGap;
    }
    return { x, label.getY(), juce::jmax (24, right - x), label.getHeight() };
}

bool paramIsLabelExtractorAddClassRow (const BuilderGraph::Node& node, const int paramIndex)
{
    return cardKind (node) == CardKind::labelExtractor && paramIndex == labelExtractorAddParamIndex (node);
}

bool paramIsLabelExtractorCutoffRow (const BuilderGraph::Node& node, const int paramIndex)
{
    return cardKind (node) == CardKind::labelExtractor && paramIndex == labelExtractorCutoffParamIndex (node);
}

juce::Rectangle<int> labelExtractorAddRowBounds (const BuilderGraph::Node& node)
{
    return BuilderGraph::paramRowBounds (node, labelExtractorAddParamIndex (node)).reduced (8, 4);
}

int paramRowCount (const BuilderGraph::Node& node)
{
    switch (cardKind (node))
    {
        case CardKind::labelExtractor:
            return labelExtractorManualClassRowCount (node) + 3;
        case CardKind::trainTestSplit:
            return 2;
        case CardKind::modelFit:
            return 3;
        case CardKind::modelPredict:
            return 2;
        case CardKind::standardScaler:
            return node.mlScalerSplitUpstream ? 2 : 1;
        case CardKind::epochsVectorizer:
        case CardKind::bandpowerExtractor:
            return 2;
        case CardKind::covarianceEstimator:
            return 2;
        default:
            break;
    }
    if (BuilderCardRenderer::nodeUsesManifestParams (node))
        return (int) BuilderCardRenderer::paramRowsForNode (node).size();
    return 0;
}

namespace
{
const char* kCovEstimators[] = { "SCM", "Ledoit-Wolf", "OAS", "MCD" };
constexpr int kCovEstimatorCount = 4;

juce::String covarianceEstimatorLabel (const BuilderGraph::Node& node)
{
    return kCovEstimators[juce::jlimit (0, kCovEstimatorCount - 1, node.mlCovarianceEstimator)];
}

void stepCovarianceEstimator (BuilderGraph::Node& node, const bool next)
{
    node.mlCovarianceEstimator = next ? (node.mlCovarianceEstimator + 1) % kCovEstimatorCount
                                    : (node.mlCovarianceEstimator + kCovEstimatorCount - 1) % kCovEstimatorCount;
}
} // namespace

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    switch (cardKind (node))
    {
        case CardKind::labelExtractor:
        {
            BuilderGraph::Node mutableNode (node);
            ensureMlClassLabels (mutableNode);
            std::vector<std::pair<juce::String, juce::String>> rows;
            rows.push_back ({ "Auto from file", mutableNode.mlAutoClassFromFile ? "On" : "Off" });
            for (int i = 0; i < labelExtractorClassRowCount (node); ++i)
            {
                const auto lbl = mutableNode.mlClassLabels.size() > i ? mutableNode.mlClassLabels[i] : juce::String();
                rows.push_back ({ "Class " + juce::String (i), lbl.isEmpty() ? "-" : lbl });
            }
            rows.push_back ({ {}, {} });
            rows.push_back ({ "Cutoff", labelExtractorCutoffModeLabel (labelExtractorCutoffModeIndex (mutableNode)) });
            return rows;
        }
        case CardKind::trainTestSplit:
            return { { "Test size", juce::String ((int) std::lround (node.mlTestSize * 100.0f)) + "%" },
                     { "Shuffle", node.mlShuffle ? "On" : "Off" } };
        case CardKind::modelFit:
            return { { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
                     { "DATA", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" },
                     { "TARGET", node.mlTargetInputFromNodeId >= 0 ? "Linked" : "-" } };
        case CardKind::modelPredict:
            return { { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
                     { "DATA", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" } };
        case CardKind::standardScaler:
            if (node.mlScalerSplitUpstream)
                return { { "Mode", "Fit train / apply test" },
                         { "DATA IN", node.mlDataInputFromNodeId >= 0 ? "Split X tr" : "-" } };
            return { { "DATA IN", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" } };
        case CardKind::epochsVectorizer:
        case CardKind::bandpowerExtractor:
        {
            const juce::String epLabel =
                (node.mlEpochingSourceNodeId >= 0 || node.inputFromNodeId >= 0) ? "Linked" : "-";
            if (cardKind (node) == CardKind::epochsVectorizer)
                return { { "Epochs", epLabel },
                         { "Note", "Short epochs only" } };
            return { { "Epochs", epLabel },
                     { "Features", "5 bands x ch" } };
        }
        case CardKind::covarianceEstimator:
        {
            const juce::String epLabel =
                (node.mlEpochingSourceNodeId >= 0 || node.inputFromNodeId >= 0) ? "Linked" : "-";
            return { { "Estimator", covarianceEstimatorLabel (node) },
                     { "Filter Bank", node.mlCovarianceFilterBank ? "On" : "Off" } };
        }
        default:
            return {};
    }
}

juce::String paramLabel (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto rows = paramsRows (node);
    if (paramIndex >= 0 && paramIndex < (int) rows.size())
        return rows[(size_t) paramIndex].first;
    return {};
}

bool paramIsLinkStatus (const BuilderGraph::Node& node, const int paramIndex)
{
    switch (cardKind (node))
    {
        case CardKind::modelFit:
            return paramIndex >= 0 && paramIndex <= 2;
        case CardKind::modelPredict:
            return paramIndex == 0 || paramIndex == 1;
        case CardKind::standardScaler:
            return node.mlScalerSplitUpstream ? paramIndex == 1 : paramIndex == 0;
        case CardKind::epochsVectorizer:
        case CardKind::bandpowerExtractor:
            return paramIndex == 0;
        default:
            return false;
    }
}

bool paramIsTextField (const BuilderGraph::Node& node, const int paramIndex)
{
    return cardKind (node) == CardKind::labelExtractor
           && labelExtractorClassIndexForParam (node, paramIndex) >= 0;
}

bool paramIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIsLinkStatus (node, paramIndex) || paramIsLabelExtractorAddClassRow (node, paramIndex))
        return false;
    if (cardKind (node) == CardKind::covarianceEstimator && paramIndex == 0)
        return true;
    if (cardKind (node) != CardKind::labelExtractor)
        return false;
    return paramIsLabelExtractorCutoffRow (node, paramIndex);
}

void setLabelExtractorClassText (BuilderGraph::Node& node, const int paramIndex, const juce::String& text)
{
    const int classIdx = labelExtractorClassIndexForParam (node, paramIndex);
    if (classIdx < 0)
        return;

    ensureMlClassLabels (node);
    while (node.mlClassLabels.size() <= classIdx)
        node.mlClassLabels.add (juce::String (node.mlClassLabels.size() + 1));

    node.mlClassLabels.set (classIdx, text.trim());
    node.mlAutoClassFromFile = false;
    node.mlClassLabelsUserEdited = true;
    syncMlClassLabelsToLegacyFieldsImpl (node);
    syncMlClassLabelsToParamsJson (node);
    syncNodeState (node);
}

bool paramIsSlider (const BuilderGraph::Node& node, const int paramIndex)
{
    return cardKind (node) == CardKind::trainTestSplit && paramIndex == 0;
}

bool paramIsToggle (const BuilderGraph::Node& node, const int paramIndex)
{
    if (cardKind (node) == CardKind::labelExtractor && paramIndex == kLabelExtractorAutoParamIndex)
        return true;
    if (cardKind (node) == CardKind::covarianceEstimator && paramIndex == 1)
        return true;
    return cardKind (node) == CardKind::trainTestSplit && paramIndex == 1;
}

juce::Rectangle<int> mlToggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsToggle (node, paramIndex))
        return {};
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    constexpr int trackW = 36;
    constexpr int trackH = 16;
    const int w = juce::jmin (trackW, control.getWidth());
    const int h = juce::jmin (trackH, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    if (cardKind (node) == CardKind::covarianceEstimator)
    {
        if (paramIndex == 0)
            stepCovarianceEstimator (node, next);
        else if (paramIndex == 1)
            node.mlCovarianceFilterBank = ! node.mlCovarianceFilterBank;
        return;
    }
    if (cardKind (node) == CardKind::labelExtractor)
    {
        if (paramIndex == kLabelExtractorAutoParamIndex)
        {
            node.mlAutoClassFromFile = ! node.mlAutoClassFromFile;
            if (node.mlAutoClassFromFile)
                node.mlClassLabelsUserEdited = false;
            syncMlClassLabelsToParamsJson (node);
            syncNodeState (node);
            return;
        }
        if (paramIsLabelExtractorCutoffRow (node, paramIndex))
        {
            const int idx = labelExtractorCutoffModeIndex (node);
            node.toolInstance.orderLow = next ? (idx + 1) % kLabelExtractorCutoffModeCount
                                              : (idx + kLabelExtractorCutoffModeCount - 1) % kLabelExtractorCutoffModeCount;
            syncMlClassLabelsToParamsJson (node);
            syncNodeState (node);
            return;
        }

        juce::ignoreUnused (paramIndex, next);
    }
    else if (cardKind (node) == CardKind::trainTestSplit)
    {
        if (paramIndex == 0)
        {
            const float step = 0.05f;
            node.mlTestSize = juce::jlimit (0.05f, 0.5f, node.mlTestSize + (next ? step : -step));
        }
        else if (paramIndex == 1)
            node.mlShuffle = ! node.mlShuffle;
    }
    syncNodeState (node);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (node.collapsed || paramRowCount (node) <= 0)
        return result;

    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (paramIsLabelExtractorAddClassRow (node, i))
        {
            if (labelExtractorAddRowBounds (node).contains (p))
            {
                result.paramIndex = i;
                result.kind = BuilderGraph::NotchParamHitKind::addClass;
                return result;
            }
            continue;
        }
        if (paramIsLinkStatus (node, i))
            continue;
        if (paramIsSlider (node, i) && sliderBounds (node, i).contains (p))
        {
            result.paramIndex = i;
            result.kind = BuilderGraph::NotchParamHitKind::slider;
            return result;
        }
        if (paramIsToggle (node, i))
        {
            if (BuilderGraph::paramControlBounds (node, i).contains (p))
            {
                result.paramIndex = i;
                result.kind = BuilderGraph::NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }
        if (paramIsTextField (node, i))
        {
            if (canRemoveLabelExtractorClass (node, i))
            {
                const auto removeBtn = labelExtractorClassRemoveButtonBounds (node, i);
                if (removeBtn.contains (p))
                {
                    result.paramIndex = i;
                    result.kind = BuilderGraph::NotchParamHitKind::removeClass;
                    return result;
                }
            }
            if (labelExtractorClassTextBounds (node, i).contains (p))
            {
                result.paramIndex = i;
                result.kind = BuilderGraph::NotchParamHitKind::textField;
                return result;
            }
            continue;
        }
        if (BuilderParamUi::tryAssignParamControlHit (result, node, i, p, paramIsDropdown (node, i)))
            return result;
    }
    return result;
}

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (node, paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (cardKind (node) == CardKind::trainTestSplit && paramIndex == 0)
        return (node.mlTestSize - 0.05f) / 0.45f;
    return 0.0f;
}

juce::String sliderDisplayValue (const BuilderGraph::Node& node, const int paramIndex)
{
    if (cardKind (node) == CardKind::trainTestSplit && paramIndex == 0)
        return juce::String ((int) std::lround (node.mlTestSize * 100.0f)) + "%";
    return {};
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (cardKind (node) == CardKind::trainTestSplit && paramIndex == 0)
        node.mlTestSize = 0.05f + juce::jlimit (0.0f, 1.0f, t) * 0.45f;
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 20 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isMlPipelineNode (node)
           && (node.rejectLastError.isNotEmpty() || node.rejectLastMessage.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    if (node.mlRunWarning && node.rejectLastWarning.isNotEmpty())
        return node.rejectLastWarning;
    return node.rejectLastMessage;
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    const int h = statusBannerHeight (node);
    if (h <= 0)
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), h };
}

void setRunStatus (BuilderGraph::Node& node, const juce::String& message, const int nSamples, const int nFeatures)
{
    node.rejectLastError.clear();
    node.mlRunWarning = false;
    node.rejectLastWarning.clear();
    node.rejectLastMessage = message;
    node.mlLastSampleCount = nSamples;
    node.mlLastFeatureCount = nFeatures;
}

void setRunWarning (BuilderGraph::Node& node,
                    const juce::String& warningMessage,
                    const juce::String& summary,
                    const int nSamples,
                    const int nFeatures)
{
    node.rejectLastError.clear();
    node.mlRunWarning = true;
    node.rejectLastWarning = warningMessage;
    node.rejectLastMessage = summary;
    node.mlLastSampleCount = nSamples;
    node.mlLastFeatureCount = nFeatures;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastError = error;
    node.mlRunWarning = false;
    node.rejectLastWarning.clear();
    node.rejectLastMessage.clear();
    node.mlLastSampleCount = -1;
    node.mlLastFeatureCount = -1;
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectLastError.clear();
    node.mlRunWarning = false;
    node.rejectLastWarning.clear();
    node.rejectLastMessage.clear();
}

void setArtifactPath (BuilderGraph::Node& node, const juce::File& manifestPath)
{
    node.mlArtifactPath = manifestPath.getFullPathName();
}

juce::Colour dataWireColour()
{
    return juce::Colour (kDataWireArgb);
}

juce::Colour targetWireColour()
{
    return juce::Colour (kTargetWireArgb);
}

juce::Point<int> mlDataOutPortPosition (const BuilderGraph::Node& node, const int portIndex, const Recording* recording)
{
    return rightMlOutputPortPosition (node, portIndex, recording);
}

juce::Point<int> mlDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const int slot = leftMlInputSlotForData (node);
    if (slot < 0)
    {
        const auto band = BuilderGraphMlPorts::computeBand (node, 0, 1, recording);
        return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
    }
    return leftMlInputPortPosition (node, slot, recording);
}

juce::Point<int> mlTargetOutPortPosition (const BuilderGraph::Node& node, const int portIndex, const Recording* recording)
{
    return rightMlOutputPortPosition (node, mlDataOutPortCount (node) + portIndex, recording);
}

juce::Point<int> mlTargetInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const int slot = leftMlInputSlotForTarget (node);
    if (slot < 0)
    {
        const auto band = BuilderGraphMlPorts::computeBand (node, 0, 1, recording);
        return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
    }
    return leftMlInputPortPosition (node, slot, recording);
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return rightMlOutputPortPosition (node, mlDataOutPortCount (node) + mlTargetOutPortCount (node), recording);
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const int slot = leftMlInputSlotForModel (node);
    if (slot < 0)
        return BuilderGraphSvm::modelInPortPosition (node, recording);
    return leftMlInputPortPosition (node, slot, recording);
}

namespace
{
bool isPlaceholderClassPair (const juce::String& class0, const juce::String& class1)
{
    return class0.isEmpty() && class1.isEmpty();
}

bool eventLabelMatchesList (const juce::String& label, const juce::StringArray& events)
{
    if (label.isEmpty() || events.isEmpty())
        return false;
    if (events.contains (label))
        return true;
    const auto trimmed = label.trim();
    for (const auto& e : events)
        if (e.trim() == trimmed)
            return true;
    return false;
}

bool eventLabelMatchesEpochsMeta (const juce::String& label,
                                  const juce::StringArray& eventKeys,
                                  const juce::var& metaRoot)
{
    if (eventLabelMatchesList (label, eventKeys))
        return true;
    if (label.isEmpty() || ! metaRoot.isObject())
        return false;

    const auto trimmed = label.trim();

    const auto markerToGlobal = metaRoot.getProperty ("marker_to_global_code", juce::var());
    if (markerToGlobal.isObject())
    {
        if (markerToGlobal.hasProperty (trimmed))
            return true;
        if (auto* obj = markerToGlobal.getDynamicObject())
            for (const auto& prop : obj->getProperties())
                if (prop.name.toString().trim().equalsIgnoreCase (trimmed))
                    return true;
    }

    const auto countsVar = metaRoot.getProperty ("event_counts", juce::var());
    if (countsVar.isObject())
    {
        if ((int) countsVar.getProperty (trimmed, 0) > 0)
            return true;
    }

    const auto eventId = metaRoot.getProperty ("event_id", juce::var());
    if (eventId.isObject())
    {
        if (eventId.hasProperty (trimmed))
            return true;
        if (trimmed.containsOnly ("0123456789"))
        {
            const int code = trimmed.getIntValue();
            if (auto* obj = eventId.getDynamicObject())
                for (const auto& prop : obj->getProperties())
                    if ((int) prop.value == code)
                        return true;
        }
    }

    const auto markerIds = metaRoot.getProperty ("marker_ids", juce::var());
    if (markerIds.isArray())
    {
        for (int i = 0; i < markerIds.size(); ++i)
            if (markerIds[i].toString().trim().equalsIgnoreCase (trimmed))
                return true;
    }

    const auto markerMap = metaRoot.getProperty ("marker_to_event", juce::var());
    if (markerMap.isObject())
    {
        if (auto* obj = markerMap.getDynamicObject())
            for (const auto& prop : obj->getProperties())
                if (prop.name.toString().trim().equalsIgnoreCase (trimmed))
                    return true;
    }
    return false;
}

bool binaryClassLabelsResolvableInEpochsMeta (const juce::String& class0,
                                              const juce::String& class1,
                                              const juce::StringArray& eventKeys,
                                              const juce::var& metaRoot)
{
    return eventLabelMatchesEpochsMeta (class0, eventKeys, metaRoot)
           && eventLabelMatchesEpochsMeta (class1, eventKeys, metaRoot);
}

bool isRestEventKey (const juce::String& key)
{
    const auto low = key.trim().toLowerCase();
    return low == "t0" || low == "rest" || low == "baseline" || key.trim() == "0";
}

/** Pick two class labels that exist in epochs_meta event_id / event_counts (e.g. "1", "59"). */
BinaryClassLabels pickBinaryClassesFromEventCounts (const juce::var& metaRoot, const juce::StringArray& eventKeys)
{
    BinaryClassLabels out;
    if (eventKeys.size() < 2 || ! metaRoot.isObject())
        return out;

    const auto countsVar = metaRoot.getProperty ("event_counts", juce::var());
    if (! countsVar.isObject())
        return out;

    struct ScoredKey
    {
        juce::String key;
        int count = 0;
    };
    std::vector<ScoredKey> scored;

    for (const auto& key : eventKeys)
    {
        if (isRestEventKey (key))
            continue;
        const int c = (int) countsVar.getProperty (key, 0);
        if (c > 0)
            scored.push_back ({ key, c });
    }

    std::sort (scored.begin(), scored.end(), [] (const ScoredKey& a, const ScoredKey& b)
    {
        return a.count > b.count;
    });

    if (scored.size() >= 2)
    {
        out.class0 = scored[0].key;
        out.class1 = scored[1].key;
        out.valid = true;
        return out;
    }

    if (scored.size() == 1 && eventKeys.size() >= 2)
    {
        for (const auto& key : eventKeys)
        {
            if (key == scored[0].key || isRestEventKey (key))
                continue;
            const int c = (int) countsVar.getProperty (key, 0);
            if (c > 0)
            {
                out.class0 = scored[0].key;
                out.class1 = key;
                out.valid = true;
                return out;
            }
        }
    }
    return out;
}

BinaryClassLabels pickBinaryClassesFromMarkerIds (const juce::var& metaRoot, const juce::StringArray& eventKeys)
{
    BinaryClassLabels out;
    if (! metaRoot.isObject())
        return out;

    const auto markerMap = metaRoot.getProperty ("marker_to_event", juce::var());
    const auto countsVar = metaRoot.getProperty ("event_counts", juce::var());
    if (! markerMap.isObject() || ! countsVar.isObject())
        return out;

    struct ScoredMarker
    {
        juce::String markerId;
        int count = 0;
    };
    std::vector<ScoredMarker> scored;

    const auto scoreId = [&] (const juce::String& markerId)
    {
        if (markerId.containsOnly ("0123456789"))
            return;
        if (isRestEventKey (markerId))
            return;
        const auto evKey = markerMap.getProperty (markerId, juce::var()).toString();
        juce::String label = evKey;
        if (label.isEmpty() || ! eventKeys.contains (label))
        {
            if (eventKeys.contains (markerId))
                label = markerId;
            else
                return;
        }
        if (isRestEventKey (label))
            return;
        const int c = (int) countsVar.getProperty (label, 0);
        if (c <= 0)
            return;
        scored.push_back ({ markerId, c });
    };

    const auto markerIds = metaRoot.getProperty ("marker_ids", juce::var());
    if (markerIds.isArray())
    {
        for (int i = 0; i < markerIds.size(); ++i)
            scoreId (markerIds[i].toString());
    }
    if (scored.empty() && markerMap.getDynamicObject() != nullptr)
    {
        for (const auto& prop : markerMap.getDynamicObject()->getProperties())
            scoreId (prop.name.toString());
    }

    std::sort (scored.begin(), scored.end(), [] (const ScoredMarker& a, const ScoredMarker& b)
    {
        return a.count > b.count;
    });

    if (scored.size() >= 2)
    {
        out.class0 = scored[0].markerId;
        out.class1 = scored[1].markerId;
        out.valid = true;
    }
    return out;
}

BinaryClassLabels pickDefaultBinaryClassesFromMeta (const juce::var& metaRoot, const juce::StringArray& eventKeys)
{
    BinaryClassLabels out;
    if (eventKeys.size() < 2)
        return out;

    if (metaRoot.isObject())
    {
        out = pickBinaryClassesFromMarkerIds (metaRoot, eventKeys);
        if (out.valid)
            return out;

        out = pickBinaryClassesFromEventCounts (metaRoot, eventKeys);
        if (out.valid)
            return out;

        const auto markerMap = metaRoot.getProperty ("marker_to_event", juce::var());
        if (markerMap.isObject())
        {
            const auto pickMarker = [&] (const char* id) -> juce::String
            {
                return markerMap.getProperty (id, juce::var()).toString();
            };
            const auto t1 = pickMarker ("T1");
            const auto t2 = pickMarker ("T2");
            if (t1.isNotEmpty() && t2.isNotEmpty() && eventKeys.contains (t1) && eventKeys.contains (t2))
            {
                out.class0 = t1;
                out.class1 = t2;
                out.valid = true;
                return out;
            }
        }

        const auto countsVar = metaRoot.getProperty ("event_counts", juce::var());
        if (countsVar.isObject() && eventKeys.size() >= 3)
        {
            int maxCount = -1;
            juce::String maxKey;
            for (const auto& key : eventKeys)
            {
                const int c = (int) countsVar.getProperty (key, 0);
                if (c > maxCount)
                {
                    maxCount = c;
                    maxKey = key;
                }
            }
            juce::StringArray rest;
            for (const auto& key : eventKeys)
            {
                const int c = (int) countsVar.getProperty (key, 0);
                if (key == maxKey && maxCount > 0 && c > maxCount * 0.85f && eventKeys.size() >= 3)
                    continue;
                const auto low = key.toLowerCase();
                if (low.contains ("rest") || low == "t0")
                    continue;
                rest.add (key);
            }
            if (rest.size() >= 2)
            {
                out.class0 = rest[0];
                out.class1 = rest[1];
                out.valid = true;
                return out;
            }
        }
    }

    if (eventKeys.size() == 2)
    {
        out.class0 = eventKeys[0];
        out.class1 = eventKeys[1];
        out.valid = true;
        return out;
    }

    if (eventKeys.size() >= 3)
    {
        out.class0 = eventKeys[1];
        out.class1 = eventKeys[2];
        out.valid = true;
    }
    return out;
}

void applyBinaryClassesToNode (BuilderGraph::Node& node, const BinaryClassLabels& labels, const juce::String& eventsJson)
{
    if (! labels.valid)
        return;
    node.mlClassLabels.clear();
    node.mlClassLabels.add (labels.class0);
    node.mlClassLabels.add (labels.class1);
    syncMlClassLabelsToLegacyFieldsImpl (node);
    syncMlClassLabelsToParamsJson (node);
    if (eventsJson.isNotEmpty())
        node.mlEventLabelsJson = eventsJson;
}

bool applyAutoClassesFromEpochsForNodeImpl (BuilderGraph& graph, const int labelNodeId, const juce::File& epochsDir)
{
    auto* n = graph.findNode (labelNodeId);
    if (n == nullptr || cardKind (*n) != CardKind::labelExtractor)
        return false;
    if (! n->mlAutoClassFromFile || n->mlClassLabelsUserEdited)
        return true;
    if (! epochsDir.isDirectory() || ! BuilderRejectRunner::hasEpochsBundle (epochsDir))
        return false;

    const auto eventKeys = loadEventLabelsFromEpochsMeta (epochsDir);
    const auto metaParsed = juce::JSON::parse (epochsDir.getChildFile ("epochs_meta.json"));
    auto picked = pickDefaultBinaryClassesFromMeta (metaParsed, eventKeys);
    if (! picked.valid)
        return false;

    juce::Array<juce::var> arr;
    for (const auto& k : eventKeys)
        arr.add (k);
    const auto eventsJson = juce::JSON::toString (juce::var (arr), false);
    applyBinaryClassesToNode (*n, picked, eventsJson);
    return true;
}
} // namespace

bool applyAutoClassesFromEpochsForNode (BuilderGraph& graph, const int labelNodeId, const juce::File& epochsDir)
{
    const bool ok = applyAutoClassesFromEpochsForNodeImpl (graph, labelNodeId, epochsDir);
    if (ok)
        if (auto* n = graph.findNode (labelNodeId))
            syncNodeState (*n);
    return ok;
}

void applyRunClassLabels (BuilderGraph::Node& node, const juce::String& class0, const juce::String& class1)
{
    if (cardKind (node) != CardKind::labelExtractor)
        return;
    if (class0.isEmpty() || class1.isEmpty())
        return;

    node.mlClassLabels.clear();
    node.mlClassLabels.add (class0);
    node.mlClassLabels.add (class1);
    syncMlClassLabelsToLegacyFields (node);
    syncNodeState (node);
}

bool usesBinaryClassResolution (CardKind k)
{
    switch (k)
    {
        case CardKind::labelExtractor:
        case CardKind::bandpowerExtractor:
        case CardKind::epochsVectorizer:
        case CardKind::covarianceEstimator:
            return true;
        default:
            return false;
    }
}

bool isBinaryClassPipelineNode (const BuilderGraph::Node& node)
{
    if (usesBinaryClassResolution (cardKind (node)))
        return true;
    return BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::epochsTensorizer;
}

namespace
{
bool labelExtractorUsesManualClasses (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::labelExtractor && ! node.mlAutoClassFromFile;
}

bool nodeUsesManualBinaryClassTruth (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    if (labelExtractorUsesManualClasses (node))
        return true;
    if (const auto* lab = findLinkedLabelExtractorForFeatureNode (graph, node.id))
        return ! lab->mlAutoClassFromFile;
    return false;
}
} // namespace

void applyBinaryClassRunOutcome (BuilderGraph& graph,
                                 BuilderGraph::Node& node,
                                 const BinaryClassRunOutcome& outcome,
                                 const bool skipStatusUpdate)
{
    const auto k = cardKind (node);
    const bool isDlTensorizer = BuilderGraphDl::cardKind (node) == BuilderGraphDl::CardKind::epochsTensorizer;
    if (! usesBinaryClassResolution (k) && ! isDlTensorizer)
        return;

    const bool strictManual = nodeUsesManualBinaryClassTruth (graph, node);

    if (strictManual && outcome.warning.isNotEmpty())
    {
        setRunError (node,
                     "Strict manual mode: class frequency fallback is forbidden. "
                     + outcome.warning);
        return;
    }

    if (outcome.resolvedClass0.isNotEmpty() && outcome.resolvedClass1.isNotEmpty())
    {
        if (k == CardKind::labelExtractor)
            applyRunClassLabels (node, outcome.resolvedClass0, outcome.resolvedClass1);
        else if (const auto* lab = findLinkedLabelExtractorForFeatureNode (graph, node.id))
            if (auto* labN = graph.findNode (lab->id))
                applyRunClassLabels (*labN, outcome.resolvedClass0, outcome.resolvedClass1);
    }

    if (skipStatusUpdate)
        return;

    const bool hasWarn = outcome.warning.isNotEmpty() && ! strictManual;
    if (hasWarn)
        setRunWarning (node, outcome.warning, outcome.summary, outcome.nSamples, outcome.nFeatures);
    else if (isDlTensorizer)
        BuilderGraphDl::setRunStatus (node, outcome.summary, outcome.nSamples, outcome.nFeatures);
    else
        setRunStatus (node, outcome.summary, outcome.nSamples, outcome.nFeatures);

    if (hasWarn && (isDlTensorizer || k != CardKind::labelExtractor))
    {
        if (const auto* lab = findLinkedLabelExtractorForFeatureNode (graph, node.id))
            if (auto* labN = graph.findNode (lab->id))
                if (! labelExtractorUsesManualClasses (*lab))
                    setRunWarning (*labN, outcome.warning, outcome.summary, outcome.nSamples, outcome.nFeatures);
    }
}

bool ensureResolvableLabelClassesBeforeRun (BuilderGraph& graph, const int labelNodeId, const juce::File& epochsDir)
{
    auto* n = graph.findNode (labelNodeId);
    if (n == nullptr || cardKind (*n) != CardKind::labelExtractor)
        return true;
    if (n->mlAutoClassFromFile)
        return applyAutoClassesFromEpochsForNode (graph, labelNodeId, epochsDir);
    if (! epochsDir.isDirectory() || ! BuilderRejectRunner::hasEpochsBundle (epochsDir))
        return true;

    syncMlClassLabelsToParamsJson (*n);
    const auto runParams = buildRunParamsJson (graph, *n);
    juce::String class0, class1;
    if (runParams.isObject())
    {
        class0 = runParams.getProperty ("class0", juce::String()).toString().trim();
        class1 = runParams.getProperty ("class1", juce::String()).toString().trim();
        if (class0.isEmpty() || class1.isEmpty())
        {
            const auto classes = runParams.getProperty ("classes", juce::var());
            if (classes.isArray() && classes.size() >= 2)
            {
                class0 = classes[0].toString().trim();
                class1 = classes[1].toString().trim();
            }
        }
    }

    if (isPlaceholderClassPair (class0, class1))
        return false;

    const auto eventKeys = loadEventLabelsFromEpochsMeta (epochsDir);
    const auto metaParsed = juce::JSON::parse (epochsDir.getChildFile ("epochs_meta.json"));
    return binaryClassLabelsResolvableInEpochsMeta (class0, class1, eventKeys, metaParsed);
}

juce::StringArray loadEventLabelsFromEpochsMeta (const juce::File& epochsDir)
{
    juce::StringArray out;
    const auto metaFile = epochsDir.getChildFile ("epochs_meta.json");
    if (! metaFile.existsAsFile())
        return out;

    const auto parsed = juce::JSON::parse (metaFile);
    if (! parsed.isObject())
        return out;

    const auto eventId = parsed.getProperty ("event_id", juce::var());
    if (eventId.isObject())
    {
        if (auto* obj = eventId.getDynamicObject())
        {
            juce::StringArray keys;
            for (const auto& prop : obj->getProperties())
                keys.add (prop.name.toString());
            keys.sort (true);
            for (const auto& k : keys)
                out.add (k);
        }
    }
    return out;
}

juce::String pythonStepName (const BuilderGraph::Node& node)
{
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return BuilderGraphGnn::pythonStepGraphAdjacency();
    switch (cardKind (node))
    {
        case CardKind::epochsVectorizer:
            return "epochs_vectorizer";
        case CardKind::labelExtractor:
            return "label_extractor";
        case CardKind::standardScaler:
            return "standard_scaler";
        case CardKind::bandpowerExtractor:
            return "bandpower_extractor";
        case CardKind::covarianceEstimator:
            return "covariance_estimator";
        case CardKind::trainTestSplit:
            return "train_test_split";
        case CardKind::modelFit:
            return "model_fit";
        case CardKind::modelPredict:
            return "model_predict";
        default:
            return {};
    }
}

juce::var buildRunParamsJson (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
        return BuilderGraphGnn::buildGraphAdjacencyRunParams (graph, node);
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    switch (cardKind (node))
    {
        case CardKind::labelExtractor:
        {
            BuilderGraph::Node mutableNode (node);
            const auto classesArr = binaryClassLabelsJsonArray (mutableNode);
            const juce::String class0 = classesArr[0].toString();
            const juce::String class1 = classesArr[1].toString();

            const bool userAutoEnabled = mutableNode.mlAutoClassFromFile;
            const bool autoFromFile = userAutoEnabled;

            o->setProperty ("classes", classesArr);
            o->setProperty ("auto_classes_from_file", autoFromFile);
            o->setProperty ("user_auto_classes_enabled", userAutoEnabled);
            o->setProperty ("requested_class0", class0);
            o->setProperty ("requested_class1", class1);
            if (! autoFromFile)
            {
                o->setProperty ("class0", class0);
                o->setProperty ("class1", class1);
            }
            o->setProperty ("cutoff_mode", labelExtractorCutoffModeLabel (labelExtractorCutoffModeIndex (mutableNode)));
            break;
        }
        case CardKind::covarianceEstimator:
        {
            static const char* estKeys[] = { "scm", "ledoit-wolf", "oas", "mcd" };
            const int ei = juce::jlimit (0, 3, node.mlCovarianceEstimator);
            o->setProperty ("estimator", estKeys[(size_t) ei]);
            o->setProperty ("filter_bank", node.mlCovarianceFilterBank);
            const int recIdx = graph.recordingIndexUpstreamOfTool (node.id);
            const auto pipelineDir = recIdx >= 0
                                         ? BuilderRejectRunner::createPipelineWorkDir (recIdx)
                                         : juce::File();
            const auto epochsDir = resolveEpochsDirForNode (graph, node.id, pipelineDir);
            if (epochsDir.isDirectory())
                appendBinaryClassRunParamsToObject (*o, graph, node.id, epochsDir);
            break;
        }
        case CardKind::epochsVectorizer:
        case CardKind::bandpowerExtractor:
        {
            const int recIdx = graph.recordingIndexUpstreamOfTool (node.id);
            const auto pipelineDir = recIdx >= 0
                                         ? BuilderRejectRunner::createPipelineWorkDir (recIdx)
                                         : juce::File();
            const auto epochsDir = resolveEpochsDirForNode (graph, node.id, pipelineDir);
            if (epochsDir.isDirectory())
                appendBinaryClassRunParamsToObject (*o, graph, node.id, epochsDir);
            else if (const auto labels = resolveBinaryClassLabelsForFeatureNode (graph, node.id); labels.valid)
            {
                juce::Array<juce::var> classesArr;
                classesArr.add (labels.class0);
                classesArr.add (labels.class1);
                o->setProperty ("classes", classesArr);
                o->setProperty ("class0", labels.class0);
                o->setProperty ("class1", labels.class1);
                o->setProperty ("cutoff_mode", resolveLabelCutoffForFeatureNode (graph, node.id));
            }
            break;
        }
        case CardKind::trainTestSplit:
            o->setProperty ("test_size", node.mlTestSize);
            o->setProperty ("shuffle", node.mlShuffle);
            break;
        case CardKind::modelFit:
            o->setProperty ("data_port", node.mlDataInputSourceOutPort);
            o->setProperty ("target_port", node.mlTargetInputSourceOutPort);
            break;
        case CardKind::modelPredict:
            o->setProperty ("data_port", node.mlDataInputSourceOutPort >= 0 ? node.mlDataInputSourceOutPort : 1);
            break;
        default:
        {
            if (nodeEmitsDataMatrix (node))
            {
                const int recIdx = graph.recordingIndexUpstreamOfTool (node.id);
                const auto pipelineDir = recIdx >= 0
                                             ? BuilderRejectRunner::createPipelineWorkDir (recIdx)
                                             : juce::File();
                const auto epochsDir = resolveEpochsDirForNode (graph, node.id, pipelineDir);
                if (epochsDir.isDirectory())
                    appendBinaryClassRunParamsToObject (*o, graph, node.id, epochsDir);
            }
            break;
        }
    }
    return juce::var (o.get());
}

juce::String linkBlockedReasonData (const BuilderGraph& graph, const int targetId, const int sourceId, const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDataInput (*target))
        return "Target has no DATA IN port.";
    const bool srcEmitsData = BuilderGraph::canEmitMlDataOut (*src);
    if (! srcEmitsData)
        return "Source has no DATA OUT.";
    if (cardKind (*target) == CardKind::trainTestSplit && BuilderGraphDl::cardKind (*src) == BuilderGraphDl::CardKind::epochsTensorizer)
    {
        if (sourceOutPort != 0)
            return "Tensorizer DATA OUT is port 0.";
    }
    const int srcDataOutPorts = BuilderGraph::mlDataOutPortCount (*src);
    if (sourceOutPort < 0 || sourceOutPort >= srcDataOutPorts)
        return "Invalid DATA OUT port.";
    if (cardKind (*target) == CardKind::standardScaler && cardKind (*src) == CardKind::trainTestSplit
        && sourceOutPort != 0)
        return "Scaler DATA IN must use X_train (port 0) from Split.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";

    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();
    if (const auto* srcMan = reg.resolveForNode (*src))
    {
        if (const auto* tgtMan = reg.resolveForNode (*target))
        {
            const auto srcKind = srcMan->artifactKindForPort ("data_out");
            if (srcKind.isNotEmpty() && tgtMan->portEnabled ("data_in"))
            {
                if (srcKind == "data_matrix" && ! tgtMan->portEnabled ("data_in"))
                    return "Target does not accept data_matrix.";
            }
        }
    }
    return {};
}

juce::String linkBlockedReasonTarget (const BuilderGraph& graph, const int targetId, const int sourceId, const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlTargetInput (*target))
        return "Target has no TARGET IN port.";
    if (! canEmitMlTargetOut (*src))
        return "Source has no TARGET OUT.";
    if (sourceOutPort < 0 || sourceOutPort >= mlTargetOutPortCount (*src))
        return "Invalid TARGET OUT port.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonModel (const BuilderGraph& graph, const int targetId, const int sourceId)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsModelInput (*target))
        return "Target has no MODEL IN port.";
    if (! canEmitModelOut (*src)
        && ! BuilderGraphSvm::emitsUntrainedModel (*src)
        && ! BuilderGraphRiemann::emitsUntrainedModel (*src)
        && ! BuilderGraphFbcspClassifier::emitsUntrainedModel (*src)
        && ! BuilderGraphXdawnClassifier::emitsUntrainedModel (*src))
        return "Source does not provide a model output.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    if (cardKind (*target) == CardKind::modelFit
        && BuilderGraphLeakageAuditor::upstreamLeakageBlocksModelFit (graph, targetId))
        return "Leakage Auditor failed (red). Fix pipeline or disable Block Model Fit.";
    return {};
}

BinaryClassLabels labelsFromNode (const BuilderGraph::Node& node)
{
    BinaryClassLabels out;
    BuilderGraph::Node scratch (node);
    ensureMlClassLabels (scratch);
    out.class0 = scratch.mlClassLabels.size() > 0 ? scratch.mlClassLabels[0] : scratch.mlClass0Label;
    out.class1 = scratch.mlClassLabels.size() > 1 ? scratch.mlClassLabels[1] : scratch.mlClass1Label;
    out.valid = out.class0.isNotEmpty() && out.class1.isNotEmpty();
    return out;
}

const BuilderGraph::Node* findLinkedLabelExtractorForFeatureNode (const BuilderGraph& graph, const int featureNodeId)
{
    const auto* feat = graph.findNode (featureNodeId);
    if (feat == nullptr)
        return nullptr;

    const auto kFeat = cardKind (*feat);
    const bool isDlTensorizer = BuilderGraphDl::cardKind (*feat) == BuilderGraphDl::CardKind::epochsTensorizer;
    const bool isFeatureEmitter = kFeat == CardKind::epochsVectorizer || kFeat == CardKind::bandpowerExtractor
                                  || kFeat == CardKind::covarianceEstimator || isDlTensorizer
                                  || nodeEmitsDataMatrix (*feat);
    if (! isFeatureEmitter)
        return nullptr;

    for (const auto& n : graph.getNodes())
    {
        if (cardKind (n) != CardKind::trainTestSplit)
            continue;
        if (n.mlDataInputFromNodeId != featureNodeId)
            continue;
        if (n.mlTargetInputFromNodeId < 0)
            continue;
        if (const auto* lab = graph.findNode (n.mlTargetInputFromNodeId))
            if (cardKind (*lab) == CardKind::labelExtractor)
                return lab;
    }

    if (feat->inputFromNodeId >= 0)
    {
        for (const auto& n : graph.getNodes())
        {
            if (cardKind (n) == CardKind::labelExtractor && n.inputFromNodeId == feat->inputFromNodeId)
                return graph.findNode (n.id);
        }
    }

    if (feat->mlEpochingSourceNodeId >= 0)
    {
        for (const auto& n : graph.getNodes())
        {
            if (cardKind (n) != CardKind::labelExtractor)
                continue;
            if (n.mlEpochingSourceNodeId == feat->mlEpochingSourceNodeId)
                return graph.findNode (n.id);
        }
    }

    return nullptr;
}

BinaryClassLabels resolveBinaryClassLabelsForFeatureNode (const BuilderGraph& graph, const int featureNodeId)
{
    BinaryClassLabels out;
    const auto* feat = graph.findNode (featureNodeId);
    if (feat == nullptr)
        return out;

    if (const auto* lab = findLinkedLabelExtractorForFeatureNode (graph, featureNodeId))
        return labelsFromNode (*lab);

    if (feat->mlClassLabels.size() >= 2
        || (feat->mlClass0Label.isNotEmpty() && feat->mlClass1Label.isNotEmpty()))
        return labelsFromNode (*feat);

    return out;
}

juce::String resolveLabelCutoffForFeatureNode (const BuilderGraph& graph, const int featureNodeId)
{
    if (const auto* lab = findLinkedLabelExtractorForFeatureNode (graph, featureNodeId))
        return labelExtractorCutoffModeLabel (labelExtractorCutoffModeIndex (*lab));
    return labelExtractorCutoffModeLabel (0);
}

bool linkedLabelExtractorUsesAutoClasses (const BuilderGraph& graph, const int featureNodeId)
{
    if (const auto* lab = findLinkedLabelExtractorForFeatureNode (graph, featureNodeId))
        return lab->mlAutoClassFromFile && ! lab->mlClassLabelsUserEdited;
    return false;
}

namespace
{
void appendBinaryClassRunParamsImpl (juce::DynamicObject& o,
                                     const BuilderGraph& graph,
                                     const int featureNodeId,
                                     const juce::File& epochsDir)
{
    const auto eventKeys = loadEventLabelsFromEpochsMeta (epochsDir);
    const auto metaParsed = juce::JSON::parse (epochsDir.getChildFile ("epochs_meta.json"));
    const auto labels = resolveBinaryClassLabelsForFeatureNode (graph, featureNodeId);
    const auto* lab = findLinkedLabelExtractorForFeatureNode (graph, featureNodeId);
    const bool userAutoEnabled = lab != nullptr && lab->mlAutoClassFromFile;

    const bool autoFromFile = userAutoEnabled
                              && linkedLabelExtractorUsesAutoClasses (graph, featureNodeId);

    juce::Array<juce::var> classesArr;
    classesArr.add (labels.class0);
    classesArr.add (labels.class1);

    if (autoFromFile)
    {
        o.setProperty ("auto_classes_from_file", true);
        o.setProperty ("user_auto_classes_enabled", userAutoEnabled);
        o.setProperty ("classes", classesArr);
        if (labels.class0.isNotEmpty())
            o.setProperty ("requested_class0", labels.class0);
        if (labels.class1.isNotEmpty())
            o.setProperty ("requested_class1", labels.class1);
        o.setProperty ("cutoff_mode", resolveLabelCutoffForFeatureNode (graph, featureNodeId));
        return;
    }

    if (! labels.valid
        || ! binaryClassLabelsResolvableInEpochsMeta (
               labels.class0, labels.class1, eventKeys, metaParsed))
    {
        o.setProperty ("auto_classes_from_file", false);
        o.setProperty ("user_auto_classes_enabled", false);
        o.setProperty ("classes", classesArr);
        o.setProperty ("class0", labels.class0);
        o.setProperty ("class1", labels.class1);
        o.setProperty ("cutoff_mode", resolveLabelCutoffForFeatureNode (graph, featureNodeId));
        return;
    }

    o.setProperty ("auto_classes_from_file", false);
    o.setProperty ("user_auto_classes_enabled", false);
    o.setProperty ("classes", classesArr);
    o.setProperty ("class0", labels.class0);
    o.setProperty ("class1", labels.class1);
    o.setProperty ("cutoff_mode", resolveLabelCutoffForFeatureNode (graph, featureNodeId));
}
} // namespace

void appendBinaryClassRunParamsToObject (juce::DynamicObject& o,
                                         const BuilderGraph& graph,
                                         const int featureNodeId,
                                         const juce::File& epochsDir)
{
    appendBinaryClassRunParamsImpl (o, graph, featureNodeId, epochsDir);
}

void syncMlNodesFromEpochsBundle (BuilderGraph& graph, const int recordingIndex, const juce::File& epochsDir)
{
    syncMlNodesFromEpochsBundle (graph, epochsDir, recordingIndex);
}

void syncMlNodesFromEpochsBundle (BuilderGraph& graph, const juce::File& epochsDir, const int recordingIndexFilter)
{
    if (! epochsDir.isDirectory() || ! BuilderRejectRunner::hasEpochsBundle (epochsDir))
        return;

    const auto eventKeys = loadEventLabelsFromEpochsMeta (epochsDir);
    if (eventKeys.isEmpty())
        return;

    juce::Array<juce::var> arr;
    for (const auto& k : eventKeys)
        arr.add (k);
    const auto eventsJson = juce::JSON::toString (juce::var (arr), false);

    const auto metaParsed = juce::JSON::parse (epochsDir.getChildFile ("epochs_meta.json"));
    const auto defaults = pickDefaultBinaryClassesFromMeta (metaParsed, eventKeys);

    for (const auto& node : graph.getNodes())
    {
        if (! isMlPipelineNode (node) || node.bypassed)
            continue;
        if (recordingIndexFilter >= 0 && graph.recordingIndexUpstreamOfTool (node.id) != recordingIndexFilter)
            continue;

        const auto k = cardKind (node);
        if (k != CardKind::labelExtractor && k != CardKind::bandpowerExtractor && k != CardKind::epochsVectorizer)
            continue;

        auto* n = graph.findNode (node.id);
        if (n == nullptr)
            continue;

        n->mlEventLabelsJson = eventsJson;

        if (k == CardKind::labelExtractor)
        {
            const auto current = labelsFromNode (*n);
            const bool resolvable = binaryClassLabelsResolvableInEpochsMeta (
                current.class0, current.class1, eventKeys, metaParsed);
            const bool manifestDefaults = current.class0 == "1" && current.class1 == "2";
            const bool shouldApplyDefaults = defaults.valid
                                             && (! resolvable || manifestDefaults || n->mlAutoClassFromFile)
                                             && (! n->mlClassLabelsUserEdited || ! resolvable || manifestDefaults);
            if (shouldApplyDefaults)
            {
                applyBinaryClassesToNode (*n, defaults, eventsJson);
                syncNodeState (*n);
            }
            continue;
        }

        const auto current = labelsFromNode (*n);
        if (isPlaceholderClassPair (current.class0, current.class1))
        {
            if (defaults.valid)
            {
                applyBinaryClassesToNode (*n, defaults, eventsJson);
                syncNodeState (*n);
            }
        }
    }
}

int findEpochingNodeIdForMlNode (const BuilderGraph& graph, const int mlNodeId)
{
    if (const auto* self = graph.findNode (mlNodeId))
    {
        if (self->mlEpochingSourceNodeId >= 0)
            if (const auto* ep = graph.findNode (self->mlEpochingSourceNodeId))
                if (BuilderGraphReject::isEpochingToolNode (*ep))
                    return self->mlEpochingSourceNodeId;
    }

    const auto chain = graph.getUpstreamToolChainToNode (mlNodeId);
    for (auto it = chain.rbegin(); it != chain.rend(); ++it)
    {
        if (const auto* n = graph.findNode (*it))
            if (BuilderGraphReject::isEpochingToolNode (*n))
                return *it;
    }

    std::set<int> visited;
    std::vector<int> stack;
    stack.push_back (mlNodeId);
    while (! stack.empty())
    {
        const int id = stack.back();
        stack.pop_back();
        if (id < 0 || visited.count (id) != 0)
            continue;
        visited.insert (id);

        const auto* n = graph.findNode (id);
        if (n == nullptr)
            continue;

        if (BuilderGraphReject::isEpochingToolNode (*n))
            return id;

        if (n->mlEpochingSourceNodeId >= 0)
            stack.push_back (n->mlEpochingSourceNodeId);
        if (n->inputFromNodeId >= 0)
            stack.push_back (n->inputFromNodeId);
        if (n->mlDataInputFromNodeId >= 0)
            stack.push_back (n->mlDataInputFromNodeId);
        if (n->mlTargetInputFromNodeId >= 0)
            stack.push_back (n->mlTargetInputFromNodeId);
        if (n->modelInputFromNodeId >= 0)
            stack.push_back (n->modelInputFromNodeId);
    }

    const int recIdx = graph.recordingIndexUpstreamWalkOnly (mlNodeId);
    if (recIdx >= 0)
    {
        if (const int datasetId = graph.findDatasetNodeIdContainingRecording (recIdx); datasetId >= 0)
            if (const int ep = graph.findEpochingNodeIdInEegChain (datasetId); ep >= 0)
                return ep;

        const int eegId = graph.findEegNodeIdForRecording (recIdx);
        if (eegId >= 0)
            return graph.findEpochingNodeIdInEegChain (eegId);
    }

    return -1;
}

int resolveRecordingForEpochsNode (const BuilderGraph& graph, const int nodeId)
{
    const int epochingId = findEpochingNodeIdForMlNode (graph, nodeId);
    if (epochingId >= 0)
    {
        const int epRec = graph.recordingIndexUpstreamOfTool (epochingId);
        if (epRec >= 0)
            return epRec;
    }
    return graph.recordingIndexUpstreamOfTool (nodeId);
}

juce::File resolveEpochsDirForNode (const BuilderGraph& graph, const int nodeId, const juce::File& pipelineWorkDir)
{
    const int poolId = graph.batchRunPooledDatasetNodeId();
    if (poolId >= 0)
    {
        const auto poolDir = BuilderRejectRunner::pooledDatasetWorkDirPath (poolId);
        if (poolDir == pipelineWorkDir && BuilderRejectRunner::hasEpochsBundle (poolDir))
            return poolDir;
    }

    const int epochingId = findEpochingNodeIdForMlNode (graph, nodeId);
    if (epochingId >= 0)
    {
        const int epRec = graph.recordingIndexUpstreamOfTool (epochingId);
        if (epRec >= 0)
        {
            const auto recDir = BuilderRejectRunner::recordingWorkDir (epRec);
            if (BuilderRejectRunner::hasEpochsBundle (recDir))
                return recDir;
        }
    }

    if (BuilderRejectRunner::hasEpochsBundle (pipelineWorkDir))
        return pipelineWorkDir;

    return {};
}
} // namespace BuilderGraphMl
