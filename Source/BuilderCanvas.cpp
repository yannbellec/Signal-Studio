// BUILDER UI: English ASCII only - Source/Builder/BUILDER_UI_LOCALE.md
#include "BuilderCanvas.h"
#include "BuilderParamUi.h"
#include "BuilderCanvasHud.h"
#include "BuilderGraphIca.h"
#include "BuilderGraphPsd.h"
#include "BuilderGraphErp.h"
#include "BuilderGraphTrialMap.h"
#include "BuilderGraphEpochingMonitor.h"
#include "BuilderGraphAutoRejectMonitor.h"
#include "BuilderGraphMneThresholdMonitor.h"
#include "BuilderGraphAveragingMonitor.h"
#include "BuilderGraphChannelMathMonitor.h"
#include "BuilderGraphPsdWelchMonitor.h"
#include "BuilderGraphMorletTfrMonitor.h"
#include "BuilderGraphResampleMonitor.h"
#include "BuilderGraphDropChannels.h"
#include "BuilderGraphDropChannelsMonitor.h"
#include "BuilderGraphExportData.h"
#include "BuilderGraphManualInterpolation.h"
#include "BuilderGraphBasicStats.h"
#include "BuilderGraphFunctionalConnectivity.h"
#include "BuilderGraphFunctionalConnectivityMonitor.h"
#include "BuilderGraphRocAucMonitor.h"
#include "BuilderGraphConcatenate.h"
#include "BuilderGraphConcatenateMonitor.h"
#include "BuilderGraphDataset.h"
#include "BuilderThresholdMonitorData.h"
#include "BuilderGraphScatter.h"
#include "BuilderGraphSvm.h"
#include "BuilderGraphRiemann.h"
#include "BuilderGraphRiemannManifold.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphLeakageAuditor.h"
#include "BuilderGraphDl.h"
#include "BuilderGraphEegNet.h"
#include "BuilderGraphDeepConvNet.h"
#include "BuilderGraphShallowConvNet.h"
#include "BuilderGraphEegTcNet.h"
#include "BuilderGraphEegConformer.h"
#include "BuilderGraphTSCeption.h"
#include "BuilderGraphGnn.h"
#include "BuilderGraphEegTransformer.h"
#include "BuilderGraphViewerInspect.h"
#include "BuilderGraphViewerInspectMonitor.h"
#include "BuilderRejectRunner.h"
#include "BuilderGraphConfusionMatrixMonitor.h"
#include "BuilderGraphMlModelInspector.h"
#include "BuilderGraphGraphStructureViewer.h"
#include "BuilderGraphAutoencoder.h"
#include "BuilderGraphReconMonitor.h"
#include "BuilderGraphLatentExplorer.h"
#include "BuilderGraphSpikeEncoder.h"
#include "BuilderGraphSnn.h"
#include "BuilderGraphSnnRasterMonitor.h"
#include "BuilderGraphDomainSplitter.h"
#include "BuilderGraphTransferLearning.h"
#include "BuilderGraphDomainAlignmentMonitor.h"
#include "BuilderGraphGenerativeArchitecture.h"
#include "BuilderGraphFilterBankExtractor.h"
#include "BuilderGraphFbcspClassifier.h"
#include "BuilderGraphFbcspSelectionViewer.h"
#include "BuilderGraphXdawnSpatialFilter.h"
#include "BuilderGraphXdawnClassifier.h"
#include "BuilderGraphXdawnErpViewer.h"
#include "BuilderGraphAdversarialFit.h"
#include "BuilderGraphSyntheticInjector.h"
#include "BuilderGraphSyntheticInspector.h"
#include "BuilderGraphDomainPorts.h"
#include "BuilderGraphEvents.h"
#include "BuilderGraphEventMapper.h"
#include "BuilderGraphReject.h"
#include "BuilderGraphLatencyShifter.h"
#include "BuilderGraphBehavioralLinker.h"
#include "BuilderNodeSelectionBar.h"
#include "BuilderCardWebEditorHost.h"
#include "BuilderCardRenderer.h"
#include "BuilderDrag.h"
#include "CardParamStore.h"
#include "CardGraphSync.h"
#include "CardRegistry.h"
#include "BuilderPipelinePaint.h"
#include "MainComponent.h"
#include "MainComponentFileImport.h"
#include "BuilderStrings.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr int kGridStep = 24;
/** Generous hit target for ports (link tool); works even when click is slightly off the dot. */
constexpr int kPortHitRadius = 18;
} // namespace

const Recording* BuilderCanvas::Content::recordingFor (const BuilderGraph::Node& node) const
{
    int recIdx = -1;
    if (node.kind == BuilderGraph::NodeKind::eeg && node.recordingIndex >= 0)
        recIdx = node.recordingIndex;
    else if (node.kind == BuilderGraph::NodeKind::dataset)
    {
        const int overrideIdx = canvas.parent_.builderGraph_.batchRunRecordingOverride();
        if (overrideIdx >= 0)
            recIdx = overrideIdx;
        else if (! node.datasetRecordingIndices.empty())
            recIdx = node.datasetRecordingIndices.front();
    }
    else
        recIdx = canvas.parent_.builderGraph_.getPrimaryRecordingIndex();

    if (recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
        return canvas.parent_.recordings[(size_t) recIdx].get();
    return nullptr;
}

int BuilderCanvas::Content::cardHeightFor (const BuilderGraph::Node& node) const
{
    return BuilderGraph::cardHeightForNode (node, recordingFor (node));
}

//==============================================================================
BuilderCanvas::Content::Content (BuilderCanvas& owner)
    : canvas (owner),
      selectionBar_ (std::make_unique<BuilderNodeSelectionBar> (BuilderNodeSelectionBar::Host {
          [this] () -> BuilderGraph& { return canvas.parent_.builderGraph_; },
          [this] () -> int& { return selectedNodeId_; },
          [this] { canvas.parent_.pushBuilderCanvasStateForUndo(); },
          [this] (const juce::String& s) { canvas.parent_.updateStatus (s); },
          [this] { syncSelectionBar(); },
          [this] { repaint(); },
          [this] (int nodeId) { canvas.parent_.openBuilderNodeInspector (nodeId); },
          [this] { canvas.parent_.closeBuilderNodeInspector(); },
          [this] (int nodeId)
          {
              if (canvas.parent_.builderNodeInspector_.getDisplayedNodeId() == nodeId)
                  canvas.parent_.builderNodeInspector_.showNode (nodeId);
          },
          [this] { canvas.parent_.runBuilderPipeline(); },
          [this] (const BuilderGraph::Node& n) { return cardHeightFor (n); } }))
{
    addChildComponent (*selectionBar_);
    selectionBar_->setVisible (false);

    webEditorHost_ = std::make_unique<BuilderCardWebEditorHost>();
    addChildComponent (*webEditorHost_);
    webEditorHost_->setInterceptsMouseClicks (false, true);
}

BuilderCanvas::Content::~Content() = default;

void BuilderCanvas::Content::syncSelectionBar()
{
    canvas.parent_.syncBuilderSecondaryToolToSelection (selectedNodeId_);

    if (selectedNodeId_ < 0)
    {
        selectionBar_->hideBar();
        canvas.parent_.closeBuilderNodeInspector();
        return;
    }

    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (selectedNodeId_);
    if (node == nullptr)
    {
        selectedNodeId_ = -1;
        selectionBar_->hideBar();
        return;
    }

    selectionBar_->syncToNode (selectedNodeId_, *node, cardHeightFor (*node));
}

bool BuilderCanvas::Content::canMoveCards() const
{
    return canvas.parent_.secondaryToolBar.selectedToolIndex == 0;
}

bool BuilderCanvas::Content::isPanToolActive() const
{
    return canvas.parent_.secondaryToolBar.selectedToolIndex == 1;
}

bool BuilderCanvas::Content::canAutoPanOnEmptyDrag() const
{
    const int tool = canvas.parent_.secondaryToolBar.selectedToolIndex;
    // Move (0), pan (1), and link (4) tools all drag empty canvas to pan. Eraser (3) keeps link-cut.
    return tool == 0 || tool == 1 || tool == 4;
}

bool BuilderCanvas::Content::shouldPanEmptyCanvasBackground (const juce::MouseEvent& e) const
{
    if (e.mods.isPopupMenu() || e.mods.isRightButtonDown())
        return false;
    if (canvas.parent_.secondaryToolBar.selectedToolIndex == 3)
        return false;
    return hitTestNodeCard (e.getPosition()) < 0;
}

void BuilderCanvas::Content::beginEmptyCanvasPan (const juce::MouseEvent& e)
{
    if (selectedNodeId_ >= 0)
    {
        selectedNodeId_ = -1;
        syncSelectionBar();
        repaint();
    }

    clearPendingLinks();
    canvas.cancelPanAndFitAnimation();
    emptySpacePressActive_ = true;
    emptySpacePressPos_ = e.getPosition();
    beginPanGesture (e.getPosition(), isPanToolActive());
}

void BuilderCanvas::Content::clearPendingLinks()
{
    pendingLinkOutputNodeId = -1;
    pendingViewOutNodeId = -1;
    pendingModelOutNodeId = -1;
    pendingMlDataOutNodeId_ = -1;
    pendingMlDataOutPort_ = 0;
    pendingMlTargetOutNodeId_ = -1;
    pendingMlTargetOutPort_ = 0;
    pendingMlGraphOutNodeId_ = -1;
    pendingMlHistoryOutNodeId_ = -1;
    pendingMlSpikesOutNodeId_ = -1;
}

void BuilderCanvas::Content::beginPanGesture (juce::Point<int> mousePos, const bool fromToolButton)
{
    canvas.cancelPanAndFitAnimation();
    isPanning = true;
    isPanningWithToolButton_ = fromToolButton;
    lastPanPos = mousePos;
    panVelX_ = panVelY_ = 0.0f;
}

bool BuilderCanvas::Content::isLinkToolActive() const
{
    return canvas.parent_.secondaryToolBar.selectedToolIndex == 4;
}

namespace
{
bool hitPortDisc (const juce::Point<int> p, const juce::Point<int> port, const int radiusPx)
{
    const int dx = p.x - port.x;
    const int dy = p.y - port.y;
    const int r = radiusPx;
    return dx * dx + dy * dy <= r * r;
}
} // namespace

bool BuilderCanvas::Content::isNearAnyLinkPort (const juce::Point<int> p) const
{
    const auto& graph = canvas.parent_.builderGraph_;

    for (const auto& node : graph.getNodes())
    {
        if (node.collapsed)
            continue;

        const auto* rec = recordingFor (node);

        if (node.kind == BuilderGraph::NodeKind::tool || BuilderGraph::isPipelineSourceNode (node))
        {
            if (hitPortDisc (p, outPort (node), kPortHitRadius))
                return true;
        }

        if (node.kind == BuilderGraph::NodeKind::tool)
        {
            const auto in = inPort (node);
            if (hitPortDisc (p, in, kPortHitRadius))
                return true;

            if (BuilderGraph::hasDualEpochInputs (node))
            {
                const auto inB = in2Port (node);
                if (hitPortDisc (p, inB, kPortHitRadius))
                    return true;
            }
        }

        if (BuilderGraph::canProvideViewOut (node))
        {
            const auto vOut = BuilderGraph::viewOutPortPosition (node, rec);
            if (hitPortDisc (p, vOut, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsViewInput (node))
        {
            const auto vIn = BuilderGraph::viewInPortPosition (node, rec);
            if (hitPortDisc (p, vIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::canEmitModelOut (node))
        {
            const auto mOut = BuilderGraph::modelOutPortPosition (node, rec);
            if (hitPortDisc (p, mOut, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsModelInput (node))
        {
            const auto mIn = BuilderGraph::modelInPortPosition (node, rec);
            if (hitPortDisc (p, mIn, kPortHitRadius))
                return true;
        }

        const int nDataOut = BuilderGraph::mlDataOutPortCount (node);
        for (int port = 0; port < nDataOut; ++port)
        {
            const auto pos = BuilderGraph::mlDataOutPortPosition (node, port, rec);
            if (hitPortDisc (p, pos, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlDataInput (node))
        {
            const auto dIn = BuilderGraph::mlDataInPortPosition (node, rec);
            if (hitPortDisc (p, dIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlTestDataInput (node))
        {
            const auto tIn = BuilderGraph::mlTestDataInPortPosition (node, rec);
            if (hitPortDisc (p, tIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlDomainTargetDataInput (node))
        {
            const auto tIn = BuilderGraph::mlDomainTargetDataInPortPosition (node, rec);
            if (hitPortDisc (p, tIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlSyntheticDataInput (node))
        {
            const auto sIn = BuilderGraph::mlSyntheticDataInPortPosition (node, rec);
            if (hitPortDisc (p, sIn, kPortHitRadius))
                return true;
        }

        const int nTgtOut = BuilderGraph::mlTargetOutPortCount (node);
        for (int port = 0; port < nTgtOut; ++port)
        {
            const auto pos = BuilderGraph::mlTargetOutPortPosition (node, port, rec);
            if (hitPortDisc (p, pos, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlTargetInput (node))
        {
            const auto tIn = BuilderGraph::mlTargetInPortPosition (node, rec);
            if (hitPortDisc (p, tIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlPredInput (node))
        {
            const auto pIn = BuilderGraph::mlPredInPortPosition (node, rec);
            if (hitPortDisc (p, pIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::canEmitMlHistoryOut (node))
        {
            const auto hOut = BuilderGraph::historyOutPortPosition (node, rec);
            if (hitPortDisc (p, hOut, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlHistoryInput (node))
        {
            const auto hIn = BuilderGraph::historyInPortPosition (node, rec);
            if (hitPortDisc (p, hIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::canEmitMlGraphOut (node))
        {
            const auto gOut = BuilderGraph::mlGraphOutPortPosition (node, rec);
            if (hitPortDisc (p, gOut, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlGraphInput (node))
        {
            const auto gIn = BuilderGraph::mlGraphInPortPosition (node, rec);
            if (hitPortDisc (p, gIn, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::canEmitMlSpikesOut (node))
        {
            const auto sOut = BuilderGraph::mlSpikesOutPortPosition (node, rec);
            if (hitPortDisc (p, sOut, kPortHitRadius))
                return true;
        }

        if (BuilderGraph::acceptsMlSpikesInput (node))
        {
            const auto sIn = BuilderGraph::mlSpikesInPortPosition (node, rec);
            if (hitPortDisc (p, sIn, kPortHitRadius))
                return true;
        }
    }

    return false;
}

juce::Point<int> BuilderCanvas::Content::outPort (const BuilderGraph::Node& n) const
{
    return BuilderGraph::outPortPosition (n);
}

juce::Point<int> BuilderCanvas::Content::inPort (const BuilderGraph::Node& n) const
{
    return BuilderGraph::inPortPosition (n);
}

juce::Point<int> BuilderCanvas::Content::in2Port (const BuilderGraph::Node& n) const
{
    return BuilderGraph::in2PortPosition (n);
}

bool BuilderCanvas::Content::hitOutPort (int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        const auto port = outPort (*n);
        return hitPortDisc (p, outPort (*n), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitInPort (int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->kind != BuilderGraph::NodeKind::tool)
            return false;
        if (BuilderGraph::hasDualEpochInputs (*n) && hitIn2Port (nodeId, p))
            return false;
        return hitPortDisc (p, inPort (*n), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitIn2Port (int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (! BuilderGraph::hasDualEpochInputs (*n))
            return false;
        return hitPortDisc (p, in2Port (*n), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitViewOutPort (int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::canProvideViewOut (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::viewOutPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitViewInPort (int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsViewInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::viewInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitModelOutPort (int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::canEmitModelOut (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::modelOutPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitModelInPort (int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsModelInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::modelInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlDataOutPort (const int nodeId, const int portIndex, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || portIndex < 0 || portIndex >= BuilderGraph::mlDataOutPortCount (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlDataOutPortPosition (*n, portIndex, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlDataInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlDataInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlDataInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlTestDataInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlTestDataInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlTestDataInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlDomainTargetDataInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlDomainTargetDataInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlDomainTargetDataInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlSyntheticDataInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlSyntheticDataInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlSyntheticDataInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlTargetOutPort (const int nodeId, const int portIndex, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || portIndex < 0 || portIndex >= BuilderGraph::mlTargetOutPortCount (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlTargetOutPortPosition (*n, portIndex, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlTargetInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlTargetInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlTargetInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlGraphOutPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::canEmitMlGraphOut (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlGraphOutPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlGraphInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlGraphInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlGraphInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlPredInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlPredInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlPredInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitHistoryOutPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::canEmitMlHistoryOut (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::historyOutPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitHistoryInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlHistoryInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::historyInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlSpikesOutPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::canEmitMlSpikesOut (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlSpikesOutPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::hitMlSpikesInPort (const int nodeId, juce::Point<int> p) const
{
    if (auto* n = canvas.parent_.builderGraph_.findNode (nodeId))
    {
        if (n->collapsed || ! BuilderGraph::acceptsMlSpikesInput (*n))
            return false;
        return hitPortDisc (p, BuilderGraph::mlSpikesInPortPosition (*n, recordingFor (*n)), kPortHitRadius);
    }
    return false;
}

bool BuilderCanvas::Content::handleFcMatrixMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (node))
        return false;
    const auto hit = BuilderGraphFunctionalConnectivityMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    if (hit.kind == BuilderGraph::NotchParamHitKind::slider
        && BuilderGraphFunctionalConnectivityMonitor::paramIsSlider (*live, hit.paramIndex))
    {
        svmSliderDragNodeId_ = node.id;
        svmSliderDragParamIndex_ = hit.paramIndex;
        const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex).reduced (2, 5);
        if (sliderR.getWidth() > 4)
        {
            const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
            BuilderGraphFunctionalConnectivityMonitor::setThresholdFromSlider (*live, t);
        }
        canvas.parent_.pushBuilderCanvasStateForUndo();
        repaint();
        return true;
    }

    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex);
        canvas.parent_.pushBuilderCanvasStateForUndo();
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }

    canvas.parent_.pushBuilderCanvasStateForUndo();
    const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext
                        || hit.kind == BuilderGraph::NotchParamHitKind::toggle;
    BuilderGraphFunctionalConnectivityMonitor::stepParam (*live, hit.paramIndex, isNext);
    live->viewerInspectPlotPath.clear();
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handleRocAucMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (node))
        return false;
    const auto hit = BuilderGraphRocAucMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex);
        canvas.parent_.pushBuilderCanvasStateForUndo();
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }
    if (auto* live = graph.findNode (node.id))
    {
        canvas.parent_.pushBuilderCanvasStateForUndo();
        const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext
                            || hit.kind == BuilderGraph::NotchParamHitKind::toggle;
        BuilderGraphRocAucMonitor::stepParam (*live, hit.paramIndex, isNext);
        live->rocAucMonitorJsonPath.clear();
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
    }
    return true;
}

bool BuilderCanvas::Content::handleConfusionMatrixMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraph::isConfusionMatrixMonitorToolNode (node))
        return false;
    const auto hit = BuilderGraphConfusionMatrixMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
            if (sliderR.getWidth() > 4)
            {
                const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                BuilderGraphConfusionMatrixMonitor::setThresholdFromSlider (*live, t);
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            canvas.parent_.refreshBuilderMonitorPlots();
            repaint();
            return true;
        }
        if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
        {
            canvas.parent_.pushBuilderCanvasStateForUndo();
            BuilderGraphConfusionMatrixMonitor::stepParam (*live, hit.paramIndex, true);
            live->confusionMatrixMonitorJsonPath.clear();
            live->dlEvalMonitorJsonPath.clear();
            canvas.parent_.refreshBuilderMonitorPlots();
            repaint();
            return true;
        }
    }
    return true;
}

bool BuilderCanvas::Content::handleAutoencoderParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node))
        return false;
    const auto hit = BuilderGraphAutoencoder::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        canvas.parent_.pushBuilderCanvasStateForUndo();
        if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
            if (sliderR.getWidth() > 4)
            {
                const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                BuilderGraphAutoencoder::setSliderFromNormalised (*live, hit.paramIndex, t);
            }
        }
        else
        {
            const bool next = hit.kind != BuilderGraph::NotchParamHitKind::toggle;
            BuilderGraphAutoencoder::stepParam (*live, hit.paramIndex, next);
        }
        repaint();
    }
    return true;
}

bool BuilderCanvas::Content::handleReconMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (node))
        return false;
    const auto hit = BuilderGraphReconMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
        canvas.parent_.pushBuilderCanvasStateForUndo();
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
        canvas.parent_.pushBuilderCanvasStateForUndo();
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }
    if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
    {
        canvas.parent_.pushBuilderCanvasStateForUndo();
        BuilderGraphReconMonitor::stepParam (*live, hit.paramIndex, true);
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
    }
    return true;
}

bool BuilderCanvas::Content::handleLatentExplorerParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (node))
        return false;
    const auto hit = BuilderGraphLatentExplorer::findParamHit (node, p);
    if (! hit.valid())
        return false;
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
        canvas.parent_.pushBuilderCanvasStateForUndo();
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
        canvas.parent_.pushBuilderCanvasStateForUndo();
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }
    if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
    {
        canvas.parent_.pushBuilderCanvasStateForUndo();
        BuilderGraphLatentExplorer::stepParam (*live, hit.paramIndex, true);
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
    }
    return true;
}

bool BuilderCanvas::Content::handleGraphStructureViewerParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (node))
        return false;
    const auto hit = BuilderGraphGraphStructureViewer::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        canvas.parent_.pushBuilderCanvasStateForUndo();
        if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
            if (sliderR.getWidth() > 4)
            {
                const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                BuilderGraphGraphStructureViewer::setSliderFromNormalised (*live, hit.paramIndex, t);
            }
        }
        else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex);
        }
        else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex);
        }
        else
        {
            const bool next = hit.kind != BuilderGraph::NotchParamHitKind::toggle;
            BuilderGraphGraphStructureViewer::stepParam (*live, hit.paramIndex, next);
        }
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
    }
    return true;
}

bool BuilderCanvas::Content::handleMlModelInspectorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphMlModelInspector::isMlModelInspectorToolNode (node))
        return false;
    const auto hit = BuilderGraphMlModelInspector::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        canvas.parent_.pushBuilderCanvasStateForUndo();
        if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
            if (sliderR.getWidth() > 4)
            {
                const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                BuilderGraphMlModelInspector::setSliderFromNormalised (*live, hit.paramIndex, t);
            }
        }
        else if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
            BuilderGraphMlModelInspector::stepParam (*live, hit.paramIndex, true);
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }
    return true;
}

bool BuilderCanvas::Content::handleMlParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (BuilderGraphDl::isDlHistoryMonitorToolNode (node))
    {
        if (BuilderGraphDl::stopButtonBounds (node).contains (p))
        {
            canvas.parent_.pushBuilderCanvasStateForUndo();
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                live->dlTrainingStopRequested = true;
                if (live->mlHistoryInputFromNodeId >= 0)
                {
                    const int recIdx = canvas.parent_.builderGraph_.recordingIndexUpstreamOfTool (live->mlHistoryInputFromNodeId);
                    if (recIdx >= 0)
                    {
                        const auto workDir = BuilderRejectRunner::createPipelineWorkDir (recIdx);
                        const auto fitWork = workDir.getChildFile ("dl_node_" + juce::String (live->mlHistoryInputFromNodeId));
                        fitWork.getChildFile ("stop.flag").create();
                    }
                }
            }
            canvas.parent_.updateStatus ("BUILDER - Stop training requested");
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphDl::isDlPipelineNode (node))
    {
        const auto hit = BuilderGraphDl::findParamHit (node, p);
        if (hit.valid() && BuilderGraphDl::paramIsSlider (node, hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraphDl::sliderBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphDl::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            canvas.parent_.refreshBuilderMonitorPlots();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::toggle)
        {
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                BuilderGraphDl::stepParam (*live, hit.paramIndex, true);
                if (BuilderGraphDl::isDlEvalMonitorToolNode (*live))
                    live->dlEvalMonitorJsonPath.clear();
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            canvas.parent_.refreshBuilderMonitorPlots();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphEegTransformer::isEegTransformerToolNode (node))
    {
        const auto hit = BuilderGraphEegTransformer::findParamHit (node, p);
        if (hit.valid() && BuilderGraphEegTransformer::paramIsSlider (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraphEegTransformer::sliderBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphEegTransformer::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::toggle)
        {
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
                BuilderGraphEegTransformer::stepParam (*live, hit.paramIndex, true);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (node))
    {
        const auto hit = BuilderGraphAutoencoder::findParamHit (node, p);
        if (hit.valid() && BuilderGraphAutoencoder::paramSliderEnabled (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphAutoencoder::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::toggle)
        {
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
                BuilderGraphAutoencoder::stepParam (*live, hit.paramIndex, true);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphEegNet::isEegNetToolNode (node))
    {
        const auto hit = BuilderGraphEegNet::findParamHit (node, p);
        if (hit.valid() && BuilderGraphEegNet::paramIsSlider (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraphEegNet::sliderBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphEegNet::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (node))
    {
        const auto hit = BuilderGraphDeepConvNet::findParamHit (node, p);
        if (hit.valid())
        {
            if (BuilderGraphDeepConvNet::paramIsSlider (hit.paramIndex))
            {
                svmSliderDragNodeId_ = node.id;
                svmSliderDragParamIndex_ = hit.paramIndex;
                if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
                {
                    const auto sliderR = BuilderGraphDeepConvNet::sliderBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphDeepConvNet::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
                return true;
            }
            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
            {
                BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
                return true;
            }
        }
        return false;
    }

    if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (node))
    {
        const auto hit = BuilderGraphShallowConvNet::findParamHit (node, p);
        if (hit.valid() && BuilderGraphShallowConvNet::paramIsSlider (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraphShallowConvNet::sliderBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphShallowConvNet::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphEegTcNet::isEegTcNetToolNode (node))
    {
        const auto hit = BuilderGraphEegTcNet::findParamHit (node, p);
        if (hit.valid())
        {
            if (BuilderGraphEegTcNet::paramIsSlider (hit.paramIndex))
            {
                svmSliderDragNodeId_ = node.id;
                svmSliderDragParamIndex_ = hit.paramIndex;
                if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
                {
                    const auto sliderR = BuilderGraphEegTcNet::sliderBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphEegTcNet::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
                return true;
            }
            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
            {
                BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
                return true;
            }
            if (BuilderGraphEegTcNet::paramIsToggle (hit.paramIndex))
            {
                if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
                    BuilderGraphEegTcNet::stepParam (*live, hit.paramIndex, true);
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
                return true;
            }
        }
        return false;
    }

    if (BuilderGraphEegConformer::isEegConformerToolNode (node))
    {
        const auto hit = BuilderGraphEegConformer::findParamHit (node, p);
        if (hit.valid() && BuilderGraphEegConformer::paramIsSlider (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraphEegConformer::sliderBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphEegConformer::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphTSCeption::isTSCeptionToolNode (node))
    {
        const auto hit = BuilderGraphTSCeption::findParamHit (node, p);
        if (hit.valid() && BuilderGraphTSCeption::paramIsSlider (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraphTSCeption::sliderBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphTSCeption::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (node))
    {
        const auto hit = BuilderGraphGnn::graphAdjacencyFindParamHit (node, p);
        if (hit.valid() && BuilderGraphGnn::graphAdjacencyParamIsSlider (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphGnn::graphAdjacencySetSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphGnn::isGnnArchitectureToolNode (node))
    {
        const auto hit = BuilderGraphGnn::gnnArchitectureFindParamHit (node, p);
        if (hit.valid() && BuilderGraphGnn::gnnArchitectureParamIsSlider (hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
            {
                const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphGnn::gnnArchitectureSetSliderFromNormalised (*live, hit.paramIndex, t);
                }
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphGnn::isGnnBrainMonitorToolNode (node))
    {
        const auto hit = BuilderGraphGnn::gnnBrainMonitorFindParamHit (node, p);
        if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, node.id, hit.paramIndex);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            canvas.parent_.refreshBuilderMonitorPlots();
            repaint();
            return true;
        }
        if (hit.valid())
        {
            if (auto* live = canvas.parent_.builderGraph_.findNode (node.id))
                BuilderGraphGnn::gnnBrainMonitorStepParam (*live, hit.paramIndex, true);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            canvas.parent_.refreshBuilderMonitorPlots();
            repaint();
            return true;
        }
        return false;
    }

    if (BuilderGraphLeakageAuditor::isLeakageAuditorToolNode (node))
    {
        const auto hit = BuilderGraphLeakageAuditor::findParamHit (node, p);
        if (! hit.valid())
            return false;
        auto& graph = canvas.parent_.builderGraph_;
        if (auto* live = graph.findNode (node.id))
        {
            if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
            {
                svmSliderDragNodeId_ = node.id;
                svmSliderDragParamIndex_ = hit.paramIndex;
                const auto sliderR = BuilderGraphLeakageAuditor::sliderBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphLeakageAuditor::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
                return true;
            }
            if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                BuilderGraphLeakageAuditor::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
        }
        return false;
    }

    if (BuilderCardRenderer::nodeUsesManifestParams (node))
    {
        const auto hit = BuilderCardRenderer::findParamHit (node, p);
        if (! hit.valid())
            return false;
        auto& graph = canvas.parent_.builderGraph_;
        if (auto* live = graph.findNode (node.id))
        {
            canvas.parent_.pushBuilderCanvasStateForUndo();
            if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
                BuilderCardRenderer::stepParam (*live, hit.paramIndex, true);
            else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
            {
                if (BuilderCardRenderer::paramIsDropdown (*live, hit.paramIndex)
                    && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
                {
                    repaint();
                    return true;
                }
            }
            else
            {
                const bool next = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
                BuilderCardRenderer::stepParam (*live, hit.paramIndex, next);
            }
            repaint();
        }
        return true;
    }

    if (! BuilderGraphMl::isMlPipelineNode (node))
        return false;
    const auto hit = BuilderGraphMl::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        if (hit.kind == BuilderGraph::NotchParamHitKind::slider
            && BuilderGraphMl::paramIsSlider (*live, hit.paramIndex))
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            const auto sliderR = BuilderGraphMl::sliderBounds (*live, hit.paramIndex);
            if (sliderR.getWidth() > 4)
            {
                const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                BuilderGraphMl::setSliderFromNormalised (*live, hit.paramIndex, t);
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.kind == BuilderGraph::NotchParamHitKind::addClass)
        {
            dismissParamTextEditor (true);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            if (BuilderGraphMl::addLabelExtractorClass (*live))
                canvas.parent_.updateStatus ("BUILDER - Label Extractor: class added");
            else
                canvas.parent_.updateStatus ("BUILDER - Label Extractor: max classes reached");
            repaint();
            return true;
        }

        if (hit.kind == BuilderGraph::NotchParamHitKind::removeClass)
        {
            dismissParamTextEditor (true);
            canvas.parent_.pushBuilderCanvasStateForUndo();
            if (BuilderGraphMl::removeLabelExtractorClass (*live, hit.paramIndex))
                canvas.parent_.updateStatus ("BUILDER - Label Extractor: class removed");
            else
                canvas.parent_.updateStatus ("BUILDER - Label Extractor: keep at least 2 classes");
            repaint();
            return true;
        }

        if (hit.kind == BuilderGraph::NotchParamHitKind::textField)
        {
            beginParamTextEdit (node.id, hit.paramIndex);
            return true;
        }

        if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
        {
            canvas.parent_.pushBuilderCanvasStateForUndo();
            BuilderGraphMl::stepParam (*live, hit.paramIndex, true);
            repaint();
            return true;
        }

        if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            if (BuilderGraphMl::paramIsDropdown (*live, hit.paramIndex)
                && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
            {
                repaint();
                return true;
            }
        }

        canvas.parent_.pushBuilderCanvasStateForUndo();
        const bool next = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
        BuilderGraphMl::stepParam (*live, hit.paramIndex, next);
        repaint();
    }
    return true;
}

void BuilderCanvas::Content::dismissParamTextEditor (const bool commit)
{
    if (paramTextEditor_ == nullptr || paramTextEditNodeId_ < 0)
        return;

    auto& graph = canvas.parent_.builderGraph_;
    if (commit)
    {
        if (auto* live = graph.findNode (paramTextEditNodeId_))
        {
            const juce::String newText = paramTextEditor_->getText().trim();
            if (newText != paramTextEditOriginal_)
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (*live)
                    && BuilderGraphFilterBankExtractor::paramIsTextField (paramTextEditParamIndex_))
                    BuilderGraphFilterBankExtractor::setBandsText (*live, newText);
                else
                    BuilderGraphMl::setLabelExtractorClassText (*live, paramTextEditParamIndex_, newText);
            }
        }
    }

    paramTextEditor_->setVisible (false);
    paramTextEditNodeId_ = -1;
    paramTextEditParamIndex_ = -1;
    paramTextEditOriginal_.clear();
    repaint();
}

void BuilderCanvas::Content::beginParamTextEdit (const int nodeId, const int paramIndex)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (*node)
        && BuilderGraphFilterBankExtractor::paramIsTextField (paramIndex))
    {
        if (paramTextEditNodeId_ == nodeId && paramTextEditParamIndex_ == paramIndex
            && paramTextEditor_ != nullptr && paramTextEditor_->isVisible())
        {
            paramTextEditor_->grabKeyboardFocus();
            return;
        }
        dismissParamTextEditor (true);
        paramTextEditNodeId_ = nodeId;
        paramTextEditParamIndex_ = paramIndex;
        paramTextEditOriginal_ = node->fbBandsText;
        if (paramTextEditor_ == nullptr)
        {
            paramTextEditor_ = std::make_unique<juce::TextEditor>();
            paramTextEditor_->setMultiLine (false);
            paramTextEditor_->setReturnKeyStartsNewLine (false);
            paramTextEditor_->setInputRestrictions (256);
            paramTextEditor_->setJustification (juce::Justification::centredLeft);
            paramTextEditor_->setFont (juce::Font (12.0f));
            paramTextEditor_->setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff2a2c32));
            paramTextEditor_->setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff5a6070));
            paramTextEditor_->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xff40c8e8));
            paramTextEditor_->setColour (juce::TextEditor::textColourId, juce::Colour (0xffe8eaed));
            paramTextEditor_->onReturnKey = [this] { dismissParamTextEditor (true); };
            paramTextEditor_->onFocusLost = [this] { dismissParamTextEditor (true); };
            addAndMakeVisible (*paramTextEditor_);
        }
        paramTextEditor_->setText (paramTextEditOriginal_, false);
        paramTextEditor_->setBounds (BuilderGraph::paramControlBounds (*node, paramIndex));
        paramTextEditor_->setVisible (true);
        paramTextEditor_->grabKeyboardFocus();
        return;
    }

    if (! BuilderGraphMl::paramIsTextField (*node, paramIndex))
        return;

    if (paramTextEditNodeId_ == nodeId && paramTextEditParamIndex_ == paramIndex
        && paramTextEditor_ != nullptr && paramTextEditor_->isVisible())
    {
        paramTextEditor_->grabKeyboardFocus();
        return;
    }

    dismissParamTextEditor (true);

    BuilderGraphMl::ensureMlClassLabels (*node);
    const int classIdx = BuilderGraphMl::labelExtractorClassIndexForParam (*node, paramIndex);
    if (classIdx < 0)
        return;

    paramTextEditNodeId_ = nodeId;
    paramTextEditParamIndex_ = paramIndex;
    paramTextEditOriginal_ = node->mlClassLabels.size() > classIdx ? node->mlClassLabels[classIdx]
                                                                   : juce::String();

    if (paramTextEditor_ == nullptr)
    {
        paramTextEditor_ = std::make_unique<juce::TextEditor>();
        paramTextEditor_->setMultiLine (false);
        paramTextEditor_->setReturnKeyStartsNewLine (false);
        paramTextEditor_->setInputRestrictions (96);
        paramTextEditor_->setJustification (juce::Justification::centredLeft);
        paramTextEditor_->setFont (juce::Font (12.0f));
        paramTextEditor_->setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff2a2c32));
        paramTextEditor_->setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff5a6070));
        paramTextEditor_->setColour (juce::TextEditor::focusedOutlineColourId, juce::Colour (0xff40c8e8));
        paramTextEditor_->setColour (juce::TextEditor::textColourId, juce::Colour (0xffe8eaed));
        paramTextEditor_->setColour (juce::TextEditor::highlightColourId, juce::Colour (0xff40c8e8).withAlpha (0.35f));
        paramTextEditor_->setColour (juce::TextEditor::highlightedTextColourId, juce::Colour (0xffe8eaed));
        paramTextEditor_->addListener (this);
        addChildComponent (*paramTextEditor_);
    }

    paramTextEditor_->setText (paramTextEditOriginal_, false);
    paramTextEditor_->setBounds (BuilderGraph::paramControlBounds (*node, paramIndex));
    paramTextEditor_->setVisible (true);
    paramTextEditor_->toFront (false);
    paramTextEditor_->grabKeyboardFocus();
    paramTextEditor_->selectAll();
}

void BuilderCanvas::Content::textEditorReturnKeyPressed (juce::TextEditor&)
{
    dismissParamTextEditor (true);
}

void BuilderCanvas::Content::textEditorFocusLost (juce::TextEditor&)
{
    dismissParamTextEditor (true);
}

bool BuilderCanvas::Content::handleRiemannManifoldParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (node))
        return false;
    const auto hit = BuilderGraphRiemannManifold::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        canvas.parent_.pushBuilderCanvasStateForUndo();
        if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            if (BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
            {
                repaint();
                return true;
            }
        }
        const bool next = hit.kind != BuilderGraph::NotchParamHitKind::toggle;
        BuilderGraphRiemannManifold::stepParam (*live, hit.paramIndex, next);
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
    }
    return true;
}

bool BuilderCanvas::Content::handleRiemannParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphRiemann::isRiemannClassifierToolNode (node))
        return false;
    const auto hit = BuilderGraphRiemann::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            if (BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
            {
                repaint();
                return true;
            }
        }
        canvas.parent_.pushBuilderCanvasStateForUndo();
        BuilderGraphRiemann::stepParam (*live, hit.paramIndex, true);
        repaint();
    }
    return true;
}

bool BuilderCanvas::Content::handleSvmParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (! BuilderGraphSvm::isSvmToolNode (node))
        return false;
    const auto hit = BuilderGraphSvm::findParamHit (node, p);
    if (! hit.valid())
        return false;
    auto& graph = canvas.parent_.builderGraph_;
    if (auto* live = graph.findNode (node.id))
    {
        if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
        {
            svmSliderDragNodeId_ = node.id;
            svmSliderDragParamIndex_ = hit.paramIndex;
            const auto sliderR = BuilderGraphSvm::sliderBounds (*live, hit.paramIndex);
            if (sliderR.getWidth() > 4)
            {
                const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                BuilderGraphSvm::setPenaltyCFromSliderNormalised (*live, t);
            }
            canvas.parent_.pushBuilderCanvasStateForUndo();
            repaint();
            return true;
        }
        if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            if (BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
            {
                repaint();
                return true;
            }
        }

        canvas.parent_.pushBuilderCanvasStateForUndo();
        const bool next = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
        BuilderGraphSvm::stepParam (*live, hit.paramIndex, next);
        repaint();
    }
    return true;
}

int BuilderCanvas::Content::hitTestNodeCard (juce::Point<int> p) const
{
    auto& graph = canvas.parent_.builderGraph_;
    for (auto it = graph.getNodes().rbegin(); it != graph.getNodes().rend(); ++it)
    {
        const int h = cardHeightFor (*it);
        const juce::Rectangle<int> r (it->position.x, it->position.y, BuilderGraph::cardWidth, h);
        if (r.contains (p))
            return it->id;
    }
    return -1;
}

void BuilderCanvas::Content::paint (juce::Graphics& g)
{
    canvas.updateContentExtentFromGraph();
    canvas.parent_.builderGraph_.syncAllHighPassNodesInGraph();
    canvas.parent_.builderGraph_.syncAllLowPassNodesInGraph();
    canvas.parent_.builderGraph_.syncAllBandPassNodesInGraph();
    canvas.parent_.builderGraph_.syncAllPolyBandPassNodesInGraph();
    canvas.parent_.builderGraph_.syncAllCarNodesInGraph();
    canvas.parent_.builderGraph_.syncAllCsdNodesInGraph();
    canvas.parent_.builderGraph_.syncAllCspNodesInGraph();
    canvas.parent_.builderGraph_.syncAllIcaNodesInGraph();
    canvas.parent_.builderGraph_.syncAllViewerNodesInGraph();

    auto bounds = getLocalBounds().toFloat();
    juce::ColourGradient gradient (juce::Colour (0xff161618), bounds.getCentre(),
                                     juce::Colour (0xff0c0c0e), bounds.getTopLeft(), true);
    g.setGradientFill (gradient);
    g.fillAll();

    if (draggedNodeId < 0)
    {
        g.setColour (juce::Colours::white.withAlpha (0.04f));
        for (int x = 0; x < getWidth(); x += kGridStep)
            g.drawVerticalLine (x, 0, getHeight());
        for (int y = 0; y < getHeight(); y += kGridStep)
            g.drawHorizontalLine (y, 0, getWidth());
    }

    const int cx = BuilderCanvas::canvasWidth_ / 2;
    const int cy = BuilderCanvas::canvasHeight_ / 2;
    g.setColour (juce::Colour (0xff5a9fd4).withAlpha (0.55f));
    g.drawLine ((float) cx, 0.0f, (float) cx, (float) getHeight(), 1.25f);
    g.setColour (juce::Colour (0xff6eb86e).withAlpha (0.55f));
    g.drawLine (0.0f, (float) cy, (float) getWidth(), (float) cy, 1.25f);

    const int recIdx = canvas.parent_.builderGraph_.getPrimaryRecordingIndex();
    Recording* rec = nullptr;
    if (recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
        rec = canvas.parent_.recordings[(size_t) recIdx].get();
    BuilderPipelinePaint::Context ctx {
        canvas.parent_.builderGraph_,
        rec,
        canvas.parent_.getBuilderPipelineStages (recIdx),
        [this] (const BuilderGraph::Node& n) -> const Recording* { return recordingFor (n); },
        draggedNodeId,
        pendingLinkOutputNodeId,
        pendingViewOutNodeId,
        pendingModelOutNodeId,
        pendingMlDataOutNodeId_,
        pendingMlDataOutPort_,
        pendingMlTargetOutNodeId_,
        pendingMlTargetOutPort_,
        pendingMlGraphOutNodeId_,
        pendingMlHistoryOutNodeId_,
        pendingMlSpikesOutNodeId_,
        selectedNodeId_,
        canvas.viewZoom_,
        [this] (juce::Graphics& pg, const BuilderGraph::Node& n, juce::Rectangle<float> plotBounds) -> bool
        {
            return canvas.parent_.paintBuilderMonitorPlot (pg, canvas.viewZoom_, n, plotBounds);
        }
    };
    BuilderPipelinePaint::paintPipeline (g, ctx, getLocalBounds());

    if (webEditorHost_ != nullptr)
    {
        webEditorHost_->syncLayout (
            canvas.parent_.builderGraph_,
            [this] (const BuilderGraph::Node& n) { return recordingFor (n); },
            [this] (const int nodeId)
            {
                juce::ignoreUnused (nodeId);
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
            });
        webEditorHost_->setBounds (getLocalBounds());
        webEditorHost_->toFront (false);
    }
}

namespace
{
bool pointNearBuilderCurve (juce::Point<int> pt, juce::Point<int> fromPort, juce::Point<int> toPort)
{
    constexpr int hitThreshold = 14;
    const float ax = (float) fromPort.x;
    const float ay = (float) fromPort.y;
    const float bx = (float) toPort.x;
    const float by = (float) toPort.y;
    const float midX = (ax + bx) * 0.5f;
    const float midY = (ay + by) * 0.5f;
    for (int s = 0; s <= 24; ++s)
    {
        const float t = (float) s / 24.0f;
        const float u = 1.0f - t;
        const float x1 = u * u * ax + 2 * u * t * midX + t * t * midX;
        const float y1 = u * u * ay + 2 * u * t * ay + t * t * midY;
        if ((pt.x - (int) x1) * (pt.x - (int) x1) + (pt.y - (int) y1) * (pt.y - (int) y1)
            <= hitThreshold * hitThreshold)
            return true;
        const float x2 = u * u * midX + 2 * u * t * midX + t * t * bx;
        const float y2 = u * u * midY + 2 * u * t * by + t * t * by;
        if ((pt.x - (int) x2) * (pt.x - (int) x2) + (pt.y - (int) y2) * (pt.y - (int) y2)
            <= hitThreshold * hitThreshold)
            return true;
    }
    return false;
}
} // namespace

void BuilderCanvas::Content::mouseDown (const juce::MouseEvent& e)
{
    canvas.parent_.lastInteracted2DView_ = &canvas;
    canvas.parent_.noteMainAreaContentFocused (&canvas);

    auto& graph = canvas.parent_.builderGraph_;
    const juce::Point<int> p = e.getPosition();

    if (paramTextEditor_ != nullptr && paramTextEditor_->isVisible()
        && ! paramTextEditor_->getBounds().contains (p))
        dismissParamTextEditor (true);

    if (handleNotchParamClick (p))
        return;

    if (shouldPanEmptyCanvasBackground (e))
    {
        const bool pendingLink = pendingLinkOutputNodeId >= 0
                              || pendingViewOutNodeId >= 0
                              || pendingModelOutNodeId >= 0
                              || pendingMlDataOutNodeId_ >= 0
                              || pendingMlTargetOutNodeId_ >= 0
                              || pendingMlGraphOutNodeId_ >= 0
                              || pendingMlHistoryOutNodeId_ >= 0
                              || pendingMlSpikesOutNodeId_ >= 0;
        if (! pendingLink || ! isLinkToolActive())
        {
            beginEmptyCanvasPan (e);
            return;
        }
    }

    const bool nearLinkPort = isNearAnyLinkPort (p);
    if (nearLinkPort && ! isPanToolActive() && ! e.mods.isShiftDown())
        canvas.parent_.activateBuilderLinkTool();

    const bool hasPendingLink = pendingModelOutNodeId >= 0
                             || pendingMlDataOutNodeId_ >= 0
                             || pendingMlTargetOutNodeId_ >= 0
                             || pendingMlGraphOutNodeId_ >= 0
                             || pendingMlHistoryOutNodeId_ >= 0
                             || pendingMlSpikesOutNodeId_ >= 0
                             || pendingViewOutNodeId >= 0
                             || pendingLinkOutputNodeId >= 0;

    if (isLinkToolActive() && (nearLinkPort || hasPendingLink))
    {
        if (pendingModelOutNodeId >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                if (! hitModelInPort (node.id, p))
                    continue;
                if (pendingModelOutNodeId != node.id)
                {
                    const auto blocked = graph.toolModelLinkBlockedReason (node.id, pendingModelOutNodeId);
                    if (blocked.isNotEmpty())
                        canvas.parent_.updateStatus ("BUILDER - MODEL link blocked: " + blocked);
                    else
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.setNodeModelInput (node.id, pendingModelOutNodeId);
                        canvas.parent_.updateStatus ("BUILDER - MODEL link created (yellow)");
                    }
                }
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            pendingModelOutNodeId = -1;
            pendingMlDataOutNodeId_ = -1;
            pendingMlTargetOutNodeId_ = -1;
        }

        if (pendingMlDataOutNodeId_ >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                const bool domainTargetIn = hitMlDomainTargetDataInPort (node.id, p);
                const bool syntheticIn = hitMlSyntheticDataInPort (node.id, p);
                const bool testDataIn = hitMlTestDataInPort (node.id, p);
                const bool dataIn = hitMlDataInPort (node.id, p);
                if (! domainTargetIn && ! syntheticIn && ! testDataIn && ! dataIn)
                    continue;
                if (pendingMlDataOutNodeId_ != node.id)
                {
                    if (testDataIn && pendingMlDataOutPort_ == 1)
                    {
                        const auto blocked = graph.toolMlTestDataLinkBlockedReason (
                            node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                        if (blocked.isNotEmpty())
                            canvas.parent_.updateStatus ("BUILDER - TEST DATA link blocked: " + blocked);
                        else
                        {
                            canvas.parent_.pushBuilderCanvasStateForUndo();
                            graph.setNodeMlTestDataInput (
                                node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                            canvas.parent_.updateStatus ("BUILDER - TEST DATA link created (cyan)");
                        }
                    }
                    else if (domainTargetIn && pendingMlDataOutPort_ == 1)
                    {
                        const auto blocked = graph.toolMlDomainTargetDataLinkBlockedReason (
                            node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                        if (blocked.isNotEmpty())
                            canvas.parent_.updateStatus ("BUILDER - TARGET DATA link blocked: " + blocked);
                        else
                        {
                            canvas.parent_.pushBuilderCanvasStateForUndo();
                            graph.setNodeMlDomainTargetDataInput (
                                node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                            canvas.parent_.updateStatus ("BUILDER - TARGET DATA link created (teal)");
                        }
                    }
                    else if (syntheticIn && pendingMlDataOutPort_ == 1)
                    {
                        const auto blocked = graph.toolMlSyntheticDataLinkBlockedReason (
                            node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                        if (blocked.isNotEmpty())
                            canvas.parent_.updateStatus ("BUILDER - SYNTHETIC DATA link blocked: " + blocked);
                        else
                        {
                            canvas.parent_.pushBuilderCanvasStateForUndo();
                            graph.setNodeMlSyntheticDataInput (
                                node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                            canvas.parent_.updateStatus ("BUILDER - SYNTHETIC DATA link created (magenta)");
                        }
                    }
                    else if (dataIn && pendingMlDataOutPort_ == 0)
                    {
                        const auto blocked = graph.toolMlDataLinkBlockedReason (
                            node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                        if (blocked.isNotEmpty())
                            canvas.parent_.updateStatus ("BUILDER - TRAIN DATA link blocked: " + blocked);
                        else
                        {
                            canvas.parent_.pushBuilderCanvasStateForUndo();
                            graph.setNodeMlDataInput (node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                            canvas.parent_.updateStatus ("BUILDER - TRAIN DATA link created (cyan)");
                        }
                    }
                    else if (dataIn && pendingMlDataOutPort_ != 1)
                    {
                        const auto blocked = graph.toolMlDataLinkBlockedReason (
                            node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                        if (blocked.isNotEmpty())
                            canvas.parent_.updateStatus ("BUILDER - DATA link blocked: " + blocked);
                        else
                        {
                            canvas.parent_.pushBuilderCanvasStateForUndo();
                            graph.setNodeMlDataInput (node.id, pendingMlDataOutNodeId_, pendingMlDataOutPort_);
                            canvas.parent_.updateStatus ("BUILDER - DATA link created (cyan)");
                        }
                    }
                }
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            pendingMlDataOutNodeId_ = -1;
        }

        if (pendingMlGraphOutNodeId_ >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                if (! hitMlGraphInPort (node.id, p))
                    continue;
                if (pendingMlGraphOutNodeId_ != node.id)
                {
                    const auto blocked = graph.toolMlGraphLinkBlockedReason (node.id, pendingMlGraphOutNodeId_);
                    if (blocked.isNotEmpty())
                        canvas.parent_.updateStatus ("BUILDER - GRAPH link blocked: " + blocked);
                    else
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.setNodeMlGraphInput (node.id, pendingMlGraphOutNodeId_, 0);
                        canvas.parent_.updateStatus ("BUILDER - GRAPH link created (orange)");
                    }
                }
                pendingMlGraphOutNodeId_ = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                repaint();
                return;
            }
            pendingMlGraphOutNodeId_ = -1;
        }

        if (pendingMlHistoryOutNodeId_ >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                if (! hitHistoryInPort (node.id, p))
                    continue;
                if (pendingMlHistoryOutNodeId_ != node.id)
                {
                    const auto blocked = BuilderGraphDl::linkBlockedReasonHistory (
                        graph, node.id, pendingMlHistoryOutNodeId_, 0);
                    if (blocked.isNotEmpty())
                        canvas.parent_.updateStatus ("BUILDER - HISTORY link blocked: " + blocked);
                    else
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.setNodeMlHistoryInput (node.id, pendingMlHistoryOutNodeId_, 0);
                        canvas.parent_.updateStatus ("BUILDER - HISTORY link created (amber)");
                    }
                }
                pendingMlHistoryOutNodeId_ = -1;
                pendingMlSpikesOutNodeId_ = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            pendingMlHistoryOutNodeId_ = -1;
        }

        if (pendingMlSpikesOutNodeId_ >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                if (! hitMlSpikesInPort (node.id, p))
                    continue;
                if (pendingMlSpikesOutNodeId_ != node.id)
                {
                    const auto blocked = graph.toolMlSpikesLinkBlockedReason (
                        node.id, pendingMlSpikesOutNodeId_, 0);
                    if (blocked.isNotEmpty())
                        canvas.parent_.updateStatus ("BUILDER - SPIKES link blocked: " + blocked);
                    else
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.setNodeMlSpikesInput (node.id, pendingMlSpikesOutNodeId_, 0);
                        canvas.parent_.updateStatus ("BUILDER - SPIKES link created (lime)");
                    }
                }
                pendingMlSpikesOutNodeId_ = -1;
                pendingMlHistoryOutNodeId_ = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            pendingMlSpikesOutNodeId_ = -1;
        }

        if (pendingMlTargetOutNodeId_ >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                if (hitMlPredInPort (node.id, p))
                {
                    if (pendingMlTargetOutNodeId_ != node.id)
                    {
                        const auto blocked = graph.toolMlPredLinkBlockedReason (
                            node.id, pendingMlTargetOutNodeId_, pendingMlTargetOutPort_);
                        if (blocked.isNotEmpty())
                            canvas.parent_.updateStatus ("BUILDER - PRED link blocked: " + blocked);
                        else
                        {
                            canvas.parent_.pushBuilderCanvasStateForUndo();
                            graph.setNodeMlPredInput (node.id, pendingMlTargetOutNodeId_, pendingMlTargetOutPort_);
                            canvas.parent_.updateStatus ("BUILDER - PRED link created (magenta)");
                        }
                    }
                    pendingMlTargetOutNodeId_ = -1;
                    pendingMlDataOutNodeId_ = -1;
                    pendingModelOutNodeId = -1;
                    pendingViewOutNodeId = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
                if (! hitMlTargetInPort (node.id, p))
                    continue;
                if (pendingMlTargetOutNodeId_ != node.id)
                {
                    const auto blocked = graph.toolMlTargetLinkBlockedReason (
                        node.id, pendingMlTargetOutNodeId_, pendingMlTargetOutPort_);
                    if (blocked.isNotEmpty())
                        canvas.parent_.updateStatus ("BUILDER - TARGET link blocked: " + blocked);
                    else
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.setNodeMlTargetInput (node.id, pendingMlTargetOutNodeId_, pendingMlTargetOutPort_);
                        const auto msg = BuilderGraph::isMlPredTruthMonitorToolNode (node)
                                             ? "BUILDER - TRUTH link created (magenta)"
                                             : "BUILDER - TARGET link created (magenta)";
                        canvas.parent_.updateStatus (msg);
                    }
                }
                pendingMlTargetOutNodeId_ = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            pendingMlTargetOutNodeId_ = -1;
        }

        if (pendingViewOutNodeId >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                if (! hitViewInPort (node.id, p))
                    continue;
                if (pendingViewOutNodeId != node.id)
                {
                    canvas.parent_.pushBuilderCanvasStateForUndo();
                    graph.setNodeViewInput (node.id, pendingViewOutNodeId);
                    canvas.parent_.updateStatus ("BUILDER - VIEW link created");
                }
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            pendingViewOutNodeId = -1;
        }

        if (pendingLinkOutputNodeId >= 0)
        {
            for (const auto& node : graph.getNodes())
            {
                if (node.kind != BuilderGraph::NodeKind::tool)
                    continue;
                const bool hitB = hitIn2Port (node.id, p);
                const bool hitA = hitInPort (node.id, p);
                if (! hitA && ! hitB)
                    continue;
                if (pendingLinkOutputNodeId != node.id)
                {
                    const auto blocked = graph.toolInputLinkBlockedReason (node.id, pendingLinkOutputNodeId);
                    if (blocked.isNotEmpty())
                    {
                        canvas.parent_.updateStatus ("BUILDER - link blocked: " + blocked);
                    }
                    else
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        if (hitB && BuilderGraph::hasDualEpochInputs (node))
                        {
                            graph.setNodeSecondInput (node.id, pendingLinkOutputNodeId);
                            canvas.parent_.updateStatus ("BUILDER - IN B link created");
                        }
                        else
                        {
                            graph.setNodeInput (node.id, pendingLinkOutputNodeId);
                            canvas.parent_.updateStatus ("BUILDER - IN A link created");
                        }
                    }
                }
                pendingLinkOutputNodeId = -1;
                pendingViewOutNodeId = -1;
                repaint();
                return;
            }
            for (const auto& node : graph.getNodes())
            {
                const int nDataPorts = BuilderGraph::mlDataOutPortCount (node);
                for (int port = 0; port < nDataPorts; ++port)
                {
                    if (hitMlDataOutPort (node.id, port, p))
                    {
                        pendingMlDataOutNodeId_ = node.id;
                        pendingMlDataOutPort_ = port;
                        pendingMlTargetOutNodeId_ = -1;
                        pendingModelOutNodeId = -1;
                        pendingViewOutNodeId = -1;
                        pendingLinkOutputNodeId = -1;
                        repaint();
                        return;
                    }
                }
                const int nTargetPorts = BuilderGraph::mlTargetOutPortCount (node);
                for (int port = 0; port < nTargetPorts; ++port)
                {
                    if (hitMlTargetOutPort (node.id, port, p))
                    {
                        pendingMlTargetOutNodeId_ = node.id;
                        pendingMlTargetOutPort_ = port;
                        pendingMlDataOutNodeId_ = -1;
                        pendingModelOutNodeId = -1;
                        pendingViewOutNodeId = -1;
                        pendingLinkOutputNodeId = -1;
                        repaint();
                        return;
                    }
                }
                if (hitHistoryOutPort (node.id, p))
                {
                    pendingMlHistoryOutNodeId_ = node.id;
                    pendingMlSpikesOutNodeId_ = -1;
                    pendingMlGraphOutNodeId_ = -1;
                    pendingMlDataOutNodeId_ = -1;
                    pendingMlTargetOutNodeId_ = -1;
                    pendingModelOutNodeId = -1;
                    pendingViewOutNodeId = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
                if (hitMlSpikesOutPort (node.id, p))
                {
                    pendingMlSpikesOutNodeId_ = node.id;
                    pendingMlHistoryOutNodeId_ = -1;
                    pendingMlGraphOutNodeId_ = -1;
                    pendingMlDataOutNodeId_ = -1;
                    pendingMlTargetOutNodeId_ = -1;
                    pendingModelOutNodeId = -1;
                    pendingViewOutNodeId = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
                if (hitMlGraphOutPort (node.id, p))
                {
                    pendingMlGraphOutNodeId_ = node.id;
                    pendingMlHistoryOutNodeId_ = -1;
                    pendingMlSpikesOutNodeId_ = -1;
                    pendingMlDataOutNodeId_ = -1;
                    pendingMlTargetOutNodeId_ = -1;
                    pendingModelOutNodeId = -1;
                    pendingViewOutNodeId = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
                if (hitModelOutPort (node.id, p))
                {
                    pendingModelOutNodeId = node.id;
                    pendingMlDataOutNodeId_ = -1;
                    pendingMlTargetOutNodeId_ = -1;
                    pendingMlGraphOutNodeId_ = -1;
                    pendingMlHistoryOutNodeId_ = -1;
                    pendingMlSpikesOutNodeId_ = -1;
                    pendingViewOutNodeId = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
                if (hitViewOutPort (node.id, p))
                {
                    pendingViewOutNodeId = node.id;
                    pendingModelOutNodeId = -1;
                    pendingMlDataOutNodeId_ = -1;
                    pendingMlTargetOutNodeId_ = -1;
                    pendingMlGraphOutNodeId_ = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
                if (hitOutPort (node.id, p))
                {
                    pendingLinkOutputNodeId = node.id;
                    pendingViewOutNodeId = -1;
                    pendingModelOutNodeId = -1;
                    pendingMlDataOutNodeId_ = -1;
                    pendingMlTargetOutNodeId_ = -1;
                    pendingMlGraphOutNodeId_ = -1;
                    repaint();
                    return;
                }
            }
            pendingLinkOutputNodeId = -1;
            repaint();
            if (shouldPanEmptyCanvasBackground (e))
            {
                beginEmptyCanvasPan (e);
                return;
            }
        }

        for (const auto& node : graph.getNodes())
        {
            const int nDataPorts = BuilderGraph::mlDataOutPortCount (node);
            for (int port = 0; port < nDataPorts; ++port)
            {
                if (hitMlDataOutPort (node.id, port, p))
                {
                    pendingMlDataOutNodeId_ = node.id;
                    pendingMlDataOutPort_ = port;
                    pendingMlTargetOutNodeId_ = -1;
                    pendingModelOutNodeId = -1;
                    pendingViewOutNodeId = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
            }
            const int nTargetPorts = BuilderGraph::mlTargetOutPortCount (node);
            for (int port = 0; port < nTargetPorts; ++port)
            {
                if (hitMlTargetOutPort (node.id, port, p))
                {
                    pendingMlTargetOutNodeId_ = node.id;
                    pendingMlTargetOutPort_ = port;
                    pendingMlDataOutNodeId_ = -1;
                    pendingModelOutNodeId = -1;
                    pendingViewOutNodeId = -1;
                    pendingLinkOutputNodeId = -1;
                    repaint();
                    return;
                }
            }
            if (hitHistoryOutPort (node.id, p))
            {
                pendingMlHistoryOutNodeId_ = node.id;
                pendingMlSpikesOutNodeId_ = -1;
                pendingMlGraphOutNodeId_ = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            if (hitMlSpikesOutPort (node.id, p))
            {
                pendingMlSpikesOutNodeId_ = node.id;
                pendingMlHistoryOutNodeId_ = -1;
                pendingMlGraphOutNodeId_ = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            if (hitMlGraphOutPort (node.id, p))
            {
                pendingMlGraphOutNodeId_ = node.id;
                pendingMlHistoryOutNodeId_ = -1;
                pendingMlSpikesOutNodeId_ = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingModelOutNodeId = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            if (hitModelOutPort (node.id, p))
            {
                pendingModelOutNodeId = node.id;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                pendingMlGraphOutNodeId_ = -1;
                pendingMlHistoryOutNodeId_ = -1;
                pendingMlSpikesOutNodeId_ = -1;
                pendingViewOutNodeId = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            if (hitViewOutPort (node.id, p))
            {
                pendingViewOutNodeId = node.id;
                pendingModelOutNodeId = -1;
                pendingMlGraphOutNodeId_ = -1;
                pendingLinkOutputNodeId = -1;
                repaint();
                return;
            }
            if (hitOutPort (node.id, p))
            {
                pendingLinkOutputNodeId = node.id;
                pendingViewOutNodeId = -1;
                pendingModelOutNodeId = -1;
                pendingMlDataOutNodeId_ = -1;
                pendingMlTargetOutNodeId_ = -1;
                repaint();
                return;
            }
        }
        if (shouldPanEmptyCanvasBackground (e))
        {
            beginEmptyCanvasPan (e);
            return;
        }
    }

    const int cardHit = hitTestNodeCard (p);
    if (cardHit < 0)
    {
        if (selectedNodeId_ >= 0)
        {
            selectedNodeId_ = -1;
            syncSelectionBar();
            repaint();
        }
    }
    else if (cardHit != selectedNodeId_)
    {
        selectedNodeId_ = cardHit;
        syncSelectionBar();
        repaint();
    }

    for (const auto& node : graph.getNodes())
    {
        if (BuilderGraph::collapseChevronBounds (node).contains (p))
        {
            graph.toggleNodeCollapsed (node.id);
            if (node.id == selectedNodeId_)
                syncSelectionBar();
            repaint();
            return;
        }
    }

    if (canvas.parent_.secondaryToolBar.selectedToolIndex == 3)
    {
        for (const auto& node : graph.getNodes())
        {
            if (BuilderGraph::acceptsViewInput (node) && node.viewInputFromNodeId >= 0)
            {
                if (auto* src = graph.findNode (node.viewInputFromNodeId))
                {
                    const auto vOut = BuilderGraph::viewOutPortPosition (*src, recordingFor (*src));
                    const auto vIn = BuilderGraph::viewInPortPosition (node, recordingFor (node));
                    if (pointNearBuilderCurve (p, vOut, vIn))
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.clearViewInput (node.id);
                        canvas.parent_.updateStatus ("BUILDER - VIEW link removed");
                        repaint();
                        return;
                    }
                }
            }
        }
        for (const auto& node : graph.getNodes())
        {
            if (BuilderGraph::acceptsViewInput (node) && node.viewInputFromNodeId >= 0
                && hitViewInPort (node.id, p))
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                graph.clearViewInput (node.id);
                canvas.parent_.updateStatus ("BUILDER - VIEW link removed");
                repaint();
                return;
            }
        }
        for (const auto& node : graph.getNodes())
        {
            if (node.kind != BuilderGraph::NodeKind::tool)
                continue;
            if (node.inputFromNodeId >= 0)
                if (auto* src = graph.findNode (node.inputFromNodeId))
                    if (pointNearBuilderCurve (p, outPort (*src), inPort (node)))
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.clearInput (node.id);
                        canvas.parent_.updateStatus ("BUILDER - IN A link removed");
                        repaint();
                        return;
                    }
            if (node.secondInputFromNodeId >= 0)
                if (auto* src2 = graph.findNode (node.secondInputFromNodeId))
                    if (pointNearBuilderCurve (p, outPort (*src2), in2Port (node)))
                    {
                        canvas.parent_.pushBuilderCanvasStateForUndo();
                        graph.clearSecondInput (node.id);
                        canvas.parent_.updateStatus ("BUILDER - IN B link removed");
                        repaint();
                        return;
                    }
        }
        for (const auto& node : graph.getNodes())
        {
            if (node.kind == BuilderGraph::NodeKind::tool && hitIn2Port (node.id, p))
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                graph.clearSecondInput (node.id);
                canvas.parent_.updateStatus ("BUILDER - IN B link removed");
                repaint();
                return;
            }
            if (node.kind == BuilderGraph::NodeKind::tool && node.inputFromNodeId >= 0 && hitInPort (node.id, p))
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                graph.clearInput (node.id);
                canvas.parent_.updateStatus ("BUILDER - IN A link removed");
                repaint();
                return;
            }
        }
        return;
    }

    if (e.mods.isPopupMenu() || e.mods.isRightButtonDown())
    {
        const int hit = hitTestNodeCard (p);
        if (hit >= 0)
        {
            if (auto* node = graph.findNode (hit))
            {
                if (node->kind == BuilderGraph::NodeKind::tool)
                {
                    juce::PopupMenu menu;
                    menu.addItem (1, "Supprimer");
                    const auto menuArea = localAreaToGlobal (juce::Rectangle<float> ((float) p.x, (float) p.y, 1.0f, 1.0f))
                                            .getSmallestIntegerContainer();
                    menu.showMenuAsync (juce::PopupMenu::Options()
                                            .withTargetComponent (this)
                                            .withTargetScreenArea (menuArea),
                                        [this, hit] (int result)
                                        {
                                            if (result != 1)
                                                return;
                                            canvas.parent_.pushBuilderCanvasStateForUndo();
                                            canvas.parent_.builderGraph_.removeNode (hit);
                                            if (selectedNodeId_ == hit)
                                                selectedNodeId_ = -1;
                                            syncSelectionBar();
                                            canvas.parent_.updateStatus ("BUILDER - tool removed");
                                            repaint();
                                        });
                    return;
                }
            }
        }
    }

    if (canMoveCards())
    {
        const int hit = hitTestNodeCard (p);
        if (hit >= 0)
        {
            if (auto* node = graph.findNode (hit))
            {
                dismissParamTextEditor (true);
                canvas.parent_.pushBuilderCanvasStateForUndo();
                draggedNodeId = hit;
                dragStartPos = node->position;
                dragStartMousePos = e.getPosition();
                skipFirstDragFrame_ = true;
                return;
            }
        }
    }

    if (shouldPanEmptyCanvasBackground (e))
    {
        beginEmptyCanvasPan (e);
        return;
    }
}

void BuilderCanvas::Content::rerunBuilderPipelineIfCached (int nodeId)
{
    if (! canvas.parent_.builderAutoRunOnEdit)
        return;

    const int recIdx = canvas.parent_.builderGraph_.recordingIndexUpstreamOfTool (nodeId);
    if (recIdx >= 0 && canvas.parent_.getBuilderRecordingResult (recIdx) != nullptr)
        canvas.parent_.runBuilderPipeline();
}

void BuilderCanvas::Content::showNotchOrderDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::clampedNotchFilterOrder (*node);
    juce::PopupMenu menu;
    for (int o = BuilderGraph::notchFilterOrderMin; o <= BuilderGraph::notchFilterOrderMax; ++o)
        menu.addItem (o, juce::String (o), true, o == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::notchFilterOrderParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < BuilderGraph::notchFilterOrderMin)
                                return;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::clampedNotchFilterOrder (*n) == result)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setNotchFilterOrder (*n, result);
                                canvas.parent_.updateStatus ("BUILDER - filter order " + juce::String (result));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showHighPassPhaseDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const bool current = BuilderGraph::highPassUsesZeroPhase (*node);
    const juce::String names[] = { BuilderStrings::highPassPhaseCausal(),
                                   BuilderStrings::highPassPhaseZero() };
    juce::PopupMenu menu;
    for (int i = 0; i < 2; ++i)
        menu.addItem (i + 1, names[i], true, (i == 1) == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::highPassPhaseParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const bool zeroPhase = (result == 2);
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::highPassUsesZeroPhase (*n) == zeroPhase)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setHighPassZeroPhase (*n, zeroPhase);
                                BuilderGraph::syncHighPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - phase "
                                                             + BuilderGraph::highPassPhaseDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showHighPassArchitectureDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::highPassArchitectureIndex (*node);
    const juce::String names[] = { BuilderStrings::highPassArchIir(),
                                   BuilderStrings::highPassArchFir() };
    juce::PopupMenu menu;
    for (int i = 0; i < BuilderGraph::highPassArchitectureOptionCount; ++i)
        menu.addItem (i + 1, names[i], true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::highPassArchitectureParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::highPassArchitectureIndex (*n) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setHighPassArchitectureByIndex (*n, index);
                                canvas.parent_.updateStatus ("BUILDER - architecture "
                                                             + BuilderGraph::highPassArchitectureDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showNotchTopologyDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::notchTopologyIndex (*node);
    static const char* names[] = { "Butterworth", "Bessel", "Chebyshev", "Elliptic" };
    juce::PopupMenu menu;
    for (int i = 0; i < BuilderGraph::notchTopologyOptionCount; ++i)
        menu.addItem (i + 1, names[i], true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::notchTopologyParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::notchTopologyIndex (*n) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setNotchTopologyByIndex (*n, index);
                                canvas.parent_.updateStatus ("BUILDER - topology "
                                                             + BuilderGraph::notchTopologyDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showLowPassPhaseDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const bool current = BuilderGraph::lowPassUsesZeroPhase (*node);
    const juce::String names[] = { BuilderStrings::lowPassPhaseCausal(),
                                   BuilderStrings::lowPassPhaseZero() };
    juce::PopupMenu menu;
    for (int i = 0; i < 2; ++i)
        menu.addItem (i + 1, names[i], true, (i == 1) == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::lowPassPhaseParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const bool zeroPhase = (result == 2);
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::lowPassUsesZeroPhase (*n) == zeroPhase)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setLowPassZeroPhase (*n, zeroPhase);
                                BuilderGraph::syncLowPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - phase "
                                                             + BuilderGraph::lowPassPhaseDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showLowPassArchitectureDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::lowPassArchitectureIndex (*node);
    const juce::String names[] = { BuilderStrings::lowPassArchIir(),
                                   BuilderStrings::lowPassArchFir() };
    juce::PopupMenu menu;
    for (int i = 0; i < BuilderGraph::lowPassArchitectureOptionCount; ++i)
        menu.addItem (i + 1, names[i], true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::lowPassArchitectureParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::lowPassArchitectureIndex (*n) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setLowPassArchitectureByIndex (*n, index);
                                BuilderGraph::syncLowPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - architecture "
                                                             + BuilderGraph::lowPassArchitectureDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

bool BuilderCanvas::Content::handleLowPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto interaction = BuilderGraph::findLowPassParamHit (node, p);
    if (! interaction.valid())
        return false;

    if (interaction.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        if (interaction.paramIndex == BuilderGraph::lowPassArchitectureParamIndex)
            showLowPassArchitectureDropdown (node.id);
        else if (interaction.paramIndex == BuilderGraph::lowPassPhaseParamIndex)
            showLowPassPhaseDropdown (node.id);
        return true;
    }

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    BuilderGraph::syncLowPassNodeState (*live);

    const bool isNext = (interaction.kind == BuilderGraph::NotchParamHitKind::stepperNext);
    juce::String status = "BUILDER - limit reached";
    bool changed = false;

    if (interaction.paramIndex == BuilderGraph::lowPassFcParamIndex)
    {
        const float before = BuilderGraph::clampedLowPassFcHz (*live);
        BuilderGraph::stepLowPassFc (*live, isNext);
        BuilderGraph::syncLowPassNodeState (*live);
        const float after = BuilderGraph::clampedLowPassFcHz (*live);
        if (std::abs (after - before) >= BuilderGraph::lowPassFcStepHz * 0.25f)
        {
            status = "BUILDER - fc " + juce::String ((int) std::lround (after)) + " Hz";
            changed = true;
        }
    }
    else if (interaction.paramIndex == BuilderGraph::lowPassOrderParamIndex)
    {
        const int before = BuilderGraph::clampedLowPassFilterOrder (*live);
        BuilderGraph::stepLowPassFilterOrder (*live, isNext);
        BuilderGraph::syncLowPassNodeState (*live);
        const int after = BuilderGraph::clampedLowPassFilterOrder (*live);
        if (after != before)
        {
            status = "BUILDER - order " + juce::String (after);
            changed = true;
        }
    }
    else if (interaction.paramIndex == BuilderGraph::lowPassTransitionBwParamIndex)
    {
        const float before = BuilderGraph::clampedLowPassTransitionBwHz (*live);
        BuilderGraph::stepLowPassTransitionBw (*live, isNext);
        BuilderGraph::syncLowPassNodeState (*live);
        const float after = BuilderGraph::clampedLowPassTransitionBwHz (*live);
        if (std::abs (after - before) >= BuilderGraph::lowPassTransitionBwStepHz * 0.25f)
        {
            status = "BUILDER - transition band " + juce::String (after, 1) + " Hz";
            changed = true;
        }
    }

    canvas.parent_.updateStatus (status);
    repaint();
    if (changed)
        rerunBuilderPipelineIfCached (live->id);
    return true;
}

void BuilderCanvas::Content::showBandPassPresetDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::bandPassPresetIndexFromNode (*node);
    juce::PopupMenu menu;
    for (int i = 0; i < BuilderGraph::bandPassPresetCount; ++i)
        menu.addItem (i + 1, BuilderGraph::bandPassPresetMenuLabel (i), true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::bandPassPresetParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setBandPassPresetByIndex (*n, index);
                                canvas.parent_.updateStatus ("BUILDER - band "
                                                             + BuilderGraph::bandPassPresetDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showBandPassArchitectureDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::bandPassArchitectureIndex (*node);
    const juce::String names[] = { BuilderStrings::bandPassArchIir(), BuilderStrings::bandPassArchFir() };
    juce::PopupMenu menu;
    for (int i = 0; i < BuilderGraph::bandPassArchitectureOptionCount; ++i)
        menu.addItem (i + 1, names[i], true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::bandPassArchitectureParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::bandPassArchitectureIndex (*n) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setBandPassArchitectureByIndex (*n, index);
                                BuilderGraph::syncBandPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - architecture "
                                                             + BuilderGraph::bandPassArchitectureDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showBandPassPhaseDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const bool current = BuilderGraph::bandPassUsesZeroPhase (*node);
    const juce::String names[] = { BuilderStrings::bandPassPhaseCausal(),
                                   BuilderStrings::bandPassPhaseZero() };
    juce::PopupMenu menu;
    for (int i = 0; i < 2; ++i)
        menu.addItem (i + 1, names[i], true, (i == 1) == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::bandPassPhaseParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const bool zeroPhase = (result == 2);
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::bandPassUsesZeroPhase (*n) == zeroPhase)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setBandPassZeroPhase (*n, zeroPhase);
                                BuilderGraph::syncBandPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - phase "
                                                             + BuilderGraph::bandPassPhaseDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

bool BuilderCanvas::Content::handleBandPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto interaction = BuilderGraph::findBandPassParamHit (node, p);
    if (! interaction.valid())
        return false;

    if (interaction.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        if (interaction.paramIndex == BuilderGraph::bandPassPresetParamIndex)
            showBandPassPresetDropdown (node.id);
        else if (interaction.paramIndex == BuilderGraph::bandPassArchitectureParamIndex)
            showBandPassArchitectureDropdown (node.id);
        else if (interaction.paramIndex == BuilderGraph::bandPassPhaseParamIndex)
            showBandPassPhaseDropdown (node.id);
        return true;
    }

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    BuilderGraph::syncBandPassNodeState (*live);

    const bool isNext = (interaction.kind == BuilderGraph::NotchParamHitKind::stepperNext);
    juce::String status = "BUILDER - limit reached";
    bool changed = false;

    if (interaction.paramIndex == BuilderGraph::bandPassLowParamIndex)
    {
        const float before = BuilderGraph::clampedBandPassLowHz (*live);
        BuilderGraph::stepBandPassLowHz (*live, isNext);
        BuilderGraph::syncBandPassNodeState (*live);
        const float after = BuilderGraph::clampedBandPassLowHz (*live);
        if (std::abs (after - before) >= 0.05f)
        {
            status = "BUILDER - low " + juce::String (after, after < 10.0f ? 1 : 0) + " Hz";
            changed = true;
        }
    }
    else if (interaction.paramIndex == BuilderGraph::bandPassHighParamIndex)
    {
        const float before = BuilderGraph::clampedBandPassHighHz (*live);
        BuilderGraph::stepBandPassHighHz (*live, isNext);
        BuilderGraph::syncBandPassNodeState (*live);
        const float after = BuilderGraph::clampedBandPassHighHz (*live);
        if (std::abs (after - before) >= 0.05f)
        {
            status = "BUILDER - high " + juce::String (after, after < 10.0f ? 1 : 0) + " Hz";
            changed = true;
        }
    }
    else if (interaction.paramIndex == BuilderGraph::bandPassOrderParamIndex)
    {
        const int before = BuilderGraph::clampedBandPassFilterOrder (*live);
        BuilderGraph::stepBandPassFilterOrder (*live, isNext);
        BuilderGraph::syncBandPassNodeState (*live);
        const int after = BuilderGraph::clampedBandPassFilterOrder (*live);
        if (after != before)
        {
            status = "BUILDER - order " + juce::String (after);
            changed = true;
        }
    }

    canvas.parent_.updateStatus (status);
    repaint();
    if (changed)
        rerunBuilderPipelineIfCached (live->id);
    return true;
}

void BuilderCanvas::Content::showPolyBandPassCombineDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::polyBandPassCombineIndex (*node);
    juce::PopupMenu menu;
    for (int i = 0; i < BuilderGraph::polyBandPassCombineOptionCount; ++i)
        menu.addItem (i + 1, BuilderGraph::polyBandPassCombineMenuLabel (i), true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::polyBandPassCombineParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::polyBandPassCombineIndex (*n) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setPolyBandPassCombineByIndex (*n, index);
                                BuilderGraph::syncPolyBandPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - combine "
                                                             + BuilderGraph::polyBandPassCombineDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showPolyBandPassArchitectureDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const int current = BuilderGraph::polyBandPassArchitectureIndex (*node);
    const juce::String names[] = { BuilderStrings::polyBandPassArchIir(), BuilderStrings::polyBandPassArchFir() };
    juce::PopupMenu menu;
    for (int i = 0; i < BuilderGraph::polyBandPassArchitectureOptionCount; ++i)
        menu.addItem (i + 1, names[i], true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::polyBandPassArchitectureParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::polyBandPassArchitectureIndex (*n) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setPolyBandPassArchitectureByIndex (*n, index);
                                BuilderGraph::syncPolyBandPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - architecture "
                                                             + BuilderGraph::polyBandPassArchitectureDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showPolyBandPassPhaseDropdown (int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    const bool current = BuilderGraph::polyBandPassUsesZeroPhase (*node);
    const juce::String names[] = { BuilderStrings::polyBandPassPhaseCausal(),
                                   BuilderStrings::polyBandPassPhaseZero() };
    juce::PopupMenu menu;
    for (int i = 0; i < 2; ++i)
        menu.addItem (i + 1, names[i], true, (i == 1) == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraph::polyBandPassPhaseParamIndex, menu,
                        [this, nodeId] (int result)
                        {
                            if (result < 1)
                                return;
                            const bool zeroPhase = (result == 2);
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraph::polyBandPassUsesZeroPhase (*n) == zeroPhase)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraph::setPolyBandPassZeroPhase (*n, zeroPhase);
                                BuilderGraph::syncPolyBandPassNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - phase "
                                                             + BuilderGraph::polyBandPassPhaseDisplayName (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

bool BuilderCanvas::Content::handleCsdParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraph::findCsdParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    juce::String status = "BUILDER - limit reached";
    bool changed = false;

    if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
    {
        BuilderGraph::stepCsdActive (*live);
        status = "BUILDER - CSD " + juce::String (BuilderGraph::csdIsActive (*live) ? "active" : "inactive");
        changed = true;
    }
    else
    {
        const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext);
        if (hit.paramIndex == BuilderGraph::csdLambdaParamIndex)
        {
            const float before = BuilderGraph::clampedCsdLambda (*live);
            BuilderGraph::stepCsdLambda (*live, isNext);
            if (std::abs (BuilderGraph::clampedCsdLambda (*live) - before) > 1.0e-12f)
            {
                status = "BUILDER - CSD lambda " + BuilderGraph::csdLambdaDisplayValue (*live);
                changed = true;
            }
        }
        else if (hit.paramIndex == BuilderGraph::csdSplineOrderParamIndex)
        {
            const int before = BuilderGraph::clampedCsdSplineOrder (*live);
            BuilderGraph::stepCsdSplineOrder (*live, isNext);
            if (BuilderGraph::clampedCsdSplineOrder (*live) != before)
            {
                status = "BUILDER - CSD spline m " + juce::String (BuilderGraph::clampedCsdSplineOrder (*live));
                changed = true;
            }
        }
        else if (hit.paramIndex == BuilderGraph::csdHeadRadiusParamIndex)
        {
            const float before = BuilderGraph::clampedCsdHeadRadiusCm (*live);
            BuilderGraph::stepCsdHeadRadiusCm (*live, isNext);
            if (std::abs (BuilderGraph::clampedCsdHeadRadiusCm (*live) - before) >= 0.05f)
            {
                status = "BUILDER - CSD head R "
                         + juce::String (BuilderGraph::clampedCsdHeadRadiusCm (*live), 1) + " cm";
                changed = true;
            }
        }
    }

    BuilderGraph::syncCsdNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    if (changed)
        rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleCspParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraph::findCspParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    juce::String status = "BUILDER - limit reached";
    bool changed = false;
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);

    if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
    {
        BuilderGraph::stepCspActive (*live);
        status = "BUILDER - CSP " + juce::String (BuilderGraph::cspIsActive (*live) ? "active" : "inactive");
        changed = true;
    }
    else if (hit.paramIndex == BuilderGraph::cspCovarianceParamIndex)
    {
        BuilderGraph::stepCspCovariance (*live, isNext);
        status = "BUILDER - CSP " + BuilderGraph::cspCovarianceDisplayName (*live);
        changed = true;
    }
    else if (hit.paramIndex == BuilderGraph::cspCovEstParamIndex)
    {
        BuilderGraph::stepCspCovEst (*live, isNext);
        status = "BUILDER - CSP " + BuilderGraph::cspCovEstDisplayName (*live);
        changed = true;
    }
    else if (hit.paramIndex == BuilderGraph::cspLabelModeParamIndex)
    {
        BuilderGraph::stepCspLabelMode (*live, isNext);
        status = "BUILDER - CSP " + BuilderGraph::cspLabelModeDisplayName (*live);
        changed = true;
    }
    else if (hit.paramIndex == BuilderGraph::cspCompOrderParamIndex)
    {
        BuilderGraph::stepCspCompOrder (*live, isNext);
        status = "BUILDER - CSP " + BuilderGraph::cspCompOrderDisplayName (*live);
        changed = true;
    }
    else if (hit.paramIndex == BuilderGraph::cspLogParamIndex)
    {
        BuilderGraph::stepCspLogTransform (*live);
        status = "BUILDER - CSP log " + juce::String (BuilderGraph::cspLogTransform (*live) ? "on" : "off");
        changed = true;
    }
    else if (hit.paramIndex == BuilderGraph::cspNormTraceParamIndex)
    {
        BuilderGraph::stepCspNormTrace (*live);
        status = "BUILDER - CSP norm trace "
                 + juce::String (BuilderGraph::cspNormTrace (*live) ? "on" : "off");
        changed = true;
    }
    else if (hit.paramIndex == BuilderGraph::cspNComponentsParamIndex)
    {
        const int before = BuilderGraph::clampedCspNComponents (*live);
        BuilderGraph::stepCspNComponents (*live, isNext);
        if (BuilderGraph::clampedCspNComponents (*live) != before)
        {
            status = "BUILDER - CSP components " + juce::String (BuilderGraph::clampedCspNComponents (*live));
            changed = true;
        }
    }
    else if (hit.paramIndex == BuilderGraph::cspShrinkageParamIndex)
    {
        const float before = BuilderGraph::clampedCspShrinkage (*live);
        BuilderGraph::stepCspShrinkage (*live, isNext);
        if (std::abs (BuilderGraph::clampedCspShrinkage (*live) - before) >= 0.01f)
        {
            status = "BUILDER - CSP shrinkage "
                     + juce::String (BuilderGraph::clampedCspShrinkage (*live), 2);
            changed = true;
        }
    }
    else if (hit.paramIndex == BuilderGraph::cspEpochLenParamIndex)
    {
        const float before = BuilderGraph::clampedCspEpochLenSec (*live);
        BuilderGraph::stepCspEpochLenSec (*live, isNext);
        if (std::abs (BuilderGraph::clampedCspEpochLenSec (*live) - before) >= 0.05f)
        {
            status = "BUILDER - CSP epoch "
                     + juce::String (BuilderGraph::clampedCspEpochLenSec (*live), 2) + " s";
            changed = true;
        }
    }
    else if (hit.paramIndex == BuilderGraph::cspOverlapParamIndex)
    {
        const float before = BuilderGraph::clampedCspOverlapPercent (*live);
        BuilderGraph::stepCspOverlapPercent (*live, isNext);
        if (std::abs (BuilderGraph::clampedCspOverlapPercent (*live) - before) >= 1.0f)
        {
            status = "BUILDER - CSP overlap "
                     + juce::String ((int) std::lround (BuilderGraph::clampedCspOverlapPercent (*live)))
                     + " %";
            changed = true;
        }
    }
    else if (hit.paramIndex == BuilderGraph::cspClassTagsParamIndex)
    {
        if (hit.kind == BuilderGraph::NotchParamHitKind::stepperPrev)
            BuilderGraph::stepCspClassTagA (*live, false);
        else
            BuilderGraph::stepCspClassTagB (*live, true);
        status = "BUILDER - CSP tags " + BuilderGraph::cspClassTagsDisplay (*live);
        changed = true;
    }

    BuilderGraph::syncCspNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    if (changed)
        rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleScatterParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphScatter::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    std::vector<Recording::Channel> channels;
    const int recIdx = graph.recordingIndexUpstreamOfTool (node.id);
    if (const auto* result = canvas.parent_.getBuilderRecordingResult (recIdx))
        channels = result->outputChannels;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphScatter::stepParam (*live, hit.paramIndex, isNext, channels);

    const auto rows = BuilderGraphScatter::paramsRows (*live, channels);
    juce::String status = "BUILDER - Scatter";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphScatter::syncScatterMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleTrialMapParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphTrialMap::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphTrialMap::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphTrialMap::paramsRows (*live);
    juce::String status = "BUILDER - Trial map";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphTrialMap::syncTrialMapMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleEpochingMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphEpochingMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphEpochingMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphEpochingMonitor::paramsRows (*live, &graph);
    juce::String status = "BUILDER - Epochs image";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphEpochingMonitor::syncEpochingMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleAutoRejectLogMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphAutoRejectMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    BuilderGraphAutoRejectMonitor::stepParam (*live, hit.paramIndex, true);

    const auto rows = BuilderGraphAutoRejectMonitor::paramsRows (*live);
    juce::String status = "BUILDER - Reject log";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphAutoRejectMonitor::syncAutoRejectLogMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

void BuilderCanvas::Content::showMneThresholdViewDropdown (const int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr)
        return;

    static const char* views[] = { "Continuous", "Epoch", "Channel" };
    const int current = juce::jlimit (0, 2, (int) std::lround (node->toolInstance.orderLow));

    juce::PopupMenu menu;
    for (int i = 0; i < 3; ++i)
        menu.addItem (i + 1, views[i], true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraphMneThresholdMonitor::thViewParamIndex, menu,
                        [this, nodeId] (const int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if ((int) std::lround (n->toolInstance.orderLow) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraphMneThresholdMonitor::setInspectViewByIndex (*n, index);
                                canvas.parent_.updateStatus ("BUILDER - view " + juce::String (views[index]));
                                canvas.parent_.refreshBuilderMonitorPlots();
                                repaint();
                            }
                        });
}

void BuilderCanvas::Content::showBasicStatsChannelPicker (const int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr || ! BuilderGraphBasicStats::isBasicStatsTtestToolNode (*node))
        return;

    std::vector<juce::String> names;
    const int recIdx = graph.recordingIndexUpstreamOfTool (nodeId);
    if (const auto* result = canvas.parent_.getBuilderRecordingResult (recIdx))
        for (const auto& ch : result->outputChannels)
            names.push_back (ch.name);
    if (names.empty() && recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
        if (const auto* rec = canvas.parent_.recordings[(size_t) recIdx].get())
        {
            const auto& src = rec->originalChannels.empty() ? rec->channels : rec->originalChannels;
            for (const auto& ch : src)
                names.push_back (ch.name);
        }

    juce::PopupMenu menu;
    int itemId = 1;
    for (const auto& n : names)
        menu.addItem (itemId++, n);
    if (names.empty())
        menu.addItem (1, "(no channels — connect EEG upstream)", false);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraphBasicStats::bsChannelParamIndex, menu,
                        [this, nodeId, names] (const int result)
                        {
                            if (result < 1 || result > (int) names.size())
                                return;
                            const auto& picked = names[(size_t) (result - 1)];
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraphBasicStats::setChannelName (*n, picked);
                                BuilderGraphBasicStats::syncBasicStatsTtestNodeState (*n);
                                BuilderGraphBasicStats::clearStatusBanner (*n);
                                canvas.parent_.updateStatus ("BUILDER - stats channel: " + picked);
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showManualInterpolationChannelPicker (const int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr || ! BuilderGraphManualInterpolation::isManualInterpolationToolNode (*node))
        return;

    std::vector<juce::String> names;
    const int recIdx = graph.recordingIndexUpstreamOfTool (nodeId);
    if (const auto* result = canvas.parent_.getBuilderRecordingResult (recIdx))
        for (const auto& ch : result->outputChannels)
            names.push_back (ch.name);
    if (names.empty() && recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
        if (const auto* rec = canvas.parent_.recordings[(size_t) recIdx].get())
        {
            const auto& src = rec->originalChannels.empty() ? rec->channels : rec->originalChannels;
            for (const auto& ch : src)
                names.push_back (ch.name);
        }

    juce::PopupMenu menu;
    int itemId = 1;
    for (const auto& n : names)
        menu.addItem (itemId++, n, true, BuilderGraphManualInterpolation::isBadChannel (*node, n));
    if (names.empty())
        menu.addItem (1, "(no channels — connect EEG upstream)", false);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraphManualInterpolation::miBadChannelsParamIndex, menu,
                        [this, nodeId, names] (const int result)
                        {
                            if (result < 1 || result > (int) names.size())
                                return;
                            const auto& picked = names[(size_t) (result - 1)];
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraphManualInterpolation::toggleBadChannel (*n, picked);
                                BuilderGraphManualInterpolation::syncManualInterpolationNodeState (*n);
                                BuilderGraphManualInterpolation::clearStatusBanner (*n);
                                canvas.parent_.updateStatus ("BUILDER - bad channels "
                                                             + BuilderGraphManualInterpolation::badChannelsDisplaySummary (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showDropChannelsPicker (const int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr || ! BuilderGraphDropChannels::isDropChannelsToolNode (*node))
        return;

    std::vector<juce::String> names;
    const int recIdx = graph.recordingIndexUpstreamOfTool (nodeId);
    if (const auto* result = canvas.parent_.getBuilderRecordingResult (recIdx))
        for (const auto& ch : result->outputChannels)
            names.push_back (ch.name);
    if (names.empty() && recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
        if (const auto* rec = canvas.parent_.recordings[(size_t) recIdx].get())
        {
            const auto& src = rec->originalChannels.empty() ? rec->channels : rec->originalChannels;
            for (const auto& ch : src)
                names.push_back (ch.name);
        }

    juce::PopupMenu menu;
    int itemId = 1;
    for (const auto& n : names)
        menu.addItem (itemId++, n, true, BuilderGraphDropChannels::isChannelDropped (*node, n));
    if (names.empty())
        menu.addItem (1, "(no channels — connect EEG upstream)", false);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraphDropChannels::dcChannelsParamIndex, menu,
                        [this, nodeId, names] (const int result)
                        {
                            if (result < 1 || result > (int) names.size())
                                return;
                            const auto& picked = names[(size_t) (result - 1)];
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraphDropChannels::toggleDroppedChannel (*n, picked);
                                BuilderGraphDropChannels::syncDropChannelsNodeState (*n);
                                BuilderGraphDropChannels::clearStatusBanner (*n);
                                canvas.parent_.updateStatus ("BUILDER - channels "
                                                             + BuilderGraphDropChannels::channelsDisplaySummary (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

void BuilderCanvas::Content::showMneThresholdTargetDropdown (const int nodeId)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* node = graph.findNode (nodeId);
    if (node == nullptr || ! BuilderGraphReject::isMneThresholdRejectToolNode (*node))
        return;

    const int current = BuilderGraphReject::thresholdTargetIndex (*node);
    const juce::String labels[] = { "Epochs", "Continuous (Raw)" };

    juce::PopupMenu menu;
    for (int i = 0; i < 2; ++i)
        menu.addItem (i + 1, labels[i], true, i == current);

    BuilderParamUi::showPopupMenuForNodeParam (*this, *node, BuilderGraphReject::mneThresholdTargetParamIndex, menu,
                        [this, nodeId] (const int result)
                        {
                            if (result < 1)
                                return;
                            const int index = result - 1;
                            auto& g = canvas.parent_.builderGraph_;
                            if (auto* n = g.findNode (nodeId))
                            {
                                if (BuilderGraphReject::thresholdTargetIndex (*n) == index)
                                    return;
                                canvas.parent_.pushBuilderCanvasStateForUndo();
                                BuilderGraphReject::setThresholdTargetByIndex (*n, index);
                                BuilderGraphReject::syncMneThresholdNodeState (*n);
                                canvas.parent_.updateStatus ("BUILDER - target "
                                                             + BuilderGraphReject::thresholdTargetDisplay (*n));
                                repaint();
                                rerunBuilderPipelineIfCached (nodeId);
                            }
                        });
}

bool BuilderCanvas::Content::handleMneThresholdMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphMneThresholdMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
        && hit.paramIndex == BuilderGraphMneThresholdMonitor::thViewParamIndex)
    {
        showMneThresholdViewDropdown (node.id);
        return true;
    }

    BuilderThresholdMonitorData monData;
    if (live->viewInputFromNodeId >= 0)
        if (const auto* src = graph.findNode (live->viewInputFromNodeId))
            if (src->rejectThresholdMonitorJsonPath.isNotEmpty())
                monData = BuilderThresholdMonitorData::fromJsonFile (
                    juce::File (src->rejectThresholdMonitorJsonPath));

    canvas.parent_.pushBuilderCanvasStateForUndo();
    const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
    BuilderGraphMneThresholdMonitor::stepParam (*live, hit.paramIndex, isNext, monData.valid ? &monData : nullptr);

    const auto rows = BuilderGraphMneThresholdMonitor::paramsRows (*live, monData.valid ? &monData : nullptr);
    juce::String status = "BUILDER - MNE threshold view";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphMneThresholdMonitor::syncMneThresholdMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handleAveragingJointMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphAveragingMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
    BuilderGraphAveragingMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphAveragingMonitor::paramsRows (*live);
    juce::String status = "BUILDER - averaging joint";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphAveragingMonitor::syncAveragingJointMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handleChannelMathJointMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphChannelMathMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
    BuilderGraphChannelMathMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphChannelMathMonitor::paramsRows (*live);
    juce::String status = "BUILDER - channel math joint";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphChannelMathMonitor::syncChannelMathJointMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handlePsdWelchMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphPsdWelchMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
    BuilderGraphPsdWelchMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphPsdWelchMonitor::paramsRows (*live);
    juce::String status = "BUILDER - PSD Welch";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphPsdWelchMonitor::syncPsdWelchPlotMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handleMorletTfrMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphMorletTfrMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
    {
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }

    canvas.parent_.pushBuilderCanvasStateForUndo();
    const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext
                        || hit.kind == BuilderGraph::NotchParamHitKind::dropdown;
    BuilderGraphMorletTfrMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphMorletTfrMonitor::paramsRows (*live);
    juce::String status = "BUILDER - Morlet TFR";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphMorletTfrMonitor::syncMorletTfrHeatmapMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handleDatasetParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphDataset::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    if (hit.kind != BuilderGraph::NotchParamHitKind::dropdown)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
    {
        repaint();
        return true;
    }

    return true;
}

bool BuilderCanvas::Content::handleConcatenateMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphConcatenateMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphConcatenateMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphConcatenateMonitor::paramsRows (*live);
    juce::String status = "BUILDER - Concatenate Monitor";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphConcatenateMonitor::syncConcatenateSummaryMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleDropChannelsMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphDropChannelsMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphDropChannelsMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphDropChannelsMonitor::paramsRows (*live);
    juce::String status = "BUILDER - Drop Channels Monitor";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphDropChannelsMonitor::syncDropChannelsSummaryMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleResampleMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphResampleMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
    {
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }

    canvas.parent_.pushBuilderCanvasStateForUndo();
    const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext
                        || hit.kind == BuilderGraph::NotchParamHitKind::dropdown;
    BuilderGraphResampleMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphResampleMonitor::paramsRows (*live);
    juce::String status = "BUILDER - Resampling";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphResampleMonitor::syncResampleSummaryMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handleErpParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphErp::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphErp::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphErp::paramsRows (*live);
    juce::String status = "BUILDER - ERP";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphErp::syncErpMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleViewerInspectMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphViewerInspectMonitor::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))
    {
        canvas.parent_.refreshBuilderMonitorPlots();
        repaint();
        return true;
    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext
                         || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphViewerInspectMonitor::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphViewerInspectMonitor::paramsRows (*live);
    juce::String status = "BUILDER - ";
    status += BuilderGraphViewerInspect::isTopoInspectMonitor (node) ? "Topo" : "PSD";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;
    status += " (Run to refresh plot)";

    canvas.parent_.updateStatus (status);
    canvas.parent_.refreshBuilderMonitorPlots();
    repaint();
    return true;
}

bool BuilderCanvas::Content::handlePsdParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    if (BuilderGraphViewerInspect::isDualPortInspectMonitor (node))
        return false;

    const auto hit = BuilderGraphPsd::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    BuilderGraphPsd::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphPsd::paramsRows (*live);
    juce::String status = "BUILDER - PSD";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphPsd::syncPsdMonitorNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleIcaParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraphIca::findParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown

        && BuilderParamUi::showCardParamDropdownMenu (*this, graph, node.id, hit.paramIndex))

    {

        repaint();

        return true;

    }

    const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext

                             || hit.kind == BuilderGraph::NotchParamHitKind::dropdown);
    const bool isToggle = (hit.kind == BuilderGraph::NotchParamHitKind::toggle);
    juce::ignoreUnused (isToggle);

    BuilderGraphIca::stepParam (*live, hit.paramIndex, isNext);

    const auto rows = BuilderGraphIca::paramsRows (*live);
    juce::String status = "BUILDER - ICA";
    if (hit.paramIndex >= 0 && hit.paramIndex < (int) rows.size())
        status += " " + rows[(size_t) hit.paramIndex].first + " " + rows[(size_t) hit.paramIndex].second;

    BuilderGraphIca::syncIcaNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleCarParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto hit = BuilderGraph::findCarParamHit (node, p);
    if (! hit.valid())
        return false;

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    juce::String status = "BUILDER - limit reached";
    bool changed = false;

    if (hit.kind == BuilderGraph::NotchParamHitKind::toggle)
    {
        if (hit.paramIndex == BuilderGraph::carActiveParamIndex)
        {
            BuilderGraph::stepCarActive (*live);
            status = "BUILDER - CAR " + juce::String (BuilderGraph::carIsActive (*live) ? "active" : "inactive");
            changed = true;
        }
        else if (hit.paramIndex == BuilderGraph::carIncludeExcludedParamIndex)
        {
            BuilderGraph::stepCarIncludeExcludedInMean (*live);
            status = "BUILDER - CAR mean "
                     + juce::String (BuilderGraph::carIncludesExcludedInMean (*live) ? "includes excluded"
                                                                                    : "active channels only");
            changed = true;
        }
    }
    else
    {
        const bool isNext = (hit.kind == BuilderGraph::NotchParamHitKind::stepperNext);
        if (hit.paramIndex == BuilderGraph::carMinChannelsParamIndex)
        {
            const int before = BuilderGraph::clampedCarMinChannels (*live);
            BuilderGraph::stepCarMinChannels (*live, isNext);
            const int after = BuilderGraph::clampedCarMinChannels (*live);
            if (after != before)
            {
                status = "BUILDER - CAR min channels " + juce::String (after);
                changed = true;
            }
        }
    }

    BuilderGraph::syncCarNodeState (*live);
    canvas.parent_.updateStatus (status);
    repaint();
    if (changed)
        rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handlePolyBandPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);

    for (int row = 0; row < BuilderGraph::polyBandPassEegBandCount; ++row)
    {
        const auto rowHit = BuilderGraph::findPolyBandPassBandRowHit (node, row, p);
        if (! rowHit.valid())
            continue;

        if (live == nullptr)
            return true;

        canvas.parent_.pushBuilderCanvasStateForUndo();
        juce::String status = "BUILDER - limit reached";
        bool changed = false;

        if (rowHit.kind == BuilderGraph::PolyBandPassRowHitKind::toggle)
        {
            BuilderGraph::stepPolyBandPassBandEnabled (*live, rowHit.bandIndex);
            BuilderGraph::syncPolyBandPassNodeState (*live);
            status = "BUILDER - " + BuilderGraph::polyBandPassBandsSummary (*live);
            changed = true;
        }
        else
        {
            const auto stepBounds = rowHit.kind == BuilderGraph::PolyBandPassRowHitKind::highStepper
                                        ? BuilderGraph::polyBandPassRowHighStepperBounds (node, row)
                                        : BuilderGraph::polyBandPassRowLowStepperBounds (node, row);
            const bool isNext = BuilderGraph::polyBandPassStepperClickIsNext (stepBounds, p);

            if (rowHit.kind == BuilderGraph::PolyBandPassRowHitKind::lowStepper)
            {
                const float before = BuilderGraph::clampedPolyBandPassLowHz (*live, rowHit.bandIndex);
                BuilderGraph::stepPolyBandPassLowHz (*live, rowHit.bandIndex, isNext);
                BuilderGraph::syncPolyBandPassNodeState (*live);
                const float after = BuilderGraph::clampedPolyBandPassLowHz (*live, rowHit.bandIndex);
                if (std::abs (after - before) >= 0.05f)
                {
                    status = "BUILDER - " + BuilderGraph::polyBandPassBandRowLabel (rowHit.bandIndex)
                             + " low " + juce::String (after, after < 10.0f ? 1 : 0) + " Hz";
                    changed = true;
                }
            }
            else if (rowHit.kind == BuilderGraph::PolyBandPassRowHitKind::highStepper)
            {
                const float before = BuilderGraph::clampedPolyBandPassHighHz (*live, rowHit.bandIndex);
                BuilderGraph::stepPolyBandPassHighHz (*live, rowHit.bandIndex, isNext);
                BuilderGraph::syncPolyBandPassNodeState (*live);
                const float after = BuilderGraph::clampedPolyBandPassHighHz (*live, rowHit.bandIndex);
                if (std::abs (after - before) >= 0.05f)
                {
                    status = "BUILDER - " + BuilderGraph::polyBandPassBandRowLabel (rowHit.bandIndex)
                             + " high " + juce::String (after, after < 10.0f ? 1 : 0) + " Hz";
                    changed = true;
                }
            }
        }

        canvas.parent_.updateStatus (status);
        repaint();
        if (changed)
            rerunBuilderPipelineIfCached (live->id);
        return true;
    }

    const auto interaction = BuilderGraph::findPolyBandPassParamHit (node, p);
    if (! interaction.valid())
        return false;

    if (interaction.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        if (interaction.paramIndex == BuilderGraph::polyBandPassCombineParamIndex)
            showPolyBandPassCombineDropdown (node.id);
        else if (interaction.paramIndex == BuilderGraph::polyBandPassArchitectureParamIndex)
            showPolyBandPassArchitectureDropdown (node.id);
        else if (interaction.paramIndex == BuilderGraph::polyBandPassPhaseParamIndex)
            showPolyBandPassPhaseDropdown (node.id);
        return true;
    }

    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    BuilderGraph::syncPolyBandPassNodeState (*live);

    const bool isNext = (interaction.kind == BuilderGraph::NotchParamHitKind::stepperNext);
    juce::String status = "BUILDER - limit reached";
    bool changed = false;

    if (interaction.paramIndex == BuilderGraph::polyBandPassOrderParamIndex)
    {
        const int before = BuilderGraph::clampedPolyBandPassFilterOrder (*live);
        BuilderGraph::stepPolyBandPassFilterOrder (*live, isNext);
        BuilderGraph::syncPolyBandPassNodeState (*live);
        const int after = BuilderGraph::clampedPolyBandPassFilterOrder (*live);
        if (after != before)
        {
            status = "BUILDER - order " + juce::String (after);
            changed = true;
        }
    }

    canvas.parent_.updateStatus (status);
    repaint();
    if (changed)
        rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleHighPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p)
{
    const auto interaction = BuilderGraph::findHighPassParamHit (node, p);
    if (! interaction.valid())
        return false;

    if (interaction.kind == BuilderGraph::NotchParamHitKind::dropdown)
    {
        if (interaction.paramIndex == BuilderGraph::highPassArchitectureParamIndex)
            showHighPassArchitectureDropdown (node.id);
        else if (interaction.paramIndex == BuilderGraph::highPassPhaseParamIndex)
            showHighPassPhaseDropdown (node.id);
        return true;
    }

    auto& graph = canvas.parent_.builderGraph_;
    auto* live = graph.findNode (node.id);
    if (live == nullptr)
        return true;

    canvas.parent_.pushBuilderCanvasStateForUndo();
    BuilderGraph::syncHighPassNodeState (*live);

    const bool isNext = (interaction.kind == BuilderGraph::NotchParamHitKind::stepperNext);
    juce::String status = "BUILDER - limit reached";
    bool changed = false;

    if (interaction.paramIndex == BuilderGraph::highPassFcParamIndex)
    {
        const float before = BuilderGraph::clampedHighPassFcHz (*live);
        BuilderGraph::stepHighPassFc (*live, isNext);
        BuilderGraph::syncHighPassNodeState (*live);
        const float after = BuilderGraph::clampedHighPassFcHz (*live);
        if (std::abs (after - before) >= BuilderGraph::highPassFcStepHz * 0.25f)
        {
            status = "BUILDER - fc " + juce::String (after, 2) + " Hz";
            changed = true;
        }
    }
    else if (interaction.paramIndex == BuilderGraph::highPassOrderParamIndex)
    {
        const int before = BuilderGraph::clampedHighPassFilterOrder (*live);
        BuilderGraph::stepHighPassFilterOrder (*live, isNext);
        BuilderGraph::syncHighPassNodeState (*live);
        const int after = BuilderGraph::clampedHighPassFilterOrder (*live);
        if (after != before)
        {
            status = "BUILDER - order " + juce::String (after);
            changed = true;
        }
    }
    else if (interaction.paramIndex == BuilderGraph::highPassTransitionBwParamIndex)
    {
        const float before = BuilderGraph::clampedHighPassTransitionBwHz (*live);
        BuilderGraph::stepHighPassTransitionBw (*live, isNext);
        BuilderGraph::syncHighPassNodeState (*live);
        const float after = BuilderGraph::clampedHighPassTransitionBwHz (*live);
        if (std::abs (after - before) >= BuilderGraph::highPassTransitionBwStepHz * 0.25f)
        {
            status = "BUILDER - transition band " + juce::String (after, 2) + " Hz";
            changed = true;
        }
    }

    canvas.parent_.updateStatus (status);
    repaint();
    if (changed)
        rerunBuilderPipelineIfCached (live->id);
    return true;
}

bool BuilderCanvas::Content::handleLatencyShifterParamClick (juce::Point<int> p)
{
    auto& graph = canvas.parent_.builderGraph_;
    for (auto it = graph.getNodes().rbegin(); it != graph.getNodes().rend(); ++it)
    {
        if (it->bypassed || ! BuilderGraph::isLatencyShifterToolNode (*it))
            continue;

        const auto hit = BuilderGraphLatencyShifter::findParamHit (*it, p);
        if (! hit.valid())
            continue;

        if (auto* live = graph.findNode (it->id))
        {
            const int recIdx = graph.recordingIndexUpstreamOfTool (live->id);
            std::vector<Recording::Marker> markers;
            if (recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
                if (const auto* rec = canvas.parent_.recordings[(size_t) recIdx].get())
                    markers = canvas.parent_.builderMarkersForRecording (recIdx);

            if (BuilderGraphLatencyShifter::paramIsVisualizeButton (hit.paramIndex))
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                BuilderGraphLatencyShifter::toggleVisualize (*live);
                canvas.parent_.refreshBuilderMonitorPlots();
                canvas.parent_.builderCanvas.repaint();
                return true;
            }

            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderParamUi::showCardParamDropdownMenu (*this, graph, live->id, hit.paramIndex))
            {
                canvas.parent_.builderCanvas.repaint();
                return true;
            }

            canvas.parent_.pushBuilderCanvasStateForUndo();
            const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext
                                || hit.kind == BuilderGraph::NotchParamHitKind::dropdown;
            BuilderGraphLatencyShifter::stepParam (*live, hit.paramIndex, isNext, markers);
            live->latencyShifterSanityBeforeMarkersJson.clear();
            canvas.parent_.refreshBuilderMonitorPlots();
            canvas.parent_.builderCanvas.repaint();
            rerunBuilderPipelineIfCached (live->id);
        }
        return true;
    }
    return false;
}

bool BuilderCanvas::Content::handleEventMapperParamClick (juce::Point<int> p)
{
    auto& graph = canvas.parent_.builderGraph_;
    for (auto it = graph.getNodes().rbegin(); it != graph.getNodes().rend(); ++it)
    {
        if (it->bypassed || ! BuilderGraph::isEventMapperToolNode (*it))
            continue;

        const auto hit = BuilderGraphEventMapper::findParamHit (*it, p);
        if (! hit.valid())
            continue;

        if (BuilderGraphEventMapper::paramIsUnmappedToggle (hit.paramIndex))
        {
            if (auto* live = graph.findNode (it->id))
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                BuilderGraphEventMapper::stepUnmappedAction (*live);
                canvas.parent_.refreshBuilderMonitorPlots();
                canvas.parent_.builderCanvas.repaint();
            }
            return true;
        }

        if (BuilderGraphEventMapper::paramIsEditButton (hit.paramIndex))
        {
            canvas.parent_.openEventMapperEditorForNode (it->id);
            return true;
        }

        if (BuilderGraphEventMapper::paramIsVisualizeButton (hit.paramIndex))
        {
            if (auto* live = graph.findNode (it->id))
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                const bool opening = ! BuilderGraphEventMapper::visualizeOpen (*live);
                BuilderGraphEventMapper::toggleVisualize (*live);
                if (opening)
                {
                    const int recIdx = graph.recordingIndexUpstreamOfTool (live->id);
                    if (recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
                        if (const auto* rec = canvas.parent_.recordings[(size_t) recIdx].get())
                            BuilderGraphEventMapper::setSanityBeforeMarkers (*live, rec->markers);
                }
                canvas.parent_.refreshBuilderMonitorPlots();
                canvas.parent_.builderCanvas.repaint();
            }
            return true;
        }
    }
    return false;
}

bool BuilderCanvas::Content::handleRejectParamClick (juce::Point<int> p)
{
    auto& graph = canvas.parent_.builderGraph_;
    for (auto it = graph.getNodes().rbegin(); it != graph.getNodes().rend(); ++it)
    {
        if (it->bypassed || ! BuilderGraphReject::isRejectPipelineToolNode (*it))
            continue;

        const auto hit = BuilderGraphReject::findParamHit (*it, p);
        if (! hit.valid())
            continue;

        if (auto* live = graph.findNode (it->id))
        {
            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderGraphExportData::isExportDataToolNode (*live)
                && BuilderGraphExportData::paramIsBrowseButton (hit.paramIndex))
            {
                canvas.parent_.chooseExportDataOutputPath (live->id);
                return true;
            }
            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderGraphReject::isMneThresholdRejectToolNode (*live)
                && hit.paramIndex == BuilderGraphReject::mneThresholdTargetParamIndex)
            {
                showMneThresholdTargetDropdown (live->id);
                return true;
            }
            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderGraphBasicStats::isBasicStatsTtestToolNode (*live)
                && hit.paramIndex == BuilderGraphBasicStats::bsChannelParamIndex)
            {
                showBasicStatsChannelPicker (live->id);
                return true;
            }
            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderGraphManualInterpolation::isManualInterpolationToolNode (*live)
                && hit.paramIndex == BuilderGraphManualInterpolation::miBadChannelsParamIndex)
            {
                showManualInterpolationChannelPicker (live->id);
                return true;
            }
            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderGraphDropChannels::isDropChannelsToolNode (*live)
                && hit.paramIndex == BuilderGraphDropChannels::dcChannelsParamIndex)
            {
                showDropChannelsPicker (live->id);
                return true;
            }

            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderGraphDropChannels::isDropChannelsToolNode (*live)
                && hit.paramIndex == BuilderGraphDropChannels::dcPresetParamIndex)
            {
                if (BuilderParamUi::showCardParamDropdownMenu (*this, graph, live->id, hit.paramIndex))
                {
                    std::vector<juce::String> chNames;
                    const int recIdx = graph.recordingIndexUpstreamOfTool (live->id);
                    if (const auto* result = canvas.parent_.getBuilderRecordingResult (recIdx))
                        for (const auto& ch : result->outputChannels)
                            chNames.push_back (ch.name);
                    if (chNames.empty() && recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
                        if (const auto* rec = canvas.parent_.recordings[(size_t) recIdx].get())
                        {
                            const auto& src = rec->originalChannels.empty() ? rec->channels : rec->originalChannels;
                            for (const auto& ch : src)
                                chNames.push_back (ch.name);
                        }
                    BuilderGraphDropChannels::applyPreset (
                        *live, BuilderGraphDropChannels::presetIndex (*live), chNames);
                    canvas.parent_.refreshBuilderMonitorPlots();
                    canvas.parent_.builderCanvas.repaint();
                    rerunBuilderPipelineIfCached (live->id);
                    return true;
                }
            }

            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
            {
                if (BuilderParamUi::showCardParamDropdownMenu (*this, graph, live->id, hit.paramIndex))
                {
                    canvas.parent_.refreshBuilderMonitorPlots();
                    canvas.parent_.builderCanvas.repaint();
                    rerunBuilderPipelineIfCached (live->id);
                    return true;
                }
            }

            canvas.parent_.pushBuilderCanvasStateForUndo();
            const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext;
            BuilderGraphReject::stepParam (*live, hit.paramIndex, isNext);
            if (BuilderGraphDropChannels::isDropChannelsToolNode (*live)
                && hit.paramIndex == BuilderGraphDropChannels::dcPresetParamIndex)
            {
                std::vector<juce::String> chNames;
                const int recIdx = graph.recordingIndexUpstreamOfTool (live->id);
                if (const auto* result = canvas.parent_.getBuilderRecordingResult (recIdx))
                    for (const auto& ch : result->outputChannels)
                        chNames.push_back (ch.name);
                if (chNames.empty() && recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
                    if (const auto* rec = canvas.parent_.recordings[(size_t) recIdx].get())
                    {
                        const auto& src = rec->originalChannels.empty() ? rec->channels : rec->originalChannels;
                        for (const auto& ch : src)
                            chNames.push_back (ch.name);
                    }
                BuilderGraphDropChannels::applyPreset (
                    *live, BuilderGraphDropChannels::presetIndex (*live), chNames);
            }
            BuilderGraphReject::clearStatusBanner (*live);
            canvas.parent_.refreshBuilderMonitorPlots();
            canvas.parent_.builderCanvas.repaint();
            rerunBuilderPipelineIfCached (live->id);
        }
        return true;
    }
    return false;
}

bool BuilderCanvas::Content::handleBehavioralLinkerParamClick (juce::Point<int> p)
{
    auto& graph = canvas.parent_.builderGraph_;
    for (auto it = graph.getNodes().rbegin(); it != graph.getNodes().rend(); ++it)
    {
        if (it->bypassed || ! BuilderGraph::isBehavioralLinkerToolNode (*it))
            continue;

        const auto hit = BuilderGraphBehavioralLinker::findParamHit (*it, p);
        if (! hit.valid())
            continue;

        if (auto* live = graph.findNode (it->id))
        {
            const int recIdx = graph.recordingIndexUpstreamOfTool (live->id);
            std::vector<Recording::Marker> markers;
            if (recIdx >= 0 && recIdx < (int) canvas.parent_.recordings.size())
                markers = canvas.parent_.builderMarkersForRecording (recIdx);

            if (BuilderGraphBehavioralLinker::paramIsPreviewButton (hit.paramIndex))
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                const bool opening = ! BuilderGraphBehavioralLinker::visualizeOpen (*live);
                BuilderGraphBehavioralLinker::toggleVisualize (*live);
                if (opening)
                    BuilderGraphBehavioralLinker::setSanityBeforeMarkers (*live, markers);
                canvas.parent_.refreshBuilderMonitorPlots();
                canvas.parent_.builderCanvas.repaint();
                return true;
            }

            if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown
                && BuilderParamUi::showCardParamDropdownMenu (*this, graph, live->id, hit.paramIndex))
            {
                canvas.parent_.builderCanvas.repaint();
                return true;
            }

            canvas.parent_.pushBuilderCanvasStateForUndo();
            const bool isNext = hit.kind == BuilderGraph::NotchParamHitKind::stepperNext
                                || hit.kind == BuilderGraph::NotchParamHitKind::dropdown;
            BuilderGraphBehavioralLinker::stepParam (*live, hit.paramIndex, isNext, markers);
            if (live->behavioralLinkerWindowMinMs > live->behavioralLinkerWindowMaxMs)
                std::swap (live->behavioralLinkerWindowMinMs, live->behavioralLinkerWindowMaxMs);
            live->behavioralLinkerSanityBeforeMarkersJson.clear();
            live->behavioralLinkerLastCreatedCount = -1;
            canvas.parent_.refreshBuilderMonitorPlots();
            canvas.parent_.builderCanvas.repaint();
            rerunBuilderPipelineIfCached (live->id);
        }
        return true;
    }
    return false;
}

bool BuilderCanvas::Content::handleEventsReadParamClick (juce::Point<int> p)
{
    auto& graph = canvas.parent_.builderGraph_;
    for (auto it = graph.getNodes().rbegin(); it != graph.getNodes().rend(); ++it)
    {
        if (it->bypassed || ! BuilderGraph::isEventsReadToolNode (*it))
            continue;

        const auto hit = BuilderGraphEvents::findParamHit (*it, p);
        if (! hit.valid() || ! BuilderGraphEvents::paramIsImportButton (hit.paramIndex))
            continue;

        canvas.parent_.importExternalMarkersForEventsNode (it->id);
        return true;
    }
    return false;
}

bool BuilderCanvas::Content::handleNotchParamClick (juce::Point<int> p)
{
    auto& graph = canvas.parent_.builderGraph_;
    for (auto it = graph.getNodes().rbegin(); it != graph.getNodes().rend(); ++it)
    {
        if (it->bypassed)
            continue;

        if (it->kind == BuilderGraph::NodeKind::dataset)
        {
            if (handleDatasetParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isEventsReadToolNode (*it))
        {
            if (handleEventsReadParamClick (p))
                return true;
            continue;
        }

        if (BuilderGraph::isEventMapperToolNode (*it))
        {
            if (handleEventMapperParamClick (p))
                return true;
            continue;
        }

        if (BuilderGraph::isLatencyShifterToolNode (*it))
        {
            if (handleLatencyShifterParamClick (p))
                return true;
            continue;
        }

        if (BuilderGraph::isBehavioralLinkerToolNode (*it))
        {
            if (handleBehavioralLinkerParamClick (p))
                return true;
            continue;
        }

        if (BuilderGraphReject::isRejectPipelineToolNode (*it))
        {
            if (handleRejectParamClick (p))
                return true;
            continue;
        }

        if (BuilderGraph::isConfusionMatrixMonitorToolNode (*it))
        {
            if (handleConfusionMatrixMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (*it))
        {
            if (handleGraphStructureViewerParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*it))
        {
            if (handleAutoencoderParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphReconMonitor::isSignalReconstructionMonitorToolNode (*it))
        {
            if (handleReconMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphLatentExplorer::isLatentSpaceExplorerToolNode (*it))
        {
            if (handleLatentExplorerParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*it))
        {
            const auto hit = BuilderGraphDomainSplitter::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphDomainSplitter::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                {
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                }
                else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphDomainSplitter::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphTransferLearning::isTransferLearningArchitectureToolNode (*it))
        {
            const auto hit = BuilderGraphTransferLearning::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphTransferLearning::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphDomainAlignmentMonitor::isDomainAlignmentMonitorToolNode (*it))
        {
            const auto hit = BuilderGraphDomainAlignmentMonitor::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphDomainAlignmentMonitor::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (*it))
        {
            const auto hit = BuilderGraphGenerativeArchitecture::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphGenerativeArchitecture::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphGenerativeArchitecture::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (*it))
        {
            const auto hit = BuilderGraphAdversarialFit::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::slider)
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                svmSliderDragNodeId_ = it->id;
                svmSliderDragParamIndex_ = hit.paramIndex;
                const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                if (sliderR.getWidth() > 4)
                {
                    const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                    BuilderGraphAdversarialFit::setSliderFromNormalised (*live, hit.paramIndex, t);
                }
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*it))
        {
            const auto hit = BuilderGraphSyntheticInjector::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphSyntheticInjector::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else
                    BuilderGraphSyntheticInjector::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphSyntheticInspector::isSyntheticInspectorToolNode (*it))
        {
            const auto hit = BuilderGraphSyntheticInspector::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphSyntheticInspector::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (*it))
        {
            const auto hit = BuilderGraphFilterBankExtractor::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                if (hit.kind == BuilderGraph::NotchParamHitKind::textField)
                {
                    beginParamTextEdit (it->id, hit.paramIndex);
                    return true;
                }
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphFilterBankExtractor::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphFilterBankExtractor::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*it))
        {
            const auto hit = BuilderGraphFbcspClassifier::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphFbcspClassifier::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphFbcspClassifier::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphFbcspSelectionViewer::isFbcspSelectionViewerToolNode (*it))
        {
            const auto hit = BuilderGraphFbcspSelectionViewer::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphFbcspSelectionViewer::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (*it))
        {
            const auto hit = BuilderGraphXdawnSpatialFilter::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphXdawnSpatialFilter::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphXdawnSpatialFilter::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphXdawnClassifier::isXdawnClassifierToolNode (*it))
        {
            const auto hit = BuilderGraphXdawnClassifier::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphXdawnClassifier::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphXdawnErpViewer::isXdawnErpViewerToolNode (*it))
        {
            const auto hit = BuilderGraphXdawnErpViewer::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphXdawnErpViewer::stepParam (*live, hit.paramIndex, true);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (*it))
        {
            const auto hit = BuilderGraphSpikeEncoder::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphSpikeEncoder::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphSpikeEncoder::stepParam (*live, hit.paramIndex, hit.kind != BuilderGraph::NotchParamHitKind::toggle);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphSnn::isSnnArchitectureToolNode (*it))
        {
            const auto hit = BuilderGraphSnn::findParamHit (*it, p);
            if (hit.valid() && hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
            {
                BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                canvas.parent_.pushBuilderCanvasStateForUndo();
                repaint();
                return true;
            }
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::slider)
                {
                    svmSliderDragNodeId_ = it->id;
                    svmSliderDragParamIndex_ = hit.paramIndex;
                    const auto sliderR = BuilderGraph::paramControlBounds (*live, hit.paramIndex);
                    if (sliderR.getWidth() > 4)
                    {
                        const float t = (float) (p.x - sliderR.getX()) / (float) sliderR.getWidth();
                        BuilderGraphSnn::setSliderFromNormalised (*live, hit.paramIndex, t);
                    }
                }
                else
                    BuilderGraphSnn::stepParam (*live, hit.paramIndex, hit.kind != BuilderGraph::NotchParamHitKind::toggle);
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphSnnRasterMonitor::isSnnRasterMonitorToolNode (*it))
        {
            const auto hit = BuilderGraphSnnRasterMonitor::findParamHit (*it, p);
            if (auto* live = canvas.parent_.builderGraph_.findNode (it->id); hit.valid())
            {
                canvas.parent_.pushBuilderCanvasStateForUndo();
                if (hit.kind == BuilderGraph::NotchParamHitKind::dropdown)
                    BuilderParamUi::showCardParamDropdownMenu (*this, canvas.parent_.builderGraph_, it->id, hit.paramIndex);
                else
                    BuilderGraphSnnRasterMonitor::stepParam (*live, hit.paramIndex, true);
                canvas.parent_.refreshBuilderMonitorPlots();
                repaint();
                return true;
            }
            continue;
        }

        if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*it))
        {
            if (handleMlModelInspectorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (*it))
        {
            if (handleFcMatrixMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphRocAucMonitor::isRocAucMonitorToolNode (*it))
        {
            if (handleRocAucMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphMl::isMlPipelineNode (*it)
            || BuilderCardRenderer::nodeUsesManifestParams (*it)
            || BuilderGraphDl::isDlPipelineNode (*it)
            || BuilderGraphDl::isDlHistoryMonitorToolNode (*it)
            || BuilderGraphEegNet::isEegNetToolNode (*it)
            || BuilderGraphDeepConvNet::isDeepConvNetToolNode (*it)
            || BuilderGraphShallowConvNet::isShallowConvNetToolNode (*it)
            || BuilderGraphEegTcNet::isEegTcNetToolNode (*it)
            || BuilderGraphEegConformer::isEegConformerToolNode (*it)
            || BuilderGraphTSCeption::isTSCeptionToolNode (*it)
            || BuilderGraphEegTransformer::isEegTransformerToolNode (*it)
            || BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*it)
            || BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (*it)
            || BuilderGraphSnn::isSnnArchitectureToolNode (*it))
        {
            if (handleMlParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphSvm::isSvmToolNode (*it))
        {
            if (handleSvmParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphRiemannManifold::isRiemannManifoldMonitorToolNode (*it))
        {
            if (handleRiemannManifoldParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphRiemann::isRiemannClassifierToolNode (*it))
        {
            if (handleRiemannParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isCarToolNode (*it))
        {
            if (handleCarParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isCsdToolNode (*it))
        {
            if (handleCsdParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isCspToolNode (*it))
        {
            if (handleCspParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphIca::isIcaToolNode (*it))
        {
            if (handleIcaParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraphViewerInspect::isDualPortInspectMonitor (*it))
        {
            if (handleViewerInspectMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isPsdMonitorToolNode (*it))
        {
            if (handlePsdParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isErpMonitorToolNode (*it))
        {
            if (handleErpParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isTrialMapMonitorToolNode (*it))
        {
            if (handleTrialMapParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isEpochingMonitorToolNode (*it))
        {
            if (handleEpochingMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isAutoRejectLogMonitorToolNode (*it))
        {
            if (handleAutoRejectLogMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isMneThresholdMonitorToolNode (*it))
        {
            if (handleMneThresholdMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isAveragingJointMonitorToolNode (*it))
        {
            if (handleAveragingJointMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isChannelMathJointMonitorToolNode (*it))
        {
            if (handleChannelMathJointMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isPsdWelchPlotMonitorToolNode (*it))
        {
            if (handlePsdWelchMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isMorletTfrHeatmapMonitorToolNode (*it))
        {
            if (handleMorletTfrMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isResampleSummaryMonitorToolNode (*it))
        {
            if (handleResampleMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isDropChannelsSummaryMonitorToolNode (*it))
        {
            if (handleDropChannelsMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isConcatenateSummaryMonitorToolNode (*it))
        {
            if (handleConcatenateMonitorParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isScatterMonitorToolNode (*it))
        {
            if (handleScatterParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isPolyBandPassToolNode (*it))
        {
            if (handlePolyBandPassParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isBandPassToolNode (*it))
        {
            if (handleBandPassParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isLowPassToolNode (*it))
        {
            if (handleLowPassParamClick (*it, p))
                return true;
            continue;
        }

        if (BuilderGraph::isHighPassToolNode (*it))
        {
            if (handleHighPassParamClick (*it, p))
                return true;
            continue;
        }

        if (! BuilderGraph::isNotchToolNode (*it))
            continue;

        const auto interaction = BuilderGraph::findNotchParamHit (*it, p);
        if (! interaction.valid())
            continue;

        if (interaction.kind == BuilderGraph::NotchParamHitKind::dropdown)
        {
            if (interaction.paramIndex == BuilderGraph::notchFilterOrderParamIndex)
                showNotchOrderDropdown (it->id);
            else if (interaction.paramIndex == BuilderGraph::notchTopologyParamIndex)
                showNotchTopologyDropdown (it->id);
            return true;
        }

        const bool isNext = (interaction.kind == BuilderGraph::NotchParamHitKind::stepperNext);

        canvas.parent_.pushBuilderCanvasStateForUndo();
        if (auto* node = graph.findNode (it->id))
        {
            juce::String status;
            bool changed = false;

            if (interaction.paramIndex == BuilderGraph::notchCutoffParamIndex)
            {
                const double hz = isNext ? 60.0 : 50.0;
                if (std::abs (node->toolInstance.value - hz) >= 0.5)
                {
                    BuilderGraph::setNotchFrequencyHz (*node, hz);
                    status = "BUILDER - notch " + juce::String ((int) hz) + " Hz";
                    changed = true;
                }
            }
            else if (interaction.paramIndex == BuilderGraph::notchHarmonicsParamIndex)
            {
                const int cur = BuilderGraph::clampedNotchHarmonics (*node);
                const int next = isNext ? juce::jmin (BuilderGraph::notchHarmonicsMax, cur + 1)
                                        : juce::jmax (BuilderGraph::notchHarmonicsMin, cur - 1);
                if (next != cur)
                {
                    BuilderGraph::setNotchHarmonics (*node, next);
                    status = "BUILDER - harmonics " + juce::String (next) + "x";
                    changed = true;
                }
            }
            else if (interaction.paramIndex == BuilderGraph::notchBandwidthParamIndex)
            {
                const float cur = BuilderGraph::notchBandwidthHz (*node);
                const float delta = BuilderGraph::notchBandwidthStepHz;
                const float next = isNext ? cur + delta : cur - delta;
                if (std::abs (next - cur) >= delta * 0.25f)
                {
                    BuilderGraph::setNotchBandwidthHz (*node, next);
                    status = "BUILDER - bandwidth "
                             + juce::String (BuilderGraph::notchBandwidthHz (*node), 2) + " Hz";
                    changed = true;
                }
            }
            else if (interaction.paramIndex == BuilderGraph::notchQParamIndex)
            {
                const float cur = BuilderGraph::clampedNotchQ (*node);
                const float delta = BuilderGraph::notchQStep;
                const float next = isNext ? cur + delta : cur - delta;
                const float clamped = juce::jlimit (BuilderGraph::notchQMin, BuilderGraph::notchQMax, next);
                if (std::abs (clamped - cur) >= delta * 0.25f)
                {
                    BuilderGraph::setNotchQ (*node, clamped);
                    status = "BUILDER - Q " + juce::String (BuilderGraph::clampedNotchQ (*node), 1);
                    changed = true;
                }
            }
            else if (interaction.paramIndex == BuilderGraph::notchPhaseParamIndex)
            {
                const bool before = BuilderGraph::notchUsesZeroPhase (*node);
                BuilderGraph::stepNotchPhase (*node, isNext);
                if (BuilderGraph::notchUsesZeroPhase (*node) != before)
                {
                    status = "BUILDER - phase " + BuilderGraph::notchPhaseDisplayName (*node);
                    changed = true;
                }
            }

            if (! changed)
                return true;

            canvas.parent_.updateStatus (status);
            repaint();
            rerunBuilderPipelineIfCached (node->id);
        }
        return true;
    }
    return false;
}

void BuilderCanvas::Content::mouseMove (const juce::MouseEvent& e)
{
    const juce::Point<int> p = e.getPosition();
    for (const auto& node : canvas.parent_.builderGraph_.getNodes())
    {
        if (BuilderGraph::findNotchParamHit (node, p).valid()
            || BuilderGraph::findHighPassParamHit (node, p).valid()
            || BuilderGraph::findLowPassParamHit (node, p).valid()
            || BuilderGraph::findBandPassParamHit (node, p).valid()
            || BuilderGraph::polyBandPassAnyParamHit (node, p)
            || BuilderGraph::carAnyParamHit (node, p)
            || BuilderGraph::csdAnyParamHit (node, p))
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
            return;
        }
    }
    if (canMoveCards() && hitTestNodeCard (p) >= 0)
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    else if (isPanToolActive() || e.mods.isShiftDown()
             || (canAutoPanOnEmptyDrag() && hitTestNodeCard (p) < 0))
        setMouseCursor (juce::MouseCursor::DraggingHandCursor);
    else if (isLinkToolActive() || isNearAnyLinkPort (p))
        setMouseCursor (juce::MouseCursor::CrosshairCursor);
    else
        setMouseCursor (juce::MouseCursor::NormalCursor);
}

void BuilderCanvas::Content::mouseDrag (const juce::MouseEvent& e)
{
    if (svmSliderDragNodeId_ >= 0)
    {
        if (auto* live = canvas.parent_.builderGraph_.findNode (svmSliderDragNodeId_))
        {
            juce::Rectangle<int> sliderR;
            if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (*live)
                && BuilderGraphFunctionalConnectivityMonitor::paramIsSlider (*live, svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_).reduced (2, 5);
            else if (BuilderGraphEegTransformer::isEegTransformerToolNode (*live)
                     && BuilderGraphEegTransformer::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraphEegTransformer::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphEegNet::isEegNetToolNode (*live)
                && BuilderGraphEegNet::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraphEegNet::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (*live)
                && BuilderGraphDeepConvNet::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraphDeepConvNet::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (*live)
                && BuilderGraphShallowConvNet::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraphShallowConvNet::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphEegTcNet::isEegTcNetToolNode (*live)
                && BuilderGraphEegTcNet::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraphEegTcNet::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphEegConformer::isEegConformerToolNode (*live)
                && BuilderGraphEegConformer::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraphEegConformer::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphTSCeption::isTSCeptionToolNode (*live)
                && BuilderGraphTSCeption::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraphTSCeption::sliderBounds (*live, svmSliderDragParamIndex_);
                else if ((BuilderGraphDl::isDlHistoryMonitorToolNode (*live) || BuilderGraphDl::isDlEvalMonitorToolNode (*live))
                     && BuilderGraphDl::paramIsSlider (*live, svmSliderDragParamIndex_))
                sliderR = BuilderGraphDl::sliderBounds (*live, svmSliderDragParamIndex_);
                else if (BuilderGraphDl::isDlPipelineNode (*live)
                     && BuilderGraphDl::paramIsSlider (*live, svmSliderDragParamIndex_))
                sliderR = BuilderGraphDl::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphMl::isMlPipelineNode (*live)
                     && BuilderGraphMl::paramIsSlider (*live, svmSliderDragParamIndex_))
                sliderR = BuilderGraphMl::sliderBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraph::isConfusionMatrixMonitorToolNode (*live)
                     && BuilderGraphConfusionMatrixMonitor::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (*live)
                     && BuilderGraphGraphStructureViewer::paramIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*live)
                     && BuilderGraphAutoencoder::paramSliderEnabled (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (*live)
                     && BuilderGraphSpikeEncoder::paramSliderEnabled (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*live)
                     && BuilderGraphDomainSplitter::paramSliderEnabled (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphSnn::isSnnArchitectureToolNode (*live)
                     && BuilderGraphSnn::paramSliderEnabled (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (*live)
                     && BuilderGraphGnn::graphAdjacencyParamIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphGnn::isGnnArchitectureToolNode (*live)
                     && BuilderGraphGnn::gnnArchitectureParamIsSlider (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (*live)
                     && BuilderGraphGenerativeArchitecture::paramSliderEnabled (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (*live)
                     && BuilderGraphAdversarialFit::paramSliderEnabled (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*live)
                     && BuilderGraphSyntheticInjector::paramSliderEnabled (svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*live)
                     && BuilderGraphMlModelInspector::paramIsSlider (*live, svmSliderDragParamIndex_))
                sliderR = BuilderGraph::paramControlBounds (*live, svmSliderDragParamIndex_);
            else
                sliderR = BuilderGraphSvm::sliderBounds (*live, svmSliderDragParamIndex_);

            if (sliderR.getWidth() > 4)
            {
                const float t = (float) (e.getPosition().x - sliderR.getX()) / (float) sliderR.getWidth();
                if (BuilderGraphFunctionalConnectivityMonitor::isFunctionalConnectivityMatrixMonitorToolNode (*live)
                    && BuilderGraphFunctionalConnectivityMonitor::paramIsSlider (*live, svmSliderDragParamIndex_))
                    BuilderGraphFunctionalConnectivityMonitor::setThresholdFromSlider (*live, t);
                else if (BuilderGraphEegTransformer::isEegTransformerToolNode (*live)
                         && BuilderGraphEegTransformer::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphEegTransformer::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphEegNet::isEegNetToolNode (*live)
                    && BuilderGraphEegNet::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphEegNet::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphDeepConvNet::isDeepConvNetToolNode (*live)
                    && BuilderGraphDeepConvNet::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphDeepConvNet::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphShallowConvNet::isShallowConvNetToolNode (*live)
                    && BuilderGraphShallowConvNet::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphShallowConvNet::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphEegTcNet::isEegTcNetToolNode (*live)
                    && BuilderGraphEegTcNet::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphEegTcNet::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphEegConformer::isEegConformerToolNode (*live)
                    && BuilderGraphEegConformer::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphEegConformer::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphTSCeption::isTSCeptionToolNode (*live)
                    && BuilderGraphTSCeption::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphTSCeption::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if ((BuilderGraphDl::isDlHistoryMonitorToolNode (*live) || BuilderGraphDl::isDlEvalMonitorToolNode (*live))
                         && BuilderGraphDl::paramIsSlider (*live, svmSliderDragParamIndex_))
                    BuilderGraphDl::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphDl::isDlPipelineNode (*live)
                         && BuilderGraphDl::paramIsSlider (*live, svmSliderDragParamIndex_))
                    BuilderGraphDl::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphMl::isMlPipelineNode (*live)
                         && BuilderGraphMl::paramIsSlider (*live, svmSliderDragParamIndex_))
                    BuilderGraphMl::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraph::isConfusionMatrixMonitorToolNode (*live)
                         && BuilderGraphConfusionMatrixMonitor::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphConfusionMatrixMonitor::setThresholdFromSlider (*live, t);
                else if (BuilderGraphGraphStructureViewer::isGraphStructureViewerToolNode (*live)
                         && BuilderGraphGraphStructureViewer::paramIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphGraphStructureViewer::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphAutoencoder::isAutoencoderArchitectureToolNode (*live)
                         && BuilderGraphAutoencoder::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphAutoencoder::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphSpikeEncoder::isSpikeEncoderToolNode (*live)
                         && BuilderGraphSpikeEncoder::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphSpikeEncoder::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphDomainSplitter::isDomainSplitterToolNode (*live)
                         && BuilderGraphDomainSplitter::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphDomainSplitter::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphGenerativeArchitecture::isGenerativeArchitectureToolNode (*live)
                         && BuilderGraphGenerativeArchitecture::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphGenerativeArchitecture::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphAdversarialFit::isAdversarialFitToolNode (*live)
                         && BuilderGraphAdversarialFit::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphAdversarialFit::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphSyntheticInjector::isSyntheticInjectorToolNode (*live)
                         && BuilderGraphSyntheticInjector::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphSyntheticInjector::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphFilterBankExtractor::isFilterBankExtractorToolNode (*live)
                         && BuilderGraphFilterBankExtractor::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphFilterBankExtractor::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphFbcspClassifier::isFbcspClassifierToolNode (*live)
                         && BuilderGraphFbcspClassifier::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphFbcspClassifier::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphXdawnSpatialFilter::isXdawnSpatialFilterToolNode (*live)
                         && BuilderGraphXdawnSpatialFilter::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphXdawnSpatialFilter::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphSnn::isSnnArchitectureToolNode (*live)
                         && BuilderGraphSnn::paramSliderEnabled (svmSliderDragParamIndex_))
                    BuilderGraphSnn::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphGnn::isGraphAdjacencyBuilderToolNode (*live)
                         && BuilderGraphGnn::graphAdjacencyParamIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphGnn::graphAdjacencySetSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphGnn::isGnnArchitectureToolNode (*live)
                         && BuilderGraphGnn::gnnArchitectureParamIsSlider (svmSliderDragParamIndex_))
                    BuilderGraphGnn::gnnArchitectureSetSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else if (BuilderGraphMlModelInspector::isMlModelInspectorToolNode (*live)
                         && BuilderGraphMlModelInspector::paramIsSlider (*live, svmSliderDragParamIndex_))
                    BuilderGraphMlModelInspector::setSliderFromNormalised (*live, svmSliderDragParamIndex_, t);
                else
                    BuilderGraphSvm::setPenaltyCFromSliderNormalised (*live, t);
                repaint();
            }
        }
        return;
    }

    if (draggedNodeId >= 0 && ! canMoveCards())
        draggedNodeId = -1;

    if (draggedNodeId >= 0 && canMoveCards())
    {
        if (skipFirstDragFrame_)
        {
            skipFirstDragFrame_ = false;
            dragStartMousePos = e.getPosition();
            if (auto* node = canvas.parent_.builderGraph_.findNode (draggedNodeId))
                dragStartPos = node->position;
        }
        else
        {
            const juce::Point<int> delta = e.getPosition() - dragStartMousePos;
            juce::Point<int> newPos = dragStartPos + delta;
            if (auto* dragNode = canvas.parent_.builderGraph_.findNode (draggedNodeId))
            {
                const int nodeH = cardHeightFor (*dragNode);
                newPos.x = juce::jlimit (0, getWidth() - BuilderGraph::cardWidth, newPos.x);
                newPos.y = juce::jlimit (0, getHeight() - nodeH, newPos.y);
                canvas.parent_.builderGraph_.setNodePosition (draggedNodeId, newPos);
            }
            dragStartPos = newPos;
            dragStartMousePos = e.getPosition();
        }
        const juce::uint32 nowMs = juce::Time::getMillisecondCounter();
        if (nowMs - lastCardDragRepaintMs_ >= 16u)
        {
            lastCardDragRepaintMs_ = nowMs;
            syncSelectionBar();
            repaint();
        }
        return;
    }

    if (! isPanning)
    {
        if (e.mods.isShiftDown() || isPanToolActive())
            beginPanGesture (e.getPosition(), isPanToolActive());
        else if (emptySpacePressActive_ && draggedNodeId < 0 && canAutoPanOnEmptyDrag())
        {
            const juce::Point<int> d = e.getPosition() - emptySpacePressPos_;
            if (d.x * d.x + d.y * d.y >= 9)
            {
                beginPanGesture (e.getPosition(), false);
                setMouseCursor (juce::MouseCursor::DraggingHandCursor);
            }
            else
                return;
        }
        else
            return;
    }

    const juce::Point<int> delta = e.getPosition() - lastPanPos;
    const int level = isPanningWithToolButton_
                          ? juce::jlimit (1, 16, canvas.parent_.getPanButtonSensitivityFactor())
                          : juce::jlimit (1, 16, canvas.parent_.getPanSensitivityFactor());
    const int factor = 17 - level;
    const float appliedX = (float) (-delta.x) / (float) factor;
    const float appliedY = (float) (-delta.y) / (float) factor;
    canvas.addViewPan ((int) appliedX, (int) appliedY);
    const float smooth = 0.35f;
    panVelX_ = panVelX_ * (1.0f - smooth) + appliedX * smooth;
    panVelY_ = panVelY_ * (1.0f - smooth) + appliedY * smooth;
    lastPanPos = e.getPosition();
}

void BuilderCanvas::Content::mouseUp (const juce::MouseEvent&)
{
    svmSliderDragNodeId_ = -1;
    svmSliderDragParamIndex_ = -1;

    if (isPanning && (std::abs (panVelX_) >= 0.3f || std::abs (panVelY_) >= 0.3f))
        canvas.startPanInertia (panVelX_, panVelY_);
    panVelX_ = panVelY_ = 0.0f;
    isPanning = false;
    isPanningWithToolButton_ = false;
    emptySpacePressActive_ = false;
    if (draggedNodeId >= 0 && selectedNodeId_ == draggedNodeId)
        syncSelectionBar();
    draggedNodeId = -1;
    skipFirstDragFrame_ = false;
    lastCardDragRepaintMs_ = 0;
}

void BuilderCanvas::Content::mouseDoubleClick (const juce::MouseEvent& e)
{
    int hit = hitTestNodeCard (e.getPosition());

    // Defensive fallback: if hit-test misses during transient transforms/drag jitter,
    // keep the interaction card-local instead of triggering a viewport fit.
    if (hit < 0)
    {
        const auto p = e.getPosition();
        const auto& nodes = canvas.parent_.builderGraph_.getNodes();
        for (auto it = nodes.rbegin(); it != nodes.rend(); ++it)
        {
            const juce::Rectangle<int> cardBounds (it->position.x,
                                                   it->position.y,
                                                   BuilderGraph::cardWidth,
                                                   cardHeightFor (*it));
            if (cardBounds.expanded (8).contains (p))
            {
                hit = it->id;
                break;
            }
        }
    }

    if (hit >= 0)
    {
        if (auto* node = canvas.parent_.builderGraph_.findNode (hit))
        {
            if (node->kind == BuilderGraph::NodeKind::eeg && node->recordingIndex >= 0)
                canvas.parent_.selectRecording (node->recordingIndex);
            else if (node->kind == BuilderGraph::NodeKind::dataset && ! node->datasetRecordingIndices.empty())
                canvas.parent_.selectRecording (node->datasetRecordingIndices.front());
        }
        return;
    }

    const bool linkInProgress = pendingLinkOutputNodeId >= 0
                                || pendingViewOutNodeId >= 0
                                || pendingModelOutNodeId >= 0
                                || pendingMlDataOutNodeId_ >= 0
                                || pendingMlTargetOutNodeId_ >= 0
                                || pendingMlGraphOutNodeId_ >= 0
                                || pendingMlHistoryOutNodeId_ >= 0
                                || pendingMlSpikesOutNodeId_ >= 0;
    if (draggedNodeId >= 0 || isPanning || linkInProgress)
        return;

    // Refit is an explicit gesture only: Option/Alt + double-click on true empty canvas.
    if (e.mods.isAltDown())
        canvas.fitViewToDefault();
}

void BuilderCanvas::Content::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    canvas.mouseWheelMove (e.getEventRelativeTo (&canvas), w);
}

bool BuilderCanvas::Content::isInterestedInDragSource (const SourceDetails& details)
{
    const auto text = details.description.toString();
    return text.startsWith (BuilderDrag::kEegPrefix)
        || text.startsWith (BuilderDrag::kDatasetPrefix)
        || text.startsWith (BuilderDrag::kToolPrefix)
        || text.startsWith (BuilderDrag::kCardPrefix)
        || text.startsWith (BuilderDrag::kLibraryToolPrefix);
}

void BuilderCanvas::Content::itemDragEnter (const SourceDetails&)
{
    dragHover_ = true;
    repaint();
}

void BuilderCanvas::Content::itemDragExit (const SourceDetails&)
{
    dragHover_ = false;
    repaint();
}

void BuilderCanvas::Content::itemDropped (const SourceDetails& details)
{
    dragHover_ = false;
    auto dropPos = details.localPosition.toInt();
    const int dropH = BuilderGraph::cardHeightForParamCount (3, false);
    dropPos.x -= BuilderGraph::cardWidth / 2;
    dropPos.y -= dropH / 2;
    dropPos.x = juce::jlimit (0, getWidth() - BuilderGraph::cardWidth, dropPos.x);
    dropPos.y = juce::jlimit (0, getHeight() - dropH, dropPos.y);
    handleDropPayload (details.description.toString(), dropPos);
    repaint();
}

void BuilderCanvas::Content::handleDropPayload (const juce::String& payload, juce::Point<int> dropPos)
{
    auto& graph = canvas.parent_.builderGraph_;

    int recIdx = -1;
    juce::String eegTitle;
    if (BuilderDrag::parseEegPayload (payload, recIdx, eegTitle))
    {
        if (recIdx < 0 || recIdx >= (int) canvas.parent_.recordings.size())
        {
            canvas.parent_.updateStatus ("BUILDER - invalid recording");
            return;
        }
        if (eegTitle.isEmpty())
            eegTitle = canvas.parent_.recordings[(size_t) recIdx]->fileName;
        canvas.parent_.pushBuilderCanvasStateForUndo();
        const int newId = graph.addEegNode (recIdx, dropPos, eegTitle);
        selectedNodeId_ = newId;
        syncSelectionBar();
        canvas.parent_.selectRecording (recIdx);
        canvas.parent_.updateStatus ("BUILDER - EEG file placed on canvas");
        return;
    }

    int folderId = -1;
    juce::String datasetTitle;
    if (BuilderDrag::parseDatasetPayload (payload, folderId, datasetTitle))
    {
        const int newId = canvas.parent_.placeDatasetOnBuilderCanvas (folderId, datasetTitle, dropPos);
        if (newId >= 0)
            selectedNodeId_ = newId;
        syncSelectionBar();
        repaint();
        return;
    }

    juce::String cardId, cardTitle;
    if (BuilderDrag::parseCardPayload (payload, cardId, cardTitle))
    {
        auto& reg = CardRegistry::instance();
        if (! reg.isLoaded())
            reg.reload();
        const CardManifest* manifest = reg.findById (cardId);
        if (manifest == nullptr || ! manifest->isValid())
            return;

        const bool isMlCard = manifest->runPhase == "ml_pipeline";
        if (isMlCard && ! graph.hasPipelineSourceNode())
        {
            canvas.parent_.updateStatus ("BUILDER - place an EEG file or Dataset folder on the canvas first");
            return;
        }

        Recording::ToolInstance defaults;
        defaults.name = manifest->displayName.isNotEmpty() ? manifest->displayName : cardId;

        canvas.parent_.pushBuilderCanvasStateForUndo();
        const juce::String title = cardTitle.isNotEmpty() ? cardTitle
                                 : (manifest->displayName.isNotEmpty() ? manifest->displayName : cardId);
        const int newId = graph.addToolNode (dropPos, title, {}, {}, defaults, -2);
        if (auto* n = graph.findNode (newId))
        {
            n->cardId = cardId;
            n->paramsJson = CardParamStore::paramsJsonString (*n, *manifest);
            CardGraphSync::ensureNodeCardId (*n);
        }
        selectedNodeId_ = newId;
        syncSelectionBar();
        if (isMlCard)
            canvas.parent_.updateStatus ("BUILDER - User card placed: wire DATA/TARGET/MODEL ports (link tool)");
        else
            canvas.parent_.updateStatus ("BUILDER - User card placed on canvas");
        return;
    }

    juce::String builtinId, toolTitle, sbuilderPath;
    if (! BuilderDrag::parseToolPayload (payload, builtinId, toolTitle, sbuilderPath))
        return;

    const bool isSvmDrop = builtinId.equalsIgnoreCase ("SVM")
                           || builtinId.containsIgnoreCase ("SUPPORT VECTOR");
    const bool isMlDrop = builtinId.equalsIgnoreCase ("EPOCHS VECTORIZER")
                          || builtinId.equalsIgnoreCase ("LABEL EXTRACTOR")
                          || builtinId.equalsIgnoreCase ("STANDARD SCALER")
                          || builtinId.equalsIgnoreCase ("BANDPOWER EXTRACTOR")
                          || builtinId.equalsIgnoreCase ("TRAIN TEST SPLIT")
                          || builtinId.equalsIgnoreCase ("LEAKAGE AUDITOR")
                          || builtinId.equalsIgnoreCase ("MODEL FIT")
                          || builtinId.equalsIgnoreCase ("MODEL PREDICT");
    const bool isCmMonitorDrop = builtinId.equalsIgnoreCase ("CONFUSION MATRIX MONITOR")
                                 || builtinId.equalsIgnoreCase ("CONFUSION_MATRIX_MONITOR");
    const bool isCrMonitorDrop = builtinId.equalsIgnoreCase ("CLASSIFICATION REPORT")
                                 || builtinId.equalsIgnoreCase ("CLASSIFICATION REPORT MONITOR")
                                 || builtinId.equalsIgnoreCase ("CLASSIFICATION_REPORT_MONITOR");
    const bool isRocMonitorDrop = builtinId.equalsIgnoreCase ("ROC AUC MONITOR")
                                  || builtinId.equalsIgnoreCase ("ROC & AUC MONITOR")
                                  || builtinId.equalsIgnoreCase ("ROC_AUC_MONITOR");
    if (! isSvmDrop && ! isMlDrop && ! isCmMonitorDrop && ! isCrMonitorDrop && ! isRocMonitorDrop
        && ! graph.hasPipelineSourceNode())
    {
        canvas.parent_.updateStatus ("BUILDER - place an EEG file or Dataset folder on the canvas first");
        return;
    }

    Recording::ToolInstance defaults;
    defaults.name = builtinId;
    if (sbuilderPath.isNotEmpty())
    {
        juce::String parsedName;
        BuilderDrag::loadToolDefaultsFromSbuilder (juce::File (sbuilderPath), builtinId, parsedName, defaults);
        if (toolTitle.isEmpty())
            toolTitle = parsedName;
    }
    if (builtinId.equalsIgnoreCase ("NOTCH"))
    {
        defaults.filterType = "Notch";
        defaults.filterDesign = "BUT";
        defaults.zeroPhase = true;
        defaults.order = 2;
        defaults.q = 30.0f;
        if (defaults.value <= 0.0)
            defaults.value = 50.0;
        if (defaults.harmonics <= 0)
            defaults.harmonics = 1;
    }
    else if (builtinId.equalsIgnoreCase ("HIGH PASS"))
    {
        defaults.filterType = "HighPass";
        const auto arch = defaults.filterDesign.toUpperCase().trim();
        if (arch.isEmpty() || arch == "BUT" || arch == "BES" || arch == "CHE" || arch == "ELL")
            defaults.filterDesign = "IIR";
        if (defaults.order <= 0)
            defaults.order = 2;
        if (defaults.value <= 0.0)
            defaults.value = 0.5;
        if (defaults.freqHigh <= 0.0f)
            defaults.freqHigh = juce::jmax (0.05f, (float) defaults.value * 0.25f);
    }
    else if (builtinId.equalsIgnoreCase ("LOW PASS"))
    {
        defaults.filterType = "LowPass";
        const auto arch = defaults.filterDesign.toUpperCase().trim();
        if (arch.isEmpty() || arch == "BUT" || arch == "BES" || arch == "CHE" || arch == "ELL")
            defaults.filterDesign = "IIR";
        if (defaults.order <= 0)
            defaults.order = 2;
        if (defaults.value <= 0.0)
            defaults.value = 40.0;
        if (defaults.freqHigh <= 0.0f)
            defaults.freqHigh = juce::jmax (1.0f, (float) defaults.value * 0.15f);
    }
    else if (builtinId.equalsIgnoreCase ("BAND PASS"))
    {
        defaults.filterType = "BandPass";
        const auto arch = defaults.filterDesign.toUpperCase().trim();
        if (arch.isEmpty() || arch == "BUT" || arch == "BES" || arch == "CHE" || arch == "ELL")
            defaults.filterDesign = "IIR";
        if (defaults.order <= 0)
            defaults.order = 2;
        defaults.zeroPhase = true;
        if (defaults.freqLow <= 0.0f && defaults.freqHigh <= 0.0f)
        {
            defaults.harmonics = 2;
            defaults.freqLow = 8.0f;
            defaults.freqHigh = 13.0f;
        }
    }
    else if (builtinId.equalsIgnoreCase ("CAR")
             || builtinId.equalsIgnoreCase ("COMMON AVERAGE REFERENCE"))
    {
        defaults.filterType = "CAR";
        defaults.value = -1.0;
        if (defaults.order <= 0)
            defaults.order = 1;
        if (defaults.freqLow <= 0.0f)
            defaults.freqLow = 1.0f;
    }
    else if (builtinId.equalsIgnoreCase ("CSD")
             || builtinId.equalsIgnoreCase ("SPLINE LAPLACIAN")
             || builtinId.equalsIgnoreCase ("SURFACE LAPLACIAN"))
    {
        defaults.filterType = "CSD";
        if (defaults.order <= 0)
            defaults.order = 1;
        if (defaults.q <= 0.0f)
            defaults.q = 1.0e-5f;
        if (defaults.freqHigh <= 0.0f)
            defaults.freqHigh = 4.0f;
        if (defaults.freqLow <= 0.0f)
            defaults.freqLow = 10.0f;
    }
    else if (builtinId.equalsIgnoreCase ("CSP")
             || builtinId.equalsIgnoreCase ("COMMON SPATIAL PATTERN"))
    {
        defaults.filterType = "CSP";
        if (defaults.order <= 0)
            defaults.order = 1;
        if (defaults.harmonics <= 0)
            defaults.harmonics = 4;
        if (defaults.polyBandFreqCsv.isEmpty())
            defaults.polyBandFreqCsv = "1|2";
        if (defaults.freqLow <= 0.0f)
            defaults.freqLow = 1.0f;
        if (defaults.freqHigh < 0.0f)
            defaults.freqHigh = 50.0f;
    }
    else if (builtinId.equalsIgnoreCase ("TOPO MONITOR")
             || builtinId.equalsIgnoreCase ("TOPO_MONITOR"))
    {
        defaults.filterType = "TopoMonitor";
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("SPECTROGRAM MONITOR")
             || builtinId.equalsIgnoreCase ("SPECTROGRAM_MONITOR")
             || builtinId.equalsIgnoreCase ("ERSP MONITOR"))
    {
        defaults.filterType = "SpectrogramMonitor";
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("SCATTER MONITOR")
             || builtinId.equalsIgnoreCase ("SCATTER_MONITOR")
             || builtinId.equalsIgnoreCase ("POINT CLOUD MONITOR"))
    {
        defaults.filterType = "ScatterMonitor";
        defaults.harmonics = 0;
        defaults.orderLow = 1;
        defaults.zeroPhase = true;
        defaults.solo = true;
        if (defaults.order <= 0)
            defaults.order = 1;
        if (defaults.polyBandFreqCsv.isEmpty())
            defaults.polyBandFreqCsv = "1|2";
    }
    else if (builtinId.equalsIgnoreCase ("PSD MONITOR")
             || builtinId.equalsIgnoreCase ("PSD_MONITOR")
             || builtinId.containsIgnoreCase ("POWER SPECTRAL"))
    {
        defaults.filterType = "PsdMonitor";
        if (defaults.order <= 0)
            defaults.order = 1;
        if (defaults.harmonics <= 0)
            defaults.harmonics = 1024;
        if (defaults.freqHigh < 0.0f)
            defaults.freqHigh = 50.0f;
        if (defaults.value <= 0.0)
            defaults.value = 80.0;
        defaults.solo = true;
    }
    else if (builtinId.equalsIgnoreCase ("ERP MONITOR")
             || builtinId.equalsIgnoreCase ("ERP_MONITOR")
             || builtinId.containsIgnoreCase ("EVOKED")
             || builtinId.containsIgnoreCase ("POTENTIEL"))
    {
        defaults.filterType = "ErpMonitor";
        if (defaults.order <= 0)
            defaults.order = 5;
        if (defaults.freqLow > 0.0f)
            defaults.freqLow = -200.0f;
        if (defaults.freqHigh < 50.0f)
            defaults.freqHigh = 800.0f;
        if (defaults.value > 0.0)
            defaults.value = -200.0;
        if (defaults.q > 0.0f)
            defaults.q = 0.0f;
        if (defaults.gain < 0.0f)
            defaults.gain = 10.0f;
        defaults.solo = true;
        if (defaults.polyBandFreqCsv.isEmpty())
            defaults.polyBandFreqCsv = "1|2";
    }
    else if (builtinId.equalsIgnoreCase ("TRIAL MAP")
             || builtinId.equalsIgnoreCase ("TRIAL_MAP")
             || builtinId.equalsIgnoreCase ("ERP IMAGE")
             || builtinId.containsIgnoreCase ("CARTE DES ESSAIS"))
    {
        defaults.filterType = "TrialMapMonitor";
        if (defaults.order <= 0)
            defaults.order = 1;
        if (defaults.freqLow > 0.0f)
            defaults.freqLow = -200.0f;
        if (defaults.freqHigh < 50.0f)
            defaults.freqHigh = 800.0f;
        if (defaults.value > 0.0)
            defaults.value = -200.0;
        if (defaults.q > 0.0f)
            defaults.q = 0.0f;
        defaults.solo = true;
        if (defaults.polyBandFreqCsv.isEmpty())
            defaults.polyBandFreqCsv = "1";
    }
    else if (builtinId.equalsIgnoreCase ("EPOCHS IMAGE")
             || builtinId.equalsIgnoreCase ("EPOCHS IMAGE MONITOR")
             || builtinId.equalsIgnoreCase ("EPOCHING MONITOR"))
    {
        defaults.filterType = "EpochingMonitor";
        if (defaults.order <= 0)
            defaults.order = 1;
        if (defaults.freqLow > 0.0f)
            defaults.freqLow = -200.0f;
        if (defaults.freqHigh < 50.0f)
            defaults.freqHigh = 800.0f;
        if (defaults.value > 0.0)
            defaults.value = -200.0;
        if (defaults.q > 0.0f)
            defaults.q = 0.0f;
        defaults.solo = true;
        defaults.linked = false;
    }
    else if (builtinId.equalsIgnoreCase ("REJECT LOG")
             || builtinId.equalsIgnoreCase ("REJECT LOG MATRIX")
             || builtinId.equalsIgnoreCase ("AUTOREJECT LOG"))
    {
        defaults.filterType = "AutoRejectLogMonitor";
        if (defaults.order <= 0)
            defaults.order = 1;
        defaults.zeroPhase = true;
    }
    else if (builtinId.equalsIgnoreCase ("MNE THRESHOLD VIEW")
             || builtinId.equalsIgnoreCase ("THRESHOLD RAW VIEW")
             || builtinId.equalsIgnoreCase ("BAD RAW MONITOR"))
    {
        defaults.filterType = "MneThresholdMonitor";
        if (defaults.order <= 0)
            defaults.order = 1;
        defaults.orderLow = 1;
        defaults.gain = 0;
        defaults.harmonics = 0;
    }
    else if (builtinId.equalsIgnoreCase ("READ EVENTS")
             || builtinId.equalsIgnoreCase ("READ_EVENTS")
             || builtinId.containsIgnoreCase ("READ EVENT"))
    {
        defaults.filterType = "EventRead";
        defaults.name = "READ EVENTS";
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("EVENT MAPPER")
             || builtinId.equalsIgnoreCase ("EVENT_MAPPER")
             || builtinId.containsIgnoreCase ("EVENT MAP"))
    {
        defaults.filterType = "EventMapper";
        defaults.name = "EVENT MAPPER";
        if (defaults.order <= 0)
            defaults.order = 2;
    }
    else if (builtinId.equalsIgnoreCase ("LATENCY SHIFTER")
             || builtinId.equalsIgnoreCase ("LATENCY_SHIFTER")
             || builtinId.containsIgnoreCase ("TIME SHIFT"))
    {
        defaults.filterType = "LatencyShifter";
        defaults.name = "LATENCY SHIFTER";
        if (defaults.order <= 0)
            defaults.order = 3;
    }
    else if (builtinId.equalsIgnoreCase ("BEHAVIORAL LINKER")
             || builtinId.equalsIgnoreCase ("BEHAVIORAL_LINKER")
             || builtinId.equalsIgnoreCase ("SEQUENCE GENERATOR")
             || builtinId.equalsIgnoreCase ("SEQUENCE LINKER")
             || builtinId.containsIgnoreCase ("SEQUENCE LINK"))
    {
        defaults.filterType = "BehavioralLinker";
        defaults.name = "BEHAVIORAL LINKER";
        if (defaults.order <= 0)
            defaults.order = 4;
    }
    else if (builtinId.equalsIgnoreCase ("EPOCHING") || builtinId.equalsIgnoreCase ("EPOCH"))
    {
        defaults.filterType = "Epoching";
        defaults.name = "Epoching";
        if (defaults.order <= 0)
            defaults.order = 10;
    }
    else if (builtinId.equalsIgnoreCase ("AUTO_REJECT") || builtinId.equalsIgnoreCase ("AUTOREJECT")
             || builtinId.containsIgnoreCase ("AUTOREJECT"))
    {
        defaults.filterType = "AutoReject";
        defaults.name = "AutoReject (Smart Cleaning)";
        if (defaults.order <= 0)
            defaults.order = 11;
    }
    else if (builtinId.equalsIgnoreCase ("MNE THRESHOLD REJECT")
             || builtinId.equalsIgnoreCase ("MNE_THRESHOLD")
             || builtinId.containsIgnoreCase ("THRESHOLD REJECT"))
    {
        defaults.filterType = "MneThreshold";
        defaults.name = "MNE Threshold Reject";
        if (defaults.order <= 0)
            defaults.order = 12;
    }
    else if (builtinId.equalsIgnoreCase ("AVERAGING")
             || builtinId.equalsIgnoreCase ("ERP AVERAGE")
             || builtinId.containsIgnoreCase ("EVOKED AVERAGE"))
    {
        defaults.filterType = "Averaging";
        defaults.name = "Averaging (Evoked)";
        defaults.polyBandFreqCsv = "target";
        defaults.gain = 1.0f;
        defaults.linked = true;
        defaults.solo = true;
        if (defaults.order <= 0)
            defaults.order = 13;
    }
    else if (builtinId.equalsIgnoreCase ("AVERAGING JOINT")
             || builtinId.containsIgnoreCase ("AVERAGING JOINT"))
    {
        defaults.filterType = "AveragingJointMonitor";
        defaults.name = "AVERAGING JOINT";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("CHANNEL MATH")
             || builtinId.equalsIgnoreCase ("CHANNEL_MATH")
             || builtinId.containsIgnoreCase ("WAVE DIFF"))
    {
        defaults.filterType = "ChannelMath";
        defaults.name = "Channel Math (Wave Diff)";
        defaults.polyBandFreqCsv = "target|standard";
        defaults.gain = 5.0f;
        defaults.linked = true;
        defaults.solo = true;
        if (defaults.order <= 0)
            defaults.order = 14;
    }
    else if (builtinId.equalsIgnoreCase ("CHANNEL MATH JOINT")
             || builtinId.containsIgnoreCase ("CHANNEL MATH JOINT"))
    {
        defaults.filterType = "ChannelMathJointMonitor";
        defaults.name = "CHANNEL MATH JOINT";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("PSD WELCH")
             || builtinId.equalsIgnoreCase ("PSD_WELCH")
             || builtinId.containsIgnoreCase ("WELCH PSD"))
    {
        defaults.filterType = "PsdWelch";
        defaults.name = "PSD Welch";
        defaults.polyBandFreqCsv = "";
        defaults.gain = 1.0f;
        defaults.linked = true;
        defaults.solo = true;
        defaults.value = 50.0f;
        defaults.harmonics = 1024;
        defaults.freqHigh = 50.0f;
        defaults.freqLow = 0.0f;
        defaults.orderLow = 0;
        if (defaults.order <= 0)
            defaults.order = 15;
    }
    else if (builtinId.equalsIgnoreCase ("PSD WELCH MONITOR")
             || builtinId.containsIgnoreCase ("PSD WELCH MONITOR"))
    {
        defaults.filterType = "PsdWelchMonitor";
        defaults.name = "PSD WELCH MONITOR";
        defaults.gain = 100.0f;
        defaults.value = 50.0f;
        defaults.linked = true;
        defaults.orderLow = 0;
        defaults.zeroPhase = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("MORLET TFR")
             || builtinId.equalsIgnoreCase ("MORLET_TFR")
             || builtinId.containsIgnoreCase ("TFR MORLET"))
    {
        defaults.filterType = "MorletTfr";
        defaults.name = "Morlet TFR";
        defaults.polyBandFreqCsv = "";
        defaults.gain = 1.0f;
        defaults.linked = true;
        defaults.solo = true;
        defaults.value = 40.0f;
        defaults.harmonics = 20;
        defaults.freqHigh = 7.0f;
        defaults.freqLow = 4.0f;
        defaults.order = 0;
    }
    else if (builtinId.equalsIgnoreCase ("MORLET TFR MONITOR")
             || builtinId.equalsIgnoreCase ("MORLET HEATMAP")
             || builtinId.containsIgnoreCase ("TFR HEATMAP"))
    {
        defaults.filterType = "MorletTfrMonitor";
        defaults.name = "MORLET TFR MONITOR";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("FUNCTIONAL CONNECTIVITY")
             || builtinId.equalsIgnoreCase ("FUNCTIONAL_CONNECTIVITY"))
    {
        defaults.filterType = "FunctionalConnectivity";
        defaults.name = "FUNCTIONAL CONNECTIVITY";
        defaults.order = 0;
        defaults.linked = true;
        defaults.solo = true;
        defaults.zeroPhase = true;
    }
    else if (builtinId.equalsIgnoreCase ("FUNCTIONAL CONNECTIVITY MATRIX")
             || builtinId.equalsIgnoreCase ("CONNECTIVITY CHORD")
             || builtinId.containsIgnoreCase ("CONNECTIVITY MATRIX"))
    {
        defaults.filterType = "FunctionalConnectivityMonitor";
        defaults.name = "FC MATRIX / CHORD";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        defaults.linked = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("RESAMPLE")
             || builtinId.equalsIgnoreCase ("RESAMPLING")
             || builtinId.containsIgnoreCase ("RE-SAMPLE"))
    {
        defaults.filterType = "Resample";
        defaults.name = "Resampling";
        defaults.value = 250.0;
        defaults.orderLow = 0;
        defaults.linked = true;
        defaults.solo = true;
        defaults.zeroPhase = true;
    }
    else if (builtinId.equalsIgnoreCase ("RESAMPLE MONITOR")
             || builtinId.containsIgnoreCase ("RESAMPLING MONITOR"))
    {
        defaults.filterType = "ResampleMonitor";
        defaults.name = "RESAMPLE MONITOR";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        defaults.linked = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("DROP CHANNELS")
             || builtinId.equalsIgnoreCase ("DROP_CHANNELS")
             || builtinId.equalsIgnoreCase ("CHANNEL DROP"))
    {
        defaults.filterType = "DropChannels";
        defaults.name = "Drop Channels";
        defaults.order = 11;
        defaults.linked = true;
        defaults.solo = true;
        defaults.zeroPhase = true;
        defaults.gain = 1.0f;
    }
    else if (builtinId.equalsIgnoreCase ("DROP CHANNELS MONITOR")
             || builtinId.containsIgnoreCase ("CHANNEL DROP MONITOR"))
    {
        defaults.filterType = "DropChannelsMonitor";
        defaults.name = "DROP CHANNELS MONITOR";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        defaults.linked = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("EXPORT DATA")
             || builtinId.equalsIgnoreCase ("EXPORT_DATA"))
    {
        defaults.filterType = "ExportData";
        defaults.name = "EXPORT DATA";
        defaults.order = 3;
        defaults.linked = true;
        defaults.solo = true;
    }
    else if (builtinId.equalsIgnoreCase ("EXPORT MONITOR")
             || builtinId.containsIgnoreCase ("EXPORT DATA MONITOR"))
    {
        defaults.filterType = "ExportMonitor";
        defaults.name = "EXPORT MONITOR";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        defaults.linked = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("BASIC STATS TTEST")
             || builtinId.equalsIgnoreCase ("BASIC STATS")
             || builtinId.equalsIgnoreCase ("BASIC_STATS"))
    {
        defaults.filterType = "BasicStatsTtest";
        defaults.name = "BASIC STATS TTEST";
        defaults.order = 0;
        defaults.linked = true;
        defaults.solo = true;
        defaults.zeroPhase = true;
    }
    else if (builtinId.equalsIgnoreCase ("MANUAL INTERPOLATION")
             || builtinId.equalsIgnoreCase ("MANUAL_INTERPOLATION"))
    {
        defaults.filterType = "ManualInterpolation";
        defaults.name = "MANUAL INTERPOLATION";
        defaults.order = 12;
        defaults.linked = true;
        defaults.solo = true;
        defaults.zeroPhase = true;
    }
    else if (builtinId.equalsIgnoreCase ("BASIC STATS REPORT")
             || builtinId.containsIgnoreCase ("BASIC STATS MONITOR"))
    {
        defaults.filterType = "BasicStatsReportMonitor";
        defaults.name = "BASIC STATS REPORT";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        defaults.linked = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("MANUAL INTERPOLATION TOPO")
             || builtinId.containsIgnoreCase ("MANUAL INTERPOLATION MONITOR"))
    {
        defaults.filterType = "ManualInterpolationTopoMonitor";
        defaults.name = "MANUAL INTERPOLATION TOPO";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        defaults.linked = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("CONCATENATE")
             || builtinId.equalsIgnoreCase ("CONCATENATE EPOCHS")
             || builtinId.containsIgnoreCase ("EPOCH CONCAT"))
    {
        defaults.filterType = "ConcatenateEpochs";
        defaults.name = "Concatenate";
        defaults.order = 13;
        defaults.orderLow = 0;
        defaults.linked = true;
        defaults.solo = true;
        defaults.zeroPhase = true;
    }
    else if (builtinId.equalsIgnoreCase ("CONCATENATE MONITOR")
             || builtinId.containsIgnoreCase ("CONCAT MONITOR"))
    {
        defaults.filterType = "ConcatenateMonitor";
        defaults.name = "CONCATENATE MONITOR";
        defaults.gain = 100.0f;
        defaults.zeroPhase = true;
        defaults.linked = true;
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("EVENTS STEM MONITOR")
             || builtinId.equalsIgnoreCase ("EVENTS_STEM_MONITOR")
             || builtinId.containsIgnoreCase ("STEM PLOT"))
    {
        defaults.filterType = "EventsStemMonitor";
        defaults.name = "EVENTS STEM MONITOR";
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("MONITOR")
             || builtinId.equalsIgnoreCase ("VIEWER")
             || builtinId.equalsIgnoreCase ("VIEWER PLOT")
             || builtinId.equalsIgnoreCase ("PLOT HOST"))
    {
        defaults.filterType = "Monitor";
        if (defaults.order <= 0)
            defaults.order = 1;
    }
    else if (builtinId.equalsIgnoreCase ("POLY BAND PASS"))
    {
        defaults.filterType = "PolyBandPass";
        const auto arch = defaults.filterDesign.toUpperCase().trim();
        if (arch.isEmpty() || arch == "BUT" || arch == "BES" || arch == "CHE" || arch == "ELL")
            defaults.filterDesign = "IIR";
        if (defaults.order <= 0)
            defaults.order = 2;
        defaults.zeroPhase = true;
        if (defaults.value > 1.5)
            defaults.value = 0.0;
        if ((defaults.harmonics & 0x1f) == 0)
            defaults.harmonics = (1 << 2) | (1 << 3);
    }
    else if (isSvmDrop)
    {
        defaults.filterType = "SvmClassifier";
        defaults.name = "SVM";
        defaults.orderLow = 0;
        defaults.gain = 1.0f;
        if (toolTitle.isEmpty())
            toolTitle = "SVM (Support Vector Machine)";
    }
    else if (builtinId.equalsIgnoreCase ("EPOCHS VECTORIZER"))
    {
        defaults.filterType = "MlEpochsVectorizer";
        defaults.name = "Epochs Vectorizer";
    }
    else if (builtinId.equalsIgnoreCase ("LABEL EXTRACTOR"))
    {
        defaults.filterType = "MlLabelExtractor";
        defaults.name = "Label Extractor";
        defaults.orderLow = 0;
    }
    else if (builtinId.equalsIgnoreCase ("STANDARD SCALER"))
    {
        defaults.filterType = "MlStandardScaler";
        defaults.name = "Standard Scaler";
    }
    else if (builtinId.equalsIgnoreCase ("BANDPOWER EXTRACTOR"))
    {
        defaults.filterType = "MlBandpowerExtractor";
        defaults.name = "Bandpower Extractor";
    }
    else if (builtinId.equalsIgnoreCase ("TRAIN TEST SPLIT"))
    {
        defaults.filterType = "MlTrainTestSplit";
        defaults.name = "Train / Test Split";
        defaults.gain = 0.2f;
    }
    else if (builtinId.equalsIgnoreCase ("LEAKAGE AUDITOR")
             || builtinId.equalsIgnoreCase ("LEAKAGE INTEGRITY AUDITOR"))
    {
        defaults.filterType = "MlLeakageAuditor";
        defaults.name = "Leakage & Integrity Auditor";
    }
    else if (builtinId.equalsIgnoreCase ("MODEL FIT"))
    {
        defaults.filterType = "MlModelFit";
        defaults.name = "Model Fit";
    }
    else if (builtinId.equalsIgnoreCase ("MODEL PREDICT"))
    {
        defaults.filterType = "MlModelPredict";
        defaults.name = "Model Predict";
    }
    else if (builtinId.equalsIgnoreCase ("CONFUSION MATRIX MONITOR")
             || builtinId.equalsIgnoreCase ("CONFUSION_MATRIX_MONITOR"))
    {
        defaults.filterType = "ConfusionMatrixMonitor";
        defaults.name = "Confusion Matrix Monitor";
    }
    else if (builtinId.equalsIgnoreCase ("CLASSIFICATION REPORT")
             || builtinId.equalsIgnoreCase ("CLASSIFICATION REPORT MONITOR")
             || builtinId.equalsIgnoreCase ("CLASSIFICATION_REPORT_MONITOR"))
    {
        defaults.filterType = "ClassificationReportMonitor";
        defaults.name = "Classification Report";
    }
    canvas.parent_.pushBuilderCanvasStateForUndo();
    const int newId = graph.addToolNode (dropPos, toolTitle, builtinId, sbuilderPath, defaults, -2);
    selectedNodeId_ = newId;
    syncSelectionBar();
    if (isSvmDrop)
        canvas.parent_.updateStatus ("BUILDER - SVM placed: MODEL OUT emits untrained sklearn.svm.SVC");
    else if (isMlDrop)
        canvas.parent_.updateStatus ("BUILDER - ML card placed: wire DATA/TARGET/MODEL ports (link tool)");
    else if (isCmMonitorDrop)
        canvas.parent_.updateStatus ("BUILDER - Confusion Matrix Monitor: link PRED + TRUTH (magenta ports)");
    else if (isCrMonitorDrop)
        canvas.parent_.updateStatus ("BUILDER - Classification Report: link PRED + TRUTH (magenta ports)");
    else if (isRocMonitorDrop)
        canvas.parent_.updateStatus ("BUILDER - ROC & AUC Monitor: link PRED + TRUTH (needs y_prob from Model Predict)");
    else
        canvas.parent_.updateStatus ("BUILDER - tool placed: connect it to EEG (link tool)");
}

juce::Point<int> BuilderCanvas::canvasLocalPointToContentDropPosition (juce::Point<int> canvasLocal) const
{
    juce::Point<int> dropPos = content_.getLocalPoint (this, canvasLocal);
    const int dropH = BuilderGraph::cardHeightForParamCount (4, false);
    dropPos.x -= BuilderGraph::cardWidth / 2;
    dropPos.y -= dropH / 2;
    dropPos.x = juce::jlimit (0, content_.getWidth() - BuilderGraph::cardWidth, dropPos.x);
    dropPos.y = juce::jlimit (0, content_.getHeight() - dropH, dropPos.y);
    return dropPos;
}

void BuilderCanvas::selectNode (const int nodeId)
{
    content_.selectedNodeId_ = nodeId;
    content_.syncSelectionBar();
    repaint();
}

bool BuilderCanvas::isInterestedInFileDrag (const juce::StringArray& files)
{
    return isInterestedInEegFileDrag (files);
}

void BuilderCanvas::fileDragEnter (const juce::StringArray&, int, int)
{
    fileDragHover_ = true;
    content_.dragHover_ = true;
    content_.repaint();
}

void BuilderCanvas::fileDragExit (const juce::StringArray&)
{
    fileDragHover_ = false;
    content_.dragHover_ = false;
    content_.repaint();
}

void BuilderCanvas::filesDropped (const juce::StringArray& files, int x, int y)
{
    fileDragHover_ = false;
    content_.dragHover_ = false;

    const juce::Point<int> dropPos = canvasLocalPointToContentDropPosition ({ x, y });

    if (auto datasetDir = inferDatasetDirectoryFromDroppedFiles (files))
    {
        parent_.importFolderAsDatasetOnBuilderCanvas (*datasetDir, dropPos);
        content_.repaint();
        repaint();
        return;
    }

    parent_.importDroppedPaths (files);
    content_.repaint();
    repaint();
}

//==============================================================================
juce::Rectangle<float> BuilderCanvas::visibleContentBounds() const
{
    const float zoom = juce::jmax (0.01f, viewZoom_);
    return { (float) viewPanX_ / zoom,
             (float) viewPanY_ / zoom,
             (float) getWidth() / zoom,
             (float) getHeight() / zoom };
}

BuilderCanvas::BuilderCanvas (MainComponent& parent)
    : parent_ (parent),
      content_ (*this),
      hud_ (*this)
{
    addAndMakeVisible (content_);
    addAndMakeVisible (runToolbar_);
    addAndMakeVisible (hud_);
    runToolbar_.onRunClicked = [this]
    {
        parent_.runBuilderPipeline();
        syncRunButtonFromPipeline();
        startTimer (8);
    };
    runToolbar_.onStopClicked = [this]
    {
        parent_.cancelBuilderPipelineRun();
        syncRunButtonFromPipeline();
    };
}

void BuilderCanvas::syncRunButtonFromPipeline()
{
    runToolbar_.setRunning (parent_.isBuilderPipelineProcessing());
}

void BuilderCanvas::mouseEnter (const juce::MouseEvent& e)
{
    parent_.lastInteracted2DView_ = this;
    parent_.noteMainAreaContentFocused (this);
    juce::Component::mouseEnter (e);
}

void BuilderCanvas::updateContentExtentFromGraph()
{
    const int recIdx = parent_.builderGraph_.getPrimaryRecordingIndex();
    const Recording* rec = (recIdx >= 0 && recIdx < (int) parent_.recordings.size())
                             ? parent_.recordings[(size_t) recIdx].get()
                             : nullptr;
    const auto needed = parent_.builderGraph_.requiredCanvasContentSize (canvasWidth_, canvasHeight_, rec);
    const int contentW = juce::jmax (needed.x, (int) std::ceil ((float) juce::jmax (1, getWidth()) / minZoom_));
    const int contentH = juce::jmax (needed.y, (int) std::ceil ((float) juce::jmax (1, getHeight()) / minZoom_));
    if (content_.getWidth() != contentW || content_.getHeight() != contentH)
        content_.setBounds (0, 0, contentW, contentH);
}

void BuilderCanvas::resized()
{
    updateMinZoom();
    updateContentExtentFromGraph();
    if (viewZoom_ < minZoom_)
        viewZoom_ = minZoom_;

    if (! initialViewCentered_ && getWidth() > 0 && getHeight() > 0)
    {
        computeFitToNodesView (viewZoom_, viewPanX_, viewPanY_);
        zoomTarget_ = viewZoom_;
        initialViewCentered_ = true;
    }

    clampViewPan();
    updateContentTransform();

    constexpr int toolbarW = BuilderRunToolbar::preferredWidth;
    constexpr int toolbarH = BuilderRunToolbar::preferredHeight;
    runToolbar_.setBounds (getWidth() - toolbarW - kToolbarMargin,
                           kToolbarMargin,
                           toolbarW,
                           toolbarH);

    constexpr int hudH = 26;
    constexpr int hudMargin = 6;
    hud_.setBounds (hudMargin,
                    getHeight() - hudH - hudMargin,
                    juce::jmax (200, getWidth() - hudMargin * 2),
                    hudH);
    hud_.toFront (false);
    runToolbar_.toFront (false);
}

void BuilderCanvas::updateMinZoom()
{
    if (getWidth() > 0 && getHeight() > 0)
    {
        minZoom_ = juce::jmin ((float) getWidth() / (float) canvasWidth_,
                               (float) getHeight() / (float) canvasHeight_);
        minZoom_ = juce::jmax (0.01f, minZoom_);
    }
}

void BuilderCanvas::clampViewPan()
{
    updateContentExtentFromGraph();
    const int cw = content_.getWidth();
    const int ch = content_.getHeight();
    const float scaledW = (float) cw * viewZoom_;
    const float scaledH = (float) ch * viewZoom_;
    const int vw = juce::jmax (1, getWidth());
    const int vh = juce::jmax (1, getHeight());
    const int slackX = juce::jmax (96, vw / 4);
    const int slackY = juce::jmax (96, vh / 4);
    const int maxPanX = juce::jmax (0, (int) (scaledW - (float) vw));
    const int maxPanY = juce::jmax (0, (int) (scaledH - (float) vh));
    viewPanX_ = juce::jlimit (-slackX, maxPanX + slackX, viewPanX_);
    viewPanY_ = juce::jlimit (-slackY, maxPanY + slackY, viewPanY_);
}

void BuilderCanvas::clearTransientInteractionState()
{
    content_.svmSliderDragNodeId_ = -1;
    content_.svmSliderDragParamIndex_ = -1;
    content_.draggedNodeId = -1;
    content_.skipFirstDragFrame_ = false;
    content_.isPanning = false;
    content_.isPanningWithToolButton_ = false;
    content_.emptySpacePressActive_ = false;
    content_.panVelX_ = content_.panVelY_ = 0.0f;
    content_.pendingLinkOutputNodeId = -1;
    content_.pendingViewOutNodeId = -1;
    content_.pendingModelOutNodeId = -1;
    content_.pendingMlDataOutNodeId_ = -1;
    content_.pendingMlDataOutPort_ = 0;
    content_.pendingMlTargetOutNodeId_ = -1;
    content_.pendingMlTargetOutPort_ = 0;
    content_.pendingMlGraphOutNodeId_ = -1;
    content_.pendingMlHistoryOutNodeId_ = -1;
    content_.pendingMlSpikesOutNodeId_ = -1;
}

void BuilderCanvas::updateContentTransform()
{
    content_.setTransform (juce::AffineTransform::translation ((float) -viewPanX_, (float) -viewPanY_)
                             .scaled (viewZoom_));
    repaint();
    hud_.repaint();
}

void BuilderCanvas::setViewPan (int panX, int panY)
{
    viewPanX_ = panX;
    viewPanY_ = panY;
    clampViewPan();
    updateContentTransform();
}

void BuilderCanvas::addViewPan (int deltaX, int deltaY)
{
    viewPanX_ += deltaX;
    viewPanY_ += deltaY;
    clampViewPan();
    updateContentTransform();
}

void BuilderCanvas::refreshMonitorPlotsIfZoomChanged()
{
    if (lastMonitorPlotRefreshZoom_ < 0.0f
        || std::abs (viewZoom_ - lastMonitorPlotRefreshZoom_) > 0.04f)
    {
        lastMonitorPlotRefreshZoom_ = viewZoom_;
        parent_.refreshBuilderMonitorPlots();
    }
}

void BuilderCanvas::setViewZoom (float zoom)
{
    viewZoom_ = juce::jlimit (minZoom_, maxZoom_, zoom);
    zoomTarget_ = viewZoom_;
    clampViewPan();
    updateContentTransform();
    refreshMonitorPlotsIfZoomChanged();
}

void BuilderCanvas::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    parent_.lastInteracted2DView_ = this;
    parent_.noteMainAreaContentFocused (this);
    if (e.mods.isShiftDown())
        return;
    const int pct = juce::jlimit (1, 25, parent_.getZoomWheelSensitivityPercent());
    const float zoomStep = 1.0f + (float) pct / 100.0f;
    float newZoom = viewZoom_ * (w.deltaY > 0.0f ? zoomStep : (w.deltaY < 0.0f ? 1.0f / zoomStep : 1.0f));
    setViewZoom (newZoom);
}

void BuilderCanvas::animateZoomTo (float targetZoom)
{
    zoomTarget_ = juce::jlimit (minZoom_, maxZoom_, targetZoom);
    if (std::abs (viewZoom_ - zoomTarget_) < 0.0001f)
        return;
    startTimer (8);
}

void BuilderCanvas::computeFitToNodesView (float& targetZoom, int& targetPanX, int& targetPanY)
{
    updateContentExtentFromGraph();

    const int recIdx = parent_.builderGraph_.getPrimaryRecordingIndex();
    const Recording* rec = (recIdx >= 0 && recIdx < (int) parent_.recordings.size())
                             ? parent_.recordings[(size_t) recIdx].get()
                             : nullptr;

    constexpr int pad = 96;
    auto bounds = parent_.builderGraph_.nodesContentBounds (rec).expanded (pad);
    const juce::Rectangle<int> contentBounds { 0, 0, juce::jmax (1, content_.getWidth()), juce::jmax (1, content_.getHeight()) };

    // Robust fit: ignore spatial outlier cards so one accidental far-away card does not
    // force a global zoom-out that makes the whole plan look empty.
    const auto& nodes = parent_.builderGraph_.getNodes();
    if (nodes.size() >= 4)
    {
        std::vector<int> cx;
        std::vector<int> cy;
        cx.reserve (nodes.size());
        cy.reserve (nodes.size());
        std::vector<juce::Rectangle<int>> cards;
        cards.reserve (nodes.size());

        for (const auto& n : nodes)
        {
            const int h = BuilderGraph::cardHeightForNode (n, rec);
            juce::Rectangle<int> r (n.position.x, n.position.y, BuilderGraph::cardWidth, juce::jmax (1, h));
            r = r.getIntersection (contentBounds);
            if (r.isEmpty())
                continue;
            cards.push_back (r);
            cx.push_back (r.getCentreX());
            cy.push_back (r.getCentreY());
        }

        if (cards.size() >= 4)
        {
            auto quartileBounds = [] (std::vector<int>& v) -> std::pair<int, int>
            {
                std::sort (v.begin(), v.end());
                const size_t q1i = v.size() / 4;
                const size_t q3i = (v.size() * 3) / 4;
                const int q1 = v[q1i];
                const int q3 = v[q3i];
                const int iqr = juce::jmax (1, q3 - q1);
                return { q1 - 2 * iqr, q3 + 2 * iqr };
            };

            auto cxCopy = cx;
            auto cyCopy = cy;
            const auto [minXKeep, maxXKeep] = quartileBounds (cxCopy);
            const auto [minYKeep, maxYKeep] = quartileBounds (cyCopy);

            juce::Rectangle<int> filtered;
            int kept = 0;
            for (const auto& r : cards)
            {
                const int x = r.getCentreX();
                const int y = r.getCentreY();
                if (x < minXKeep || x > maxXKeep || y < minYKeep || y > maxYKeep)
                    continue;
                filtered = kept == 0 ? r : filtered.getUnion (r);
                ++kept;
            }

            if (kept >= 2)
                bounds = filtered.expanded (pad).getIntersection (contentBounds);
        }
    }

    // Protect against transient/aberrant bounds causing extreme zoom-out.
    if (! bounds.intersects (contentBounds))
        bounds = contentBounds.reduced (juce::jmin (contentBounds.getWidth() / 4, 96),
                                        juce::jmin (contentBounds.getHeight() / 4, 96));
    else
        bounds = bounds.getIntersection (contentBounds);

    const int minFitW = juce::jmax (BuilderGraph::cardWidth, 320);
    const int minFitH = juce::jmax (BuilderGraph::cardHeightForParamCount (3, false), 220);
    if (bounds.getWidth() < minFitW || bounds.getHeight() < minFitH)
    {
        const int cx = bounds.getCentreX();
        const int cy = bounds.getCentreY();
        bounds = juce::Rectangle<int> (minFitW, minFitH).withCentre ({ cx, cy }).getIntersection (contentBounds);
    }

    if (bounds.isEmpty())
    {
        const auto visible = visibleContentBounds().toNearestInt();
        const int w = juce::jmax (contentBounds.getWidth() / 3, BuilderGraph::cardWidth);
        const int h = juce::jmax (contentBounds.getHeight() / 3, BuilderGraph::cardHeightForParamCount (3, false));
        bounds = juce::Rectangle<int> (w, h).withCentre (visible.getCentre()).getIntersection (contentBounds);
    }

    const float vw = (float) juce::jmax (1, getWidth());
    const float vh = (float) juce::jmax (1, getHeight());
    float z = juce::jmin (vw / (float) juce::jmax (1, bounds.getWidth()),
                          vh / (float) juce::jmax (1, bounds.getHeight()));
    targetZoom = juce::jlimit (minZoom_, maxZoom_, z);

    targetPanX = (int) std::round ((float) bounds.getCentreX() * targetZoom - vw * 0.5f);
    targetPanY = (int) std::round ((float) bounds.getCentreY() * targetZoom - vh * 0.5f);
}

void BuilderCanvas::animateFitViewToDefault()
{
    cancelPanAndFitAnimation();
    computeFitToNodesView (zoomTarget_, fitTargetPanX_, fitTargetPanY_);
    fitAnimationActive_ = true;
    startTimer (8);
}

void BuilderCanvas::fitViewToDefault()
{
    animateFitViewToDefault();
}

void BuilderCanvas::cancelPanAndFitAnimation()
{
    panInertiaActive_ = false;
    panInertiaVelX_ = panInertiaVelY_ = 0.0f;
    fitAnimationActive_ = false;
}

void BuilderCanvas::startPanInertia (float vx, float vy)
{
    panInertiaVelX_ = vx;
    panInertiaVelY_ = vy;
    panInertiaActive_ = (std::abs (vx) >= 0.3f || std::abs (vy) >= 0.3f);
    if (panInertiaActive_)
        startTimer (8);
}

void BuilderCanvas::timerCallback()
{
    const float zoomEase = 0.18f;
    const float panEase = 0.16f;
    const float panFriction = 0.92f;
    const float panStopThreshold = 0.25f;
    bool needTimer = false;

    if (fitAnimationActive_)
    {
        float diffZoom = zoomTarget_ - viewZoom_;
        if (std::abs (diffZoom) >= 0.001f)
            viewZoom_ += diffZoom * zoomEase;
        else
            viewZoom_ = zoomTarget_;

        int diffPanX = fitTargetPanX_ - viewPanX_;
        int diffPanY = fitTargetPanY_ - viewPanY_;
        if (std::abs (diffPanX) <= 2 && std::abs (diffPanY) <= 2)
        {
            viewPanX_ = fitTargetPanX_;
            viewPanY_ = fitTargetPanY_;
            fitAnimationActive_ = false;
        }
        else
        {
            int stepX = (int) ((float) diffPanX * panEase);
            int stepY = (int) ((float) diffPanY * panEase);
            if (stepX == 0 && diffPanX != 0)
                stepX = diffPanX > 0 ? 1 : -1;
            if (stepY == 0 && diffPanY != 0)
                stepY = diffPanY > 0 ? 1 : -1;
            viewPanX_ += stepX;
            viewPanY_ += stepY;
        }
        needTimer = fitAnimationActive_;
    }

    if (! fitAnimationActive_)
    {
        const float diff = zoomTarget_ - viewZoom_;
        if (std::abs (diff) >= 0.001f)
        {
            viewZoom_ += diff * zoomEase;
            needTimer = true;
        }
        else
        {
            viewZoom_ = zoomTarget_;
        }
    }

    if (panInertiaActive_ && ! fitAnimationActive_)
    {
        const int dx = (int) std::round (panInertiaVelX_);
        const int dy = (int) std::round (panInertiaVelY_);
        if (dx != 0 || dy != 0)
        {
            const int prevX = viewPanX_;
            const int prevY = viewPanY_;
            addViewPan (dx, dy);
            if (viewPanX_ == prevX)
                panInertiaVelX_ = 0.0f;
            if (viewPanY_ == prevY)
                panInertiaVelY_ = 0.0f;
        }
        panInertiaVelX_ *= panFriction;
        panInertiaVelY_ *= panFriction;
        if (std::abs (panInertiaVelX_) < panStopThreshold && std::abs (panInertiaVelY_) < panStopThreshold)
        {
            panInertiaVelX_ = 0.0f;
            panInertiaVelY_ = 0.0f;
            panInertiaActive_ = false;
        }
        else
        {
            needTimer = true;
        }
    }

    clampViewPan();
    updateContentTransform();

    if (std::abs (viewZoom_ - zoomTarget_) < 0.001f)
        refreshMonitorPlotsIfZoomChanged();

    if (! needTimer)
        stopTimer();
}
