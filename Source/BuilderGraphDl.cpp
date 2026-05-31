#include "BuilderGraphDl.h"
#include "BuilderMonitorPlotRender.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderGraphSpikeEncoder.h"
#include "BuilderGraphSnn.h"
#include "BuilderGraphSpikesPorts.h"
#include "BuilderGraphDomainPorts.h"
#include "BuilderGraphTransferLearning.h"
#include "BuilderGraphGnnPorts.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderRejectRunner.h"
#include "BuilderGraphSvm.h"
#include "BuilderParamUi.h"

namespace BuilderGraphDl
{
namespace
{
bool pathMatches (const BuilderGraph::Node& node, const char* segment)
{
    return node.sbuilderPath.containsIgnoreCase (segment);
}

bool isTokensTensorizerMode (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::epochsTensorizer && node.dlTensorMode != 0;
}

bool neuralNetFitUsesTransformer (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    if (cardKind (node) != CardKind::neuralNetFit || node.modelInputFromNodeId < 0)
        return false;
    const auto* src = graph.findNode (node.modelInputFromNodeId);
    return src != nullptr && BuilderGraphEegTransformer::isEegTransformerToolNode (*src);
}

constexpr juce::uint32 kHistoryWireArgb = 0xff60a8e8;

CardKind kindFromFilter (const juce::String& ft)
{
    if (ft.equalsIgnoreCase ("DlEpochsTensorizer"))
        return CardKind::epochsTensorizer;
    if (ft.equalsIgnoreCase ("DlNeuralNetFit"))
        return CardKind::neuralNetFit;
    if (ft.equalsIgnoreCase ("DlNeuralNetPredict"))
        return CardKind::neuralNetPredict;
    if (ft.equalsIgnoreCase ("DlLossAccuracyMonitor") || ft.equalsIgnoreCase ("MlTrainingHistoryMonitor"))
        return CardKind::lossAccuracyMonitor;
    if (ft.equalsIgnoreCase ("DlEvalMonitor"))
        return CardKind::dlEvalMonitor;
    return CardKind::none;
}

int countLeftInputPorts (const BuilderGraph::Node& node)
{
    int n = 0;
    if (acceptsModelInput (node))
        ++n;
    if (acceptsMlDataInput (node))
        ++n;
    if (acceptsMlTargetInput (node))
        ++n;
    if (acceptsMlHistoryInput (node))
        ++n;
    if (acceptsMlGraphInput (node))
        ++n;
    if (acceptsMlSpikesInput (node))
        ++n;
    if (acceptsMlDomainTargetDataInput (node))
        ++n;
    if (isDlEvalMonitorToolNode (node))
        return 2;
    if (isDlHistoryMonitorToolNode (node))
        return 1;
    return n;
}

int rightOutputSlotCount (const BuilderGraph::Node& node)
{
    int slots = mlDataOutPortCount (node) + mlTargetOutPortCount (node);
    if (canEmitModelOut (node))
        ++slots;
    if (canEmitMlHistoryOut (node))
        ++slots;
    return juce::jmax (slots, 1);
}

BuilderGraphMlPorts::BandMetrics portBandFor (const BuilderGraph::Node& node, const Recording* recording)
{
    return BuilderGraphMlPorts::computeBand (node, countLeftInputPorts (node), rightOutputSlotCount (node), recording);
}

int rightRowForOutputSlot (const BuilderGraph::Node& node, const int slotIndex, const int rowCount)
{
    const auto k = cardKind (node);
    if (k == CardKind::neuralNetFit && rowCount >= 3)
    {
        if (slotIndex == 0)
            return 0;
        return 2;
    }
    if (k == CardKind::neuralNetPredict && rowCount >= 2)
        return slotIndex == 0 ? 1 : slotIndex;
    return BuilderGraphMlPorts::rightRowForOutputSlot (slotIndex, rowCount);
}

juce::Point<int> rightOutputPort (const BuilderGraph::Node& node, const int slotIndex, const Recording* recording)
{
    const auto band = portBandFor (node, recording);
    const int row = rightRowForOutputSlot (node, slotIndex, band.rowCount);
    return BuilderGraphMlPorts::rightPortAtRow (node, row, band);
}

juce::Point<int> leftInputPort (const BuilderGraph::Node& node, const int slotIndex, const Recording* recording)
{
    const auto band = portBandFor (node, recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, slotIndex, band);
}
} // namespace

CardKind cardKind (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return CardKind::none;
    auto k = kindFromFilter (node.toolInstance.filterType);
    if (k != CardKind::none)
        return k;
    const auto u = node.builtinId.toUpperCase();
    if (u.contains ("EPOCHS TENSORIZER"))
        return CardKind::epochsTensorizer;
    if (u.contains ("NEURAL NET FIT"))
        return CardKind::neuralNetFit;
    if (u.contains ("NEURAL NET PREDICT"))
        return CardKind::neuralNetPredict;
    if (u.contains ("LOSS") && u.contains ("ACCURACY"))
        return CardKind::lossAccuracyMonitor;
    if (u.contains ("DL EVAL"))
        return CardKind::dlEvalMonitor;
    if (pathMatches (node, "epochs-tensorizer"))
        return CardKind::epochsTensorizer;
    if (pathMatches (node, "neural-net-fit"))
        return CardKind::neuralNetFit;
    if (pathMatches (node, "neural-net-predict"))
        return CardKind::neuralNetPredict;
    if (pathMatches (node, "loss-accuracy-monitor"))
        return CardKind::lossAccuracyMonitor;
    if (pathMatches (node, "dl-eval-monitor"))
        return CardKind::dlEvalMonitor;
    return CardKind::none;
}

bool isDlPipelineNode (const BuilderGraph::Node& node)
{
    return cardKind (node) != CardKind::none;
}

bool isDlRunnableStepNode (const BuilderGraph::Node& node)
{
    return pythonStepName (node).isNotEmpty();
}

bool isDlHistoryMonitorToolNode (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::lossAccuracyMonitor;
}

bool isTrainingHistoryMonitorToolNode (const BuilderGraph::Node& node)
{
    return isDlHistoryMonitorToolNode (node);
}

bool isDlEvalMonitorToolNode (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::dlEvalMonitor;
}

void syncDlHistoryMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isDlHistoryMonitorToolNode (node))
        return;
    node.builtinId = "TRAINING HISTORY";
    node.toolInstance.name = "Training History";
    node.toolInstance.filterType = "MlTrainingHistoryMonitor";
    node.dlHistCurveDisplay = juce::jlimit (0, 2, node.dlHistCurveDisplay);
    node.dlHistSmoothing = juce::jlimit (0.0f, 0.99f, node.dlHistSmoothing);
}

void syncDlEvalMonitorNodeState (BuilderGraph::Node& node)
{
    if (! isDlEvalMonitorToolNode (node))
        return;
    node.builtinId = "EVALUATION MONITOR";
    node.toolInstance.name = "Evaluation Monitor";
    node.toolInstance.filterType = "MlEvaluationMonitor";
    node.dlEvalDecisionThreshold = juce::jlimit (0.1f, 0.9f, node.dlEvalDecisionThreshold);
}

void syncNodeState (BuilderGraph::Node& node)
{
    const auto k = cardKind (node);
    if (k == CardKind::none)
        return;
    if (k == CardKind::lossAccuracyMonitor)
        syncDlHistoryMonitorNodeState (node);
    else if (k == CardKind::dlEvalMonitor)
        syncDlEvalMonitorNodeState (node);
    else if (k == CardKind::epochsTensorizer)
    {
        if (node.builtinId.isEmpty())
            node.builtinId = "EPOCHS TENSORIZER";
        node.toolInstance.filterType = "DlEpochsTensorizer";
    }
    else if (k == CardKind::neuralNetFit)
    {
        if (node.builtinId.isEmpty())
            node.builtinId = "NEURAL NET FIT";
        node.toolInstance.filterType = "DlNeuralNetFit";
        node.dlBatchSize = juce::jlimit (4, 128, node.dlBatchSize > 0 ? node.dlBatchSize : 16);
        node.dlMaxEpochs = juce::jlimit (1, 500, node.dlMaxEpochs > 0 ? node.dlMaxEpochs : 100);
        if (node.dlLearningRate <= 0.0f)
            node.dlLearningRate = 0.001f;
        node.dlLearningRate = juce::jlimit (0.00001f, 0.1f, node.dlLearningRate);
    }
    else if (k == CardKind::neuralNetPredict)
    {
        if (node.builtinId.isEmpty())
            node.builtinId = "NEURAL NET PREDICT";
        node.toolInstance.filterType = "DlNeuralNetPredict";
    }
}

bool acceptsEpochsInput (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::epochsTensorizer;
}

bool acceptsMlDataInput (const BuilderGraph::Node& node)
{
    const auto k = cardKind (node);
    return k == CardKind::neuralNetFit || k == CardKind::neuralNetPredict;
}

bool acceptsMlTargetInput (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::neuralNetFit;
}

bool acceptsModelInput (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::neuralNetFit || cardKind (node) == CardKind::neuralNetPredict;
}

bool acceptsMlHistoryInput (const BuilderGraph::Node& node)
{
    return isDlHistoryMonitorToolNode (node);
}

bool acceptsMlGraphInput (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::neuralNetFit;
}

bool acceptsMlSpikesInput (const BuilderGraph::Node& node)
{
    const auto k = cardKind (node);
    return k == CardKind::neuralNetFit || k == CardKind::neuralNetPredict;
}

bool acceptsMlDomainTargetDataInput (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::neuralNetFit;
}

bool acceptsMlPredInput (const BuilderGraph::Node& node)
{
    return isDlEvalMonitorToolNode (node);
}

bool canEmitMlDataOut (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::epochsTensorizer;
}

bool canEmitMlTargetOut (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::neuralNetPredict;
}

bool canEmitModelOut (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::neuralNetFit;
}

bool canEmitMlHistoryOut (const BuilderGraph::Node& node)
{
    return cardKind (node) == CardKind::neuralNetFit;
}

int mlDataOutPortCount (const BuilderGraph::Node& node)
{
    return canEmitMlDataOut (node) ? 1 : 0;
}

int mlTargetOutPortCount (const BuilderGraph::Node& node)
{
    return canEmitMlTargetOut (node) ? 1 : 0;
}

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    juce::ignoreUnused (recording);
    if (isDlHistoryMonitorToolNode (node) || isDlEvalMonitorToolNode (node))
        return 58;
    if (! isDlPipelineNode (node))
        return 0;
    const int leftN = countLeftInputPorts (node);
    const int rightN = rightOutputSlotCount (node);
    return BuilderGraphMlPorts::stripHeightForRowCount (juce::jmax (leftN, rightN, 1));
}

bool usesDlStylePortLayout (const BuilderGraph::Node& node)
{
    return isDlPipelineNode (node) || BuilderGraphEegNet::isEegNetToolNode (node)
           || BuilderGraphDeepConvNet::isDeepConvNetToolNode (node)
           || BuilderGraphShallowConvNet::isShallowConvNetToolNode (node)
           || BuilderGraphEegTcNet::isEegTcNetToolNode (node)
           || BuilderGraphEegConformer::isEegConformerToolNode (node)
           || BuilderGraphTSCeption::isTSCeptionToolNode (node)
           || BuilderGraphEegTransformer::isEegTransformerToolNode (node)
           || BuilderGraphGnn::isGnnArchitectureToolNode (node)
           || BuilderGraphSnn::isSnnArchitectureToolNode (node)
           || BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node)
           || BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node)
           || BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node)
           || BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node);
}

juce::Point<int> mlSpikesInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    int slot = 0;
    if (acceptsModelInput (node))
        ++slot;
    if (acceptsMlDataInput (node))
        ++slot;
    if (acceptsMlDomainTargetDataInput (node))
        ++slot;
    return leftInputPort (node, slot, recording);
}

juce::Point<int> mlDomainTargetDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    int slot = 0;
    if (acceptsModelInput (node))
        ++slot;
    if (acceptsMlDataInput (node))
        ++slot;
    return leftInputPort (node, slot, recording);
}

int plotAreaHeight (const BuilderGraph::Node& node)
{
    if (isDlHistoryMonitorToolNode (node) || isDlEvalMonitorToolNode (node))
        return BuilderMonitorPlotRender::universalMonitorPlotLayoutHeightPx;
    return 0;
}

constexpr int kHistoryMonitorStopStripHeight = 30;

int historyMonitorStopStripHeight()
{
    return kHistoryMonitorStopStripHeight;
}

int monitorParamsPixelHeight (const BuilderGraph::Node& node)
{
    if (isDlHistoryMonitorToolNode (node))
        return kHistoryMonitorStopStripHeight + paramRowCount (node) * BuilderGraph::paramRowHeight;
    if (isDlEvalMonitorToolNode (node))
        return paramRowCount (node) * BuilderGraph::paramRowHeight;
    return 0;
}

juce::Colour dataWireColour() { return BuilderGraphMl::dataWireColour(); }
juce::Colour targetWireColour() { return BuilderGraphMl::targetWireColour(); }
juce::Colour historyWireColour() { return juce::Colour (kHistoryWireArgb); }

juce::Point<int> mlDataOutPortPosition (const BuilderGraph::Node& node, const int, const Recording* recording)
{
    return rightOutputPort (node, 0, recording);
}

juce::Point<int> mlDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    int slot = 0;
    if (acceptsModelInput (node))
        ++slot;
    return leftInputPort (node, slot, recording);
}

juce::Point<int> mlTargetOutPortPosition (const BuilderGraph::Node& node, const int, const Recording* recording)
{
    int slot = mlDataOutPortCount (node);
    if (canEmitModelOut (node))
        ++slot;
    return rightOutputPort (node, slot, recording);
}

juce::Point<int> mlTargetInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    if (isDlEvalMonitorToolNode (node))
        return truthInPortPosition (node, recording);
    int slot = 0;
    if (acceptsModelInput (node))
        ++slot;
    if (acceptsMlDataInput (node))
        ++slot;
    if (acceptsMlDomainTargetDataInput (node))
        ++slot;
    if (acceptsMlSpikesInput (node))
        ++slot;
    return leftInputPort (node, slot, recording);
}

juce::Point<int> mlGraphInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    int slot = 0;
    if (acceptsModelInput (node))
        ++slot;
    if (acceptsMlDataInput (node))
        ++slot;
    if (acceptsMlDomainTargetDataInput (node))
        ++slot;
    if (acceptsMlSpikesInput (node))
        ++slot;
    if (acceptsMlTargetInput (node))
        ++slot;
    return leftInputPort (node, slot, recording);
}

juce::Point<int> modelOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    int slot = mlDataOutPortCount (node);
    return rightOutputPort (node, slot, recording);
}

juce::Point<int> modelInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return leftInputPort (node, 0, recording);
}

juce::Point<int> historyOutPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    int slot = mlDataOutPortCount (node);
    if (canEmitModelOut (node))
        ++slot;
    return rightOutputPort (node, slot, recording);
}

juce::Point<int> historyInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return leftInputPort (node, 0, recording);
}

juce::Point<int> predInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return leftInputPort (node, 0, recording);
}

juce::Point<int> truthInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    return leftInputPort (node, 1, recording);
}

int paramRowCount (const BuilderGraph* graph, const BuilderGraph::Node& node)
{
    switch (cardKind (node))
    {
        case CardKind::epochsTensorizer:
            return isTokensTensorizerMode (node) ? 7 : 4;
        case CardKind::neuralNetFit:
            return 5;
        case CardKind::neuralNetPredict:
            return 2;
        case CardKind::lossAccuracyMonitor:
            return 4;
        case CardKind::dlEvalMonitor:
            return 7;
        default:
            return 0;
    }
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return paramRowCount (nullptr, node);
}

juce::String paramLabel (const BuilderGraph::Node& node, const int paramIndex)
{
    const auto rows = paramsRows (node);
    if (paramIndex >= 0 && paramIndex < (int) rows.size())
        return rows[(size_t) paramIndex].first;
    return {};
}

bool paramIsSlider (const BuilderGraph::Node& node, const int paramIndex)
{
    if (isTokensTensorizerMode (node) && (paramIndex == 1 || paramIndex == 2))
        return true;
    if (cardKind (node) == CardKind::neuralNetFit)
    {
        if (paramIndex >= 0 && paramIndex <= 2)
            return true;
    }
    if (cardKind (node) == CardKind::lossAccuracyMonitor && paramIndex == 2)
        return true;
    if (cardKind (node) == CardKind::dlEvalMonitor && paramIndex == 2)
        return true;
    return false;
}

bool paramIsDropdown (const BuilderGraph::Node& node, const int paramIndex)
{
    if (cardKind (node) == CardKind::epochsTensorizer && paramIndex == 0)
        return true;
    if (cardKind (node) == CardKind::neuralNetFit && (paramIndex == 3 || paramIndex == 4))
        return true;
    if (cardKind (node) == CardKind::lossAccuracyMonitor && (paramIndex == 1 || paramIndex == 3))
        return true;
    if (cardKind (node) == CardKind::dlEvalMonitor && (paramIndex == 3 || paramIndex >= 4))
        return true;
    return false;
}

bool paramIsToggle (const BuilderGraph::Node& node, const int paramIndex)
{
    if (isTokensTensorizerMode (node) && paramIndex == 3)
        return true;
    if (cardKind (node) == CardKind::dlEvalMonitor && paramIndex >= 4 && paramIndex <= 6)
        return true;
    return false;
}

bool paramIsLinkStatus (const BuilderGraph::Node& node, const int paramIndex)
{
    if (isDlHistoryMonitorToolNode (node))
        return paramIndex == 0;
    if (isDlEvalMonitorToolNode (node))
        return paramIndex == 0 || paramIndex == 1;
    if (isTokensTensorizerMode (node))
        return paramIndex == 4;
    if (cardKind (node) == CardKind::epochsTensorizer)
        return paramIndex == 1;
    if (cardKind (node) == CardKind::neuralNetPredict)
        return paramIndex == 0 || paramIndex == 1;
    return false;
}

bool paramIsReadOnlyInfo (const BuilderGraph::Node& node, const int paramIndex)
{
    if (isTokensTensorizerMode (node))
        return paramIndex == 5 || paramIndex == 6;
    return cardKind (node) == CardKind::epochsTensorizer && (paramIndex == 2 || paramIndex == 3);
}

bool paramIsStopButton (const BuilderGraph::Node& node, const int paramIndex)
{
    return isDlHistoryMonitorToolNode (node) && paramIndex == 0;
}

juce::Rectangle<int> stopButtonBounds (const BuilderGraph::Node& node)
{
    const int rowY = node.position.y + BuilderGraph::headerHeight + BuilderGraph::outPortRowHeight
                     + BuilderGraph::bodyTopGap + statusBannerHeight (node);
    return { node.position.x + 12, rowY + 4, BuilderGraph::cardWidth - 24, 22 };
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph* graph,
                                                                 const BuilderGraph::Node& node)
{
    switch (cardKind (node))
    {
        case CardKind::epochsTensorizer:
        {
            const juce::String modeLabel = node.dlTensorMode != 0 ? "Tokens / Patches" : "Standard (3D)";
            const juce::String epLabel =
                node.mlEpochingSourceNodeId >= 0 ? "Linked" : "-";
            juce::String classes = "From Label";
            juce::String cutoff = "-";
            if (graph != nullptr)
            {
                const auto labels = BuilderGraphMl::resolveBinaryClassLabelsForFeatureNode (*graph, node.id);
                if (labels.valid)
                    classes = labels.class0 + " / " + labels.class1;
                cutoff = BuilderGraphMl::resolveLabelCutoffForFeatureNode (*graph, node.id);
            }
            if (isTokensTensorizerMode (node))
            {
                return {
                    { "Mode", modeLabel },
                    { "Patch Size", juce::String (node.dlPatchSizeMs, 0) + " ms" },
                    { "Overlap", juce::String (node.dlPatchOverlapPercent, 0) + "%" },
                    { "Pos Encoding", node.dlPositionalEncoding ? "On" : "Off" },
                    { "Epochs", epLabel },
                    { "Classes", classes },
                    { "Cutoff", cutoff },
                };
            }
            return {
                { "Mode", modeLabel },
                { "Epochs", epLabel },
                { "Classes", classes },
                { "Cutoff", cutoff },
            };
        }
        case CardKind::neuralNetFit:
        {
            std::vector<std::pair<juce::String, juce::String>> rows = {
                { "Batch Size", juce::String (node.dlBatchSize) },
                { "Max Epochs", juce::String (node.dlMaxEpochs) },
                { "Peak LR", juce::String (node.dlLearningRate, 4) },
            };
            if (graph != nullptr && neuralNetFitUsesTransformer (*graph, node))
            {
                rows.push_back ({ "LR Schedule", node.dlLrScheduler != 0 ? "Warmup+Cosine" : "Fixed" });
                rows.push_back ({ "Optimizer", node.dlUseAdamW ? "AdamW" : "Adam" });
            }
            return rows;
        }
        case CardKind::neuralNetPredict:
            return { { "MODEL", node.modelInputFromNodeId >= 0 ? "Linked" : "-" },
                       { "DATA", node.mlDataInputFromNodeId >= 0 ? "Linked" : "-" } };
        case CardKind::lossAccuracyMonitor:
        {
            const juce::String curves = node.dlHistCurveDisplay == 0 ? "Loss"
                                        : (node.dlHistCurveDisplay == 1 ? "Accuracy" : "Both");
            return {
                { "HISTORY IN", node.mlHistoryInputFromNodeId >= 0 ? "Linked" : "-" },
                { "Metric", curves },
                { "Smoothing", juce::String (node.dlHistSmoothing, 2) },
                { "Y-Axis Scale", node.dlHistLogScale ? "Logarithmic" : "Linear" },
            };
        }
        case CardKind::dlEvalMonitor:
            return {
                { "PRED IN", node.mlPredInputFromNodeId >= 0 ? "Linked" : "-" },
                { "TARGET IN", node.mlTargetInputFromNodeId >= 0 ? "Linked" : "-" },
                { "Decision Threshold", juce::String (node.dlEvalDecisionThreshold, 2) },
                { "Display Format", node.dlEvalShowPercent ? "Percentages" : "Counts" },
                { "Accuracy", node.dlEvalShowAccuracy ? "Show" : "Hide" },
                { "F1-Score", node.dlEvalShowF1 ? "Show" : "Hide" },
                { "Kappa", node.dlEvalShowKappa ? "Show" : "Hide" },
            };
        default:
            break;
    }
    return {};
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    return paramsRows (nullptr, node);
}

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (node, paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex).reduced (2, 5);
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (isTokensTensorizerMode (node) && paramIndex == 1)
        return juce::jlimit (0.0f, 1.0f, (node.dlPatchSizeMs - 25.0f) / 175.0f);
    if (isTokensTensorizerMode (node) && paramIndex == 2)
        return juce::jlimit (0.0f, 1.0f, node.dlPatchOverlapPercent / 75.0f);
    if (cardKind (node) == CardKind::lossAccuracyMonitor && paramIndex == 2)
        return juce::jlimit (0.0f, 1.0f, node.dlHistSmoothing / 0.99f);
    if (cardKind (node) == CardKind::dlEvalMonitor && paramIndex == 2)
        return (node.dlEvalDecisionThreshold - 0.1f) / 0.8f;
    if (cardKind (node) != CardKind::neuralNetFit)
        return 0.5f;
    if (paramIndex == 0)
        return (float) (node.dlBatchSize - 4) / 124.0f;
    if (paramIndex == 1)
        return (float) (node.dlMaxEpochs - 1) / 499.0f;
    if (paramIndex == 2)
    {
        const float lr = juce::jlimit (0.00001f, 0.1f, node.dlLearningRate);
        return (std::log10 (lr) + 5.0f) / 4.0f;
    }
    return 0.5f;
}

juce::String sliderDisplayValue (const BuilderGraph::Node& node, const int paramIndex)
{
    if (isTokensTensorizerMode (node) && paramIndex == 1)
        return juce::String (node.dlPatchSizeMs, 0) + " ms";
    if (isTokensTensorizerMode (node) && paramIndex == 2)
        return juce::String (node.dlPatchOverlapPercent, 0) + "%";
    if (cardKind (node) == CardKind::lossAccuracyMonitor && paramIndex == 2)
        return juce::String (node.dlHistSmoothing, 2);
    if (cardKind (node) == CardKind::dlEvalMonitor && paramIndex == 2)
        return juce::String (node.dlEvalDecisionThreshold, 2);
    if (cardKind (node) != CardKind::neuralNetFit)
        return {};
    if (paramIndex == 0)
        return juce::String (node.dlBatchSize);
    if (paramIndex == 1)
        return juce::String (node.dlMaxEpochs);
    if (paramIndex == 2)
        return juce::String (node.dlLearningRate, 4);
    return {};
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    const float u = juce::jlimit (0.0f, 1.0f, t);
    if (isTokensTensorizerMode (node) && paramIndex == 1)
    {
        node.dlPatchSizeMs = 25.0f + u * 175.0f;
        return;
    }
    if (isTokensTensorizerMode (node) && paramIndex == 2)
    {
        node.dlPatchOverlapPercent = u * 75.0f;
        return;
    }
    if (cardKind (node) == CardKind::lossAccuracyMonitor && paramIndex == 2)
    {
        node.dlHistSmoothing = u * 0.99f;
        return;
    }
    if (cardKind (node) == CardKind::dlEvalMonitor && paramIndex == 2)
    {
        node.dlEvalDecisionThreshold = 0.1f + u * 0.8f;
        node.dlEvalMonitorJsonPath.clear();
        return;
    }
    if (cardKind (node) != CardKind::neuralNetFit)
        return;
    if (paramIndex == 0)
        node.dlBatchSize = 4 + (int) std::lround (u * 124.0f);
    else if (paramIndex == 1)
        node.dlMaxEpochs = 1 + (int) std::lround (u * 499.0f);
    else if (paramIndex == 2)
        node.dlLearningRate = std::pow (10.0f, -5.0f + u * 4.0f);
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult r;
    if (paramIsStopButton (node, 0) && stopButtonBounds (node).contains (p))
    {
        r.paramIndex = 0;
        r.kind = BuilderGraph::NotchParamHitKind::toggle;
        return r;
    }
    for (int i = 0; i < paramRowCount (node); ++i)
    {
        if (paramIsSlider (node, i) && sliderBounds (node, i).contains (p))
        {
            r.paramIndex = i;
            r.kind = BuilderGraph::NotchParamHitKind::slider;
            return r;
        }
        if (paramIsToggle (node, i) && BuilderGraph::paramControlBounds (node, i).contains (p))
        {
            r.paramIndex = i;
            r.kind = BuilderGraph::NotchParamHitKind::toggle;
            return r;
        }
        if (paramIsDropdown (node, i)
            && BuilderParamUi::tryAssignParamControlHit (r, node, i, p, true))
            return r;
    }
    return r;
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool)
{
    if (cardKind (node) == CardKind::epochsTensorizer && paramIndex == 0)
        node.dlTensorMode = 1 - juce::jlimit (0, 1, node.dlTensorMode);
    else if (isTokensTensorizerMode (node) && paramIndex == 3)
        node.dlPositionalEncoding = ! node.dlPositionalEncoding;
    else if (cardKind (node) == CardKind::lossAccuracyMonitor && paramIndex == 1)
        node.dlHistCurveDisplay = (node.dlHistCurveDisplay + 1) % 3;
    else if (cardKind (node) == CardKind::lossAccuracyMonitor && paramIndex == 3)
        node.dlHistLogScale = ! node.dlHistLogScale;
    else if (cardKind (node) == CardKind::dlEvalMonitor && paramIndex >= 3)
    {
        if (paramIndex == 3)
            node.dlEvalShowPercent = ! node.dlEvalShowPercent;
        else if (paramIndex == 4)
            node.dlEvalShowAccuracy = ! node.dlEvalShowAccuracy;
        else if (paramIndex == 5)
            node.dlEvalShowF1 = ! node.dlEvalShowF1;
        else if (paramIndex == 6)
            node.dlEvalShowKappa = ! node.dlEvalShowKappa;
        node.dlEvalMonitorJsonPath.clear();
        node.confusionMatrixMonitorJsonPath.clear();
    }
    else if (cardKind (node) == CardKind::neuralNetFit && paramIndex == 3)
        node.dlLrScheduler = 1 - juce::jlimit (0, 1, node.dlLrScheduler);
    else if (cardKind (node) == CardKind::neuralNetFit && paramIndex == 4)
        node.dlUseAdamW = ! node.dlUseAdamW;
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    return hasStatusBanner (node) ? 22 : 0;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isDlPipelineNode (node)
           && ((node.mlRunWarning && node.rejectLastWarning.isNotEmpty()) || node.mlLastSampleCount != -1);
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.mlLastSampleCount == -2)
        return "Error";
    if (node.mlRunWarning && node.rejectLastWarning.isNotEmpty())
        return node.rejectLastWarning;
    if (node.mlLastSampleCount < 0)
        return {};
    if (node.mlLastSampleCount == -2)
        return "Error";
    if (node.mlLastFeatureCount > 0)
        return juce::String (node.mlLastSampleCount) + " samples, " + juce::String (node.mlLastFeatureCount) + " features";
    return juce::String (node.mlLastSampleCount) + " samples";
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
    node.mlLastSampleCount = nSamples >= 0 ? nSamples : 1;
    node.mlLastFeatureCount = nFeatures;
}

void setRunWarning (BuilderGraph::Node& node,
                    const juce::String& warningMessage,
                    const juce::String& summary,
                    const int nSamples,
                    const int nFeatures)
{
    BuilderGraphMl::setRunWarning (node, warningMessage, summary, nSamples, nFeatures);
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastError = error;
    node.mlRunWarning = false;
    node.rejectLastWarning.clear();
    node.rejectLastMessage.clear();
    node.mlLastSampleCount = -2;
    node.mlLastFeatureCount = -1;
    juce::ignoreUnused (error);
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectLastError.clear();
    node.mlRunWarning = false;
    node.rejectLastWarning.clear();
    node.rejectLastMessage.clear();
    node.mlLastSampleCount = -1;
    node.mlLastFeatureCount = -1;
}

void setArtifactPath (BuilderGraph::Node& node, const juce::File& manifestPath)
{
    node.mlArtifactPath = manifestPath.getFullPathName();
}

void setHistoryJsonPath (BuilderGraph::Node& node, const juce::File& path)
{
    node.dlHistoryJsonPath = path.getFullPathName();
}

juce::String pythonStepName (const BuilderGraph::Node& node)
{
    switch (cardKind (node))
    {
        case CardKind::epochsTensorizer:
            return "epochs_tensorizer";
        case CardKind::neuralNetFit:
            return "neural_net_fit";
        case CardKind::neuralNetPredict:
            return "neural_net_predict";
        default:
            return {};
    }
}

juce::var buildRunParamsJson (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    if (cardKind (node) == CardKind::epochsTensorizer)
    {
        const int recIdx = graph.recordingIndexUpstreamOfTool (node.id);
        const auto epochsDir = recIdx >= 0
                                   ? BuilderRejectRunner::createPipelineWorkDir (recIdx)
                                   : juce::File();
        if (epochsDir.isDirectory())
            BuilderGraphMl::appendBinaryClassRunParamsToObject (*o, graph, node.id, epochsDir);
        o->setProperty ("tensor_mode", node.dlTensorMode != 0 ? "tokens" : "standard");
        o->setProperty ("patch_size_ms", (double) node.dlPatchSizeMs);
        o->setProperty ("patch_overlap_pct", (double) node.dlPatchOverlapPercent);
        o->setProperty ("positional_encoding", node.dlPositionalEncoding);
    }
    else if (cardKind (node) == CardKind::neuralNetFit)
    {
        o->setProperty ("batch_size", node.dlBatchSize);
        o->setProperty ("max_epochs", node.dlMaxEpochs);
        o->setProperty ("learning_rate", (double) node.dlLearningRate);
        o->setProperty ("data_port", 0);
        o->setProperty ("target_port", 0);
        if (neuralNetFitUsesTransformer (graph, node))
        {
            o->setProperty ("optimizer", node.dlUseAdamW ? "adamw" : "adam");
            o->setProperty ("lr_scheduler", node.dlLrScheduler != 0 ? "warmup_cosine" : "fixed");
        }
    }
    else if (cardKind (node) == CardKind::neuralNetPredict)
    {
        o->setProperty ("data_port", node.mlDataInputSourceOutPort >= 0 ? node.mlDataInputSourceOutPort : 1);
    }
    return juce::var (o.get());
}

juce::String linkBlockedReasonData (const BuilderGraph& graph, const int targetId, const int sourceId,
                                    const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDataInput (*target))
        return "Target has no DATA IN.";
    if (! BuilderGraphMl::canEmitMlDataOut (*src) && ! canEmitMlDataOut (*src))
        return "Source has no DATA OUT.";
    const int srcDataOutPorts = BuilderGraphMl::canEmitMlDataOut (*src)
                                    ? BuilderGraphMl::mlDataOutPortCount (*src)
                                    : mlDataOutPortCount (*src);
    if (sourceOutPort < 0 || sourceOutPort >= srcDataOutPorts)
        return "Invalid DATA OUT port.";
    if (cardKind (*target) == CardKind::neuralNetFit || cardKind (*target) == CardKind::neuralNetPredict)
    {
        if (target->modelInputFromNodeId >= 0)
        {
            if (const auto* modelSrc = graph.findNode (target->modelInputFromNodeId);
                modelSrc != nullptr && BuilderGraphSnn::isSnnArchitectureToolNode (*modelSrc))
                return "SNN uses SPIKES IN — wire Spike Encoder to green SPIKES port.";
        }
        if (cardKind (*src) != CardKind::epochsTensorizer
            && BuilderGraphMl::cardKind (*src) != BuilderGraphMl::CardKind::trainTestSplit)
            return "DATA IN expects Tensorizer or Train/Test Split.";
        if (cardKind (*src) == CardKind::epochsTensorizer && sourceOutPort != 0)
            return "Tensorizer DATA OUT is port 0.";
        if (cardKind (*target) == CardKind::neuralNetFit
            && BuilderGraphMl::cardKind (*src) == BuilderGraphMl::CardKind::trainTestSplit
            && sourceOutPort != 0)
            return "Fit DATA IN must use X_tr (port 0) from Split.";
        if (cardKind (*target) == CardKind::neuralNetFit
            && cardKind (*src) == CardKind::epochsTensorizer
            && target->modelInputFromNodeId >= 0)
        {
            if (const auto* modelSrc = graph.findNode (target->modelInputFromNodeId);
                modelSrc != nullptr && BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*modelSrc))
                return {};
        }
        if (cardKind (*target) == CardKind::neuralNetPredict
            && BuilderGraphMl::cardKind (*src) == BuilderGraphMl::CardKind::trainTestSplit
            && sourceOutPort != 1)
            return "Predict DATA IN must use X_te (port 1) from Split.";
    }
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonTarget (const BuilderGraph& graph, const int targetId, const int sourceId,
                                      const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (cardKind (*target) == CardKind::neuralNetFit)
    {
        if (const auto* modelSrc = target->modelInputFromNodeId >= 0 ? graph.findNode (target->modelInputFromNodeId) : nullptr;
            modelSrc != nullptr && BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*modelSrc))
            return {};
        if (! BuilderGraphMl::canEmitMlTargetOut (*src))
            return "Source has no TARGET OUT.";
        if (BuilderGraphMl::cardKind (*src) != BuilderGraphMl::CardKind::trainTestSplit)
            return "TGT IN expects Train/Test Split y_train (optional for Autoencoder).";
        if (sourceOutPort != 0)
            return "Use y_train port (TARGET OUT 0).";
    }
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
        return "Target has no MODEL IN.";
    if (! BuilderGraphAutoencoder::emitsUntrainedModel (*src)
        && ! BuilderGraphSnn::emitsUntrainedModel (*src)
        && ! BuilderGraphTransferLearning::emitsUntrainedModel (*src)
        && ! BuilderGraphEegNet::emitsUntrainedModel (*src)
        && ! BuilderGraphEegTransformer::emitsUntrainedModel (*src)
        && ! canEmitModelOut (*src))
        return "Source has no MODEL OUT.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonSpikes (const BuilderGraph& graph, const int targetId, const int sourceId,
                                      const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlSpikesInput (*target))
        return "Target has no SPIKES IN.";
    if (! BuilderGraphSpikeEncoder::canEmitMlSpikesOut (*src))
        return "Source has no SPIKES OUT.";
    if (sourceOutPort != 0)
        return "SPIKES OUT is port 0.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonHistory (const BuilderGraph& graph, const int targetId, const int sourceId,
                                         const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlHistoryInput (*target))
        return "Target has no HISTORY IN.";
    if (! canEmitMlHistoryOut (*src))
        return "Source has no HISTORY OUT.";
    if (sourceOutPort != 0)
        return "Invalid HISTORY OUT port.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonPred (const BuilderGraph& graph, const int targetId, const int sourceId,
                                    const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! isDlEvalMonitorToolNode (*target))
        return "Target is not DL Evaluation Monitor.";
    if (! canEmitMlTargetOut (*src))
        return "Source has no PRED OUT.";
    if (sourceOutPort != 0)
        return "Invalid PRED OUT port.";
    if (cardKind (*src) != CardKind::neuralNetPredict)
        return "PRED IN expects Neural Net Predict.";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}

juce::String linkBlockedReasonTruth (const BuilderGraph& graph, const int targetId, const int sourceId,
                                     const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! isDlEvalMonitorToolNode (*target))
        return "Target is not DL Evaluation Monitor.";
    if (! BuilderGraphMl::canEmitMlTargetOut (*src))
        return "Source has no TARGET OUT.";
    if (BuilderGraphMl::cardKind (*src) != BuilderGraphMl::CardKind::trainTestSplit || sourceOutPort != 1)
        return "TRUTH IN expects Split y_test (TARGET OUT 1).";
    if (sourceId == targetId)
        return "Cannot link a node to itself.";
    return {};
}
} // namespace BuilderGraphDl
