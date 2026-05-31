#pragma once
#include <array>
#include <atomic>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <JuceHeader.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "Tools/Recording.h"
#include "Tools/SignalProcessor.h"
#include "Tools/ModernLookAndFeel.h"
#include "Tools/FilterParametersWindow.h"
#include "Tools/NotchWindow.h"
#include "Tools/BandB1Window.h"
#include "Tools/SignalProcessorWindow.h"
#include "Tools/SensorHealthCheckWindow.h"
#include "Tools/StatsWindow.h"
#include "Tools/TemplateWindow.h"
#include "Tools/KnobWindow.h"
#include "Tools/TestWindow.h"
#include "Tools/KestrelWindow.h"
#include "Tools/NaiveBayesQdaWindow.h"
#include "Tools/PreferencesWindow.h"
#include "Tools/ReRefWindow.h"
#include "Tools/Map2DWindow.h"
#include "Tools/TopomapWindow.h"
#include "Tools/R1RejectWindow.h"
#include "GraphEngine.h"
#include "BuilderCanvas.h"
#include "BuilderGraph.h"
#include "BuilderSideRail.h"
#include "BuilderNodeInfoPanel.h"
#include "Import/EegImportFacade.h"
#include "BuilderSidePanel.h"
#include "BuilderLibraryModal.h"
#include "CodeTokenisers.h"

// forward declare ICAWindow to avoid include cycles in headers
class ICAWindow;

/** Suivi des imports de dossier (plusieurs fichiers asynchrones). */
struct FolderImportBatchState
{
    int pendingImports = 0;
    int successCount = 0;
    int failCount = 0;
    std::vector<std::function<void()>> whenIdleCallbacks;
};

using FolderImportBatchPtr = std::shared_ptr<FolderImportBatchState>;

//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/
class MainComponent  : public juce::Component,
                       public juce::MenuBarModel,
                       public juce::DragAndDropContainer,
                       public juce::FileDragAndDropTarget
{
    friend class BuilderCanvas;

public:
    //==============================================================================
    MainComponent();
    ~MainComponent() override;
    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;

    /** Dernier contenu de la zone d’onglets ayant reçu une interaction (split / quad) : barre basse visualiseur. */
    void noteMainAreaContentFocused (juce::Component* c) noexcept { lastInteractedMainAreaContent_ = c; }
    
    // MenuBarModel implementation
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex (int menuIndex, const juce::String& menuName) override;
    void menuItemSelected (int menuItemID, int topLevelMenuIndex) override;

    /** Cible « racine » pour glisser-déposer OS : JUCE remonte aux parents depuis le composant sous le curseur. */
    bool isInterestedInFileDrag (const juce::StringArray& files) override;
    void fileDragEnter (const juce::StringArray& files, int x, int y) override;
    void fileDragExit (const juce::StringArray& files) override;
    void filesDropped (const juce::StringArray& files, int x, int y) override;

    /** Glisser-déposer système / fenêtre principale : un point d’entrée pour tous les imports. */
    void importDroppedPaths (const juce::StringArray& paths);

    // ── Builder subsystem public interface ──────────────────────────
    BuilderGraph&       getBuilderGraph() noexcept;
    const BuilderGraph& getBuilderGraph() const noexcept;

    int                 getRecordingCount() const noexcept;
    Recording*          getRecording (int index) noexcept;
    const Recording*    getRecording (int index) const noexcept;

    void                updateStatus (const juce::String& text);
    bool                isMainAreaShowingComponent (const juce::Component* c) const noexcept;
    juce::String        formatBuilderCanvasHudLine (float fps) const;

    /** Declarative ML/DL pipeline phases (RunPhaseOrder); invoked from RunScheduler. */
    void runSchedulerMlDlPipeline();
    void promptNewUserCard();

private:
    // Enum pour les catégories de tools
    enum class ToolCategory
    {
        Filters,
        Visualizers,
        Analyzers,
        Cleaning,
        UI,
        Classifiers
    };
    
    // Composant pour un outil dans la boîte à outils
    struct ToolItem : public juce::Component
    {
        ToolItem(const juce::String& name, ToolCategory category);
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& e) override;
        
        juce::String toolName;
        ToolCategory category;
    };
    
    // Composant pour une catégorie de tools (avec header pliable)
    struct ToolCategorySection : public juce::Component
    {
        ToolCategorySection(const juce::String& categoryName, ToolCategory category);
        void paint(juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;
        
        void addTool(ToolItem* tool);
        void setExpanded(bool expanded);
        bool isExpanded() const { return expanded_; }
        /** Hauteur totale (header + outils) pour le layout. */
        int getPreferredHeight() const;

        juce::String categoryName;
        ToolCategory category;
        bool expanded_ = true;
        std::vector<ToolItem*> tools;
        juce::Rectangle<int> headerBounds;
    };

    // Composant pour la boîte à outils
    struct Toolbox : public juce::Component
    {
        Toolbox();
        void paint(juce::Graphics& g) override;
        void resized() override;
        
        ToolCategorySection filtersSection { "FILTERS", ToolCategory::Filters };
        ToolCategorySection visualizersSection { "VISUALIZERS", ToolCategory::Visualizers };
        ToolCategorySection analyzersSection { "ANALYZERS", ToolCategory::Analyzers };
        ToolCategorySection cleaningSection { "CLEANING", ToolCategory::Cleaning };
        ToolCategorySection uiSection { "UI", ToolCategory::UI };
        ToolCategorySection classifiersSection { "CLASSIFIERS", ToolCategory::Classifiers };
        
        ToolItem filterProTool { "FILTER PRO", ToolCategory::Filters };
        ToolItem notchTool { "NOTCH", ToolCategory::Filters };
        ToolItem bandB1Tool { "BAND B1", ToolCategory::Filters };
        ToolItem bandB2Tool { "BAND B2", ToolCategory::Filters };
        ToolItem reRefTool { "RE-REF", ToolCategory::Filters };
        ToolItem map2DTool { "2D MAP", ToolCategory::Visualizers };
        ToolItem topomapTool { "TOPOMAP", ToolCategory::Visualizers };
        ToolItem r1RejectTool { "R1 REJECT", ToolCategory::Cleaning };
        ToolItem icaTool { "NEURICA", ToolCategory::Cleaning };
        ToolItem signalProcessorTool { "SIGNAL PROCESSOR", ToolCategory::Visualizers };
        ToolItem sensorHealthCheckTool { "SENSOR HEALTH CHECK", ToolCategory::Analyzers };
        ToolItem statssTool { "STATSS", ToolCategory::Analyzers };
        ToolItem templateTool { "TEMPLATE", ToolCategory::Visualizers };
        ToolItem testTool { "Exponent", ToolCategory::Visualizers };
        ToolItem kestrelTool { "Kestrel", ToolCategory::Visualizers };
        ToolItem eegnetTool { "EEGNET", ToolCategory::Visualizers };
        ToolItem knobTool { "KNOB", ToolCategory::UI };
        ToolItem naiveBayesQdaTool { NaiveBayesQdaTool::displayName(), ToolCategory::Classifiers };
    };

    // Composant pour la bande de traitement (Drop Zone)
    struct ProcessingStrip : public juce::Component, public juce::DragAndDropTarget
    {
        ProcessingStrip(MainComponent& p);
        void paint(juce::Graphics& g) override;
        void resized() override;
        
        // DragAndDropTarget implementation
        bool isInterestedInDragSource (const juce::DragAndDropTarget::SourceDetails& dragSourceDetails) override;
        void itemDropped (const juce::DragAndDropTarget::SourceDetails& dragSourceDetails) override;
        void itemDragEnter (const juce::DragAndDropTarget::SourceDetails& dragSourceDetails) override;
        void itemDragExit (const juce::DragAndDropTarget::SourceDetails& dragSourceDetails) override;

        void updateLayout();
        void refreshFromCurrentRecording();
        void updateFileSelector();

        MainComponent& parent;
        bool isDraggingOver = false;
        
        juce::ComboBox fileSelector;
        juce::Label selectorLabel;
        
        struct AppliedTool : public juce::Component
        {
            AppliedTool(const juce::String& name, double initialVal, 
                        std::function<void(double)> onValChange,
                        std::function<void()> onRemove,
                        std::function<void()> onSettings = nullptr);
            void paint(juce::Graphics& g) override;
            void resized() override;
            
            juce::String toolName;
            juce::TextButton removeButton { "X" };
            juce::TextButton settingsButton { "⚙" };
            juce::Slider paramSlider;
            bool isFilter = false;
        };

        juce::OwnedArray<AppliedTool> tools;
    };

    // Composants pour les onglets
    struct EEGVisualizer : public juce::Component,
                           public juce::ScrollBar::Listener,
                           public juce::FileDragAndDropTarget
    {
        EEGVisualizer();
        void paint (juce::Graphics& g) override;
        void resized() override;
        void scrollBarMoved (juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDoubleClick(const juce::MouseEvent& e) override;

        bool isInterestedInFileDrag (const juce::StringArray& files) override;
        void fileDragEnter (const juce::StringArray& files, int x, int y) override;
        void fileDragExit (const juce::StringArray& files) override;
        void filesDropped (const juce::StringArray& files, int x, int y) override;
        
        void clearData();
        void loadFromRecording(const Recording& rec);
        void updateChannelsOnly(const std::vector<Recording::Channel>& newChannels);
        void updateProcessing(const std::vector<Recording::ToolInstance>& tools);
        
        std::function<void(const juce::String&)> onStatusUpdate;
        std::function<void(const juce::String&)> onParamUpdate; // Pour afficher les réglages de zoom
        
        bool useAntiAliasing = false;
        bool showStats = false;
        int gridStyle = 3; // 3: Technical Graph par défaut
        juce::Colour signalColour = juce::Colour (0xff4da3ff);
        int groupingSize = 0; // 0 for None, or 2, 4, 6, 8, 10
        
        juce::ScrollBar scrollBar { false };
        juce::ScrollBar vScrollBar { true };
        
        float timeScale = 500.0f;
        float verticalZoom = 1.0f;
        float amplitudeMultiplier = 1.0f;
        double visibleStartTime = 0.0;
        int vScrollOffset = 0;
        
        double totalDuration = 0.0;
        double sampleRate = 250.0;
        int totalSamples = 0;

        typedef Recording::Channel Channel;
        typedef Recording::Marker Marker;
        std::vector<Channel> channels;
        std::vector<Channel> rawChannels;
        std::vector<Marker> markers;
        
        // Pour le renommage des canaux
        int getChannelIndexAtPosition(int x, int y);
        juce::Rectangle<int> getChannelNameBounds(int channelIndex);
        void startRenamingChannel(int channelIndex);
        Recording* currentRecording = nullptr; // Pointeur vers le Recording pour mettre à jour les noms
        
        int editingChannelIndex = -1;
        std::unique_ptr<juce::TextEditor> channelNameEditor;
    };

    struct TabContent : public juce::Component,
                        public juce::FileDragAndDropTarget
    {
        static constexpr int kCodeToolbarHeight = 28;

        void paint (juce::Graphics& g) override;
        void resized() override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDoubleClick(const juce::MouseEvent& e) override;

        bool isInterestedInFileDrag(const juce::StringArray& files) override;
        void filesDropped(const juce::StringArray& files, int x, int y) override;
        EEGVisualizer* visualizerPtr = nullptr;

        juce::Label codeLanguageLabel_;
        juce::ComboBox codeLanguageCombo_;
        bool codeToolbarInitialized_ = false;

        enum class CodeLanguage { python, json };
        CodeLanguage codeLanguage_ = CodeLanguage::python;

        /** Éditeur plein cadre (onglet CODE) : coloration + tabulations selon le langage. */
        juce::CodeDocument analysisCodeDocument_;
        PythonCodeTokeniser pythonCodeTokeniser_;
        JsonCodeTokeniser jsonCodeTokeniser_;
        std::unique_ptr<juce::CodeEditorComponent> analysisCodeEditor_;

        void ensureCodeToolbarWidgets();
        void ensureAnalysisEditorCreated();
        void rebuildCodeEditorForLanguage();
        void onCodeLanguageChanged();
    };

    // Canevas 2D zoomable/pannable pour l'onglet HOME : glisser les tools librement
    struct HomeCanvas : public juce::Component, public juce::Timer
    {
        HomeCanvas(MainComponent& p);
        /** ~250 Hz sur le canvas RELATION (physique + libellés fluides), ~120 Hz sur HOME. */
        void startUiTimer();
        void resized() override;
        void mouseEnter (const juce::MouseEvent&) override;
        void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;
        void timerCallback() override;

        void setViewPan(int panX, int panY);
        void addViewPan(int deltaX, int deltaY);
        void setViewZoom(float zoom);
        float getViewZoom() const { return viewZoom_; }
        /** Zoom animé vers la valeur cible (fluide). */
        void animateZoomTo(float targetZoom);
        /** Remet la vue centrée par défaut (zoom 100%). */
        void fitViewToDefault();

        MainComponent& parent;

        struct CanvasContent : public juce::Component,
                               public juce::DragAndDropTarget,
                               public juce::FileDragAndDropTarget
        {
            CanvasContent(HomeCanvas& canvas);
            void paint(juce::Graphics& g) override;
            void resized() override;
            void mouseDown(const juce::MouseEvent& e) override;
            void mouseMove(const juce::MouseEvent& e) override;
            void mouseDrag(const juce::MouseEvent& e) override;
            void mouseUp(const juce::MouseEvent& e) override;
            void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;

            bool isInterestedInFileDrag(const juce::StringArray& files) override;
            void filesDropped(const juce::StringArray& files, int x, int y) override;

            bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails&) override;
            void itemDropped(const juce::DragAndDropTarget::SourceDetails&) override;
            void itemDragEnter(const juce::DragAndDropTarget::SourceDetails&) override;
            void itemDragExit(const juce::DragAndDropTarget::SourceDetails&) override;

            HomeCanvas& canvas;
            bool isPanning = false;
            bool isPanningWithToolButton_ = false;  // pan via bouton barre secondaire (sensibilité dédiée)
            juce::Point<int> lastPanPos;
            int draggedToolIndex = -2;  // -2 = aucun, -1 = signal, >=0 = outil
            juce::Point<int> dragStartPos;
            juce::Point<int> dragStartMousePos;  // position souris au début du drag (pour suivi fluide)
            bool skipFirstDragFrame_ = false;   // évite la "téléportation" au premier mouvement
            /** Limite les repaint pendant le drag carte (~60 Hz) pour éviter le lag avec beaucoup d’outils. */
            juce::uint32 lastCardDragRepaintMs_ = 0;
            /** Mode "tracer un lien" : -2 = aucun, -1 = sortie Signal, >=0 = sortie outil i (en attente d'une entrée) */
            int pendingLinkOutputNode_ = -2;
            /** Vitesse du pan (lissée) pour inertie au relâchement. */
            float panVelX_ = 0.0f, panVelY_ = 0.0f;

            /** Moteur données / physique pour l’onglet RELATION (flottement idle autour des ancres). */
            GraphEngine relationGraphEngine_;
            /** Dernier tick haute résolution pour calculer dt (fiable sur toutes plateformes). */
            juce::int64 lastRelationPhysicsHiResTick_ = 0;
            /** Dernière taille utile RELATION : évite de vider le graphe à chaque resized. */
            int relationLayoutInnerW_ = -1;
            int relationLayoutInnerH_ = -1;
            void ensureRelationNodesSized();
            void stepRelationPhysicsMvp(float dtSeconds);
        };

        static constexpr int canvasWidth_ = 4000;
        static constexpr int canvasHeight_ = 3000;
        static constexpr float maxZoom_ = 10.0f;  // zoom max 1000% ("jusqu'à 100%")
        float viewZoom_ = 1.0f;
        float minZoom_ = 0.2f;  // limite de dézoom = background entièrement visible
        int viewPanX_ = 0;
        int viewPanY_ = 0;
        bool initialViewCentered_ = false;
        CanvasContent canvasContent;
        void updateContentTransform();
        void updateMinZoom();
        void clampViewPan();
        float zoomTarget_ = 1.0f;  // pour l'animation de zoom
        /** Inertie du pan : vitesse en px/frame, décélération fluide. */
        float panInertiaVelX_ = 0.0f, panInertiaVelY_ = 0.0f;
        bool panInertiaActive_ = false;
        void startPanInertia(float vx, float vy);
        /** Animation Fit : vue par défaut (zoom 100 %, centrée) avec transition fluide. */
        bool fitAnimationActive_ = false;
        int fitTargetPanX_ = 0, fitTargetPanY_ = 0;
        void animateFitViewToDefault();
        /** Annule l'animation Fit et l'inertie du pan (pour ne pas perturber le pan manuel). */
        void cancelPanAndFitAnimation();
    };

    // Composant pour la barre latérale
    struct SideBar : public juce::Component {
        struct NativeFilesPanel : public juce::Component,
                                  private juce::FileBrowserListener
        {
            explicit NativeFilesPanel(MainComponent& mc);
            ~NativeFilesPanel() override;
            void resized() override;
            void refreshFromDisk();

        private:
            void selectionChanged() override;
            void fileClicked(const juce::File& file, const juce::MouseEvent& e) override;
            void fileDoubleClicked(const juce::File& file) override;
            void browserRootChanged(const juce::File& newRoot) override;
            void importSelection();

            MainComponent& parent;
            juce::TextButton importButton { "Importer selection" };
            juce::TextButton homeButton { "Accueil" };
            juce::FileBrowserComponent browser;
        };

        struct RecordingListPanel : public juce::Component,
                                   public juce::FileDragAndDropTarget,
                                   public juce::DragAndDropTarget,
                                   private juce::Timer
        {
            RecordingListPanel(MainComponent& mc);
            void paint(juce::Graphics& g) override;
            void resized() override;
            void mouseDown(const juce::MouseEvent& e) override;
            void mouseMove(const juce::MouseEvent& e) override;
            void mouseExit(const juce::MouseEvent& e) override;
            void mouseDrag(const juce::MouseEvent& e) override;
            void mouseUp(const juce::MouseEvent& e) override;
            bool isInterestedInFileDrag(const juce::StringArray& files) override;
            void fileDragEnter(const juce::StringArray& files, int x, int y) override;
            void fileDragExit(const juce::StringArray& files) override;
            void filesDropped(const juce::StringArray& files, int x, int y) override;
            bool isInterestedInDragSource(const juce::DragAndDropTarget::SourceDetails& det) override;
            void itemDropped(const juce::DragAndDropTarget::SourceDetails& det) override;
            void itemDragEnter(const juce::DragAndDropTarget::SourceDetails& det) override;
            void itemDragMove(const juce::DragAndDropTarget::SourceDetails& det) override;
            void itemDragExit(const juce::DragAndDropTarget::SourceDetails& det) override;
            void syncSizeToContent();
            void timerCallback() override;
            void beginInlineFolderRename(int folderId);
            juce::String buildAutoFolderName() const;

        private:
            struct Row {
                enum Kind { ToolbarNewFolder, FolderHeader, FileEntry } kind;
                int folderId = -1;
                int recordingIndex = -1;
                int depth = 0;
                juce::Rectangle<int> bounds;
            };
            void rebuildRows();
            std::vector<int> buildFlatRecordingOrder() const;
            int flatInsertIndexFromY(int y) const;
            MainComponent& parent;
            std::vector<Row> rows_;
            int contentHeight_ = 120;
            static constexpr int kToolbarH = 26;
            static constexpr int kFolderHeaderH = 28;
            static constexpr int kFileRowH = 32;
            int dragRecordingIndex_ = -1;
            int hoverInsertFlatIndex_ = -1;
            bool externalDragHover_ = false;
            int pendingDragRecordingIdx_ = -1;
            bool reorderDragStarted_ = false;
            int pendingDragFolderIdx_ = -1;
            bool folderDragStarted_ = false;
            int hoverFolderDropTarget_ = -1;
            bool suggestDropToRoot_ = false;
            float dragPulsePhase_ = 0.0f;
            int hoverRowRecordingIdx_ = -1;
            int hoverRowFolderIdx_ = -1;
            int editingFolderId_ = -1;
            std::unique_ptr<juce::TextEditor> folderNameEditor_;
        };

        SideBar(MainComponent& p);
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void resized() override;
        void refreshFileList();

        MainComponent& parent;
        juce::TabbedComponent sidebarTabs { juce::TabbedButtonBar::TabsAtTop };
        juce::Viewport filesViewport;
        RecordingListPanel filesPanel;
        Toolbox toolbox;
    };

    // Onglets type navigateur : fermeture, déplacement par glisser-déposer, style app
    struct BrowserStyleTabBar : public juce::Component
    {
        enum class LayoutMode { alone, splitTwo, quadFour };

        BrowserStyleTabBar() = default;
        void paint (juce::Graphics& g) override;
        void paintOverChildren (juce::Graphics& g) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override;

        void addTab (const juce::String& name, juce::Component* content);
        void removeTab (int index);
        int getSelectedIndex() const { return selectedIndex_; }
        void setSelectedIndex (int i);
        int getNumTabs() const { return static_cast<int>(tabs_.size()); }
        /** Contenu de l’onglet à l’index donné (après réordonnancement, RELATION n’est plus forcément 1). */
        juce::Component* getTabContent (int index) const noexcept;

        LayoutMode getLayoutMode() const noexcept { return layoutMode_; }
        /** Vrai si au moins deux volets (split ou quad). */
        bool isSplitLayout() const noexcept { return layoutMode_ != LayoutMode::alone; }
        bool isQuadLayout() const noexcept { return layoutMode_ == LayoutMode::quadFour; }
        void setLayoutMode (LayoutMode mode);
        /** Raccourci menu : seul volet vs deux volets horizontaux. */
        void setSplitLayout (bool split);
        int getSplitLeftTabIndex() const noexcept { return splitPaneLeftIndex_; }
        int getSplitRightTabIndex() const noexcept { return splitPaneRightIndex_; }
        /** Quad : 0=HG, 1=HD, 2=BG, 3=BD. */
        int getQuadPaneTabIndex (int quadrant) const noexcept;

        int getTotalTabBarHeight() const noexcept { return tabBarHeight_; }

        std::function<void(int selectedIndex)> onTabChanged;
        /** Async menu (doit rester callable depuis le lambda JUCE). */
        void finishPaneTabMenuAsync (int paneSlot, int menuResultId);

        bool canReopenClosedTab() const noexcept { return ! closedTabs_.empty(); }
        bool reopenLastClosedTab();

    private:
        struct Tab { juce::String name; juce::Component* content = nullptr; };
        std::vector<Tab> tabs_;
        std::vector<Tab> closedTabs_;
        int selectedIndex_ = 0;
        LayoutMode layoutMode_ = LayoutMode::alone;
        int splitPaneLeftIndex_ = 0;
        int splitPaneRightIndex_ = 1;
        int quadPaneTabIdx_[4] = { 0, 1, 2, 3 };
        static constexpr int tabBarHeight_ = 24;   // Plus fin (style Explorateur Windows)
        static constexpr int closeButtonSize_ = 16;
        static constexpr int minTabWidth_ = 120;   // Plus large
        std::vector<juce::Rectangle<int>> tabRects_;
        std::vector<juce::Rectangle<int>> closeRects_;
        /** Hit zones en mode split : moitié gauche / droite de la barre (index = indice d’onglet, rectangle vide si non affiché). */
        std::vector<juce::Rectangle<int>> splitRow0TabRects_, splitRow0CloseRects_;
        std::vector<juce::Rectangle<int>> splitRow1TabRects_, splitRow1CloseRects_;
        /** Hit zones quad : 4 bandeaux dans la barre (même structure : par onglet). */
        std::array<std::vector<juce::Rectangle<int>>, 4> quadRowTabRects_, quadRowCloseRects_;
        int dragSourceIndex_ = -1;
        int insertIndex_ = -1;
        void updateContentVisibility();
        void ensureSplitPaneIndicesDistinct();
        void ensureQuadPaneIndicesDistinct();
        void showPaneTabMenu (int paneSlot);
    };

    //==============================================================================
    /** Unified import (MNE bridge or Signal Studio HDF5). */
    void importDataFile (const juce::File& file, int targetSidebarFolderId = -1, int fdtNbchan = 0, double fdtSrate = 0.0,
                         FolderImportBatchPtr batch = nullptr);
    void finishRecordingImport (std::unique_ptr<Recording> rec, const juce::String& statusMessage, int targetSidebarFolderId,
                                FolderImportBatchPtr batch = nullptr);
    void notifyFolderImportScheduled (FolderImportBatchPtr batch);
    void notifyFolderImportFinished (FolderImportBatchPtr batch, bool success);
    void importDataFileWithChooser (const juce::String& title, const juce::String& wildcard);
    void loadCsvFile();
    void loadXdfFile();
    void loadEeglabFile();
    void loadFdtFile();
    void loadFdtFromPath (const juce::File& file, int targetSidebarFolderId = -1, FolderImportBatchPtr batch = nullptr);
    void loadBrainVisionFile();
    void loadEdfBdfFile();
    void loadHdf5File();
    void tryLoadExternalDataFile(const juce::File& file);
    void loadDataFilesFromDirectory(const juce::File& directory, bool recursive);
    void importDirectoryPreservingStructure(const juce::File& directory, int parentFolderId = -1,
                                            FolderImportBatchPtr batch = nullptr);
    void importOneDataFileByExtension(const juce::File& file, int targetSidebarFolderId = -1,
                                      FolderImportBatchPtr batch = nullptr);
    int ensureSidebarFolder(const juce::String& baseName, int parentFolderId = -1);
    int createSidebarFolderAndGetIndex(const juce::String& name, int parentFolderId = -1);
    void createSidebarFolder(const juce::String& name, int parentFolderId = -1);
    void renameSidebarFolder(int folderId, const juce::String& newName);
    void deleteSidebarFolder(int folderId, bool recursive = false);
    void moveSidebarFolder(int folderId, int newParentFolderId);
    void reorderSidebarFolderSibling(int folderId, int targetSiblingId, bool placeAfter);
    void importPathIntoSidebarFolder(const juce::File& path, int folderId);
    void openBrainVisionCompanionImportWindow(int folderId, juce::File hintDirectory, const juce::String& sessionLabel);
    void closeBrainVisionCompanionWindow();
    /** Returns scale factor to multiply samples by to get µV: V->1e6, mV->1000, uV/µV->1.0 */
    static double getUnitScaleFactorToMicrovolts(const juce::String& unit);
    /** Normalize all channels to µV using the same unit string (e.g. "V", "mV", "uV"). */
    void normalizeRecordingUnits(Recording& rec, const juce::String& unit);
    /** Normalize each channel to µV using per-channel unit strings (e.g. for EDF/BDF physDim). */
    void normalizeRecordingUnitsPerChannel(Recording& rec, const std::vector<juce::String>& unitsPerChannel);
    void selectRecording(int index);
    void deleteRecording(int index);
    void updateVisualizerProcessing();
    void exportProcessedFile();
    void exportHdf5File(bool exportProcessed = false);
    void savePresetFile();
    void loadPresetFile();

    int getPanSensitivityFactor() const { return panSensitivityFactor_; }
    void setPanSensitivityFactor(int factor);
    int getPanButtonSensitivityFactor() const { return panButtonSensitivityFactor_; }
    void setPanButtonSensitivityFactor(int factor);
    int getZoomWheelSensitivityPercent() const { return zoomWheelSensitivityPercent_; }
    void setZoomWheelSensitivityPercent(int percent);
    /** Zoom step for secondary bar +/- buttons (10 = 1.10x, 25 = 1.25x, 50 = 1.50x). */
    float getZoomButtonFactor() const { return 1.0f + (float)zoomButtonFactorPercent_ / 100.0f; }
    int getZoomButtonFactorPercent() const { return zoomButtonFactorPercent_; }
    void setZoomButtonFactorPercent(int percent);

    bool getPipelineStripEnabled() const { return pipelineStripEnabled_; }
    void setPipelineStripEnabled(bool enabled);

    // Background Processing
    double convertVarToDoubleSafe(const juce::var& var, const juce::String& warningMessage);
    void runBackgroundProcessing();
    juce::ThreadPool threadPool { 2 };

    /** Mode global B2 : REJECT / INTERPOLATE / FLAG ONLY (défaut). */
    Recording::BandB2ThresholdMode getBandB2ThresholdMode() const { return bandB2ThresholdMode_; }
    void setBandB2ThresholdMode(Recording::BandB2ThresholdMode mode);
    std::atomic<bool> processingInProgress { false };
    bool updatePending = false;
    juce::uint32 lastUpdateTime = 0;

    // Éléments d'interface
    ModernLookAndFeel modernLookAndFeel;
    SideBar sideBar { *this };
    juce::ResizableEdgeComponent resizableEdge { &sideBar, &sideLayoutConstraints, juce::ResizableEdgeComponent::rightEdge };
    juce::ComponentBoundsConstrainer sideLayoutConstraints;
    int sideBarWidth = 200;
    bool sideBarOpen = true;
    int lastSideBarWidth = 200;

    // Languette pour ouvrir/fermer la barre latérale
    struct SideBarToggleButton : public juce::TextButton {
        SideBarToggleButton() {
        }
        void paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override {
            auto area = getLocalBounds().toFloat();
            g.setColour(juce::Colours::black.withAlpha(0.4f));
            
            juce::Path p;
            p.addRoundedRectangle(area.getX(), area.getY(), area.getWidth() * 2, area.getHeight(), 6.0f, 6.0f, false, true, false, true);
            g.fillPath(p);
            
            g.setColour(juce::Colours::white.withAlpha(isMouseOverButton ? 0.9f : 0.6f));
            g.setFont(juce::FontOptions(14.0f, juce::Font::bold));
            g.drawText(getButtonText(), getLocalBounds(), juce::Justification::centred);
        }
    };

    std::vector<std::unique_ptr<Recording>> recordings;
    int selectedRecordingIdx = -1;

    // Barre File / View / Visualizer ; zone vide = glisser la fenêtre
    struct DraggableMenuBar : public juce::MenuBarComponent
    {
        DraggableMenuBar() = default;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent&) override;
        int getItemIndexAt (int x, int y);
        juce::ComponentDragger windowDragger;
        bool dragWindowMode = false;
        bool dragStarted = false;
    };
    // Logo + "Signal Studio" à gauche dans la 2e barre (zone glissable pour la fenêtre)
    struct LogoTitleBlock : public juce::Component
    {
        LogoTitleBlock() = default;
        void paint (juce::Graphics& g) override;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent&) override;
        static constexpr int preferredWidth = 200;
        juce::ComponentDragger windowDragger;
        bool dragStarted = false;
    };
    LogoTitleBlock logoTitleBlock;

    DraggableMenuBar inContentMenuBar;

    // Boutons fenêtre (réduire, plein écran, fermer) style app dans la 2e barre
    struct WindowControlStrip : public juce::Component
    {
        WindowControlStrip() = default;
        void paint (juce::Graphics& g) override;
        void mouseMove (const juce::MouseEvent& e) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent& e) override;
        int getButtonIndexAt (int x, int y) const;
        static constexpr int numButtons = 3;
        static constexpr int buttonSize = 40;
        int hoverButton = -1;
    };
    WindowControlStrip windowControlStrip;

    // Barre secondaire sous le menu (File, View, Visualizer)
    struct SecondaryToolBar : public juce::Component
    {
        struct UndoRedoButton : public juce::Component
        {
            bool isRedo = false;
            void paint (juce::Graphics&) override {}
            void mouseDown (const juce::MouseEvent&) override;
        };
        SecondaryToolBar();
        void paint (juce::Graphics& g) override;
        void resized() override;
        void mouseMove (const juce::MouseEvent& e) override;
        void mouseExit (const juce::MouseEvent&) override;
        void mouseDown (const juce::MouseEvent& e) override;
        int getToolButtonIndexAt (int x, int y) const;
        /** -1 = rien, 0 = zoom out, 1 = zoom in */
        int getZoomControlAt (int x, int y) const;
        /** -1 = rien, 0 = fit, 1 = undo, 2 = redo */
        int getFitOrUndoRedoAt (int x, int y) const;
        void drawToolIcon (juce::Graphics& g, int index, juce::Rectangle<float> area, bool selected) const;
        static constexpr int preferredHeight = 36;
        static constexpr int numToolButtons = 5;
        static constexpr int toolButtonSize = 28;
        static constexpr int toolButtonPadding = 6;
        static constexpr int separatorMargin = 8;
        static constexpr int zoomButtonWidth = 24;
        static constexpr int zoomLabelWidth = 52;
        static constexpr int zoomGap = 4;
        UndoRedoButton undoButton;
        UndoRedoButton redoButton;
        int selectedToolIndex = 0;
        int hoverToolIndex = -1;
        int hoverZoomControl = -1;  // 0 = out, 1 = in
        int hoverFitUndoRedo = -1;  // 0 = fit, 1 = undo, 2 = redo
    };
    SecondaryToolBar secondaryToolBar;

    BrowserStyleTabBar browserTabs;

    /** Pont Phase 1–2 : UI locale + événements natifs (`knobValueChanged`, etc.). Options construites dans MainComponent.cpp. */
    juce::WebBrowserComponent webComponent;

    /** Si true, une bande à droite affiche la webview (débogage Phase 1). Les futurs knobs HTML iront dans les fenêtres Tools. */
    bool webUiDevPanelEnabled_ = false;

    juce::Label statusBar;
    juce::ToggleButton antiAliasToggle { "Light" };
    juce::ComboBox signalColorCombo;
    juce::TextButton unloadButton { "Unload" };
    juce::ToggleButton statsToggle { "STAT" };
    
    EEGVisualizer visualizer;
    ProcessingStrip processingStrip { *this };
    HomeCanvas homeCanvas { *this };
    /** Vue graphe de fichiers (RELATION) : données enregistrements partagées, plan 2D / physique propres à ce volet. */
    HomeCanvas relationCanvas { *this };
    /** Plan 2D infini indépendant (onglet BUILDER), sans logique HOME/RELATION. */
    BuilderCanvas builderCanvas { *this };
    BuilderGraph builderGraph_;
    juce::File lastBuilderGraphFile_;
    struct BuilderGraphState
    {
        BuilderGraph::Snapshot graph;
    };
    static bool builderGraphStateEquals (const BuilderGraphState& a, const BuilderGraphState& b);
    std::vector<BuilderGraphState> undoBuilderCanvasStack_;
    std::vector<BuilderGraphState> redoBuilderCanvasStack_;
    struct BuilderRecordingResult
    {
        std::vector<std::vector<Recording::Channel>> stages;
        std::vector<Recording::Channel> outputChannels;
        std::vector<float> fftDataDb;
        std::vector<Recording::BandB2EpochThresholdFlags> bandB2EpochFlags;
        /** Markers after READ EVENTS / EVENT MAPPER chain (Run); does not mutate Recording::markers. */
        std::vector<Recording::Marker> pipelineMarkers;
    };
    std::map<int, BuilderRecordingResult> builderResultsByRec_;
    std::map<int, juce::Image> builderMonitorPlotByNodeId_;
    std::atomic<bool> builderProcessingInProgress { false };
    bool builderUpdatePending = false;
    bool backgroundProcessingDeferred_ = false;
    /** When false (default), editing card params does not re-run the pipeline; use Run button only. */
    bool builderAutoRunOnEdit = false;
    std::atomic<juce::uint32> builderProcessingGeneration_ { 0 };
    juce::uint32 builderPipelineStartMs_ = 0;
    std::atomic<int> builderPipelineIterations_ { 0 };
    int builderGraphRevision_ = 1;
    juce::CriticalSection builderConsoleLock_;
    juce::String builderConsoleText_;
    BuilderSideRail builderSideRail;
    BuilderSidePanel builderSidePanel { *this };
    BuilderNodeInfoPanel builderNodeInspector_ { *this };
    TabContent tab2;

    /** Infobulle BUILDER (au-dessus du canevas, sans bloquer les clics). */
    struct BuilderRailTooltipLayer : public juce::Component
    {
        explicit BuilderRailTooltipLayer (MainComponent& owner);
        void paint (juce::Graphics& g) override;

    private:
        MainComponent& owner_;
    };
    BuilderRailTooltipLayer builderRailTooltip_ { *this };
    BuilderLibraryModal builderLibraryModal_;

    void updateBuilderChromeLayout();
    void layoutBuilderChromeZOrder();
    void refreshBuilderFilesPanel();
    std::vector<int> collectRecordingIndicesInFolderTree (int folderId) const;
    void refreshBuilderDatasetNodes();
    int placeDatasetOnBuilderCanvas (int folderId, const juce::String& title, juce::Point<int> dropPos);
    void importFolderAsDatasetOnBuilderCanvas (const juce::File& directory, juce::Point<int> dropPos);
    void runBuilderMlPipelineForRecordingIndices (const std::vector<int>& recordingIndices);
    /** Per-file or pooled ML/DL after signal chain (respects Dataset Processing Mode). */
    void runBuilderMlAfterSignalChain (const std::vector<int>& recordingIndices);
    void updateDatasetBatchSummariesFromResults();
    int findRootSidebarFolderByName (const juce::String& name) const;

    enum class Active2DViewport { Home, Relation, Builder };

    /** Canevas 2D ciblé par zoom, fit et outils de la barre secondaire (en split : dernier survolé/cliqué). */
    HomeCanvas& getActiveHomeCanvasForToolBar() noexcept;
    Active2DViewport getActive2DViewport() const noexcept;
    bool isBuilderTabActive() const noexcept;
    /** Vrai seulement en mode onglet seul avec BUILDER sélectionné (barre FILES/TOOLS). */
    bool usesBuilderLeftChrome() const noexcept;
    void runBuilderPipeline();
    void placeBuilderModelFromLibrary (const juce::String& modelId);
    /** Model Library SVM: place Vectorizer, Labels, Scaler, Split, SVM, Fit, Predict wired on canvas. */
    void placeBuilderSvmMlWorkflowFromLibrary();
    void placeBuilderRiemannMlWorkflowFromLibrary();
    void placeBuilderFbcspWorkflowFromLibrary();
    void placeBuilderXdawnWorkflowFromLibrary();
    void placeBuilderRiemannAutoencoderWorkflowFromLibrary();
    void placeBuilderSnnWorkflowFromLibrary();
    void placeBuilderDomainAdaptationWorkflowFromLibrary();
    void placeBuilderEegnetDlWorkflowFromLibrary();
    void placeBuilderDeepConvNetWorkflowFromLibrary();
    void placeBuilderShallowConvNetWorkflowFromLibrary();
    void placeBuilderEegTcNetWorkflowFromLibrary();
    void placeBuilderEegConformerWorkflowFromLibrary();
    void placeBuilderTSCeptionWorkflowFromLibrary();
    void placeBuilderGnnWorkflowFromLibrary();
    void processBuilderGnnCards();
    void processBuilderSvmCards();
    void processBuilderRiemannCards();
    void processBuilderFilterBankExtractorCards();
    void processBuilderFbcspClassifierCards();
    void processBuilderFbcspSelectionMonitors();
    void processBuilderXdawnSpatialFilterCards();
    void processBuilderXdawnClassifierCards();
    void processBuilderXdawnErpViewerMonitors();
    void processBuilderRiemannManifoldMonitors();
    void processBuilderGraphStructureViewerMonitors();
    void processBuilderMlModelInspectorMonitors();
    void processBuilderAutoencoderCards();
    void processBuilderSpikeEncoderCards();
    void processBuilderDomainSplitterCards();
    void processBuilderTransferLearningCards();
    void processBuilderDomainAlignmentMonitors();
    void placeBuilderGenerativeWorkflowFromLibrary();
    void processBuilderGenerativeArchitectureCards();
    void processBuilderAdversarialFitCards();
    void processBuilderSyntheticInjectorCards();
    void processBuilderSyntheticInspectorMonitors();
    void processBuilderSnnCards();
    void processBuilderSnnRasterMonitors();
    void processBuilderReconMonitorMonitors();
    void processBuilderLatentExplorerMonitors();
    void processBuilderEegNetCards();
    void processBuilderDeepConvNetCards();
    void processBuilderShallowConvNetCards();
    void processBuilderEegTcNetCards();
    void processBuilderEegConformerCards();
    void processBuilderTSCeptionCards();
    void processBuilderEegTransformerCards();
    void processBuilderFcInspectMonitors();
    void placeBuilderEegTransformerDlWorkflowFromLibrary();
    void processBuilderMlCards();
    void processBuilderMlCardsForRunPhase (const juce::String& runPhase);
    void processBuilderDlTensorizerCards();
    void processBuilderDlCards();
    void processBuilderMlMonitorCards();
    void processBuilderDlMonitorCards();
    void runBuilderMlPipelineOnWorker();
    void repairEegnetDlMlLinksOnGraph();
    void refreshDlMonitorArtifactsForPipeline();
    void finishBuilderPipelineRun (juce::uint32 generation);
    void scheduleDeferredBackgroundProcessing();
    void cancelBuilderPipelineRun();
    void resetBuilderConsoleForRun();
    void appendBuilderConsole (const juce::String& text);
    void flushBuilderConsoleToUi();
    void openBuilderConsolePanel();
    void logBuilderCardResult (const juce::String& phase,
                               const BuilderGraph::Node& node,
                               bool ok,
                               const juce::String& message,
                               const juce::String& processLog = {},
                               const juce::String& warning = {});
    void refreshBuilderMonitorPlots();
    void processBuilderViewerInspectMonitors();
    bool paintBuilderMonitorPlot (juce::Graphics& g,
                                  float viewZoom,
                                  const BuilderGraph::Node& node,
                                  juce::Rectangle<float> plotBounds);
    void runBuilderGraphProcessing();
    /** Companion markers from source path. Skipped if rec.markers already filled (import bridge) unless replaceAlways. */
    void importEventsIntoRecording (Recording& rec, bool replaceAlways);
    /** Invalidate EVENT MAPPER snapshots and cached pipeline markers when source markers change. */
    void onRecordingMarkersSourceChanged (int recordingIndex);
    const std::vector<Recording::Marker>& builderMarkersForRecording (int recIdx) const;
    /** Markers after upstream Events cards, before @p toolNodeId (for live LATENCY SHIFTER preview). */
    std::vector<Recording::Marker> builderMarkersUpstreamOfTool (int toolNodeId) const;
    /** READ EVENTS card: file chooser for external marker file; updates upstream recording. */
    void importExternalMarkersForEventsNode (int eventsNodeId);
    void chooseExportDataOutputPath (int exportNodeId);
    void openEventMapperEditorForNode (int eventMapperNodeId);
    void openBuilderNodeInspector (int nodeId);
    void closeBuilderNodeInspector();
    /** Builder toolbar: pan (1) when no card selected, move card (0) when a card is selected. */
    void syncBuilderSecondaryToolToSelection (int selectedNodeId);
    /** Secondary toolbar index 4 = link tool. */
    void activateBuilderLinkTool();
    void pushBuilderCanvasStateForUndo();
    void undoBuilderCanvas();
    void redoBuilderCanvas();
    bool canUndoBuilderCanvas() const;
    bool canRedoBuilderCanvas() const;
    void saveBuilderGraphFile();
    void loadBuilderGraphFile();
    const std::vector<std::vector<Recording::Channel>>* getBuilderPipelineStages (int recIdx) const;
    const BuilderRecordingResult* getBuilderRecordingResult (int recIdx) const;
    const std::vector<Recording::Channel>* getBuilderOutputChannels (int recIdx) const;
    bool isPipelineProcessing() const noexcept { return processingInProgress || builderProcessingInProgress; }
    bool isBuilderPipelineProcessing() const noexcept { return builderProcessingInProgress; }
    float getActive2DViewZoom() const noexcept;
    void animateActive2DZoomTo (float targetZoom);
    void fitActive2DView();
    void repaintBothHomeCanvases();

    void setupWebComponent();
    /** Vrai si l’onglet actif affiche relationCanvas (indépendant de l’index après drag des onglets). */
    bool isRelationTabActive() const noexcept;

    /** Barre basse (couleur, unload, …) : seulement si l’onglet Visualisation est celui affiché / actif. */
    bool shouldShowVisualizerBottomChrome() const noexcept;

    /** Split : dernier volet 2D (HOME / RELATION / BUILDER) ayant reçu la souris. */
    juce::Component* lastInteracted2DView_ = nullptr;
    juce::Component* lastInteractedMainAreaContent_ = nullptr;

    // Positions des tools sur le canevas HOME : (recordingIndex, toolIndex) -> position
    // toolIndex == -1 : case "Signal" (représente le fichier importé), toujours affichée en premier
    std::map<std::pair<int, int>, juce::Point<int>> toolPositionsOnCanvas;

    /** Undo/redo : états du canevas (positions + liens + état complet des outils par enregistrement). */
    struct CanvasState {
        std::map<std::pair<int, int>, juce::Point<int>> positions;
        std::map<int, std::vector<int>> inputSources;
        std::map<int, std::vector<Recording::ToolInstance>> appliedToolsByRecording;
        int selectedRecordingIdx = -1;
    };
    void pushCanvasStateForUndo();
    /** Compare deux états (éviter doublons dans la pile undo). */
    static bool canvasStateEquals(const CanvasState& a, const CanvasState& b);
    void undoCanvas();
    void redoCanvas();
    bool canUndoCanvas() const;
    bool canRedoCanvas() const;
    std::vector<CanvasState> undoCanvasStack_;
    std::vector<CanvasState> redoCanvasStack_;
    static constexpr size_t kMaxUndoSteps = 50;

    // Source d'entrée de chaque outil par enregistrement : recIdx -> pour chaque outil j, source[j] = -2 (aucune), -1 (Signal), ou i (sortie de l'outil i)
    // Permet de connecter le Signal à n'importe quel outil et de réorganiser le pipeline.
    std::map<int, std::vector<int>> toolInputSourceByRecording_;
    /** Instant de connexion de l'entrée (pour animation de remplissage une fois). (recIdx, toolIdx) -> secondes. */
    std::map<std::pair<int, int>, double> connectionTimeByRecAndTool_;
    /** Signaux après chaque outil dans l'ordre effectif (pour affichage crates). recIdx -> stages[0]=après 1er outil, etc. */
    std::map<int, std::vector<std::vector<Recording::Channel>>> pipelineStagesByRec_;
    /** Retourne les étapes de pipeline pour l'enregistrement (nullptr si absent). */
    const std::vector<std::vector<Recording::Channel>>* getPipelineStages(int recIdx) const;
    /** Ordre effectif des outils (chaîne connectée au Signal). */
    std::vector<int> getEffectiveToolOrder(int recIdx) const;
    int getEffectiveToolCount(int recIdx) const;
    /** Source d'entrée de l'outil j (-2 aucune, -1 Signal, >=0 outil i). Tient compte des défauts si non initialisé. */
    int getToolInputSource(int recIdx, int toolIdx) const;
    /** Définit la source d'entrée de l'outil j (appelé quand on trace ou coupe un lien). */
    void setToolInputSource(int recIdx, int toolIdx, int source);
    /** Instant de connexion de l'entrée outil (pour animation), ou -1 si non connecté / inconnu. */
    double getInConnectionTime(int recIdx, int toolIdx) const;
    /** Met à jour la taille du vecteur de sources après ajout d'outil (nouvel outil connecté au précédent ou au Signal). */
    void ensureToolInputSourceSize(int recIdx);
    /** Ouvre la fenêtre de paramètres de l'outil à l'index donné (double-clic sur une crate du plan). */
    void openToolWindowForIndex(int recIdx, int toolIdx);

    int panSensitivityFactor_ = 13;  // 1 = faible, 16 = forte (Shift + glisser)
    int panButtonSensitivityFactor_ = 13;  // 1 = faible, 16 = forte (bouton pan barre secondaire)
    int zoomWheelSensitivityPercent_ = 2;  // % par cran molette (zoom plan 2D)
    int zoomButtonFactorPercent_ = 25;     // % step for secondary bar zoom +/- (10-50 -> factor 1.10-1.50)
    bool pipelineStripEnabled_ = false;    // afficher la barre de pipeline (outils) en bas ; false = barre cachée par défaut (case cochée)
    Recording::BandB2ThresholdMode bandB2ThresholdMode_ = Recording::BandB2ThresholdMode::FlagOnly;

    EegImportFacade eegImportFacade_;
    std::unique_ptr<juce::FileChooser> fileChooser;
    struct BrainVisionCompanionWindow;
    std::unique_ptr<BrainVisionCompanionWindow> brainVisionCompanionWindow_;
    
    SideBarToggleButton sideBarToggleButton;

    juce::OwnedArray<FilterParametersWindow> filterWindows;
    juce::OwnedArray<NotchWindow> notchWindows;
    juce::OwnedArray<BandB1Window> bandB1Windows;
    juce::OwnedArray<SignalProcessorWindow> signalProcessorWindows;
    juce::OwnedArray<SensorHealthCheckWindow> sensorHealthCheckWindows;
    juce::OwnedArray<StatsWindow> statssWindows;
    juce::OwnedArray<TemplateWindow> templateWindows;
    juce::OwnedArray<KnobWindow> knobWindows;
    juce::OwnedArray<TestWindow> testWindows;
    juce::OwnedArray<KestrelWindow> kestrelWindows;
    juce::OwnedArray<NaiveBayesQdaWindow> naiveBayesQdaWindows;
    juce::OwnedArray<ReRefWindow> reRefWindows;
    juce::OwnedArray<Map2DWindow> map2DWindows;
    juce::OwnedArray<TopomapWindow> topomapWindows;
    juce::OwnedArray<R1RejectWindow> r1RejectWindows;
    juce::OwnedArray<ICAWindow> icaWindows;
    juce::OwnedArray<PreferencesWindow> preferenceWindows;

    /** Bypass visuel (sans modifier Recording) pour certains tools (ex: RE-REF). (recIdx, toolIdx) -> true = bypass visuel */
    std::map<std::pair<int, int>, bool> toolVisualBypassByRecAndTool_;

    /** Liste FILES : dossiers virtuels (indices alignés avec sidebarFolderExpanded_). */
    std::vector<juce::String> sidebarFolderNames_;
    std::vector<bool> sidebarFolderExpanded_;
    std::vector<int> sidebarFolderParent_;
    FolderImportBatchPtr folderImportBatch_;

    /** Réordonne recordings et met à jour les maps (HOME, pipeline, undo liés aux indices). perm[i] = ancien index à la position i. */
    void applyRecordingPermutation(const std::vector<int>& newOrderOfOldIndices);
    void refreshFilesSidebar();

    friend struct SideBar::RecordingListPanel;
    friend class BuilderFilesPanel;
    friend struct BrainVisionCompanionWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
