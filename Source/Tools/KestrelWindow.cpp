#include "KestrelWindow.h"
#include "EegIcaChannelFilter.h"
#include "FastIca.h"
#include "ICLabelClassifier.h"
#include <algorithm>
#include <functional>
#include <map>

namespace
{
constexpr int kFrame4CanvasWidth = 3000;
constexpr int kFrame4CanvasHeight = 4000;
constexpr int kFigmaImageShadowOffsetY = 2; // nudge rasters to match SVG slots (drop shadow in PNGs)
// Red outline around each button; set true when aligning slots.
constexpr bool kKestrelDebugDrawButtonBounds = false;
// Agrandit l’écran vers le haut seulement (bord bas fixe, face supérieure étirée).
constexpr int kDisplayScreenStretchUpPx = 224; // ÷1.2 par rapport à 269 (arrondi)
const juce::StringArray kIcaAlgorithmKeys {
    "fastica", "infomax", "extended-infomax", "picard", "picard-o",
    "sobi", "jade", "rica", "sica", "kica", "tica", "slowica",
    "robustica", "complex-ica", "group-ica", "vae-ica", "ivae", "flow-ica", "tcl", "amica"
};
const juce::StringArray kIcaAlgorithmLabels {
    "[P] FastICA", "[P] Infomax", "[P] Extended Infomax", "[P] Picard", "[P] Picard-O",
    "[B] SOBI", "[B] JADE", "[B] RICA", "[B] SICA", "[B] kICA", "[B] TICA", "[B] SlowICA",
    "[R] RobustICA", "[R] Complex ICA", "[R] Group ICA", "[R] VAE-ICA", "[R] iVAE", "[R] Flow-ICA", "[R] TCL", "[R] AMICA-like"
};

constexpr int kIcaContrastOptionCount = 7;
constexpr int kIcaNlOptionCount = 8;
constexpr int kIcaInitializationOptionCount = 7;

/** Aligné sur ``scripts/ica_menu_params.py``. */
static void icaAlgorithmUiParamSupport(const juce::String& algorithmKey,
                                       bool& outDeflation,
                                       bool& outExtended,
                                       bool& outContrastPanel,
                                       bool contrastRowOk[7],
                                       bool& outNlPanel,
                                       bool nlRowOk[8],
                                       bool initRowOk[7]) noexcept
{
    const juce::String k = algorithmKey.trim().toLowerCase();
    outDeflation = (k == "fastica");
    outExtended = (k == "fastica" || k == "infomax" || k == "extended-infomax" || k == "picard" || k == "picard-o");

    for (int i = 0; i < kIcaContrastOptionCount; ++i)
        contrastRowOk[i] = false;

    if (k == "fastica")
    {
        contrastRowOk[0] = contrastRowOk[1] = contrastRowOk[2] = contrastRowOk[3] = true;
    }
    else if (k == "rica" || k == "sica" || k == "kica" || k == "tica" || k == "slowica"
             || k == "robustica" || k == "complex-ica" || k == "group-ica")
    {
        contrastRowOk[0] = contrastRowOk[1] = contrastRowOk[2] = contrastRowOk[3] = true;
        contrastRowOk[5] = true;
    }

    outContrastPanel = false;
    for (int i = 0; i < kIcaContrastOptionCount; ++i)
        if (contrastRowOk[i])
            outContrastPanel = true;

    for (int i = 0; i < kIcaNlOptionCount; ++i)
        nlRowOk[i] = false;
    if (k == "rica" || k == "sica" || k == "kica" || k == "tica" || k == "slowica"
        || k == "robustica" || k == "complex-ica" || k == "group-ica")
    {
        for (int i = 0; i < kIcaNlOptionCount; ++i)
            nlRowOk[i] = true;
    }
    else if (k == "vae-ica" || k == "ivae" || k == "flow-ica" || k == "tcl")
    {
        nlRowOk[0] = nlRowOk[1] = nlRowOk[3] = nlRowOk[4] = nlRowOk[5] = nlRowOk[6] = nlRowOk[7] = true;
    }
    outNlPanel = false;
    for (int i = 0; i < kIcaNlOptionCount; ++i)
        if (nlRowOk[i])
            outNlPanel = true;

    for (int i = 0; i < kIcaInitializationOptionCount; ++i)
        initRowOk[i] = false;

    const bool fixedInit = (k == "sobi" || k == "jade" || k == "amica");
    if (fixedInit)
        initRowOk[5] = true;
    else if (k == "fastica" || k == "infomax" || k == "extended-infomax" || k == "picard" || k == "picard-o"
             || k == "rica" || k == "sica" || k == "kica" || k == "tica" || k == "slowica"
             || k == "robustica" || k == "complex-ica" || k == "group-ica")
    {
        initRowOk[0] = initRowOk[1] = initRowOk[2] = initRowOk[3] = initRowOk[5] = true;
    }
    else if (k == "vae-ica" || k == "ivae" || k == "flow-ica" || k == "tcl")
    {
        initRowOk[0] = initRowOk[1] = initRowOk[2] = initRowOk[5] = true;
        initRowOk[4] = (k == "vae-ica" || k == "ivae");
    }
    else
        initRowOk[5] = true;
}

static juce::Rectangle<int> displayBoundsStretchedUp(int x, int y, int w, int h) noexcept
{
    return { x, y - kDisplayScreenStretchUpPx, w, h + kDisplayScreenStretchUpPx };
}

struct OscMetrics
{
    juce::String kept = "0";
    juce::String rej = "0";
    juce::String brain = "-";
    juce::String snr = "-";
};

static OscMetrics buildOscMetrics(const Recording* recording)
{
    OscMetrics out;
    int kept = 0;
    int rej = 0;

    if (recording != nullptr)
    {
        std::vector<int> keptIndices;
        EegIcaChannelFilter::collectIcaIclabelSensorIndices(*recording, keptIndices);
        kept = (int) keptIndices.size();
        rej = juce::jmax(0, (int) recording->channels.size() - kept);
    }

    if (recording != nullptr && recording->icaDecompositionValid
        && recording->icaTimeCourses.size() >= 2
        && recording->icaClassifierLabels.size() == recording->icaTimeCourses.size())
    {
        const int k = (int) recording->icaTimeCourses.size();
        double brainVar = 0.0;
        double otherVar = 1e-30;
        double totalVar = 1e-30;

        for (int i = 0; i < k; ++i)
        {
            double acc = 0.0;
            for (float s : recording->icaTimeCourses[(size_t) i])
                acc += (double) s * (double) s;

            totalVar += acc;
            const juce::String label = recording->icaClassifierLabels[(size_t) i].toUpperCase();
            if (label.contains("BRAIN"))
                brainVar += acc;
            else
                otherVar += acc;
        }

        if (totalVar > 1e-20)
            out.brain = juce::String(std::lround(100.0 * brainVar / totalVar)) + "%";

        const double snrLin = brainVar / otherVar;
        if (snrLin > 1.0e-18 && std::isfinite(snrLin))
            out.snr = juce::String(juce::jlimit(-99.9, 99.9, 10.0 * std::log10(snrLin)), 1) + "dB";
    }

    out.kept = juce::String(kept);
    out.rej = juce::String(rej);
    return out;
}

static std::map<juce::String, juce::Point<float>> makeDefaultKestrelPngOffsets()
{
    std::map<juce::String, juce::Point<float>> offsets;
    // Correction globale (remonte tout de 2px)
    // Les exceptions :
    offsets["bt_select"] = { 0.0f, -6.0f }; // Référence de hauteur
    offsets["bt_ica"]    = { -6.0f, -10.0f }; // Monte de 4px de plus
    offsets["bt_comp"]   = { -6.0f, -10.0f }; // Monte de 4px de plus
    offsets["bt_topo"]   = { -6.0f, -10.0f }; // Monte de 4px de plus
    offsets["bt_up"] = { 8.0f, -5.0f };     // X positif pour aller à droite, Y négatif pour monter
    offsets["bt_down"] = { 8.0f, -5.0f };
    offsets["in"] = { 0.0f, -25.0f };
    offsets["out"] = { 0.0f, -25.0f };
    offsets["audio"] = { 0.0f, -25.0f };
    return offsets;
}

} // namespace

KestrelWindow::KestrelWindow(const juce::String& name, Recording* initialRecording)
    : DocumentWindow(name, juce::Colours::transparentBlack, 0),
      pngOffsets(makeDefaultKestrelPngOffsets()),
      content_(initialRecording, &pngOffsets)
{
    setLookAndFeel(&modernLookAndFeel);
    setOpaque(false); // Fenêtre réellement transparente hors châssis (pas de fond noir).
    setUsingNativeTitleBar(false);
    setTitleBarHeight(0);
    setTitleBarButtonsRequired(0, false);
    setDropShadowEnabled(false);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    setContentNonOwned(&content_, false);
    setResizable(true, true);

    const auto& displays = juce::Desktop::getInstance().getDisplays();
    const auto userArea = displays.getPrimaryDisplay() != nullptr
                            ? displays.getPrimaryDisplay()->userArea
                            : juce::Rectangle<int>(0, 0, 1440, 900);

    // Applique une réduction réelle de la fenêtre en partant d'abord de la taille MAX qui rentre
    // dans l'écran, puis en réduisant ce rectangle (évite qu'un clamp annule l'effet).
    constexpr float kInitialWindowScale = 0.85f; // 15% plus petit
    const float aspect = (float) kFrame4CanvasWidth / (float) kFrame4CanvasHeight;

    int maxFitWidth = userArea.getWidth();
    int maxFitHeight = juce::roundToInt((float) maxFitWidth / aspect);
    if (maxFitHeight > userArea.getHeight())
    {
        maxFitHeight = userArea.getHeight();
        maxFitWidth = juce::roundToInt((float) maxFitHeight * aspect);
    }

    const int targetWidth = juce::roundToInt((float) maxFitWidth * kInitialWindowScale);
    const int targetHeight = juce::roundToInt((float) maxFitHeight * kInitialWindowScale);

    setResizeLimits(840, 630, userArea.getWidth(), userArea.getHeight());
    if (auto* constrainer = getConstrainer())
        constrainer->setFixedAspectRatio((double) kFrame4CanvasWidth / (double) kFrame4CanvasHeight);
    centreWithSize(targetWidth, targetHeight);
    // Recrée le peer natif : pendant la construction de la base, le style dérivé n’est pas
    // encore appliqué, donc on réapplique ici bordure sans titlebar (châssis = toute la fenêtre).
    recreateDesktopWindow();
    resized();
    setVisible(true);
    toBack();
    setMinimised(false);
}

KestrelWindow::~KestrelWindow()
{
    setLookAndFeel(nullptr);
}

int KestrelWindow::getDesktopWindowStyleFlags() const
{
    int flags = DocumentWindow::getDesktopWindowStyleFlags();
    flags &= ~juce::ComponentPeer::windowHasTitleBar;
    return flags;
}

juce::BorderSize<int> KestrelWindow::getBorderThickness() const
{
    // Pas de bande autour du contenu : le châssis occupe toute la vue (le redimensionnement reste au coin).
    return {};
}

void KestrelWindow::resized()
{
    content_.setBounds(0, 0, kFrame4CanvasWidth, kFrame4CanvasHeight);

    const auto area = getLocalBounds();
    const float scaleByWidth = area.getWidth() > 0 ? (float) area.getWidth() / (float) kFrame4CanvasWidth : 1.0f;
    const float scaleByHeight = area.getHeight() > 0 ? (float) area.getHeight() / (float) kFrame4CanvasHeight : 1.0f;
    const float scale = juce::jmin(scaleByWidth, scaleByHeight);

    // Centrer le design (sinon bandes noires du ResizableWindow si le ratio fenêtre ≠ canvas Figma).
    const float scaledW = (float) kFrame4CanvasWidth * scale;
    const float scaledH = (float) kFrame4CanvasHeight * scale;
    const float xoff = 0.5f * ((float) area.getWidth() - scaledW);
    const float yoff = 0.5f * ((float) area.getHeight() - scaledH);

    content_.setTransform(juce::AffineTransform::scale(scale).translated(xoff, yoff));
}

void KestrelWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void KestrelWindow::minimiseButtonPressed()
{
    setMinimised(true);
}

KestrelWindow::ContentComponent::ContentComponent(Recording* initialRecording,
                                                  const std::map<juce::String, juce::Point<float>>* pngNudgeStems)
    : currentRecording_(initialRecording), pngNudgeStems_(pngNudgeStems)
{
    displayScreen_.onAlgorithmStepRequest = [this](int delta)
    {
        stepIcaAlgorithm(delta);
    };
    displayScreen_.onAlgorithmSelectRequest = [this](int selectedIndex)
    {
        selectedAlgorithmIndex_ = juce::jlimit(0, kIcaAlgorithmKeys.size() - 1, selectedIndex);
        // Synchronise immédiatement l'état UI + bande algo + backend run.
        refreshDisplayScreenData();
        if (currentRecording_ != nullptr)
            saveKestrelStateToRecording();
    };
    displayScreen_.onNeuricaPersistRequest = [this]()
    {
        if (currentRecording_ != nullptr)
            saveKestrelStateToRecording();
    };
    displayScreen_.onNeuricaRandomSeedEditRequest = [this]()
    {
        if (! displayScreen_.getIcaUiRandomSeedSupportedByAlgorithm())
            return;
        auto* aw = new juce::AlertWindow("NEURICA",
                                         "Random seed (integer >= 0):",
                                         juce::AlertWindow::QuestionIcon);
        aw->addTextEditor("seed", juce::String(displayScreen_.getIcaRandomSeedFixedValue()),
                           "Value");
        aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        aw->enterModalState(true,
                              juce::ModalCallbackFunction::create([this, aw](int result)
                                                                  {
                                                                      if (result == 1)
                                                                      {
                                                                          const int v = aw->getTextEditorContents("seed").getIntValue();
                                                                          displayScreen_.setIcaRandomSeedFixedValue(v);
                                                                          if (currentRecording_ != nullptr)
                                                                              saveKestrelStateToRecording();
                                                                          refreshDisplayScreenData();
                                                                      }
                                                                      delete aw;
                                                                  }),
                              true);
    };
    displayScreen_.onNeuricaNRestartsEditRequest = [this]()
    {
        if (! displayScreen_.getIcaUiRandomSeedSupportedByAlgorithm())
            return;
        auto* aw = new juce::AlertWindow("NEURICA",
                                         "Number of restarts (1 to 64):",
                                         juce::AlertWindow::QuestionIcon);
        aw->addTextEditor("nr", juce::String(displayScreen_.getIcaNRestartsFixedValue()),
                           "N");
        aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        aw->enterModalState(true,
                              juce::ModalCallbackFunction::create([this, aw](int result)
                                                                  {
                                                                      if (result == 1)
                                                                      {
                                                                          const int v = aw->getTextEditorContents("nr").getIntValue();
                                                                          displayScreen_.setIcaNRestartsFixedValue(v);
                                                                          if (currentRecording_ != nullptr)
                                                                              saveKestrelStateToRecording();
                                                                          refreshDisplayScreenData();
                                                                      }
                                                                      delete aw;
                                                                  }),
                              true);
    };
    displayScreen_.onNeuricaInitAmplitudeScaleEditRequest = [this]()
    {
        if (! displayScreen_.getIcaUiRandomSeedSupportedByAlgorithm())
            return;
        auto* aw = new juce::AlertWindow("NEURICA",
                                         "Init amplitude scale (scalar > 0):",
                                         juce::AlertWindow::QuestionIcon);
        aw->addTextEditor("amp", juce::String(displayScreen_.getIcaInitAmplitudeScaleFixedValue(), 8),
                           "Value");
        aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        aw->enterModalState(true,
                              juce::ModalCallbackFunction::create([this, aw](int result)
                                                                  {
                                                                      if (result == 1)
                                                                      {
                                                                          const double v = aw->getTextEditorContents("amp").getDoubleValue();
                                                                          displayScreen_.setIcaInitAmplitudeScaleFixedValue(v);
                                                                          if (currentRecording_ != nullptr)
                                                                              saveKestrelStateToRecording();
                                                                          refreshDisplayScreenData();
                                                                      }
                                                                      delete aw;
                                                                  }),
                              true);
    };
    displayScreen_.onNeuricaRejectionManualEditRequest = [this]()
    {
        auto* aw = new juce::AlertWindow("NEURICA",
                                         "Comma-separated IC indices to reject (0-based, e.g. 0,2,5):",
                                         juce::AlertWindow::QuestionIcon);
        aw->addTextEditor("idx", displayScreen_.getIcaRejectionManualIndices(), "Indices");
        aw->addButton("OK", 1, juce::KeyPress(juce::KeyPress::returnKey));
        aw->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
        aw->enterModalState(true,
                              juce::ModalCallbackFunction::create([this, aw](int result)
                                                                  {
                                                                      if (result == 1)
                                                                      {
                                                                          displayScreen_.setIcaRejectionManualIndices(aw->getTextEditorContents("idx"));
                                                                          if (currentRecording_ != nullptr)
                                                                              saveKestrelStateToRecording();
                                                                          refreshDisplayScreenData();
                                                                      }
                                                                      delete aw;
                                                                  }),
                              true);
    };
    setPaintingIsUnclipped(true);
    refreshDisplayScreenData();
    restoreKestrelStateFromRecording();
    buildFigmaPngMappingTables();
    buildLayoutFromFrame42Svg();
    if (!chassisBackgroundImage_.isValid())
    {
        chassisBackgroundImage_ = loadFigmaPngByAssetStem("chassis");
    }
    addAndMakeVisible(displayScreen_);
    rebuildLayerComponents();
    if (displayScreen_.getWidth() <= 0)
    {
        juce::Logger::writeToLog("KESTREL DEBUG : ECRAN INTROUVABLE DANS LE SVG. Utilisation du fallback.");
        // On force des coordonnées énormes au centre pour être sûr de le voir
        displayScreen_.setBounds(displayBoundsStretchedUp(200, 500, 2600, 1400));
        displayScreen_.setVisible(true);
        displayScreen_.toBack(); // On le met derrière les boutons mais devant le fond
    }
    else
    {
        juce::Logger::writeToLog("KESTREL DEBUG : ECRAN TROUVE ! Coordonnees : " + displayScreen_.getBounds().toString());
        displayScreen_.toBack();
    }
    setSize(kFrame4CanvasWidth, kFrame4CanvasHeight);

    addAndMakeVisible(selectButton_);

    auto normal = loadBinaryImageByHint("btn_select_normal");
    if (!normal.isValid())
        normal = loadBinaryImageByHint("bt_select");

    auto hover = loadBinaryImageByHint("btn_select_hover");
    if (!hover.isValid())
        hover = normal;

    auto down = loadBinaryImageByHint("btn_select_down");
    if (!down.isValid())
        down = normal;

    selectButton_.setImages(false, true, true,
                            normal, 1.0f, juce::Colours::transparentBlack,
                            hover, 1.0f, juce::Colours::transparentBlack,
                            down, 1.0f, juce::Colours::transparentBlack);
    selectButton_.setTooltip("Select");
    selectButton_.setVisible(false);
    selectButton_.toFront(false);
}

void KestrelWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (chassisBackgroundImage_.isValid())
    {
        g.drawImage(chassisBackgroundImage_, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);
    }
    else
    {
        g.fillAll(juce::Colours::black);
    }
}

void KestrelWindow::ContentComponent::resized()
{
    auto area = getLocalBounds();
    auto w = juce::jmax(56, area.getWidth() / 8);
    auto h = juce::jmax(22, area.getHeight() / 12);
    selectButton_.setBounds(area.withSizeKeepingCentre(w, h));

    for (auto* layer : layerComponents_)
        if (layer != nullptr)
            layer->setInterceptsMouseClicks(true, false);
}

void KestrelWindow::ContentComponent::mouseDown(const juce::MouseEvent& e)
{
    if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
        windowDragger_.startDraggingComponent(window, e);
}

void KestrelWindow::ContentComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (auto* window = findParentComponentOfClass<juce::DocumentWindow>())
        windowDragger_.dragComponent(window, e, nullptr);
}

juce::Rectangle<int> KestrelWindow::ContentComponent::getPreferredContentBounds() const noexcept
{
    return { 0, 0, kFrame4CanvasWidth, kFrame4CanvasHeight };
}

KestrelWindow::ContentComponent::LayerImageComponent::LayerImageComponent(const LayerSpec& spec)
    : layerName_(spec.name), image_(spec.image), clickable_(spec.clickable), imageDrawOffsetY_(spec.imageDrawOffsetY)
{
    setPaintingIsUnclipped(true);
    const juce::Rectangle<int> bounds = spec.bounds;
    const float cx = (float) bounds.getX() + (float) bounds.getWidth() / 2.0f;
    const float cy = (float) bounds.getY() + (float) bounds.getHeight() / 2.0f;

    // 1. Remplacement ciblé du bouton central
    if (spec.name == "bt_menu" && spec.bounds.getX() < 1000)
        image_ = juce::ImageCache::getFromMemory(BinaryData::bt_round_png, BinaryData::bt_round_pngSize);

    // 2. Échelles spécifiques
    float currentScale = 2.5f;
    if (spec.name == "bt_up" || spec.name == "bt_down")
        currentScale = 1.6f;
    else if (spec.name == "eeg")
        currentScale = 1.8f;
    else if (spec.name == "bt_menu" && spec.bounds.getX() < 1000)
        currentScale = 1.7f; // Grossit le bouton rond central

    // 3. Nudges spécifiques
    juce::Point<float> appliedNudge = spec.nudge;
    if (appliedNudge.isOrigin())
        appliedNudge = { 0.0f, -2.0f }; // Nudge global

    if (spec.name == "bt_menu" && spec.bounds.getX() < 1000)
        appliedNudge.x -= 8.0f;

    const int logicalW = juce::roundToInt((float) image_.getWidth() / currentScale);
    const int logicalH = juce::roundToInt((float) image_.getHeight() / currentScale);
    if (image_.isValid() && logicalW > 0 && logicalH > 0)
    {
        setBounds(juce::roundToInt(cx - (float) logicalW / 2.0f + appliedNudge.x),
                  juce::roundToInt(cy - (float) logicalH / 2.0f + appliedNudge.y + (float) imageDrawOffsetY_),
                  logicalW,
                  logicalH);
    }
    else
        setBounds(bounds);

    setMouseCursor(clickable_ ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    setInterceptsMouseClicks(clickable_, false);
}

void KestrelWindow::ContentComponent::LayerImageComponent::paint(juce::Graphics& g)
{
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    if (!image_.isValid())
        return;

    g.setOpacity(pressed_ ? 0.90f : 1.0f);
    g.drawImage(image_, getLocalBounds().toFloat(), juce::RectanglePlacement::fillDestination);

    if (kKestrelDebugDrawButtonBounds)
    {
        g.setOpacity(1.0f);
        g.setColour(juce::Colours::red);
        g.drawRect(getLocalBounds().toFloat(), 1.0f);
    }
}

void KestrelWindow::ContentComponent::LayerImageComponent::mouseDown(const juce::MouseEvent&)
{
    if (!clickable_)
        return;

    pressed_ = true;
    repaint();
}

void KestrelWindow::ContentComponent::LayerImageComponent::mouseUp(const juce::MouseEvent&)
{
    if (!clickable_)
        return;

    pressed_ = false;
    repaint();

    if (auto* owner = findParentComponentOfClass<ContentComponent>())
        owner->handleLayerClick(layerName_);
}

juce::Image KestrelWindow::ContentComponent::loadBinaryImageByHint(const juce::String& hint) const
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String resourceName(BinaryData::namedResourceList[i]);
        if (!resourceName.containsIgnoreCase(hint))
            continue;

        int dataSize = 0;
        if (const auto* data = BinaryData::getNamedResource(BinaryData::namedResourceList[i], dataSize))
        {
            if (dataSize > 0)
                return juce::ImageFileFormat::loadFrom(data, (size_t) dataSize);
        }
    }

    return {};
}

void KestrelWindow::ContentComponent::buildFigmaPngMappingTables()
{
    figmaPngStemToResourceName_.clear();
    allFigmaPngStemsFromBinary_.clear();

    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String resName(BinaryData::namedResourceList[i]);
        if (const char* p = BinaryData::getNamedResourceOriginalFilename(resName.toRawUTF8()))
        {
            juce::String o(p);
            if (!o.endsWithIgnoreCase(".png"))
                continue;
            juce::String stem = o.fromLastOccurrenceOf("/", false, false).upToLastOccurrenceOf(".", false, false);
            figmaPngStemToResourceName_.insert(std::make_pair(stem, resName));
            allFigmaPngStemsFromBinary_.insert(stem);
        }
    }
}

juce::Image KestrelWindow::ContentComponent::loadFigmaPngByAssetStem(const juce::String& assetStem) const
{
    const auto it = figmaPngStemToResourceName_.find(assetStem);
    if (it == figmaPngStemToResourceName_.end())
        return {};
    int dataSize = 0;
    if (const auto* data = BinaryData::getNamedResource(it->second.toRawUTF8(), dataSize);
        data != nullptr && dataSize > 0)
    {
        return juce::ImageFileFormat::loadFrom(data, (size_t) dataSize);
    }
    return {};
}

juce::Image KestrelWindow::ContentComponent::loadLayerImageForName(const juce::String& layerName) const
{
    return loadFigmaPngByAssetStem(layerName.trim());
}

juce::String KestrelWindow::ContentComponent::findFrame42SvgInBinaryData()
{
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String n(BinaryData::namedResourceList[i]);
        if (!n.containsIgnoreCase("svg"))
            continue;
        if (n.equalsIgnoreCase("Frame_42_svg")
            || n.containsIgnoreCase("Frame_42")
            || n.containsIgnoreCase("Frame4_2")
            || n.containsIgnoreCase("Frame_4_2")
            || n.containsIgnoreCase("Frame-4-2")
            || n.containsIgnoreCase("Frame_4-2"))
            return n;
    }
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String n(BinaryData::namedResourceList[i]);
        if (n.containsIgnoreCase("Frame") && n.containsIgnoreCase("4-2") && n.containsIgnoreCase("svg"))
            return n;
    }
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        const juce::String n(BinaryData::namedResourceList[i]);
        if (n.equalsIgnoreCase("Frame_svg"))
            return n;
    }
    return {};
}

juce::Rectangle<int> KestrelWindow::ContentComponent::parseRectBoundsFromElement(const juce::XmlElement& rect)
{
    const int x = juce::roundToInt(rect.getStringAttribute("x", "0").getDoubleValue());
    const int y = juce::roundToInt(rect.getStringAttribute("y", "0").getDoubleValue());
    const int w = juce::roundToInt(rect.getStringAttribute("width", "0").getDoubleValue());
    const int h = juce::roundToInt(rect.getStringAttribute("height", "0").getDoubleValue());
    return { x, y, w, h };
}

juce::String KestrelWindow::ContentComponent::assetPngStemForSvgGid(const juce::String& svgGid) const
{
    if (svgGid.isEmpty())
        return {};
    // 1:1 — <g id> from the SVG is the exact PNG stem (e.g. id="bt_up" -> bt_up.png, id="A0" -> A0.png)
    if (allFigmaPngStemsFromBinary_.count(svgGid) != 0)
        return svgGid;
    return {};
}

bool KestrelWindow::ContentComponent::isAncestorId(juce::XmlElement& documentRoot, const juce::XmlElement& e,
                                                    const juce::String& ancestorGid)
{
    for (const juce::XmlElement* p = documentRoot.findParentElementOf(&e); p != nullptr;
         p = documentRoot.findParentElementOf(p))
    {
        if (p->getStringAttribute("id").trim() == ancestorGid)
            return true;
    }
    return false;
}

juce::String KestrelWindow::ContentComponent::resolveLayerNameForRect(const juce::XmlElement& rect,
                                                                         juce::XmlElement& documentRoot)
{
    const juce::String fill = rect.getStringAttribute("fill").toLowerCase();
    if (fill == "white" || fill == "#fff" || fill == "#ffffff" || fill.contains("rgb(255,255,255)"))
        return {};

    juce::Rectangle<int> b = parseRectBoundsFromElement(rect);
    if (b.getWidth() >= 2900 && b.getHeight() >= 3800)
        return "chassis";

    for (const juce::XmlElement* p = documentRoot.findParentElementOf(&rect); p != nullptr;
         p = documentRoot.findParentElementOf(p))
    {
        const juce::String gid = p->getStringAttribute("id").trim();
        if (gid.isEmpty() || gid == "Frame 4" || gid == "Frame 3")
            continue;
        if (gid.startsWithIgnoreCase("shw_") || gid.startsWithIgnoreCase("txt_"))
            continue;

        if (gid.startsWithIgnoreCase("bt_") || gid.startsWithIgnoreCase("ht_"))
            return gid;
        if (gid.length() == 2 && gid[0] == 'A' && juce::CharacterFunctions::isDigit(gid[1]))
            return gid;
        if (gid == "eeg" || gid == "in" || gid == "out" || gid == "audio")
            return gid;
    }

    const juce::String rid = rect.getStringAttribute("id");
    if (rid.containsIgnoreCase("circle") && isAncestorId(documentRoot, rect, "Frame 3"))
        return "bt_menu";

    return {};
}

void KestrelWindow::ContentComponent::buildLayoutFromFrame42Svg()
{
    const juce::String res = findFrame42SvgInBinaryData();
    if (res.isEmpty())
        return;

    int n = 0;
    const void* data = nullptr;
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        if (juce::String(BinaryData::namedResourceList[i]) == res)
        {
            int sz = 0;
            if (const auto* d = BinaryData::getNamedResource(BinaryData::namedResourceList[i], sz);
                d != nullptr && sz > 0)
            {
                data = d;
                n = sz;
            }
            break;
        }
    }
    if (data == nullptr || n <= 0)
        return;

    juce::XmlDocument doc(juce::String::fromUTF8((const char*)data, n));
    std::unique_ptr<juce::XmlElement> root(doc.getDocumentElement());
    if (root == nullptr)
        return;

    layers_.clear();
    usedLayerSlots_.clear();
    chassisBackgroundImage_ = {};
    juce::XmlElement* const documentRoot = root.get();

    juce::Logger::writeToLog("=== Kestrel: mapping 1:1 (SVG <g id> == PNG file stem, no remapping) ===");
    for (int i = 0; i < BinaryData::namedResourceListSize; ++i)
    {
        if (const char* p = BinaryData::getNamedResourceOriginalFilename(BinaryData::namedResourceList[i]))
        {
            juce::String o(p);
            if (!o.endsWithIgnoreCase(".png"))
                continue;
            juce::String stem = o.fromLastOccurrenceOf("/", false, false).upToLastOccurrenceOf(".", false, false);
            juce::Logger::writeToLog("  stem=\"" + stem + "\"  file=" + o + "  resource=" + juce::String(BinaryData::namedResourceList[i]));
        }
    }
    juce::Logger::writeToLog("=== Kestrel: rects from SVG (each row: g_id -> resource) ===");

    std::function<void(const juce::XmlElement&)> visit = [&](const juce::XmlElement& e) {
        if (e.hasTagName("rect"))
        {
            juce::String rectId = e.getStringAttribute("id").toLowerCase();
            juce::String parentId;
            if (auto* parent = documentRoot->findParentElementOf(&e))
            {
                parentId = parent->getStringAttribute("id").toLowerCase();
            }

            if (rectId.contains("screen") || parentId.contains("screen")
                || rectId.contains("display") || parentId.contains("display")
                || rectId.contains("ecran") || parentId.contains("ecran"))
            {
                const int rx = e.getIntAttribute("x");
                const int ry = e.getIntAttribute("y");
                const int rw = e.getIntAttribute("width");
                const int rh = e.getIntAttribute("height");
                displayScreen_.setBounds(displayBoundsStretchedUp(rx, ry, rw, rh));
                displayScreen_.setVisible(true);
                displayScreen_.toFront(false);
            }
            else
            {
                const juce::String fill = e.getStringAttribute("fill");
                if (fill.equalsIgnoreCase("white") || fill == "#fff" || fill == "#ffffff" || fill.contains("rgb(255,255,255)"))
                {
                }
                else
                {
                const juce::Rectangle<int> rectBounds = parseRectBoundsFromElement(e);
                juce::String svgGid = resolveLayerNameForRect(e, *documentRoot);
                // Trou central D-Pad (Frame 4-2) : graphique rond = bt_comp.png (pas bt_menu).
                static const juce::Rectangle<int> kDpadCenterSlot(1526, 2247, 283, 125);
                if (rectBounds == kDpadCenterSlot)
                    svgGid = "bt_comp";

                juce::String assetStem = assetPngStemForSvgGid(svgGid);
                if (assetStem.isEmpty() && svgGid.isNotEmpty())
                {
                    juce::Logger::writeToLog("Kestrel: skip  g_id=\"" + svgGid
                                            + "\"  (no BinaryData stem with this exact name)  "
                                            + rectBounds.toString());
                }
                if (assetStem.isNotEmpty())
                {
                    if (rectBounds.getWidth() > 0 && rectBounds.getHeight() > 0)
                    {
                        const juce::String slotKey = rectBounds.toString() + "@" + assetStem;
                        if (usedLayerSlots_.count(slotKey) != 0)
                        {
                            juce::Logger::writeToLog("Kestrel: skip duplicate instance " + slotKey);
                        }
                        else
                        {
                            juce::Image image = loadFigmaPngByAssetStem(assetStem);
                            if (image.isValid())
                            {
                                if (assetStem == "chassis")
                                {
                                    chassisBackgroundImage_ = std::move(image);
                                    juce::Logger::writeToLog("Kestrel: chassis -> background, native @ drawImageAt");
                                }
                                else
                                {
                                    usedLayerSlots_.insert(slotKey);
                                    LayerSpec spec;
                                    spec.name = assetStem;
                                    spec.svgGid = svgGid;
                                    spec.image = std::move(image);
                                    spec.layoutCentre = rectBounds.getCentre();
                                    spec.bounds = rectBounds;
                                    spec.zIndex = computeZIndexForLayer(assetStem);
                                    spec.clickable = isClickableLayer(assetStem);
                                    spec.imageDrawOffsetY = kFigmaImageShadowOffsetY;
                                    layers_.push_back(std::move(spec));
                                    juce::String resN = figmaPngStemToResourceName_.count(assetStem) != 0
                                                            ? figmaPngStemToResourceName_.find(assetStem)->second
                                                            : juce::String();
                                    juce::Logger::writeToLog("Kestrel: placed  g_id=\"" + svgGid + "\"  ->  " + resN
                                                            + "  centre " + spec.layoutCentre.toString() + "  rect "
                                                            + rectBounds.toString());
                                }
                            }
                        }
                    }
                }
                }
            }
        }
        for (const auto* c = e.getFirstChildElement(); c != nullptr; c = c->getNextElement())
            visit(*c);
    };

    visit(*root);
    juce::Logger::writeToLog("=== End Kestrel layout (" + juce::String((int) layers_.size()) + " layers) ===");
    
}

void KestrelWindow::ContentComponent::buildLayoutFromFrame4Preset()
{
    struct LayerPlacement
    {
        const char* name;
        int x;
        int y;
        int w;
        int h;
    };

    static constexpr LayerPlacement placements[] = {
        { "chassis", 0, 0, 3000, 4000 },
        { "bt_empty", 256, 1967, 285, 129 },
        { "bt_comp", 1200, 2473, 285, 129 },
        { "bt_ica", 1200, 2704, 285, 129 },
        { "bt_class", 1520, 2704, 285, 129 },
        { "A0", 2237, 2370, 285, 129 },
        { "A1", 2237, 2577, 285, 129 },
        { "A2", 2237, 2784, 285, 129 },
        { "A3", 2237, 2991, 285, 129 },
        { "bt_noise", 1200, 2936, 285, 129 },
        { "bt_muscle", 1520, 2936, 285, 129 },
        { "bt_eye", 1200, 3168, 285, 129 },
        { "bt_brain", 1520, 3168, 285, 129 },
        { "bt_topo", 1830, 2936, 285, 129 },
        { "bt_copy", 887, 3168, 285, 129 },
        { "bt_select", 1830, 3168, 285, 129 },
        { "bt_apply", 1522, 2474, 280, 126 },
        { "bt_--", 755, 2682, 285, 129 },
        { "bt_++", 213, 2682, 285, 129 },
        { "bt_-", 577, 1967, 285, 129 },
        { "bt_+", 896, 1967, 285, 129 },
        { "bt_left", 881, 2243, 291, 128 },
        { "bt_down", 1208, 2247, 285, 128 },
        { "bt_right", 1844, 2247, 289, 128 },
        { "bt_up", 1526, 2247, 283, 125 },
        { "A4", 1216, 1967, 285, 129 },
        { "A5", 1520, 1967, 285, 129 },
        { "A6", 1841, 1967, 285, 129 },
        { "A7", 2151, 1967, 285, 129 },
        { "bt_run", 2465, 1967, 285, 129 },
        { "out", 560, 2880, 129, 276 },
        { "in", 560, 2341, 129, 276 },
        { "bt_menu", 544, 2663, 162, 162 },
        { "eeg", 1209, 3373, 587, 190 },
        { "bt_reset", 878, 3845, 77, 76 },
        { "bt_reset", 1017, 3845, 77, 76 },
        { "audio", 2030, 3767, 143, 186 },
    };

    layers_.clear();
    layers_.reserve((int)(sizeof(placements) / sizeof(placements[0])));

    for (const auto& p : placements)
    {
        auto image = loadLayerImageForName(p.name);
        if (!image.isValid())
            continue;

        if (juce::String(p.name) == "chassis")
        {
            chassisBackgroundImage_ = std::move(image);
            continue;
        }

        LayerSpec spec;
        spec.name = p.name;
        spec.svgGid = {};
        spec.image = std::move(image);
        spec.layoutCentre = { p.x + p.w / 2, p.y + p.h / 2 };
        spec.bounds = { p.x, p.y, p.w, p.h };
        spec.zIndex = computeZIndexForLayer(spec.name);
        spec.clickable = isClickableLayer(spec.name);
        spec.imageDrawOffsetY = kFigmaImageShadowOffsetY;
        layers_.push_back(std::move(spec));
    }

    
}

void KestrelWindow::ContentComponent::buildLayoutFromJson()
{
    juce::String jsonText;
    int jsonSize = 0;

    if (const auto* data = BinaryData::getNamedResource("layout_json", jsonSize))
        jsonText = juce::String::fromUTF8(data, jsonSize);
    else if (const auto* data = BinaryData::getNamedResource("eeg_structure_json", jsonSize))
        jsonText = juce::String::fromUTF8(data, jsonSize);

    if (jsonText.isEmpty())
        return;

    auto parsed = juce::JSON::parse(jsonText);
    if (parsed.isVoid())
        return;

    auto* rootObj = parsed.getDynamicObject();
    if (rootObj == nullptr)
        return;

    const auto structure = rootObj->getProperty("structure");
    if (structure.isVoid())
        return;

    parseLayerNode(structure, { 0, 0 });
}

void KestrelWindow::ContentComponent::parseLayerNode(const juce::var& node, juce::Point<int> parentOffset)
{
    auto* obj = node.getDynamicObject();
    if (obj == nullptr)
        return;

    const juce::String layerName = obj->getProperty("name").toString();
    const auto localOffset = readNodeOffset(node);
    const auto absoluteOffset = parentOffset + localOffset;
    const auto bounds = readNodeBounds(node, absoluteOffset);

    if (layerName.isNotEmpty())
    {
        auto image = loadLayerImageForName(layerName);
        if (image.isValid())
        {
            LayerSpec spec;
            spec.name = layerName;
            spec.svgGid = {};
            spec.image = std::move(image);
            if (bounds.getWidth() > 0 && bounds.getHeight() > 0)
                spec.layoutCentre = bounds.getCentre();
            else
                spec.layoutCentre = { bounds.getX(), bounds.getY() };
            spec.bounds = bounds;
            spec.zIndex = computeZIndexForLayer(layerName);
            spec.clickable = isClickableLayer(layerName);
            spec.imageDrawOffsetY = kFigmaImageShadowOffsetY;
            layers_.push_back(std::move(spec));
        }
    }

    const auto children = obj->getProperty("children");
    if (!children.isArray())
        return;

    for (const auto& child : *children.getArray())
        parseLayerNode(child, absoluteOffset);
}

juce::Point<int> KestrelWindow::ContentComponent::readNodeOffset(const juce::var& node)
{
    auto* obj = node.getDynamicObject();
    if (obj == nullptr)
        return {};

    auto readIntProperty = [](const juce::DynamicObject& o, const juce::Identifier& key) -> int
    {
        const auto val = o.getProperty(key);
        if (val.isInt() || val.isInt64() || val.isDouble())
            return (int)juce::roundToInt((double)val);
        return 0;
    };

    return { readIntProperty(*obj, "x"), readIntProperty(*obj, "y") };
}

juce::Rectangle<int> KestrelWindow::ContentComponent::readNodeBounds(const juce::var& node, juce::Point<int> absoluteOffset)
{
    auto* obj = node.getDynamicObject();
    if (obj == nullptr)
        return { absoluteOffset.x, absoluteOffset.y, 0, 0 };

    int w = 0;
    int h = 0;
    if (auto size = obj->getProperty("size"); auto* sizeObj = size.getDynamicObject())
    {
        const auto wVar = sizeObj->getProperty("w");
        const auto hVar = sizeObj->getProperty("h");
        if (wVar.isInt() || wVar.isInt64() || wVar.isDouble()) w = juce::roundToInt((double)wVar);
        if (hVar.isInt() || hVar.isInt64() || hVar.isDouble()) h = juce::roundToInt((double)hVar);
    }

    return { absoluteOffset.x, absoluteOffset.y, w, h };
}

int KestrelWindow::ContentComponent::computeZIndexForLayer(const juce::String& layerName)
{
    if (layerName == "chassis")
        return 0;
    if (isScreenOrTextLayer(layerName))
        return 2;
    return 1;
}

bool KestrelWindow::ContentComponent::isClickableLayer(const juce::String& layerName)
{
    if (layerName == "chassis")
        return false;
    if (layerName == "eeg" || layerName == "audio")
        return true;
    if (layerName.startsWith("bt_"))
        return true;
    if (layerName == "in" || layerName == "out")
        return true;
    if (layerName.length() == 2 && layerName[0] == 'A' && juce::CharacterFunctions::isDigit(layerName[1]))
        return true;
    return false;
}

bool KestrelWindow::ContentComponent::isScreenOrTextLayer(const juce::String& layerName)
{
    return layerName == "eeg";
}

juce::String KestrelWindow::ContentComponent::sanitizeLayerName(const juce::String& layerName)
{
    auto s = layerName.trim().toLowerCase();
    s = s.replaceCharacter(' ', '_');
    return s;
}

juce::StringArray KestrelWindow::ContentComponent::buildNameCandidates(const juce::String& layerName)
{
    juce::StringArray names;
    auto s = sanitizeLayerName(layerName);

    auto addCandidate = [&names](const juce::String& value)
    {
        if (value.isNotEmpty() && !names.contains(value))
            names.add(value);
    };

    addCandidate(s);
    addCandidate(s.replaceCharacter('-', '_'));
    if (s.contains("-"))
        addCandidate(s.upToLastOccurrenceOf("-", false, false));
    if (s.endsWith("_1"))
        addCandidate(s.dropLastCharacters(2));
    if (s.endsWith("-1"))
        addCandidate(s.dropLastCharacters(2));
    if (s.endsWith("1") && !s.endsWith("_1"))
        addCandidate(s.dropLastCharacters(1));

    return names;
}

juce::String KestrelWindow::ContentComponent::toBinaryResourceStem(const juce::String& filePath)
{
    auto name = filePath.fromLastOccurrenceOf("/", false, false);
    name = name.replaceCharacter('\\', '/').fromLastOccurrenceOf("/", false, false);
    name = name.upToLastOccurrenceOf(".", false, false);
    return sanitizeLayerName(name);
}

void KestrelWindow::ContentComponent::rebuildLayerComponents()
{
    layerComponents_.clear(true);

    std::sort(layers_.begin(), layers_.end(), [](const LayerSpec& a, const LayerSpec& b) {
        if (a.zIndex != b.zIndex)
            return a.zIndex < b.zIndex;
        return a.name < b.name;
    });

    for (const auto& layer : layers_)
    {
        if (!layer.image.isValid())
            continue;
        if (layer.bounds.getWidth() <= 0 || layer.bounds.getHeight() <= 0)
            continue;
        LayerSpec spec = layer;
        // (0,0) : LayerImageComponent applique alors {0,-2} comme nudge par défaut (voir constructeur).
        constexpr juce::Point<float> kDefaultNudge(0.0f, 0.0f);
        if (pngNudgeStems_ != nullptr)
        {
            const auto it = pngNudgeStems_->find(spec.name);
            if (it != pngNudgeStems_->end())
                spec.nudge = it->second;
            else
                spec.nudge = kDefaultNudge;
        }
        else
        {
            spec.nudge = kDefaultNudge;
        }
        auto* component = layerComponents_.add(new LayerImageComponent(spec));
        addAndMakeVisible(component);
        if (spec.zIndex == 0)
            component->toBack();
    }
}

void KestrelWindow::ContentComponent::refreshDisplayScreenData()
{
    displayScreen_.setRecording(currentRecording_);
    displayScreen_.setAlgorithmName(currentIcaAlgorithmDisplayName());
    displayScreen_.setAlgorithmEntries(kIcaAlgorithmLabels, selectedAlgorithmIndex_);
    {
        bool d = false, e = false, cPanel = false, nlPanel = false;
        bool cRows[7] = {};
        bool nlRows[8] = {};
        bool initRows[7] = {};
        icaAlgorithmUiParamSupport(currentIcaAlgorithmKey(), d, e, cPanel, cRows, nlPanel, nlRows, initRows);
        displayScreen_.setIcaNeuricaAlgorithmKeyContext(currentIcaAlgorithmKey());
        displayScreen_.setIcaNeuricaAlgoSupport(d, e, cPanel, cRows, nlPanel, nlRows, initRows);
        displayScreen_.recomputeIcaLogcoshBetaPane();
        displayScreen_.recomputeIcaAnnealPane();
        displayScreen_.recomputeIcaBatchPane();
        displayScreen_.recomputeIcaParallelPane();
        displayScreen_.recomputeIcaOptimizerPane();
        displayScreen_.recomputeIcaRandomSeedRow();
        if (! cPanel && displayScreen_.getIcaAlgorithmMiddleTabRow() == 3)
            displayScreen_.setIcaAlgorithmMiddleTabRow(0);
        if (! nlPanel && displayScreen_.getIcaAlgorithmMiddleTabRow() == 4)
            displayScreen_.setIcaAlgorithmMiddleTabRow(0);
        if (! displayScreen_.getIcaUiBetaPaneByAlgorithm() && displayScreen_.getIcaAlgorithmMiddleTabRow() == 5)
            displayScreen_.setIcaAlgorithmMiddleTabRow(0);
        if (! displayScreen_.getIcaUiAnnealPanelByAlgorithm() && displayScreen_.getIcaAlgorithmMiddleTabRow() == 6)
            displayScreen_.setIcaAlgorithmMiddleTabRow(0);
        if (! displayScreen_.getIcaUiBatchPanelByAlgorithm() && displayScreen_.getIcaAlgorithmMiddleTabRow() == 7)
            displayScreen_.setIcaAlgorithmMiddleTabRow(0);
        if (! displayScreen_.getIcaUiParallelPanelByAlgorithm() && displayScreen_.getIcaAlgorithmMiddleTabRow() == 8)
            displayScreen_.setIcaAlgorithmMiddleTabRow(0);
    }
    displayScreen_.syncNeuricaTableSelectionWithMiddleTab();
    const auto metrics = buildOscMetrics(currentRecording_);
    displayScreen_.setAlgorithmMetrics(metrics.kept, metrics.rej, metrics.brain, metrics.snr);
}

juce::String KestrelWindow::ContentComponent::currentIcaAlgorithmKey() const
{
    const int idx = juce::jlimit(0, kIcaAlgorithmKeys.size() - 1, selectedAlgorithmIndex_);
    return kIcaAlgorithmKeys[idx];
}

juce::String KestrelWindow::ContentComponent::currentIcaAlgorithmDisplayName() const
{
    const int idx = juce::jlimit(0, kIcaAlgorithmLabels.size() - 1, selectedAlgorithmIndex_);
    return kIcaAlgorithmLabels[idx];
}

void KestrelWindow::ContentComponent::stepIcaAlgorithm(int delta)
{
    if (kIcaAlgorithmKeys.isEmpty() || delta == 0)
        return;
    const int count = kIcaAlgorithmKeys.size();
    selectedAlgorithmIndex_ = (selectedAlgorithmIndex_ + delta) % count;
    if (selectedAlgorithmIndex_ < 0)
        selectedAlgorithmIndex_ += count;
    refreshDisplayScreenData();
    if (currentRecording_ != nullptr)
        saveKestrelStateToRecording();
}

void KestrelWindow::ContentComponent::handleLayerClick(const juce::String& layerName)
{
    if (layerName == "bt_run")
    {
        runNeuricaIcaFromKestrel();
        return;
    }
    if (layerName == "bt_reset")
    {
        resetKestrelToolState();
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon,
                                               "Kestrel",
                                               "Tool reset complete.");
        return;
    }
    if (layerName == "bt_menu")
    {
        if (currentRecording_ != nullptr && displayScreen_.getMenuTwoColumnView())
            saveKestrelStateToRecording();
        // Menu = retour direct à l'écran principal.
        displayScreen_.setMenuBlankView(false);
        displayScreen_.setMenuTwoColumnView(false);
        return;
    }
    if (layerName == "bt_ica")
    {
        // Bascule : écran ICA (3 colonnes) <-> écran principal.
        if (displayScreen_.getMenuTwoColumnView())
        {
            displayScreen_.setMenuTwoColumnView(false);
            displayScreen_.setMenuBlankView(false);
            displayScreen_.setCompMenuMode(false);
        }
        else
        {
            displayScreen_.setMenuBlankView(true);
            displayScreen_.setMenuTwoColumnView(true);
            displayScreen_.setCompMenuMode(false);
        }
        refreshDisplayScreenData();
        if (displayScreen_.getMenuTwoColumnView())
            reapplyNeuricaGridFromKestrelJsonIfStored();
        return;
    }
    if (layerName == "bt_comp")
    {
        // Même système que ICA, mais en mode COMP (même écran, mêmes 3 colonnes).
        if (displayScreen_.getMenuTwoColumnView() && displayScreen_.getCompMenuMode())
        {
            displayScreen_.setMenuTwoColumnView(false);
            displayScreen_.setMenuBlankView(false);
            displayScreen_.setCompMenuMode(false);
        }
        else
        {
            displayScreen_.setMenuBlankView(true);
            displayScreen_.setMenuTwoColumnView(true);
            displayScreen_.setCompMenuMode(true);
        }
        refreshDisplayScreenData();
        if (displayScreen_.getMenuTwoColumnView())
            reapplyNeuricaGridFromKestrelJsonIfStored();
        return;
    }
    if (layerName == "bt_left")
    {
        stepIcaAlgorithm(-1);
        return;
    }
    if (layerName == "bt_right")
    {
        stepIcaAlgorithm(+1);
        return;
    }
    if (layerName == "bt_class")
    {
        displayScreen_.setShowClassLabels(!displayScreen_.getShowClassLabels());
        return;
    }
    if (layerName == "bt_apply")
    {
        saveKestrelStateToRecording();
        juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::InfoIcon,
                                               "Kestrel",
                                               "Tool state saved.");
        return;
    }
}

void KestrelWindow::ContentComponent::runNeuricaIcaFromKestrel()
{
    if (icaRunning_ || currentRecording_ == nullptr)
        return;

    saveKestrelStateToRecording();

    const juce::String algorithmKey = currentIcaAlgorithmKey();
    if (algorithmKey == "robustica" || algorithmKey == "complex-ica" || algorithmKey == "group-ica"
        || algorithmKey == "vae-ica" || algorithmKey == "ivae" || algorithmKey == "flow-ica"
        || algorithmKey == "tcl" || algorithmKey == "amica")
    {
        juce::AlertWindow::showMessageBoxAsync(
            juce::AlertWindow::WarningIcon,
            "Kestrel - Research Algorithm",
            "Selected ICA algorithm is marked Research and may be slower or less stable.");
    }

    icaRunning_ = true;
    juce::Component::SafePointer<ContentComponent> safeThis(this);
    Recording* rec = currentRecording_;

    const bool fasticaDeflation = displayScreen_.getIcaFasticaDeflationEnabled();
    const bool fasticaExtendedSubgaussian = displayScreen_.getIcaFasticaExtendedSubgaussian();
    const juce::String contrastFun = displayScreen_.getIcaContrastFunKey();
    const juce::String nonlin = displayScreen_.getIcaNonlinearityKey();
    const double logcoshBeta = displayScreen_.getIcaLogcoshBeta();
    const bool icaAnnealOn = displayScreen_.getIcaAnnealEnabled();
    const juce::String icaAnnealSchedule = displayScreen_.getIcaAnnealScheduleKey();
    const juce::String icaBatchMode = displayScreen_.getIcaBatchModeKey();
    const int icaBatchSize = displayScreen_.getIcaBatchSize();
    const int icaNWorkers = displayScreen_.getIcaNWorkers();
    const juce::String icaOptimizer = displayScreen_.getIcaOptimizerKey();
    const double icaLearningRate = displayScreen_.getIcaLearningRate();
    const bool icaAdaptiveLr = displayScreen_.getIcaAdaptiveLrEnabled();
    const juce::String icaLrSchedule = displayScreen_.getIcaLrScheduleKey();
    const double icaMomentum = displayScreen_.getIcaMomentum();
    const double icaAdamEpsilon = displayScreen_.getIcaAdamEpsilon();
    const double icaWeightDecay = displayScreen_.getIcaWeightDecay();
    const bool icaGradientClipping = displayScreen_.getIcaGradientClippingEnabled();
    const double icaGradientClipValue = displayScreen_.getIcaGradientClipValue();
    const int icaMaxIterations = displayScreen_.getIcaMaxIterations();
    const double icaTolerance = displayScreen_.getIcaTolerance();
    const int icaPatience = displayScreen_.getIcaEarlyStoppingPatience();
    const bool icaNesterovMomentum = displayScreen_.getIcaNesterovMomentumEnabled();
    const juce::String icaInitialization = displayScreen_.getIcaInitializationKey();
    const bool icaRandomSeedAuto = displayScreen_.getIcaRandomSeedAuto();
    const int icaRandomSeed = displayScreen_.getIcaRandomSeedFixedValue();
    const bool icaNRestartsAuto = displayScreen_.getIcaNRestartsAuto();
    const int icaNRestarts = displayScreen_.getIcaNRestartsFixedValue();
    const bool icaInitAmplitudeScaleAuto = displayScreen_.getIcaInitAmplitudeScaleAuto();
    const double icaInitAmplitudeScale = displayScreen_.getIcaInitAmplitudeScaleFixedValue();
    const bool icaStabPrec32 = displayScreen_.getIcaStabilityPrecisionFloat32();
    const juce::String icaStabDev = displayScreen_.getIcaStabilityDeviceKey();
    const juce::String icaStabWreg = displayScreen_.getIcaStabilityWRegKey();
    const bool icaStabCondMon = displayScreen_.getIcaStabilityCondMonitorEnabled();
    const double icaStabCondTh = displayScreen_.getIcaStabilityCondThreshold();
    const juce::String icaStabOrtho = displayScreen_.getIcaStabilityOrthogonalizationKey();
    const bool icaStabSymDec = displayScreen_.getIcaStabilitySymmetricDecorrelation();
    const juce::String icaStabSign = displayScreen_.getIcaStabilitySignFlipKey();
    const juce::String icaStabSort = displayScreen_.getIcaStabilitySortKey();
    const int icaRejStrat = displayScreen_.getIcaRejectionStrategyIndex();
    const bool icaRejCompAuto = displayScreen_.getIcaRejectionComponentsAuto();
    const juce::String icaRejManual = displayScreen_.getIcaRejectionManualIndices();
    const double icaRejSoftA = displayScreen_.getIcaRejectionSoftAlpha();
    const double icaRejBfmin = displayScreen_.getIcaRejectionBandFmin();
    const double icaRejBfmax = displayScreen_.getIcaRejectionBandFmax();
    const int icaRejReref = displayScreen_.getIcaRejectionRerefIndex();
    const int icaRejInterp = displayScreen_.getIcaRejectionInterpIndex();
    const bool icaRejWavOn = displayScreen_.getIcaRejectionWaveletOn();
    const int icaRejWavLv = displayScreen_.getIcaRejectionWaveletLevel();
    const bool icaRejBase = displayScreen_.getIcaRejectionBaselineOn();
    const double icaRejHp = displayScreen_.getIcaRejectionPostHighpassHz();

    juce::Thread::launch([safeThis, rec, algorithmKey, fasticaDeflation, fasticaExtendedSubgaussian, contrastFun, nonlin, logcoshBeta, icaAnnealOn, icaAnnealSchedule, icaBatchMode, icaBatchSize, icaNWorkers, icaOptimizer, icaLearningRate, icaAdaptiveLr, icaLrSchedule, icaMomentum, icaAdamEpsilon, icaWeightDecay, icaGradientClipping, icaGradientClipValue, icaMaxIterations, icaTolerance, icaPatience, icaNesterovMomentum, icaInitialization, icaRandomSeedAuto, icaRandomSeed, icaNRestartsAuto, icaNRestarts, icaInitAmplitudeScaleAuto, icaInitAmplitudeScale, icaStabPrec32, icaStabDev, icaStabWreg, icaStabCondMon, icaStabCondTh, icaStabOrtho, icaStabSymDec, icaStabSign, icaStabSort, icaRejStrat, icaRejCompAuto, icaRejManual, icaRejSoftA, icaRejBfmin, icaRejBfmax, icaRejReref, icaRejInterp, icaRejWavOn, icaRejWavLv, icaRejBase, icaRejHp]() {
        juce::String err;
        juce::String icaAsyncWarning;
        bool ok = false;
        bool dnnOk = true;
        juce::String dnnErr;

        try
        {
            ok = FastIca::runOnRecording(*rec, err, &icaAsyncWarning, algorithmKey, fasticaDeflation, fasticaExtendedSubgaussian, contrastFun, nonlin, logcoshBeta, icaAnnealOn, icaAnnealSchedule, icaBatchMode, icaBatchSize, icaNWorkers, icaOptimizer, icaLearningRate, icaAdaptiveLr, icaLrSchedule, icaMomentum, icaAdamEpsilon, icaWeightDecay, icaGradientClipping, icaGradientClipValue, icaMaxIterations, icaTolerance, icaPatience, icaNesterovMomentum, icaInitialization, icaRandomSeedAuto, icaRandomSeed, icaNRestartsAuto, icaNRestarts, icaInitAmplitudeScaleAuto, icaInitAmplitudeScale, icaStabPrec32, icaStabDev, icaStabWreg, icaStabCondMon, icaStabCondTh, icaStabOrtho, icaStabSymDec, icaStabSign, icaStabSort, icaRejStrat, icaRejCompAuto, icaRejManual, icaRejSoftA, icaRejBfmin, icaRejBfmax, icaRejReref, icaRejInterp, icaRejWavOn, icaRejWavLv, icaRejBase, icaRejHp);
            if (ok)
            {
                ICLabelClassifier dnn;
                dnnOk = dnn.classify(*rec, dnnErr);
            }
        }
        catch (const std::exception& e)
        {
            ok = false;
            err = e.what();
        }
        catch (...)
        {
            ok = false;
            err = "Unknown exception during ICA.";
        }

        juce::MessageManager::callAsync([safeThis, ok, err, dnnOk, dnnErr, icaAsyncWarning]() {
            if (safeThis == nullptr)
                return;

            safeThis->icaRunning_ = false;

            if (ok)
            {
                safeThis->refreshDisplayScreenData();
                safeThis->displayScreen_.repaint();
                if (safeThis->currentRecording_ != nullptr)
                    safeThis->saveKestrelStateToRecording();
                if (icaAsyncWarning.isNotEmpty())
                {
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
                                                           "Kestrel - ICA warning",
                                                           icaAsyncWarning);
                }
                if (!dnnOk && dnnErr.isNotEmpty())
                {
                    juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
                                                           "Kestrel - ICLabel",
                                                           dnnErr);
                }
            }
            else
            {
                juce::AlertWindow::showMessageBoxAsync(juce::AlertWindow::WarningIcon,
                                                       "Kestrel - Fast ICA",
                                                       err);
            }
        });
    });
}

void KestrelWindow::ContentComponent::resetKestrelToolState()
{
    selectedAlgorithmIndex_ = 0;
    displayScreen_.setIcaFasticaDeflationEnabled(false);
    displayScreen_.setIcaFasticaExtendedSubgaussian(false);
    displayScreen_.setIcaContrastFunKey("logcosh");
    displayScreen_.setIcaNonlinearityKey("tanh");
    displayScreen_.setIcaLogcoshBeta(1.0);
    displayScreen_.setIcaAnnealEnabled(false);
    displayScreen_.setIcaAnnealScheduleKey("cosine");
    displayScreen_.setIcaBatchModeKey("full");
    displayScreen_.setIcaBatchSize(64);
    displayScreen_.setIcaNWorkers(1);
    displayScreen_.setIcaOptimizerKey("adam");
    displayScreen_.setIcaLearningRate(1.0e-3);
    displayScreen_.setIcaAdaptiveLrEnabled(false);
    displayScreen_.setIcaLrScheduleKey("constant");
    displayScreen_.setIcaMomentum(0.9);
    displayScreen_.setIcaAdamEpsilon(1.0e-8);
    displayScreen_.setIcaWeightDecay(0.0);
    displayScreen_.setIcaGradientClippingEnabled(false);
    displayScreen_.setIcaGradientClipValue(1.0);
    displayScreen_.setIcaMaxIterations(100);
    displayScreen_.setIcaTolerance(1.0e-6);
    displayScreen_.setIcaEarlyStoppingPatience(12);
    displayScreen_.setIcaNesterovMomentumEnabled(true);
    displayScreen_.setIcaInitializationKey("identity");
    displayScreen_.setIcaRandomSeedAuto(true);
    displayScreen_.setIcaRandomSeedFixedValue(97);
    displayScreen_.setIcaNRestartsAuto(true);
    displayScreen_.setIcaNRestartsFixedValue(5);
    displayScreen_.setIcaInitAmplitudeScaleAuto(true);
    displayScreen_.setIcaInitAmplitudeScaleFixedValue(1.0);
    displayScreen_.restoreIcaStabilityFromPersisted(0, true, 2, 1, false, 1.0e12, 3, false, 0, 4);
    displayScreen_.restoreIcaRejectionFromPersisted(0, 0, true, {}, 0.25, 48.0, 52.0, 0, 0, false, 3, false, 0.5);
    displayScreen_.restoreIcaOptimizerNavigationFromPersisted(0, 0);
    displayScreen_.setIcaAlgorithmMiddleTabRow(0);
    displayScreen_.setIcaMasterMenuRow(0);
    displayScreen_.setUiState(DisplayScreenComponent::UiState{});
    if (currentRecording_ != nullptr)
    {
        // Reset complet des résultats NEURICA/Kestrel.
        currentRecording_->icaDecompositionValid = false;
        currentRecording_->icaFittedTimeSamples = 0;
        currentRecording_->icaTimeCourses.clear();
        currentRecording_->icaTopography.clear();
        currentRecording_->icaWOnWhitened.clear();
        currentRecording_->icaPcaV.clear();
        currentRecording_->icaPcaEigenvalues.clear();
        currentRecording_->icaChannelMean.clear();
        currentRecording_->icaClassifierLabels.clear();
        currentRecording_->icaUnmixingMode = "legacy";

        // Clear persisted Kestrel state (new storage).
        currentRecording_->kestrelUiStateJson.clear();

        // Backward compatibility cleanup: remove legacy KESTREL tool snapshot.
        auto& tools = currentRecording_->appliedTools;
        tools.erase(std::remove_if(tools.begin(), tools.end(),
                                   [](const Recording::ToolInstance& t) { return t.name == "KESTREL"; }),
                    tools.end());
    }

    refreshDisplayScreenData();
    displayScreen_.repaint();
}

void KestrelWindow::ContentComponent::reapplyNeuricaGridFromKestrelJsonIfStored() noexcept
{
    if (currentRecording_ == nullptr)
        return;
    const juce::String json = currentRecording_->kestrelUiStateJson;
    if (json.isEmpty())
        return;
    const juce::var parsed = juce::JSON::parse(json);
    auto* obj = parsed.getDynamicObject();
    if (obj == nullptr || ! obj->hasProperty("icaNeuricaGridRow") || ! obj->hasProperty("icaNeuricaGridCol"))
        return;
    auto readInt = [](const juce::var& v, int fallback) -> int
    {
        if (v.isInt() || v.isInt64() || v.isDouble())
            return (int) juce::roundToInt((double) v);
        return fallback;
    };
    const int rawMiddle = obj->hasProperty("icaMiddleTabRow") ? readInt(obj->getProperty("icaMiddleTabRow"), 0) : 0;
    if (obj->hasProperty("icaMiddleTabRow"))
        displayScreen_.setIcaAlgorithmMiddleTabRow(rawMiddle > 8 ? 0 : rawMiddle);
    int gr = readInt(obj->getProperty("icaNeuricaGridRow"), 0);
    int gc = readInt(obj->getProperty("icaNeuricaGridCol"), 1);
    int gm = obj->hasProperty("icaMasterMenuRow") ? readInt(obj->getProperty("icaMasterMenuRow"), 0) : 0;
    const int gscroll = obj->hasProperty("icaAlgoSubmenuScroll") ? readInt(obj->getProperty("icaAlgoSubmenuScroll"), 0) : 0;
    if (rawMiddle == 9)
    {
        gm = 1;
        gc = 2;
    }
    if (obj->hasProperty("icaInitializationMiddleTabRow"))
        displayScreen_.setIcaInitializationMiddleTabRow(readInt(obj->getProperty("icaInitializationMiddleTabRow"), 0));
    displayScreen_.restoreNeuricaTableGridFromPersisted(gm, gr, gc, gscroll);
    displayScreen_.syncNeuricaTableSelectionWithMiddleTab();
    if (gm == 1)
    {
        const int oscr = obj->hasProperty("icaOptimizerSubmenuScroll")
                             ? readInt(obj->getProperty("icaOptimizerSubmenuScroll"), 0)
                             : 0;
        int opr = 0;
        if (obj->hasProperty("icaOptimizerParamRow"))
            opr = readInt(obj->getProperty("icaOptimizerParamRow"), 0);
        else if (gc == 1)
            opr = (gr <= 0 ? 0 : juce::jlimit(1, 12, gr + oscr));
        displayScreen_.restoreIcaOptimizerNavigationFromPersisted(opr, oscr);
        displayScreen_.syncNeuricaTableSelectionWithMiddleTab();
    }
    displayScreen_.repaint();
}

void KestrelWindow::ContentComponent::saveKestrelStateToRecording()
{
    if (currentRecording_ == nullptr)
        return;

    const auto ui = displayScreen_.getUiState();

    // DynamicObject est ref-counté par juce::var : éviter un double ownership (unique_ptr + var).
    juce::var stateVar(new juce::DynamicObject());
    if (auto* obj = stateVar.getDynamicObject())
    {
        obj->setProperty("version", 1);
        obj->setProperty("col0", ui.c0);
        obj->setProperty("col1", ui.c1);
        obj->setProperty("col2", ui.c2);
        obj->setProperty("col3", ui.c3);
        obj->setProperty("scrollRow", ui.scrollRow);
        obj->setProperty("selectedIc", ui.selectedIc);
        obj->setProperty("showClassLabels", ui.showClassLabels);
        obj->setProperty("menuBlankView", ui.menuBlankView);
        obj->setProperty("menuTwoColumnView", ui.menuTwoColumnView);
        obj->setProperty("compMenuMode", ui.compMenuMode);
        obj->setProperty("icaAlgorithmKey", currentIcaAlgorithmKey());
        obj->setProperty("icaFasticaDeflation", displayScreen_.getIcaFasticaDeflationEnabled());
        obj->setProperty("icaFasticaExtendedSubgaussian", displayScreen_.getIcaFasticaExtendedSubgaussian());
        obj->setProperty("icaMiddleTabRow", displayScreen_.getIcaAlgorithmMiddleTabRow());
        obj->setProperty("icaContrastFun", displayScreen_.getIcaContrastFunKey());
        obj->setProperty("icaNonlinearity", displayScreen_.getIcaNonlinearityKey());
        obj->setProperty("icaLogcoshBeta", displayScreen_.getIcaLogcoshBeta());
        obj->setProperty("icaAnnealOn", displayScreen_.getIcaAnnealEnabled());
        obj->setProperty("icaAnnealSchedule", displayScreen_.getIcaAnnealScheduleKey());
        obj->setProperty("icaBatchMode", displayScreen_.getIcaBatchModeKey());
        obj->setProperty("icaBatchSize", displayScreen_.getIcaBatchSize());
        obj->setProperty("icaNWorkers", displayScreen_.getIcaNWorkers());
        obj->setProperty("icaOptimizer", displayScreen_.getIcaOptimizerKey());
        obj->setProperty("icaLearningRate", displayScreen_.getIcaLearningRate());
        obj->setProperty("icaAdaptiveLr", displayScreen_.getIcaAdaptiveLrEnabled());
        obj->setProperty("icaLrSchedule", displayScreen_.getIcaLrScheduleKey());
        obj->setProperty("icaMomentum", displayScreen_.getIcaMomentum());
        obj->setProperty("icaAdamEpsilon", displayScreen_.getIcaAdamEpsilon());
        obj->setProperty("icaWeightDecay", displayScreen_.getIcaWeightDecay());
        obj->setProperty("icaGradientClipping", displayScreen_.getIcaGradientClippingEnabled());
        obj->setProperty("icaGradientClipValue", displayScreen_.getIcaGradientClipValue());
        obj->setProperty("icaMaxIterations", displayScreen_.getIcaMaxIterations());
        obj->setProperty("icaTolerance", displayScreen_.getIcaTolerance());
        obj->setProperty("icaPatience", displayScreen_.getIcaEarlyStoppingPatience());
        obj->setProperty("icaNesterovMomentum", displayScreen_.getIcaNesterovMomentumEnabled());
        obj->setProperty("icaInitialization", displayScreen_.getIcaInitializationKey());
        obj->setProperty("icaRandomSeedAuto", displayScreen_.getIcaRandomSeedAuto());
        obj->setProperty("icaRandomSeed", displayScreen_.getIcaRandomSeedFixedValue());
        obj->setProperty("icaNRestartsAuto", displayScreen_.getIcaNRestartsAuto());
        obj->setProperty("icaNRestarts", displayScreen_.getIcaNRestartsFixedValue());
        obj->setProperty("icaInitAmplitudeScaleAuto", displayScreen_.getIcaInitAmplitudeScaleAuto());
        obj->setProperty("icaInitAmplitudeScale", displayScreen_.getIcaInitAmplitudeScaleFixedValue());
        obj->setProperty("icaOptimizerParamRow", displayScreen_.getIcaOptimizerParamRow());
        obj->setProperty("icaOptimizerSubmenuScroll", displayScreen_.getIcaOptimizerSubmenuScroll());
        obj->setProperty("icaNeuricaGridRow", displayScreen_.getIcaNeuricaGridCellRow());
        obj->setProperty("icaNeuricaGridCol", displayScreen_.getIcaNeuricaGridCellCol());
        obj->setProperty("icaMasterMenuRow", displayScreen_.getIcaMasterMenuRow());
        obj->setProperty("icaInitializationMiddleTabRow", displayScreen_.getIcaInitializationMiddleTabRow());
        obj->setProperty("icaStabilityMiddleTabRow", displayScreen_.getIcaStabilityMiddleTabRow());
        obj->setProperty("icaStabilityPrecisionFloat32", displayScreen_.getIcaStabilityPrecisionFloat32());
        obj->setProperty("icaStabilityGpuIndex", displayScreen_.getIcaStabilityGpuIndex());
        obj->setProperty("icaStabilityWRegIndex", displayScreen_.getIcaStabilityWRegIndex());
        obj->setProperty("icaStabilityCondMonitor", displayScreen_.getIcaStabilityCondMonitorEnabled());
        obj->setProperty("icaStabilityCondThreshold", displayScreen_.getIcaStabilityCondThreshold());
        obj->setProperty("icaStabilityOrthoIndex", displayScreen_.getIcaStabilityOrthoIndex());
        obj->setProperty("icaStabilitySymmetricDecorr", displayScreen_.getIcaStabilitySymmetricDecorrelation());
        obj->setProperty("icaStabilitySignFlipIndex", displayScreen_.getIcaStabilitySignFlipIndex());
        obj->setProperty("icaStabilitySortIndex", displayScreen_.getIcaStabilitySortIndex());
        obj->setProperty("icaRejectionMiddleTabRow", displayScreen_.getIcaRejectionMiddleTabRow());
        obj->setProperty("icaRejectionStrategyIndex", displayScreen_.getIcaRejectionStrategyIndex());
        obj->setProperty("icaRejectionComponentsAuto", displayScreen_.getIcaRejectionComponentsAuto());
        obj->setProperty("icaRejectionManualIndices", displayScreen_.getIcaRejectionManualIndices());
        obj->setProperty("icaRejectionSoftAlpha", displayScreen_.getIcaRejectionSoftAlpha());
        obj->setProperty("icaRejectionBandFmin", displayScreen_.getIcaRejectionBandFmin());
        obj->setProperty("icaRejectionBandFmax", displayScreen_.getIcaRejectionBandFmax());
        obj->setProperty("icaRejectionRerefIndex", displayScreen_.getIcaRejectionRerefIndex());
        obj->setProperty("icaRejectionInterpIndex", displayScreen_.getIcaRejectionInterpIndex());
        obj->setProperty("icaRejectionWaveletOn", displayScreen_.getIcaRejectionWaveletOn());
        obj->setProperty("icaRejectionWaveletLevel", displayScreen_.getIcaRejectionWaveletLevel());
        obj->setProperty("icaRejectionBaselineOn", displayScreen_.getIcaRejectionBaselineOn());
        obj->setProperty("icaRejectionPostHighpassHz", displayScreen_.getIcaRejectionPostHighpassHz());
        obj->setProperty("icaAlgoSubmenuScroll", displayScreen_.getIcaAlgorithmSubmenuScroll());
    }

    const juce::String json = juce::JSON::toString(stateVar, false);
    currentRecording_->kestrelUiStateJson = json;
}

void KestrelWindow::ContentComponent::restoreKestrelStateFromRecording()
{
    if (currentRecording_ == nullptr)
        return;

    juce::String json = currentRecording_->kestrelUiStateJson;
    if (json.isEmpty())
    {
        // Compatibilité descendante : anciennes sessions stockées dans appliedTools.
        auto& tools = currentRecording_->appliedTools;
        auto it = std::find_if(tools.begin(), tools.end(), [](const Recording::ToolInstance& t) { return t.name == "KESTREL"; });
        if (it != tools.end())
            json = it->filterType;
    }

    if (json.isEmpty())
        return;

    const juce::var parsed = juce::JSON::parse(json);
    auto* obj = parsed.getDynamicObject();
    if (obj == nullptr)
        return;

    DisplayScreenComponent::UiState ui;
    auto readFloat = [](const juce::var& v, float fallback) -> float
    {
        if (v.isDouble() || v.isInt() || v.isInt64())
            return (float) (double) v;
        return fallback;
    };
    auto readInt = [](const juce::var& v, int fallback) -> int
    {
        if (v.isInt() || v.isInt64() || v.isDouble())
            return (int) juce::roundToInt((double) v);
        return fallback;
    };

    ui.c0 = readFloat(obj->getProperty("col0"), ui.c0);
    ui.c1 = readFloat(obj->getProperty("col1"), ui.c1);
    ui.c2 = readFloat(obj->getProperty("col2"), ui.c2);
    ui.c3 = readFloat(obj->getProperty("col3"), ui.c3);
    ui.scrollRow = readInt(obj->getProperty("scrollRow"), ui.scrollRow);
    ui.selectedIc = readInt(obj->getProperty("selectedIc"), ui.selectedIc);
    if (obj->hasProperty("showClassLabels"))
        ui.showClassLabels = (bool) obj->getProperty("showClassLabels");
    if (obj->hasProperty("menuBlankView"))
        ui.menuBlankView = (bool) obj->getProperty("menuBlankView");
    if (obj->hasProperty("menuTwoColumnView"))
        ui.menuTwoColumnView = (bool) obj->getProperty("menuTwoColumnView");
    if (obj->hasProperty("compMenuMode"))
        ui.compMenuMode = (bool) obj->getProperty("compMenuMode");
    if (obj->hasProperty("icaAlgorithmKey"))
    {
        const juce::String key = obj->getProperty("icaAlgorithmKey").toString().trim().toLowerCase();
        const int idx = kIcaAlgorithmKeys.indexOf(key);
        if (idx >= 0)
            selectedAlgorithmIndex_ = idx;
    }
    if (obj->hasProperty("icaFasticaDeflation"))
        displayScreen_.setIcaFasticaDeflationEnabled((bool) obj->getProperty("icaFasticaDeflation"));
    if (obj->hasProperty("icaFasticaExtendedSubgaussian"))
        displayScreen_.setIcaFasticaExtendedSubgaussian((bool) obj->getProperty("icaFasticaExtendedSubgaussian"));

    displayScreen_.setUiState(ui);
    const int rawIcaMiddleTabRow = obj->hasProperty("icaMiddleTabRow")
                                       ? readInt(obj->getProperty("icaMiddleTabRow"), 0)
                                       : 0;
    displayScreen_.setIcaAlgorithmMiddleTabRow(rawIcaMiddleTabRow > 8 ? 0 : rawIcaMiddleTabRow);
    if (obj->hasProperty("icaContrastFun"))
        displayScreen_.setIcaContrastFunKey(obj->getProperty("icaContrastFun").toString());
    if (obj->hasProperty("icaNonlinearity"))
        displayScreen_.setIcaNonlinearityKey(obj->getProperty("icaNonlinearity").toString());
    if (obj->hasProperty("icaLogcoshBeta"))
        displayScreen_.setIcaLogcoshBeta((double) obj->getProperty("icaLogcoshBeta"));
    if (obj->hasProperty("icaAnnealOn"))
        displayScreen_.setIcaAnnealEnabled((bool) obj->getProperty("icaAnnealOn"));
    if (obj->hasProperty("icaAnnealSchedule"))
        displayScreen_.setIcaAnnealScheduleKey(obj->getProperty("icaAnnealSchedule").toString());
    if (obj->hasProperty("icaBatchMode"))
        displayScreen_.setIcaBatchModeKey(obj->getProperty("icaBatchMode").toString());
    if (obj->hasProperty("icaBatchSize"))
        displayScreen_.setIcaBatchSize((int) juce::roundToInt((double) obj->getProperty("icaBatchSize")));
    if (obj->hasProperty("icaNWorkers"))
        displayScreen_.setIcaNWorkers((int) juce::roundToInt((double) obj->getProperty("icaNWorkers")));
    if (obj->hasProperty("icaOptimizer"))
        displayScreen_.setIcaOptimizerKey(obj->getProperty("icaOptimizer").toString());
    if (obj->hasProperty("icaLearningRate"))
        displayScreen_.setIcaLearningRate((double) obj->getProperty("icaLearningRate"));
    if (obj->hasProperty("icaAdaptiveLr"))
        displayScreen_.setIcaAdaptiveLrEnabled((bool) obj->getProperty("icaAdaptiveLr"));
    if (obj->hasProperty("icaLrSchedule"))
        displayScreen_.setIcaLrScheduleKey(obj->getProperty("icaLrSchedule").toString());
    if (obj->hasProperty("icaMomentum"))
        displayScreen_.setIcaMomentum((double) obj->getProperty("icaMomentum"));
    if (obj->hasProperty("icaAdamEpsilon"))
        displayScreen_.setIcaAdamEpsilon((double) obj->getProperty("icaAdamEpsilon"));
    if (obj->hasProperty("icaWeightDecay"))
        displayScreen_.setIcaWeightDecay((double) obj->getProperty("icaWeightDecay"));
    if (obj->hasProperty("icaGradientClipping"))
        displayScreen_.setIcaGradientClippingEnabled((bool) obj->getProperty("icaGradientClipping"));
    if (obj->hasProperty("icaGradientClipValue"))
        displayScreen_.setIcaGradientClipValue((double) obj->getProperty("icaGradientClipValue"));
    if (obj->hasProperty("icaMaxIterations"))
        displayScreen_.setIcaMaxIterations((int) juce::roundToInt((double) obj->getProperty("icaMaxIterations")));
    if (obj->hasProperty("icaTolerance"))
        displayScreen_.setIcaTolerance((double) obj->getProperty("icaTolerance"));
    if (obj->hasProperty("icaPatience"))
        displayScreen_.setIcaEarlyStoppingPatience((int) juce::roundToInt((double) obj->getProperty("icaPatience")));
    if (obj->hasProperty("icaNesterovMomentum"))
        displayScreen_.setIcaNesterovMomentumEnabled((bool) obj->getProperty("icaNesterovMomentum"));
    if (obj->hasProperty("icaInitialization"))
        displayScreen_.setIcaInitializationKey(obj->getProperty("icaInitialization").toString());
    if (obj->hasProperty("icaRandomSeedAuto"))
        displayScreen_.setIcaRandomSeedAuto((bool) obj->getProperty("icaRandomSeedAuto"));
    if (obj->hasProperty("icaRandomSeed"))
        displayScreen_.setIcaRandomSeedFixedValue(readInt(obj->getProperty("icaRandomSeed"), 97));
    if (obj->hasProperty("icaNRestartsAuto"))
        displayScreen_.setIcaNRestartsAuto((bool) obj->getProperty("icaNRestartsAuto"));
    if (obj->hasProperty("icaNRestarts"))
        displayScreen_.setIcaNRestartsFixedValue(readInt(obj->getProperty("icaNRestarts"), 5));
    if (obj->hasProperty("icaInitAmplitudeScaleAuto"))
        displayScreen_.setIcaInitAmplitudeScaleAuto((bool) obj->getProperty("icaInitAmplitudeScaleAuto"));
    if (obj->hasProperty("icaInitAmplitudeScale"))
        displayScreen_.setIcaInitAmplitudeScaleFixedValue((double) obj->getProperty("icaInitAmplitudeScale"));
    if (obj->hasProperty("icaStabilityMiddleTabRow"))
    {
        const int stabMid = readInt(obj->getProperty("icaStabilityMiddleTabRow"), 0);
        const bool stabPrec = obj->hasProperty("icaStabilityPrecisionFloat32")
                                  ? (bool) obj->getProperty("icaStabilityPrecisionFloat32")
                                  : true;
        const int stabGpu = obj->hasProperty("icaStabilityGpuIndex") ? readInt(obj->getProperty("icaStabilityGpuIndex"), 2) : 2;
        const int stabWreg = obj->hasProperty("icaStabilityWRegIndex") ? readInt(obj->getProperty("icaStabilityWRegIndex"), 1) : 1;
        const bool stabCond = obj->hasProperty("icaStabilityCondMonitor") ? (bool) obj->getProperty("icaStabilityCondMonitor") : false;
        const double stabCondTh = obj->hasProperty("icaStabilityCondThreshold")
                                      ? (double) obj->getProperty("icaStabilityCondThreshold")
                                      : 1.0e12;
        const int stabOrtho = obj->hasProperty("icaStabilityOrthoIndex") ? readInt(obj->getProperty("icaStabilityOrthoIndex"), 3) : 3;
        const bool stabSym = obj->hasProperty("icaStabilitySymmetricDecorr") ? (bool) obj->getProperty("icaStabilitySymmetricDecorr") : false;
        const int stabSign = obj->hasProperty("icaStabilitySignFlipIndex") ? readInt(obj->getProperty("icaStabilitySignFlipIndex"), 0) : 0;
        const int stabSort = obj->hasProperty("icaStabilitySortIndex") ? readInt(obj->getProperty("icaStabilitySortIndex"), 4) : 4;
        displayScreen_.restoreIcaStabilityFromPersisted(stabMid, stabPrec, stabGpu, stabWreg, stabCond, stabCondTh, stabOrtho, stabSym, stabSign, stabSort);
    }
    if (obj->hasProperty("icaRejectionStrategyIndex") || obj->hasProperty("icaRejectionMiddleTabRow"))
    {
        const int rejMid = obj->hasProperty("icaRejectionMiddleTabRow") ? readInt(obj->getProperty("icaRejectionMiddleTabRow"), 0) : 0;
        const int rejStrat = obj->hasProperty("icaRejectionStrategyIndex") ? readInt(obj->getProperty("icaRejectionStrategyIndex"), 0) : 0;
        const bool rejAuto = obj->hasProperty("icaRejectionComponentsAuto") ? (bool) obj->getProperty("icaRejectionComponentsAuto") : true;
        const juce::String rejMan = obj->hasProperty("icaRejectionManualIndices") ? obj->getProperty("icaRejectionManualIndices").toString() : juce::String();
        const double rejSoft = obj->hasProperty("icaRejectionSoftAlpha") ? (double) obj->getProperty("icaRejectionSoftAlpha") : 0.25;
        const double rejBfmin = obj->hasProperty("icaRejectionBandFmin") ? (double) obj->getProperty("icaRejectionBandFmin") : 48.0;
        const double rejBfmax = obj->hasProperty("icaRejectionBandFmax") ? (double) obj->getProperty("icaRejectionBandFmax") : 52.0;
        const int rejReref = obj->hasProperty("icaRejectionRerefIndex") ? readInt(obj->getProperty("icaRejectionRerefIndex"), 0) : 0;
        const int rejInterp = obj->hasProperty("icaRejectionInterpIndex") ? readInt(obj->getProperty("icaRejectionInterpIndex"), 0) : 0;
        const bool rejWavOn = obj->hasProperty("icaRejectionWaveletOn") ? (bool) obj->getProperty("icaRejectionWaveletOn") : false;
        const int rejWavLv = obj->hasProperty("icaRejectionWaveletLevel") ? readInt(obj->getProperty("icaRejectionWaveletLevel"), 3) : 3;
        const bool rejBase = obj->hasProperty("icaRejectionBaselineOn") ? (bool) obj->getProperty("icaRejectionBaselineOn") : false;
        const double rejHp = obj->hasProperty("icaRejectionPostHighpassHz") ? (double) obj->getProperty("icaRejectionPostHighpassHz") : 0.5;
        displayScreen_.restoreIcaRejectionFromPersisted(rejMid, rejStrat, rejAuto, rejMan, rejSoft, rejBfmin, rejBfmax, rejReref, rejInterp, rejWavOn, rejWavLv, rejBase, rejHp);
    }
    refreshDisplayScreenData();
    if (obj->hasProperty("icaNeuricaGridRow") && obj->hasProperty("icaNeuricaGridCol"))
    {
        int gr = readInt(obj->getProperty("icaNeuricaGridRow"), 0);
        int gc = readInt(obj->getProperty("icaNeuricaGridCol"), 1);
        int gm = obj->hasProperty("icaMasterMenuRow") ? readInt(obj->getProperty("icaMasterMenuRow"), 0) : 0;
        const int gscroll = obj->hasProperty("icaAlgoSubmenuScroll") ? readInt(obj->getProperty("icaAlgoSubmenuScroll"), 0) : 0;
        if (rawIcaMiddleTabRow == 9)
        {
            gm = 1;
            gc = 2;
        }
        if (obj->hasProperty("icaInitializationMiddleTabRow"))
            displayScreen_.setIcaInitializationMiddleTabRow(readInt(obj->getProperty("icaInitializationMiddleTabRow"), 0));
        displayScreen_.restoreNeuricaTableGridFromPersisted(gm, gr, gc, gscroll);
        displayScreen_.syncNeuricaTableSelectionWithMiddleTab();
        if (gm == 1)
        {
            const int oscr = obj->hasProperty("icaOptimizerSubmenuScroll")
                                 ? readInt(obj->getProperty("icaOptimizerSubmenuScroll"), 0)
                                 : 0;
            int opr = 0;
            if (obj->hasProperty("icaOptimizerParamRow"))
                opr = readInt(obj->getProperty("icaOptimizerParamRow"), 0);
            else if (gc == 1)
                opr = (gr <= 0 ? 0 : juce::jlimit(1, 12, gr + oscr));
            displayScreen_.restoreIcaOptimizerNavigationFromPersisted(opr, oscr);
            displayScreen_.syncNeuricaTableSelectionWithMiddleTab();
        }
    }
}
