#include "BuilderParamUi.h"
#include "BuilderGraphDataset.h"
#include "BuilderGraphMl.h"
#include "BuilderCardRenderer.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphIca.h"
#include "BuilderGraphAutoRejectMonitor.h"
#include "BuilderGraphMneThresholdMonitor.h"
#include "BuilderGraphResample.h"
#include "BuilderGraphDropChannels.h"
#include "BuilderGraphFunctionalConnectivity.h"
#include "BuilderGraphForwardModel.h"
#include "BuilderGraphSourceEstimate.h"
#include "BuilderGraphConcatenate.h"
#include "BuilderGraphDataset.h"
#include "BuilderGraphExportData.h"
#include "BuilderGraphMorletTfr.h"
#include "BuilderGraphBehavioralLinker.h"
#include "BuilderGraphEventMapper.h"
#include "BuilderGraphScatter.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderGraphSnn.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphReconMonitor.h"
#include "BuilderGraphLatentExplorer.h"
#include "BuilderGraphSpikeEncoder.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphTransferLearning.h"
#include "BuilderGraphDomainAlignmentMonitor.h"
#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderGraphSyntheticInspector.h"
#include "BuilderGraphFilterBankExtractor.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphFbcspSelectionViewer.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphXdawnErpViewer.h"
#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderGraphRocAucMonitor.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphRiemannManifold.h"
#include "BuilderGraphErp.h"
#include "BuilderGraphTrialMap.h"
#include "BuilderGraphEpochingMonitor.h"
#include "BuilderGraphAveraging.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphViewerInspectMonitor.h"
#include "BuilderGraphClusterPermutation.h"
#include "BuilderGraphPsd.h"
#include "BuilderGraphMorletTfrMonitor.h"

namespace BuilderParamUi
{
namespace
{
void drawStepperArrow (juce::Graphics& g, juce::Rectangle<float> area, bool pointsLeft, juce::Colour colour)
{
    const float s = juce::jmin (area.getWidth(), area.getHeight()) * 0.22f;
    const float cx = area.getCentreX();
    const float cy = area.getCentreY();
    juce::Path path;
    if (pointsLeft)
    {
        path.startNewSubPath (cx + s * 0.35f, cy - s);
        path.lineTo (cx - s * 0.55f, cy);
        path.lineTo (cx + s * 0.35f, cy + s);
    }
    else
    {
        path.startNewSubPath (cx - s * 0.35f, cy - s);
        path.lineTo (cx + s * 0.55f, cy);
        path.lineTo (cx - s * 0.35f, cy + s);
    }
    path.closeSubPath();
    g.setColour (colour);
    g.fillPath (path);
}
} // namespace

juce::Rectangle<int> paramStepperPrevBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int arrowW = juce::jmin (kStepperArrowWidth, control.getWidth() / 4);
    return { control.getX(), control.getY(), arrowW, control.getHeight() };
}

juce::Rectangle<int> paramStepperNextBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int arrowW = juce::jmin (kStepperArrowWidth, control.getWidth() / 4);
    return { control.getRight() - arrowW, control.getY(), arrowW, control.getHeight() };
}

juce::Rectangle<int> paramDropdownChevronBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (kDropdownChevronWidth, control.getWidth() / 3);
    return { control.getRight() - w, control.getY(), w, control.getHeight() };
}

juce::Rectangle<int> paramStepperValueBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    auto prev = paramStepperPrevBounds (node, paramIndex);
    auto next = paramStepperNextBounds (node, paramIndex);
    return { prev.getRight(), control.getY(), juce::jmax (0, next.getX() - prev.getRight()), control.getHeight() };
}

juce::Rectangle<int> paramDropdownValueBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    auto chevron = paramDropdownChevronBounds (node, paramIndex);
    return { control.getX(), control.getY(), juce::jmax (0, chevron.getX() - control.getX()), control.getHeight() };
}

BuilderGraph::NotchParamHitResult classifyParamControlHit (const BuilderGraph::Node& node,
                                                           const int paramIndex,
                                                           juce::Point<int> p,
                                                           const bool isDropdown)
{
    BuilderGraph::NotchParamHitResult result;
    result.paramIndex = paramIndex;

    if (! BuilderGraph::paramControlBounds (node, paramIndex).contains (p))
        return result;

    if (isDropdown)
    {
        result.kind = BuilderGraph::NotchParamHitKind::dropdown;
        return result;
    }

    if (paramStepperPrevBounds (node, paramIndex).contains (p))
        result.kind = BuilderGraph::NotchParamHitKind::stepperPrev;
    else if (paramStepperNextBounds (node, paramIndex).contains (p))
        result.kind = BuilderGraph::NotchParamHitKind::stepperNext;
    return result;
}

bool tryAssignParamControlHit (BuilderGraph::NotchParamHitResult& result,
                               const BuilderGraph::Node& node,
                               const int paramIndex,
                               juce::Point<int> p,
                               const bool isDropdown)
{
    auto hit = classifyParamControlHit (node, paramIndex, p, isDropdown);
    if (! hit.valid())
        return false;
    result = hit;
    return true;
}

void drawStepperArrows (juce::Graphics& g,
                        const BuilderGraph::Node& node,
                        const int paramIndex,
                        juce::Colour arrowColour)
{
    drawStepperArrow (g, paramStepperPrevBounds (node, paramIndex).toFloat(), true, arrowColour);
    drawStepperArrow (g, paramStepperNextBounds (node, paramIndex).toFloat(), false, arrowColour);
}

void drawDropdownChevron (juce::Graphics& g,
                          const BuilderGraph::Node& node,
                          const int paramIndex,
                          juce::Colour colour)
{
    const auto chevron = paramDropdownChevronBounds (node, paramIndex).toFloat();
    const float w = 7.0f;
    const float h = 4.0f;
    const float cx = chevron.getCentreX();
    const float cy = chevron.getCentreY();
    juce::Path path;
    path.startNewSubPath (cx - w * 0.5f, cy - h * 0.35f);
    path.lineTo (cx, cy + h * 0.55f);
    path.lineTo (cx + w * 0.5f, cy - h * 0.35f);
    g.setColour (colour);
    g.strokePath (path, juce::PathStrokeType (1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

juce::Rectangle<int> paramControlScreenArea (const juce::Component& canvasContent,
                                              const BuilderGraph::Node& node,
                                              const int paramIndex)
{
    return canvasContent.localAreaToGlobal (
               BuilderGraph::paramControlBounds (node, paramIndex).toFloat())
        .getSmallestIntegerContainer();
}

void showPopupMenuForNodeParam (juce::Component& canvasContent,
                                const BuilderGraph::Node& node,
                                const int paramIndex,
                                juce::PopupMenu& menu,
                                std::function<void (int)> onResult)
{
    const auto screenArea = paramControlScreenArea (canvasContent, node, paramIndex);
    menu.showMenuAsync (juce::PopupMenu::Options()
                            .withTargetComponent (&canvasContent)
                            .withTargetScreenArea (screenArea),
                        std::move (onResult));
}

void showIndexedChoiceMenu (juce::Component& canvasContent,
                            const BuilderGraph::Node& node,
                            const int paramIndex,
                            const juce::StringArray& choices,
                            int currentIndex,
                            std::function<void (int choiceIndex)> onPick)
{
    if (choices.isEmpty())
        return;

    currentIndex = juce::jlimit (0, choices.size() - 1, currentIndex);
    juce::PopupMenu menu;
    for (int i = 0; i < choices.size(); ++i)
        menu.addItem (i + 1, choices[i], true, i == currentIndex);

    showPopupMenuForNodeParam (canvasContent, node, paramIndex, menu,
                               [onPick] (int result)
                               {
                                   if (result < 1)
                                       return;
                                   onPick (result - 1);
                               });
}

static bool mlDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                               juce::StringArray& choices, int& current)
{
    if (BuilderGraphMl::cardKind (node) == BuilderGraphMl::CardKind::covarianceEstimator && paramIndex == 0)
    {
        choices = { "SCM", "Ledoit-Wolf", "OAS", "MCD" };
        current = juce::jlimit (0, choices.size() - 1, node.mlCovarianceEstimator);
        return true;
    }

    if (BuilderGraphMl::cardKind (node) != BuilderGraphMl::CardKind::labelExtractor)
        return false;

    if (BuilderGraphMl::paramIsLabelExtractorCutoffRow (node, paramIndex))
    {
        choices = { "Drop other", "Map to 0", "Map to 1" };
        current = juce::jlimit (0, choices.size() - 1, node.toolInstance.orderLow);
        return true;
    }

    return false;
}

static void mlApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (BuilderGraphMl::cardKind (node) == BuilderGraphMl::CardKind::covarianceEstimator && paramIndex == 0)
    {
        node.mlCovarianceEstimator = juce::jlimit (0, 3, choiceIndex);
        BuilderGraphMl::syncNodeState (node);
        return;
    }

    if (BuilderGraphMl::paramIsLabelExtractorCutoffRow (node, paramIndex))
    {
        node.toolInstance.orderLow = choiceIndex;
        BuilderGraphMl::syncMlClassLabelsToParamsJson (node);
        BuilderGraphMl::syncNodeState (node);
    }
}

static bool svmDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                juce::StringArray& choices, int& current)
{
    if (! BuilderGraphSvm::isSvmToolNode (node))
        return false;
    if (paramIndex == BuilderGraphSvm::svmKernelParamIndex)
    {
        for (int i = 0; i < 3; ++i)
            choices.add (BuilderGraphSvm::kernelLabel (i));
        current = BuilderGraphSvm::kernelIndex (node);
        return true;
    }
    if (paramIndex == BuilderGraphSvm::svmGammaParamIndex)
    {
        for (int i = 0; i < 2; ++i)
            choices.add (BuilderGraphSvm::gammaLabel (i));
        current = BuilderGraphSvm::gammaIndex (node);
        return true;
    }
    return false;
}

static void svmApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphSvm::svmKernelParamIndex)
    {
        node.toolInstance.orderLow = juce::jlimit (0, 2, choiceIndex);
        BuilderGraphSvm::syncSvmNodeState (node);
    }
    else if (paramIndex == BuilderGraphSvm::svmGammaParamIndex)
    {
        node.toolInstance.orderLow = juce::jlimit (0, 1, choiceIndex);
        BuilderGraphSvm::syncSvmNodeState (node);
    }
}

static bool deepConvNetDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                        juce::StringArray& choices, int& current)
{
    if (! BuilderGraphDeepConvNet::isDeepConvNetToolNode (node))
        return false;
    if (paramIndex == BuilderGraphDeepConvNet::paramActivation)
    {
        for (int i = 0; i < BuilderGraphDeepConvNet::numActivationChoices(); ++i)
            choices.add (BuilderGraphDeepConvNet::activationName (i));
        current = BuilderGraphDeepConvNet::activationIndex (node);
        return true;
    }
    if (paramIndex == BuilderGraphDeepConvNet::paramPooling)
    {
        for (int i = 0; i < BuilderGraphDeepConvNet::numPoolingChoices(); ++i)
            choices.add (BuilderGraphDeepConvNet::poolingName (i));
        current = BuilderGraphDeepConvNet::poolingIndex (node);
        return true;
    }
    return false;
}

static void deepConvNetApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphDeepConvNet::paramActivation)
        BuilderGraphDeepConvNet::setActivationIndex (node, choiceIndex);
    else if (paramIndex == BuilderGraphDeepConvNet::paramPooling)
        BuilderGraphDeepConvNet::setPoolingIndex (node, choiceIndex);
}

static bool eegTcNetDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                     juce::StringArray& choices, int& current)
{
    if (! BuilderGraphEegTcNet::isEegTcNetToolNode (node))
        return false;
    if (paramIndex == BuilderGraphEegTcNet::paramDilationMult)
    {
        choices = { "x2", "x3" };
        current = BuilderGraphEegTcNet::dilationMultIndex (node);
        return true;
    }
    return false;
}

static void eegTcNetApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphEegTcNet::paramDilationMult)
        BuilderGraphEegTcNet::setDilationMultIndex (node, choiceIndex);
}

static bool eegTransformerDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                           juce::StringArray& choices, int& current)
{
    if (! BuilderGraphEegTransformer::isEegTransformerToolNode (node))
        return false;
    if (paramIndex == BuilderGraphEegTransformer::eegTransformerEmbedParamIndex)
    {
        choices = { "64", "128", "256" };
        const int dim = BuilderGraphEegTransformer::embedDim (node);
        current = dim == 256 ? 2 : (dim == 128 ? 1 : 0);
        return true;
    }
    if (paramIndex == BuilderGraphEegTransformer::eegTransformerMlpParamIndex)
    {
        choices = { "2x", "4x" };
        current = BuilderGraphEegTransformer::mlpExpansion (node) == 2 ? 0 : 1;
        return true;
    }
    return false;
}

static void eegTransformerApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphEegTransformer::eegTransformerEmbedParamIndex)
    {
        static constexpr int kOptions[] = { 64, 128, 256 };
        BuilderGraphEegTransformer::setEmbedDim (node, kOptions[juce::jlimit (0, 2, choiceIndex)]);
    }
    else if (paramIndex == BuilderGraphEegTransformer::eegTransformerMlpParamIndex)
    {
        BuilderGraphEegTransformer::setMlpExpansion (node, choiceIndex == 0 ? 2 : 4);
    }
}

static bool autoencoderDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                        juce::StringArray& choices, int& current)
{
    if (! BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node))
        return false;
    if (paramIndex == 0)
    {
        choices = { "CNN / 1D-Conv", "LSTM / Temporal", "Transformer" };
        current = juce::jlimit (0, 2, node.aeBackboneType);
        return true;
    }
    return false;
}

static void autoencoderApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == 0)
    {
        node.aeBackboneType = juce::jlimit (0, 2, choiceIndex);
        BuilderGraphAutoencoder::syncAutoencoderNodeState (node);
    }
}

static bool snnDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                juce::StringArray& choices, int& current)
{
    if (! BuilderGraphSnn::isSnnArchitectureToolNode (node))
        return false;
    if (paramIndex == 0)
    {
        choices = { "LIF", "Izhikevich" };
        current = juce::jlimit (0, 1, node.snnNeuronDynamics);
        return true;
    }
    return false;
}

static void snnApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == 0)
    {
        node.snnNeuronDynamics = juce::jlimit (0, 1, choiceIndex);
        BuilderGraphSnn::syncSnnNodeState (node);
    }
}

static bool gnnDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                juce::StringArray& choices, int& current)
{
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
    {
        if (paramIndex == BuilderGraphGnn::gaEdgeMethodParamIndex)
        {
            choices = { "Physical Distance", "Functional Correlation", "Learnable Adjacency" };
            current = juce::jlimit (0, 2, node.gnnEdgeMethod);
            return true;
        }
    }
    if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
    {
        if (paramIndex == BuilderGraphGnn::gnnLayerTypeParamIndex)
        {
            choices = { "GCN", "GAT", "ChebConv" };
            current = juce::jlimit (0, 2, node.gnnLayerType);
            return true;
        }
        if (paramIndex == BuilderGraphGnn::gnnPoolParamIndex)
        {
            choices = { "Mean", "Add", "Max" };
            current = juce::jlimit (0, 2, node.gnnGlobalPool);
            return true;
        }
    }
    return false;
}

static void gnnApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
    {
        if (paramIndex == BuilderGraphGnn::gaEdgeMethodParamIndex)
        {
            node.gnnEdgeMethod = juce::jlimit (0, 2, choiceIndex);
            BuilderGraphGnn::syncGraphAdjacencyBuilderNodeState (node);
        }
    }
    if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
    {
        if (paramIndex == BuilderGraphGnn::gnnLayerTypeParamIndex)
        {
            node.gnnLayerType = juce::jlimit (0, 2, choiceIndex);
            BuilderGraphGnn::syncGnnArchitectureNodeState (node);
        }
        else if (paramIndex == BuilderGraphGnn::gnnPoolParamIndex)
        {
            node.gnnGlobalPool = juce::jlimit (0, 2, choiceIndex);
            BuilderGraphGnn::syncGnnArchitectureNodeState (node);
        }
    }
}

static bool dlDropdownChoices (const BuilderGraph::Node& node, const BuilderGraph& graph,
                               const int paramIndex, juce::StringArray& choices, int& current)
{
    const auto kind = BuilderGraphDl::cardKind (node);

    if (kind == BuilderGraphDl::CardKind::epochsTensorizer && paramIndex == 0)
    {
        choices = { "Standard (3D)", "Tokens / Patches" };
        current = juce::jlimit (0, 1, node.dlTensorMode);
        return true;
    }
    if (kind == BuilderGraphDl::CardKind::neuralNetFit && paramIndex == 3)
    {
        choices = { "Fixed", "Warmup+Cosine" };
        current = juce::jlimit (0, 1, node.dlLrScheduler);
        return true;
    }
    if (kind == BuilderGraphDl::CardKind::neuralNetFit && paramIndex == 4)
    {
        choices = { "Adam", "AdamW" };
        current = node.dlUseAdamW ? 1 : 0;
        return true;
    }
    if (kind == BuilderGraphDl::CardKind::lossAccuracyMonitor && paramIndex == 1)
    {
        choices = { "Loss", "Accuracy", "Both" };
        current = juce::jlimit (0, 2, node.dlHistCurveDisplay);
        return true;
    }
    if (kind == BuilderGraphDl::CardKind::lossAccuracyMonitor && paramIndex == 3)
    {
        choices = { "Linear", "Logarithmic" };
        current = node.dlHistLogScale ? 1 : 0;
        return true;
    }
    if (kind == BuilderGraphDl::CardKind::dlEvalMonitor && paramIndex == 3)
    {
        choices = { "Counts", "Percentages" };
        current = node.dlEvalShowPercent ? 1 : 0;
        return true;
    }

    juce::ignoreUnused (graph);
    return false;
}

static void dlApplyDropdownChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    const auto kind = BuilderGraphDl::cardKind (node);

    if (kind == BuilderGraphDl::CardKind::epochsTensorizer && paramIndex == 0)
        node.dlTensorMode = juce::jlimit (0, 1, choiceIndex);
    else if (kind == BuilderGraphDl::CardKind::neuralNetFit && paramIndex == 3)
        node.dlLrScheduler = juce::jlimit (0, 1, choiceIndex);
    else if (kind == BuilderGraphDl::CardKind::neuralNetFit && paramIndex == 4)
        node.dlUseAdamW = (choiceIndex != 0);
    else if (kind == BuilderGraphDl::CardKind::lossAccuracyMonitor && paramIndex == 1)
        node.dlHistCurveDisplay = juce::jlimit (0, 2, choiceIndex);
    else if (kind == BuilderGraphDl::CardKind::lossAccuracyMonitor && paramIndex == 3)
        node.dlHistLogScale = (choiceIndex != 0);
    else if (kind == BuilderGraphDl::CardKind::dlEvalMonitor && paramIndex == 3)
        node.dlEvalShowPercent = (choiceIndex != 0);

    BuilderGraphDl::syncNodeState (node);
}

static bool graphStructureViewerDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                                 juce::StringArray& choices, int& current)
{
    if (! BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return false;
    if (! BuilderGraphGraphStructureViewer::paramIsCycle (paramIndex))
        return false;
    choices = { "3D Cap", "2D Topo", "Force-Directed" };
    current = juce::jlimit (0, 2, node.gnnGraphLayoutMode);
    return true;
}

static void graphStructureViewerApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.gnnGraphLayoutMode = juce::jlimit (0, 2, choiceIndex);
    node.gnnGraphStructureJsonPath.clear();
}

static bool reconMonitorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                         juce::StringArray& choices, int& current)
{
    if (! BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return false;
    if (! BuilderGraphReconMonitor::paramIsCycle (paramIndex))
        return false;
    if (paramIndex == 2)
    {
        choices = { "Ch " + juce::String (juce::jmax (0, node.aeReconChannelIndex - 1)),
                    "Ch " + juce::String (node.aeReconChannelIndex),
                    "Ch " + juce::String (node.aeReconChannelIndex + 1) };
        current = 1;
        return true;
    }
    if (paramIndex == 3)
    {
        choices = { "Superposed", "Side-by-Side", "Residual Error" };
        current = juce::jlimit (0, 2, node.aeReconOverlayMode);
        return true;
    }
    return false;
}

static void reconMonitorApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == 2)
        node.aeReconChannelIndex = juce::jmax (0, node.aeReconChannelIndex + (choiceIndex - 1));
    else if (paramIndex == 3)
        node.aeReconOverlayMode = juce::jlimit (0, 2, choiceIndex);
    node.aeReconMonitorJsonPath.clear();
}

static bool latentExplorerDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                           juce::StringArray& choices, int& current)
{
    if (! BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return false;
    if (! BuilderGraphLatentExplorer::paramIsCycle (paramIndex))
        return false;
    choices = { "PCA", "UMAP", "t-SNE" };
    current = juce::jlimit (0, 2, node.aeLatentProjection);
    return true;
}

static void latentExplorerApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.aeLatentProjection = juce::jlimit (0, 2, choiceIndex);
    node.aeLatentExplorerJsonPath.clear();
}

static bool spikeEncoderDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                         juce::StringArray& choices, int& current)
{
    if (! BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (node))
        return false;
    if (! BuilderGraphSpikeEncoder::paramIsCycle (paramIndex))
        return false;
    choices = { "Rate Coding", "Delta Modulation", "Latency Coding" };
    current = juce::jlimit (0, 2, node.snnEncodingMethod);
    return true;
}

static void spikeEncoderApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.snnEncodingMethod = juce::jlimit (0, 2, choiceIndex);
    node.snnSpikesManifestPath.clear();
}

static bool domainSplitterDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                           juce::StringArray& choices, int& current)
{
    if (! BuilderGraphDomainSplitter::isDomainSplitterToolNode (node))
        return false;
    if (! BuilderGraphDomainSplitter::paramIsCycle (paramIndex))
        return false;
    for (int i = 0; i < 12; ++i)
        choices.add ("Subject " + juce::String (i));
    current = juce::jlimit (0, 11, node.daTargetSubjectIndex);
    return true;
}

static void domainSplitterApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.daTargetSubjectIndex = juce::jlimit (0, 11, choiceIndex);
    node.daSourceManifestPath.clear();
}

static bool transferLearningDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                             juce::StringArray& choices, int& current)
{
    if (! BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (node))
        return false;
    if (! BuilderGraphTransferLearning::paramIsCycle (paramIndex))
        return false;
    if (paramIndex == 0)
    {
        choices = { "Adversarial (DANN)", "CORAL", "Riemannian Procrustes" };
        current = juce::jlimit (0, 2, node.daAlignmentStrategy);
        return true;
    }
    if (paramIndex == 1)
    {
        choices = { "EEGNet", "ShallowConvNet", "Transformer" };
        current = juce::jlimit (0, 2, node.daBackboneType);
        return true;
    }
    return false;
}

static void transferLearningApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == 0)
        node.daAlignmentStrategy = juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == 1)
        node.daBackboneType = juce::jlimit (0, 2, choiceIndex);
    node.daModelSpecJsonPath.clear();
    node.daModelTrained = false;
}

static bool domainAlignmentMonitorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                                   juce::StringArray& choices, int& current)
{
    if (! BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (node))
        return false;
    if (! BuilderGraphDomainAlignmentMonitor::paramIsCycle (paramIndex))
        return false;
    choices = { "PCA", "UMAP", "t-SNE" };
    current = juce::jlimit (0, 2, node.daProjectionMethod);
    return true;
}

static void domainAlignmentMonitorApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.daProjectionMethod = juce::jlimit (0, 2, choiceIndex);
    node.daAlignmentMonitorJsonPath.clear();
}

static bool generativeArchDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                           juce::StringArray& choices, int& current)
{
    if (! BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (node))
        return false;
    if (! BuilderGraphGenerativeArchitecture::paramIsCycle (paramIndex))
        return false;
    if (paramIndex == 0)
    {
        choices = { "WGAN-GP", "Diffusion (DDPM)" };
        current = juce::jlimit (0, 1, node.genAlgorithmType);
        return true;
    }
    if (paramIndex == 1)
    {
        choices = { "CNN 1D", "LSTM" };
        current = juce::jlimit (0, 1, node.genBackboneType);
        return true;
    }
    return false;
}

static void generativeArchApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == 0)
        node.genAlgorithmType = juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == 1)
        node.genBackboneType = juce::jlimit (0, 1, choiceIndex);
    node.genModelSpecJsonPath.clear();
}

static bool syntheticInspectorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                               juce::StringArray& choices, int& current)
{
    if (! BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (node))
        return false;
    if (! BuilderGraphSyntheticInspector::paramIsCycle (paramIndex))
        return false;
    choices = { "Time Domain (Ondes)", "Frequency Domain (PSD)", "UMAP / t-SNE Projection" };
    current = juce::jlimit (0, 2, node.genInspectorViewMode);
    return true;
}

static void syntheticInspectorApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.genInspectorViewMode = juce::jlimit (0, 2, choiceIndex);
    node.genInspectorJsonPath.clear();
}

static bool filterBankExtractorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                                juce::StringArray& choices, int& current)
{
    if (! BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (node))
        return false;
    if (! BuilderGraphFilterBankExtractor::paramIsCycle (paramIndex))
        return false;
    choices = { "Butterworth", "Chebyshev", "FIR" };
    current = juce::jlimit (0, 2, node.fbFilterDesign);
    return true;
}

static void filterBankExtractorApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.fbFilterDesign = juce::jlimit (0, 2, choiceIndex);
    node.mlArtifactPath.clear();
}

static bool fbcspClassifierDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                            juce::StringArray& choices, int& current)
{
    if (! BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (node))
        return false;
    if (! BuilderGraphFbcspClassifier::paramIsCycle (paramIndex))
        return false;
    if (paramIndex == 1)
    {
        choices = { "MIBIF (Mutual Information)", "ANOVA F-Value", "Lasso (L1)" };
        current = juce::jlimit (0, 2, node.fbcspFeatureSelection);
        return true;
    }
    if (paramIndex == 3)
    {
        choices = { "SVM (Linear)", "LDA", "XGBoost" };
        current = juce::jlimit (0, 2, node.fbcspFinalClassifier);
        return true;
    }
    return false;
}

static void fbcspClassifierApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == 1)
        node.fbcspFeatureSelection = juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == 3)
        node.fbcspFinalClassifier = juce::jlimit (0, 2, choiceIndex);
    node.fbcspModelSpecJsonPath.clear();
    node.fbcspModelTrained = false;
}

static bool fbcspSelectionViewerDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                                 juce::StringArray& choices, int& current)
{
    if (! BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (node))
        return false;
    if (! BuilderGraphFbcspSelectionViewer::paramIsCycle (paramIndex))
        return false;
    choices = { "Band Order", "Feature Importance" };
    current = juce::jlimit (0, 1, node.fbcspViewerSortMode);
    return true;
}

static void fbcspSelectionViewerApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.fbcspViewerSortMode = juce::jlimit (0, 1, choiceIndex);
    node.fbcspSelectionJsonPath.clear();
}

static bool xdawnSpatialFilterDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                               juce::StringArray& choices, int& current)
{
    if (! BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (node))
        return false;
    if (! BuilderGraphXdawnSpatialFilter::paramIsCycle (paramIndex))
        return false;
    choices = { "Averaging", "LMMSE" };
    current = juce::jlimit (0, 1, node.xdawnSignalEstimator);
    return true;
}

static void xdawnSpatialFilterApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.xdawnSignalEstimator = juce::jlimit (0, 1, choiceIndex);
    node.mlArtifactPath.clear();
    node.xdawnModelManifestPath.clear();
    node.xdawnSpatialFilterDone = false;
}

static bool xdawnClassifierDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                            juce::StringArray& choices, int& current)
{
    if (! BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (node))
        return false;
    if (! BuilderGraphXdawnClassifier::paramIsCycle (paramIndex))
        return false;
    choices = { "BLDA (Bayesian LDA)", "SVM (Linear)" };
    current = juce::jlimit (0, 1, node.xdawnClassifierType);
    return true;
}

static void xdawnClassifierApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.xdawnClassifierType = juce::jlimit (0, 1, choiceIndex);
    node.xdawnClassifierSpecJsonPath.clear();
    node.xdawnClassifierTrained = false;
}

static bool xdawnErpViewerDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                           juce::StringArray& choices, int& current)
{
    if (! BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (node))
        return false;
    if (! BuilderGraphXdawnErpViewer::paramIsCycle (paramIndex))
        return false;
    choices = { "Raw Electrode Cz", "xDAWN Spatial Filter 1", "xDAWN Spatial Filter 2", "xDAWN Spatial Filter 3" };
    current = juce::jlimit (0, 3, node.xdawnErpDisplayMode);
    return true;
}

static void xdawnErpViewerApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.xdawnErpDisplayMode = juce::jlimit (0, 3, choiceIndex);
    node.xdawnErpJsonPath.clear();
}

static bool snnRasterMonitorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                             juce::StringArray& choices, int& current)
{
    if (! BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (node))
        return false;
    if (! BuilderGraphSnnRasterMonitor::paramIsCycle (paramIndex))
        return false;
    choices = { "Input Spikes", "Hidden Layer 1", "Output Layer" };
    current = juce::jlimit (0, 2, node.snnRasterLayerIndex);
    return true;
}

static void snnRasterMonitorApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.snnRasterLayerIndex = juce::jlimit (0, 2, choiceIndex);
    node.snnRasterMonitorJsonPath.clear();
}

static bool rocAucMonitorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                          juce::StringArray& choices, int& current)
{
    if (! BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node))
        return false;
    if (paramIndex != BuilderGraphRocAucMonitor::rocCurveKindParamIndex)
        return false;
    choices = { "ROC", "Precision-Recall" };
    current = juce::jlimit (0, 1, node.dlRocCurveKind);
    return true;
}

static void rocAucMonitorApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.dlRocCurveKind = juce::jlimit (0, 1, choiceIndex);
    node.rocAucMonitorJsonPath.clear();
}

static bool gnnBrainMonitorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                            juce::StringArray& choices, int& current)
{
    if (! BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
        return false;
    if (! BuilderGraphGnn::gnnBrainMonitorParamIsDropdown (paramIndex))
        return false;
    choices = { "Layer 1", "Layer 2", "Pooling" };
    current = juce::jlimit (0, 2, node.gnnVisualizePhase);
    return true;
}

static void gnnBrainMonitorApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.gnnVisualizePhase = juce::jlimit (0, 2, choiceIndex);
}

static bool riemannDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                    juce::StringArray& choices, int& current)
{
    if (! BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        return false;
    if (! BuilderGraphRiemann::paramIsDropdown (paramIndex))
        return false;
    if (paramIndex == BuilderGraphRiemann::riemannAlgorithmParamIndex)
    {
        choices = { "MDM", "Tangent+LR", "Tangent+SVM" };
        current = juce::jlimit (0, 2, node.riemannAlgorithm);
        return true;
    }
    if (paramIndex == BuilderGraphRiemann::riemannMetricParamIndex)
    {
        choices = { "Riemann", "Log-Euclidean", "Kullback-Leibler" };
        current = juce::jlimit (0, 2, node.riemannMetric);
        return true;
    }
    return false;
}

static void riemannApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphRiemann::riemannAlgorithmParamIndex)
        node.riemannAlgorithm = juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == BuilderGraphRiemann::riemannMetricParamIndex)
        node.riemannMetric = juce::jlimit (0, 2, choiceIndex);
}

static bool riemannManifoldDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                            juce::StringArray& choices, int& current)
{
    if (! BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return false;
    if (! BuilderGraphRiemannManifold::paramIsDropdown (node, paramIndex))
        return false;
    choices = { "Covariance Heatmaps", "Tangent Scatter" };
    current = juce::jlimit (0, 1, node.riemannManifoldViewMode);
    return true;
}

static void riemannManifoldApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.riemannManifoldViewMode = juce::jlimit (0, 1, choiceIndex);
}

static bool morletTfrDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                      juce::StringArray& choices, int& current)
{
    if (BuilderGraphMorletTfr::isMorletTfrToolNode (node)
        && paramIndex == BuilderGraphMorletTfr::mtCyclesModeParamIndex)
    {
        choices = { "fixed", "f/2" };
        current = juce::jlimit (0, 1, (int) node.toolInstance.order);
        return true;
    }
    if (BuilderGraphMorletTfrMonitor::isMorletTfrHeatmapMonitorToolNode (node)
        && paramIndex == BuilderGraphMorletTfr::mtMonColormapParamIndex)
    {
        choices = { "viridis", "jet", "magma" };
        current = juce::jlimit (0, 2, (int) node.toolInstance.freqLow);
        return true;
    }
    return false;
}

static void morletTfrApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphMorletTfr::mtCyclesModeParamIndex)
        node.toolInstance.order = (float) juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == BuilderGraphMorletTfr::mtMonColormapParamIndex)
        node.toolInstance.freqLow = (float) juce::jlimit (0, 2, choiceIndex);
}

static bool resampleDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                     juce::StringArray& choices, int& current)
{
    if (! BuilderGraphResample::isResampleToolNode (node))
        return false;
    if (! BuilderGraphResample::paramIsDropdown (paramIndex))
        return false;
    if (paramIndex == BuilderGraphResample::rsInputModeParamIndex)
    {
        choices = { "auto", "raw", "epochs" };
        current = juce::jlimit (0, 2, (int) node.toolInstance.orderLow);
        return true;
    }
    if (paramIndex == BuilderGraphResample::rsNpadParamIndex)
    {
        choices = { "auto", "zero" };
        current = juce::jlimit (0, 1, (int) node.toolInstance.order);
        return true;
    }
    return false;
}

static void resampleApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphResample::rsInputModeParamIndex)
        node.toolInstance.orderLow = (float) juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == BuilderGraphResample::rsNpadParamIndex)
        node.toolInstance.order = (float) juce::jlimit (0, 1, choiceIndex);
}

static bool scatterDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                    juce::StringArray& choices, int& current)
{
    if (! BuilderGraphScatter::isScatterMonitorToolNode (node))
        return false;
    if (paramIndex != BuilderGraphScatter::scFeatureParamIndex)
        return false;
    choices = { "Variance", "log10(var)" };
    current = node.toolInstance.zeroPhase ? 1 : 0;
    return true;
}

static void scatterApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.toolInstance.zeroPhase = (choiceIndex == 1);
}

static bool erpDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                juce::StringArray& choices, int& current)
{
    if (! BuilderGraphErp::isErpMonitorToolNode (node))
        return false;
    if (paramIndex != BuilderGraphErp::erpChannelsParamIndex)
        return false;
    choices = { "Single", "All" };
    current = node.toolInstance.linked ? 1 : 0;
    return true;
}

static void erpApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.toolInstance.linked = (choiceIndex == 1);
}

static bool trialMapDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                     juce::StringArray& choices, int& current)
{
    if (! BuilderGraphTrialMap::isTrialMapMonitorToolNode (node))
        return false;
    if (paramIndex == BuilderGraphTrialMap::tmChannelsParamIndex)
    {
        choices = { "Single", "All" };
        current = node.toolInstance.linked ? 1 : 0;
        return true;
    }
    if (paramIndex == BuilderGraphTrialMap::tmColormapParamIndex)
    {
        choices = { "Red-Blue", "Jet" };
        current = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
        return true;
    }
    if (paramIndex == BuilderGraphTrialMap::tmScaleParamIndex)
    {
        choices = { "Full", "Symmetric" };
        current = node.toolInstance.solo ? 1 : 0;
        return true;
    }
    if (paramIndex == BuilderGraphTrialMap::tmSortParamIndex)
    {
        choices = { "Order", "By peak" };
        current = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.gain));
        return true;
    }
    return false;
}

static void trialMapApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphTrialMap::tmChannelsParamIndex)
        node.toolInstance.linked = (choiceIndex == 1);
    else if (paramIndex == BuilderGraphTrialMap::tmColormapParamIndex)
        node.toolInstance.orderLow = (double) juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == BuilderGraphTrialMap::tmScaleParamIndex)
        node.toolInstance.solo = (choiceIndex == 1);
    else if (paramIndex == BuilderGraphTrialMap::tmSortParamIndex)
        node.toolInstance.gain = (double) juce::jlimit (0, 1, choiceIndex);
}

static bool epochingMonitorDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                            juce::StringArray& choices, int& current)
{
    if (! BuilderGraphEpochingMonitor::isEpochingMonitorToolNode (node))
        return false;
    if (paramIndex == BuilderGraphEpochingMonitor::eiChannelsParamIndex)
    {
        choices = { "Single", "All" };
        current = node.toolInstance.linked ? 1 : 0;
        return true;
    }
    if (paramIndex == BuilderGraphEpochingMonitor::eiColormapParamIndex)
    {
        choices = { "Red-Blue", "Jet" };
        current = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
        return true;
    }
    if (paramIndex == BuilderGraphEpochingMonitor::eiScaleParamIndex)
    {
        choices = { "Full", "Symmetric" };
        current = node.toolInstance.solo ? 1 : 0;
        return true;
    }
    if (paramIndex == BuilderGraphEpochingMonitor::eiSortParamIndex)
    {
        choices = { "Order", "By peak" };
        current = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.gain));
        return true;
    }
    return false;
}

static void epochingMonitorApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphEpochingMonitor::eiChannelsParamIndex)
        node.toolInstance.linked = (choiceIndex == 1);
    else if (paramIndex == BuilderGraphEpochingMonitor::eiColormapParamIndex)
        node.toolInstance.orderLow = (float) juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == BuilderGraphEpochingMonitor::eiScaleParamIndex)
        node.toolInstance.solo = (choiceIndex == 1);
    else if (paramIndex == BuilderGraphEpochingMonitor::eiSortParamIndex)
        node.toolInstance.gain = (float) juce::jlimit (0, 1, choiceIndex);
}

static bool datasetDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                    juce::StringArray& choices, int& current)
{
    if (node.kind != BuilderGraph::NodeKind::dataset)
        return false;
    if (! BuilderGraphDataset::paramIsDropdown (paramIndex))
        return false;
    choices = BuilderGraphDataset::processingModeChoices();
    current = juce::jlimit (0, 1, node.datasetProcessingMode);
    return true;
}

static void datasetApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    BuilderGraphDataset::setProcessingMode (node,
                                            choiceIndex <= 0 ? BuilderGraphDataset::ProcessingMode::perFile
                                                             : BuilderGraphDataset::ProcessingMode::pooled);
}

static bool concatenateDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                        juce::StringArray& choices, int& current)
{
    if (! BuilderGraphConcatenate::isConcatenateSummaryMonitorToolNode (node))
        return false;
    if (paramIndex != BuilderGraphConcatenate::catCopyAnnotParamIndex)
        return false;
    choices = { "drop", "copy" };
    current = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
    return true;
}

static void concatenateApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.toolInstance.orderLow = (double) juce::jlimit (0, 1, choiceIndex);
}

static bool dropChannelsDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                         juce::StringArray& choices, int& current)
{
    if (! BuilderGraphDropChannels::isDropChannelsSummaryMonitorToolNode (node)
        && ! BuilderGraphDropChannels::isDropChannelsToolNode (node))
        return false;
    if (paramIndex != BuilderGraphDropChannels::dcPresetParamIndex)
        return false;
    choices = { "none", "ECG/EKG", "EMG", "EOG", "non-EEG" };
    current = juce::jlimit (0, 4, (int) std::lround (node.toolInstance.order));
    return true;
}

static void dropChannelsApplyChoice (BuilderGraph::Node& node, const int, const int choiceIndex)
{
    node.toolInstance.order = (float) juce::jlimit (0, 4, choiceIndex);
}

static bool viewerInspectDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                          juce::StringArray& choices, int& current)
{
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node))
    {
        if (paramIndex == 0)
        {
            choices = { "RdBu", "Viridis", "Hot" };
            current = juce::jlimit (0, 2, node.viewerInspectColormapIndex);
            return true;
        }
        return false;
    }
    if (BuilderGraphViewerInspect::isPsdInspectMonitor (node))
    {
        if (paramIndex == 1)
        {
            choices = { "Linear", "dB" };
            current = juce::jlimit (0, 1, (int) std::lround (node.toolInstance.orderLow));
            return true;
        }
        if (paramIndex == 2)
        {
            choices = { "Hann", "Hamming", "Blackman" };
            current = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.gain));
            return true;
        }
        return false;
    }
    return false;
}

static void viewerInspectApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (BuilderGraphViewerInspect::isTopoInspectMonitor (node) && paramIndex == 0)
        node.viewerInspectColormapIndex = juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == 1)
        node.toolInstance.orderLow = (double) juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == 2)
        node.toolInstance.gain = (double) juce::jlimit (0, 2, choiceIndex);
}

static bool functionalConnectivityDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                                   juce::StringArray& choices, int& current)
{
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityToolNode (node))
    {
        if (paramIndex == BuilderGraphFunctionalConnectivity::fcMetricParamIndex)
        {
            choices = { "wPLI", "PLV", "Correlation" };
            current = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.order));
            return true;
        }
        if (paramIndex == BuilderGraphFunctionalConnectivity::fcBandParamIndex)
        {
            choices = { "Theta", "Alpha", "Beta" };
            current = juce::jlimit (0, 2, node.rejectModeIndex);
            return true;
        }
        return false;
    }
    if (BuilderGraphFunctionalConnectivity::isFunctionalConnectivityMatrixMonitorToolNode (node))
    {
        if (paramIndex == BuilderGraphFunctionalConnectivity::fcMonViewParamIndex)
        {
            choices = { "Heatmap 2D", "Connectome" };
            current = juce::jlimit (0, 1, node.rejectModeIndex);
            return true;
        }
        if (paramIndex == BuilderGraphFunctionalConnectivity::fcMonLayerParamIndex)
        {
            for (int i = 0; i <= 11; ++i)
                choices.add ("Layer " + juce::String (i));
            current = juce::jlimit (0, 11, node.dlFcAttnLayer < 0 ? 11 : node.dlFcAttnLayer);
            return true;
        }
        if (paramIndex == BuilderGraphFunctionalConnectivity::fcMonHeadParamIndex)
        {
            for (int i = 0; i <= 15; ++i)
                choices.add ("Head " + juce::String (i));
            current = juce::jlimit (0, 15, node.dlFcAttnHead);
            return true;
        }
        return false;
    }
    return false;
}

static void functionalConnectivityApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphFunctionalConnectivity::fcMetricParamIndex)
        node.toolInstance.order = (float) juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == BuilderGraphFunctionalConnectivity::fcBandParamIndex)
        node.rejectModeIndex = juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == BuilderGraphFunctionalConnectivity::fcMonViewParamIndex)
        node.rejectModeIndex = juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == BuilderGraphFunctionalConnectivity::fcMonLayerParamIndex)
        node.dlFcAttnLayer = juce::jlimit (0, 11, choiceIndex);
    else if (paramIndex == BuilderGraphFunctionalConnectivity::fcMonHeadParamIndex)
        node.dlFcAttnHead = juce::jlimit (0, 15, choiceIndex);
}

//==============================================================================
static bool forwardModelDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                         juce::StringArray& choices, int& current)
{
    if (! BuilderGraphForwardModel::isForwardModelToolNode (node))
        return false;
    if (paramIndex == BuilderGraphForwardModel::fmTemplateParamIndex)
    {
        choices = { "fsaverage" };
        current = juce::jlimit (0, 0, node.toolInstance.order);
        return true;
    }
    if (paramIndex == BuilderGraphForwardModel::fmModelTypeParamIndex)
    {
        choices = { "BEM", "Sphere" };
        current = juce::jlimit (0, 1, node.toolInstance.orderLow);
        return true;
    }
    if (paramIndex == BuilderGraphForwardModel::fmSpacingParamIndex)
    {
        choices = { "ico5", "ico6", "oct6" };
        const int g = juce::jmax (1, (int) std::lround (node.toolInstance.gain));
        current = juce::jlimit (0, 2, g - 1);
        return true;
    }
    return false;
}

static void forwardModelApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphForwardModel::fmTemplateParamIndex)
        node.toolInstance.order = juce::jlimit (0, 0, choiceIndex);
    else if (paramIndex == BuilderGraphForwardModel::fmModelTypeParamIndex)
        node.toolInstance.orderLow = juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == BuilderGraphForwardModel::fmSpacingParamIndex)
        node.toolInstance.gain = (float) (juce::jlimit (0, 2, choiceIndex) + 1);
}

//==============================================================================
static bool sourceEstimateDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                           juce::StringArray& choices, int& current)
{
    if (! BuilderGraphSourceEstimate::isSourceEstimateToolNode (node))
        return false;
    if (paramIndex == BuilderGraphSourceEstimate::seMethodParamIndex)
    {
        choices = { "sLORETA", "eLORETA", "dSPM" };
        current = juce::jlimit (0, 2, node.toolInstance.order);
        return true;
    }
    return false;
}

static void sourceEstimateApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphSourceEstimate::seMethodParamIndex)
        node.toolInstance.order = juce::jlimit (0, 2, choiceIndex);
}

//==============================================================================
static bool exportDataDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                       juce::StringArray& choices, int& current)
{
    if (! BuilderGraphExportData::isExportDataToolNode (node))
        return false;
    if (paramIndex == BuilderGraphExportData::exFormatParamIndex)
    {
        choices = { ".csv", ".edf", ".set (EEGLAB)", ".fif (MNE)" };
        current = juce::jlimit (0, 3, node.toolInstance.order);
        return true;
    }
    return false;
}

static void exportDataApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphExportData::exFormatParamIndex)
        node.toolInstance.order = juce::jlimit (0, 3, choiceIndex);
}

//==============================================================================
static bool psdDropdownChoices (const BuilderGraph::Node& node, const int paramIndex,
                                juce::StringArray& choices, int& current)
{
    if (! BuilderGraphPsd::isPsdMonitorToolNode (node))
        return false;
    if (paramIndex == BuilderGraphPsd::psdScaleParamIndex)
    {
        choices = { "dB", "Linear" };
        current = juce::jlimit (0, 1, node.toolInstance.orderLow);
        return true;
    }
    if (paramIndex == BuilderGraphPsd::psdChannelsParamIndex)
    {
        choices = { "All", "Single" };
        current = node.toolInstance.linked ? 0 : 1;
        return true;
    }
    if (paramIndex == BuilderGraphPsd::psdWindowParamIndex)
    {
        choices = { "Hann", "Hamming", "Blackman" };
        current = juce::jlimit (0, 2, (int) std::lround (node.toolInstance.gain));
        return true;
    }
    if (paramIndex == BuilderGraphPsd::psdAggregateParamIndex)
    {
        choices = { "Median", "Mean" };
        current = node.toolInstance.zeroPhase ? 0 : 1;
        return true;
    }
    return false;
}

static void psdApplyChoice (BuilderGraph::Node& node, const int paramIndex, const int choiceIndex)
{
    if (paramIndex == BuilderGraphPsd::psdScaleParamIndex)
        node.toolInstance.orderLow = juce::jlimit (0, 1, choiceIndex);
    else if (paramIndex == BuilderGraphPsd::psdChannelsParamIndex)
        node.toolInstance.linked = (choiceIndex == 0);
    else if (paramIndex == BuilderGraphPsd::psdWindowParamIndex)
        node.toolInstance.gain = (float) juce::jlimit (0, 2, choiceIndex);
    else if (paramIndex == BuilderGraphPsd::psdAggregateParamIndex)
        node.toolInstance.zeroPhase = (choiceIndex == 0);
}

bool showCardParamDropdownMenu (juce::Component& canvasContent,
                                BuilderGraph& graph,
                                const int nodeId,
                                const int paramIndex)
{
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return false;

    juce::StringArray choices;
    int current = 0;

    if (mlDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       mlApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (svmDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       svmApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (deepConvNetDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       deepConvNetApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (eegTcNetDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       eegTcNetApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (eegTransformerDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       eegTransformerApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (autoencoderDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       autoencoderApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (snnDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       snnApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (gnnDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       gnnApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (dlDropdownChoices (*node, graph, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       dlApplyDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (graphStructureViewerDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       graphStructureViewerApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (reconMonitorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       reconMonitorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (latentExplorerDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       latentExplorerApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (spikeEncoderDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       spikeEncoderApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (domainSplitterDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       domainSplitterApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (transferLearningDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       transferLearningApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (domainAlignmentMonitorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       domainAlignmentMonitorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (generativeArchDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       generativeArchApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (syntheticInspectorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       syntheticInspectorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (filterBankExtractorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       filterBankExtractorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (fbcspClassifierDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       fbcspClassifierApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (fbcspSelectionViewerDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       fbcspSelectionViewerApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (xdawnSpatialFilterDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       xdawnSpatialFilterApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (xdawnClassifierDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       xdawnClassifierApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (xdawnErpViewerDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       xdawnErpViewerApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (snnRasterMonitorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       snnRasterMonitorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (rocAucMonitorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       rocAucMonitorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (gnnBrainMonitorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       gnnBrainMonitorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (riemannDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       riemannApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (riemannManifoldDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       riemannManifoldApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (morletTfrDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       morletTfrApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (resampleDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       resampleApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (scatterDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       scatterApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (erpDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       erpApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (trialMapDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       trialMapApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (epochingMonitorDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       epochingMonitorApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (datasetDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       datasetApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (concatenateDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       concatenateApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (dropChannelsDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       dropChannelsApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (viewerInspectDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       viewerInspectApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (functionalConnectivityDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       functionalConnectivityApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (BuilderGraphReject::isAutoRejectToolNode (*node)
        && paramIndex == BuilderGraphReject::autoRejectNInterpolateParamIndex)
    {
        for (int i = 0; i < 5; ++i)
        {
            BuilderGraph::Node tmp (*node);
            tmp.rejectNInterpolatePresetIndex = i;
            choices.add (BuilderGraphReject::nInterpolatePresetDisplay (tmp));
        }
        current = BuilderGraphReject::nInterpolatePresetIndex (*node);
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                   {
                                       n->rejectNInterpolatePresetIndex = idx;
                                       BuilderGraphReject::syncAutoRejectNodeState (*n);
                                   }
                               });
        return true;
    }

    if (BuilderGraphReject::isEpochingToolNode (*node)
        && paramIndex == BuilderGraphReject::epochEventRepeatedParamIndex)
    {
        choices = { "Drop", "Merge", "Error" };
        current = BuilderGraphReject::epochEventRepeatedIndex (*node);
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                   {
                                       BuilderGraphReject::setEpochEventRepeatedIndex (*n, idx);
                                       BuilderGraphReject::syncEpochingNodeState (*n);
                                   }
                               });
        return true;
    }

    if (BuilderGraphReject::isAutoRejectToolNode (*node)
        && paramIndex == BuilderGraphReject::autoRejectModeParamIndex)
    {
        choices = { "Fast (random search)", "Exhaustive (Bayesian)" };
        current = BuilderGraphReject::modeIndex (*node);
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                   {
                                       n->rejectModeIndex = idx;
                                       BuilderGraphReject::syncAutoRejectNodeState (*n);
                                   }
                               });
        return true;
    }

    if (forwardModelDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       forwardModelApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (sourceEstimateDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       sourceEstimateApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (exportDataDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       exportDataApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (psdDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       psdApplyChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    if (BuilderGraphIca::dropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                   {
                                       BuilderGraphIca::applyDropdownChoice (*n, paramIndex, idx);
                                       BuilderGraphIca::syncIcaNodeState (*n);
                                   }
                               });
        return true;
    }

    if (BuilderCardRenderer::manifestDropdownChoices (*node, paramIndex, choices, current))
    {
        showIndexedChoiceMenu (canvasContent, *node, paramIndex, choices, current,
                               [&graph, nodeId, paramIndex] (int idx)
                               {
                                   if (auto* n = graph.findNode (nodeId))
                                       BuilderCardRenderer::applyManifestDropdownChoice (*n, paramIndex, idx);
                               });
        return true;
    }

    return false;
}
} // namespace BuilderParamUi
