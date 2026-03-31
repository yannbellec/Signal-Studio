#pragma once
#include <map>
#include <JuceHeader.h>
#include "Tools/Recording.h"
#include "Tools/SignalProcessor.h"
#include "Tools/ModernLookAndFeel.h"
#include "Tools/FilterParametersWindow.h"
#include "Tools/NotchWindow.h"
#include "Tools/BandB1Window.h"
#include "Tools/SignalProcessorWindow.h"
#include "Tools/SensorHealthCheckWindow.h"
#include "Tools/StatssWindow.h"
#include "Tools/TemplateWindow.h"
#include "Tools/TestWindow.h"
#include "Tools/PreferencesWindow.h"
#include "Tools/ReRefWindow.h"

//==============================================================================
/*
    This component lives inside our window, and this is where you should put all
    your controls and content.
*/
class MainComponent  : public juce::Component,
                       public juce::MenuBarModel,
                       public juce::DragAndDropContainer
{
public:
    //==============================================================================
    MainComponent();
    ~MainComponent() override;
    //==============================================================================
    void paint (juce::Graphics&) override;
    void resized() override;
    
    // MenuBarModel implementation
    juce::StringArray getMenuBarNames() override;
    juce::PopupMenu getMenuForIndex (int menuIndex, const juce::String& menuName) override;
    void menuItemSelected (int menuItemID, int topLevelMenuIndex) override;

private:
    // Enum pour les catégories de tools
    enum class ToolCategory
    {
        Filters,
        Visualizers,
        Analyzers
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
        
        ToolItem filterProTool { "FILTER PRO", ToolCategory::Filters };
        ToolItem notchTool { "NOTCH", ToolCategory::Filters };
        ToolItem bandB1Tool { "BAND B1", ToolCategory::Filters };
        ToolItem bandB2Tool { "BAND B2", ToolCategory::Filters };
        ToolItem reRefTool { "RE-REF", ToolCategory::Filters };
        ToolItem signalProcessorTool { "SIGNAL PROCESSOR", ToolCategory::Visualizers };
        ToolItem sensorHealthCheckTool { "SENSOR HEALTH CHECK", ToolCategory::Analyzers };
        ToolItem statssTool { "STATSS", ToolCategory::Analyzers };
        ToolItem templateTool { "TEMPLATE", ToolCategory::Visualizers };
        ToolItem testTool { "Exponent", ToolCategory::Visualizers };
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
    struct EEGVisualizer : public juce::Component, public juce::ScrollBar::Listener
    {
        EEGVisualizer();
        void paint (juce::Graphics& g) override;
        void resized() override;
        void scrollBarMoved (juce::ScrollBar* scrollBarThatHasMoved, double newRangeStart) override;
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDoubleClick(const juce::MouseEvent& e) override;
        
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

    struct TabContent : public juce::Component
    {
        void paint (juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDoubleClick(const juce::MouseEvent& e) override;
        EEGVisualizer* visualizerPtr = nullptr;
    };

    // Canevas 2D zoomable/pannable pour l'onglet HOME : glisser les tools librement
    struct HomeCanvas : public juce::Component, public juce::Timer
    {
        HomeCanvas(MainComponent& p);
        void resized() override;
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

        struct CanvasContent : public juce::Component, public juce::DragAndDropTarget
        {
            CanvasContent(HomeCanvas& canvas);
            void paint(juce::Graphics& g) override;
            void resized() override;
            void mouseDown(const juce::MouseEvent& e) override;
            void mouseDrag(const juce::MouseEvent& e) override;
            void mouseUp(const juce::MouseEvent& e) override;
            void mouseMove(const juce::MouseEvent& e) override;
            void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override;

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
            /** Mode "tracer un lien" : -2 = aucun, -1 = sortie Signal, >=0 = sortie outil i (en attente d'une entrée) */
            int pendingLinkOutputNode_ = -2;
            /** Vitesse du pan (lissée) pour inertie au relâchement. */
            float panVelX_ = 0.0f, panVelY_ = 0.0f;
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
        SideBar(MainComponent& p);
        void paint(juce::Graphics& g) override;
        void mouseDown(const juce::MouseEvent& e) override;
        void mouseDrag(const juce::MouseEvent& e) override;
        void resized() override;
        
        MainComponent& parent;
        juce::TabbedComponent sidebarTabs { juce::TabbedButtonBar::TabsAtTop };
        
        struct RecordingList : public juce::Component {
            RecordingList(MainComponent& p) : parent(p) {}
            void paint(juce::Graphics& g) override;
            void mouseDown(const juce::MouseEvent& e) override;
            MainComponent& parent;
        };
        
        RecordingList recordingList;
        Toolbox toolbox;
    };

    // Onglets type navigateur : fermeture, déplacement par glisser-déposer, style app
    struct BrowserStyleTabBar : public juce::Component
    {
        BrowserStyleTabBar() = default;
        void paint (juce::Graphics& g) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent& e) override;
        void mouseDrag (const juce::MouseEvent& e) override;
        void mouseUp (const juce::MouseEvent& e) override;

        void addTab (const juce::String& name, juce::Component* content);
        void removeTab (int index);
        int getSelectedIndex() const { return selectedIndex_; }
        void setSelectedIndex (int i);
        int getNumTabs() const { return static_cast<int>(tabs_.size()); }

        std::function<void(int selectedIndex)> onTabChanged;

    private:
        struct Tab { juce::String name; juce::Component* content = nullptr; };
        std::vector<Tab> tabs_;
        int selectedIndex_ = 0;
        static constexpr int tabBarHeight_ = 24;   // Plus fin (style Explorateur Windows)
        static constexpr int closeButtonSize_ = 16;
        static constexpr int minTabWidth_ = 120;   // Plus large
        std::vector<juce::Rectangle<int>> tabRects_;
        std::vector<juce::Rectangle<int>> closeRects_;
        int dragSourceIndex_ = -1;
        int insertIndex_ = -1;
        void updateContentVisibility();
    };

    //==============================================================================
    void loadCsvFile();
    void loadCsvFileDirect(const juce::File& file); // Direct load without file chooser
    void loadXdfFile();
    void loadCsvFileFromJson(const juce::var& parsedJson, const juce::String& fileName); // Shared JSON parsing for CSV and XDF
    void loadEeglabFile();
    void loadBrainVisionFile();
    void loadEdfBdfFile();
    void loadHdf5File();
    /** Returns scale factor to multiply samples by to get µV: V->1e6, mV->1000, uV/µV->1.0 */
    static double getUnitScaleFactorToMicrovolts(const juce::String& unit);
    /** Normalize all channels to µV using the same unit string (e.g. "V", "mV", "uV"). */
    void normalizeRecordingUnits(Recording& rec, const juce::String& unit);
    /** Normalize each channel to µV using per-channel unit strings (e.g. for EDF/BDF physDim). */
    void normalizeRecordingUnitsPerChannel(Recording& rec, const std::vector<juce::String>& unitsPerChannel);
    void updateStatus (const juce::String& message);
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
    juce::ThreadPool threadPool { 1 };

    /** Mode global B2 : REJECT / INTERPOLATE / FLAG ONLY (défaut). */
    Recording::BandB2ThresholdMode getBandB2ThresholdMode() const { return bandB2ThresholdMode_; }
    void setBandB2ThresholdMode(Recording::BandB2ThresholdMode mode);
    bool processingInProgress = false;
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
        int getItemIndexAt (int x, int y) const;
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
    juce::Label statusBar;
    juce::ToggleButton antiAliasToggle { "Light" };
    juce::ComboBox signalColorCombo;
    juce::TextButton unloadButton { "Unload" };
    juce::ToggleButton statsToggle { "STAT" };
    
    EEGVisualizer visualizer;
    ProcessingStrip processingStrip { *this };
    HomeCanvas homeCanvas { *this };
    TabContent tab2;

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

    std::unique_ptr<juce::FileChooser> fileChooser;
    
    SideBarToggleButton sideBarToggleButton;

    juce::OwnedArray<FilterParametersWindow> filterWindows;
    juce::OwnedArray<NotchWindow> notchWindows;
    juce::OwnedArray<BandB1Window> bandB1Windows;
    juce::OwnedArray<SignalProcessorWindow> signalProcessorWindows;
    juce::OwnedArray<SensorHealthCheckWindow> sensorHealthCheckWindows;
    juce::OwnedArray<StatssWindow> statssWindows;
    juce::OwnedArray<TemplateWindow> templateWindows;
    juce::OwnedArray<TestWindow> testWindows;
    juce::OwnedArray<ReRefWindow> reRefWindows;
    juce::OwnedArray<PreferencesWindow> preferenceWindows;

    /** Bypass visuel (sans modifier Recording) pour certains tools (ex: RE-REF). (recIdx, toolIdx) -> true = bypass visuel */
    std::map<std::pair<int, int>, bool> toolVisualBypassByRecAndTool_;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MainComponent)
};
