#pragma once

#include "BuilderGraph.h"
#include "BuilderRunToolbar.h"
#include "BuilderCanvasHud.h"
#include <JuceHeader.h>
#include <memory>

class MainComponent;
class BuilderNodeSelectionBar;
class BuilderCardWebEditorHost;

/** BUILDER 2D canvas (content + pan/zoom, same model as HomeCanvas). */
class BuilderCanvas : public juce::Component,
                        public juce::Timer,
                        public juce::FileDragAndDropTarget
{
public:
    explicit BuilderCanvas (MainComponent& parent);

    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    juce::Point<int> canvasLocalPointToContentDropPosition (juce::Point<int> canvasLocal) const;
    void selectNode (int nodeId);
    void mouseEnter (const juce::MouseEvent& e) override;
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;
    void timerCallback() override;

    float getViewZoom() const { return viewZoom_; }
    int getViewPanX() const { return viewPanX_; }
    int getViewPanY() const { return viewPanY_; }

    /** Visible region in canvas content coordinates (inverse of pan/zoom). */
    juce::Rectangle<float> visibleContentBounds() const;
    void animateZoomTo (float targetZoom);
    void fitViewToDefault();
    void syncRunButtonFromPipeline();
    int getSelectedNodeId() const { return content_.selectedNodeId_; }

    void setViewPan (int panX, int panY);
    void addViewPan (int deltaX, int deltaY);
    void setViewZoom (float zoom);
    void updateContentTransform();
    void updateMinZoom();
    void updateContentExtentFromGraph();
    void clampViewPan();
    void cancelPanAndFitAnimation();
    void startPanInertia (float vx, float vy);
    void animateFitViewToDefault();
    void computeFitToNodesView (float& targetZoom, int& targetPanX, int& targetPanY);
    void clearTransientInteractionState();

    struct Content : public juce::Component,
                     public juce::DragAndDropTarget,
                     private juce::TextEditor::Listener
    {
        explicit Content (BuilderCanvas& owner);
        ~Content() override;

        void syncSelectionBar();
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseMove (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override;
        void mouseDoubleClick (const juce::MouseEvent& e) override;
        void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;

        bool isInterestedInDragSource (const SourceDetails&) override;
        void itemDragEnter (const SourceDetails&) override;
        void itemDragExit (const SourceDetails&) override;
        void itemDropped (const SourceDetails&) override;

        BuilderCanvas& canvas;

        bool isPanning = false;
        bool isPanningWithToolButton_ = false;
        juce::Point<int> lastPanPos;
        int draggedNodeId = -1;
        juce::Point<int> dragStartPos;
        juce::Point<int> dragStartMousePos;
        bool skipFirstDragFrame_ = false;
        juce::uint32 lastCardDragRepaintMs_ = 0;
        int pendingLinkOutputNodeId = -1;
        int pendingViewOutNodeId = -1;
        int pendingModelOutNodeId = -1;
        int pendingMlDataOutNodeId_ = -1;
        int pendingMlDataOutPort_ = 0;
        int pendingMlTargetOutNodeId_ = -1;
        int pendingMlTargetOutPort_ = 0;
        int pendingMlGraphOutNodeId_ = -1;
        int pendingMlHistoryOutNodeId_ = -1;
        int pendingMlSpikesOutNodeId_ = -1;
        int svmSliderDragNodeId_ = -1;
        int svmSliderDragParamIndex_ = -1;
        int selectedNodeId_ = -1;
        std::unique_ptr<BuilderNodeSelectionBar> selectionBar_;
        std::unique_ptr<BuilderCardWebEditorHost> webEditorHost_;
        float panVelX_ = 0.0f;
        float panVelY_ = 0.0f;
        bool dragHover_ = false;
        bool emptySpacePressActive_ = false;
        juce::Point<int> emptySpacePressPos_;

    private:
        const Recording* recordingFor (const BuilderGraph::Node& node) const;
        int cardHeightFor (const BuilderGraph::Node& node) const;
        bool canMoveCards() const;
        bool isPanToolActive() const;
        bool canAutoPanOnEmptyDrag() const;
        bool shouldPanEmptyCanvasBackground (const juce::MouseEvent& e) const;
        void beginEmptyCanvasPan (const juce::MouseEvent& e);
        bool isLinkToolActive() const;
        void clearPendingLinks();
        void beginPanGesture (juce::Point<int> mousePos, bool fromToolButton);
        bool isNearAnyLinkPort (juce::Point<int> p) const;
        void handleDropPayload (const juce::String& payload, juce::Point<int> dropPos);
        int hitTestNodeCard (juce::Point<int> p) const;
        juce::Point<int> outPort (const BuilderGraph::Node& n) const;
        juce::Point<int> inPort (const BuilderGraph::Node& n) const;
        juce::Point<int> in2Port (const BuilderGraph::Node& n) const;
        bool hitOutPort (int nodeId, juce::Point<int> p) const;
        bool hitInPort (int nodeId, juce::Point<int> p) const;
        bool hitIn2Port (int nodeId, juce::Point<int> p) const;
        bool hitViewOutPort (int nodeId, juce::Point<int> p) const;
        bool hitViewInPort (int nodeId, juce::Point<int> p) const;
        bool hitModelOutPort (int nodeId, juce::Point<int> p) const;
        bool hitModelInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlDataOutPort (int nodeId, int portIndex, juce::Point<int> p) const;
        bool hitMlGraphOutPort (int nodeId, juce::Point<int> p) const;
        bool hitMlGraphInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlDataInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlTestDataInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlDomainTargetDataInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlSyntheticDataInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlTargetOutPort (int nodeId, int portIndex, juce::Point<int> p) const;
        bool hitMlTargetInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlPredInPort (int nodeId, juce::Point<int> p) const;
        bool hitHistoryOutPort (int nodeId, juce::Point<int> p) const;
        bool hitHistoryInPort (int nodeId, juce::Point<int> p) const;
        bool hitMlSpikesOutPort (int nodeId, juce::Point<int> p) const;
        bool hitMlSpikesInPort (int nodeId, juce::Point<int> p) const;
        bool handleConfusionMatrixMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleGraphStructureViewerParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleAutoencoderParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleReconMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleLatentExplorerParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleMlModelInspectorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleFcMatrixMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleRocAucMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleSvmParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleRiemannParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleRiemannManifoldParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleMlParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleNotchParamClick (juce::Point<int> p);
        bool handleHighPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleLowPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleBandPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handlePolyBandPassParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleCarParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleCsdParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleCspParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleIcaParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handlePsdParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleViewerInspectMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleErpParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleTrialMapParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleEpochingMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleAutoRejectLogMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleMneThresholdMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleAveragingJointMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleChannelMathJointMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handlePsdWelchMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleMorletTfrMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleResampleMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleDropChannelsMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleDatasetParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleConcatenateMonitorParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleScatterParamClick (const BuilderGraph::Node& node, juce::Point<int> p);
        bool handleEventsReadParamClick (juce::Point<int> p);
        bool handleEventMapperParamClick (juce::Point<int> p);
        bool handleLatencyShifterParamClick (juce::Point<int> p);
        bool handleBehavioralLinkerParamClick (juce::Point<int> p);
        bool handleRejectParamClick (juce::Point<int> p);
        void showNotchOrderDropdown (int nodeId);
        void showNotchTopologyDropdown (int nodeId);
        void showHighPassArchitectureDropdown (int nodeId);
        void showHighPassPhaseDropdown (int nodeId);
        void showLowPassArchitectureDropdown (int nodeId);
        void showLowPassPhaseDropdown (int nodeId);
        void showBandPassPresetDropdown (int nodeId);
        void showBandPassArchitectureDropdown (int nodeId);
        void showBandPassPhaseDropdown (int nodeId);
        void showPolyBandPassCombineDropdown (int nodeId);
        void showPolyBandPassArchitectureDropdown (int nodeId);
        void showPolyBandPassPhaseDropdown (int nodeId);
        void showMneThresholdViewDropdown (int nodeId);
        void showMneThresholdTargetDropdown (int nodeId);
        void showDropChannelsPicker (int nodeId);
        void showManualInterpolationChannelPicker (int nodeId);
        void showBasicStatsChannelPicker (int nodeId);
        void rerunBuilderPipelineIfCached (int nodeId);

        void dismissParamTextEditor (bool commit);
        void beginParamTextEdit (int nodeId, int paramIndex);
        void textEditorReturnKeyPressed (juce::TextEditor&) override;
        void textEditorFocusLost (juce::TextEditor&) override;

        std::unique_ptr<juce::TextEditor> paramTextEditor_;
        int paramTextEditNodeId_ = -1;
        int paramTextEditParamIndex_ = -1;
        juce::String paramTextEditOriginal_;
    };

    static constexpr int canvasWidth_ = 50000;
    static constexpr int canvasHeight_ = 50000;

    MainComponent& parent_;
    Content content_;
    BuilderRunToolbar runToolbar_;
    BuilderCanvasHud hud_;
    static constexpr int kToolbarMargin = 10;

    float viewZoom_ = 1.0f;
    float minZoom_ = 0.2f;
    static constexpr float maxZoom_ = 10.0f;
    int viewPanX_ = 0;
    int viewPanY_ = 0;
    bool initialViewCentered_ = false;

    float zoomTarget_ = 1.0f;
    float lastMonitorPlotRefreshZoom_ = -1.0f;

    void refreshMonitorPlotsIfZoomChanged();
    float panInertiaVelX_ = 0.0f;
    float panInertiaVelY_ = 0.0f;
    bool panInertiaActive_ = false;
    bool fitAnimationActive_ = false;
    int fitTargetPanX_ = 0;
    int fitTargetPanY_ = 0;
    bool fileDragHover_ = false;
};
