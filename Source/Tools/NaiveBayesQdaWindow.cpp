#include "NaiveBayesQdaWindow.h"
#include <thread>

namespace
{
constexpr int kMinClasses = 2;
constexpr int kMaxClasses = 8;
constexpr auto kEventTrain = "nbqdaTrain";
constexpr auto kEventPredict = "nbqdaPredict";

[[nodiscard]] juce::WebBrowserComponent::Options makeNbQdaPanelBrowserOptions(
    std::function<void(const juce::var&)> onTrain,
    std::function<void(const juce::var&)> onPredict)
{
    juce::WebBrowserComponent::Options opts;
#if JUCE_WINDOWS && JUCE_USE_WIN_WEBVIEW2
    opts = opts.withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
               .withWinWebView2Options(
                   juce::WebBrowserComponent::Options::WinWebView2{}.withBackgroundColour(
                       juce::Colour(0xff0a0b0d)));
#endif
    opts = opts.withAppleWkWebViewOptions(
                  juce::WebBrowserComponent::Options::AppleWkWebView{}.withAllowAccessToEnclosingDirectory(
                      true))
               .withNativeIntegrationEnabled(true)
               .withUserScript(
                   "(function(){document.documentElement.style.background='#0a0b0d';"
                   "document.body.style.background='#0a0b0d';"
                   "document.body.style.margin='0';document.body.style.overflow='hidden';})();");

    opts = opts.withEventListener(
        juce::Identifier(kEventTrain),
        [onTrain](const juce::var& payload) {
            if (onTrain)
                onTrain(payload);
        });
    opts = opts.withEventListener(
        juce::Identifier(kEventPredict),
        [onPredict](const juce::var& payload) {
            if (onPredict)
                onPredict(payload);
        });
    return opts;
}

[[nodiscard]] juce::File findNbQdaPanelHtml()
{
    juce::Array<juce::File> candidates;
    auto addIf = [&candidates](const juce::File& f) {
        if (!f.existsAsFile())
            return;
        for (const auto& e : candidates)
            if (e == f)
                return;
        candidates.add(f);
    };

#if JUCE_MAC
    {
        const juce::File app(juce::File::getSpecialLocation(juce::File::currentApplicationFile));
        addIf(app.getChildFile("Contents")
                  .getChildFile("Resources")
                  .getChildFile("NbQda")
                  .getChildFile("nbqda_panel.html"));
    }
#endif
    juce::File dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
    for (int i = 0; i < 24; ++i)
    {
        addIf(dir.getChildFile("Resources").getChildFile("NbQda").getChildFile("nbqda_panel.html"));
        addIf(dir.getChildFile("NbQda").getChildFile("nbqda_panel.html"));
        dir = dir.getParentDirectory();
        if (!dir.exists())
            break;
    }

    juce::File best;
    juce::int64 bestMs = -1;
    for (const auto& f : candidates)
    {
        const juce::int64 ms = f.getLastModificationTime().toMilliseconds();
        if (ms > bestMs)
        {
            bestMs = ms;
            best = f;
        }
    }
    return best;
}

[[nodiscard]] juce::String recordingDisplayName(const Recording* rec)
{
    if (rec == nullptr || rec->fileName.isEmpty())
        return {};
    return rec->fileName;
}
} // namespace

//==============================================================================
class NaiveBayesQdaWindow::NbQdaPanelBrowser : public juce::WebBrowserComponent
{
public:
    NbQdaPanelBrowser(juce::WebBrowserComponent::Options opts, NaiveBayesQdaWindow::ContentComponent& owner)
        : juce::WebBrowserComponent(std::move(opts)), owner_(owner)
    {
    }

    void pageFinishedLoading(const juce::String& url) override
    {
        juce::WebBrowserComponent::pageFinishedLoading(url);
        owner_.onPanelPageReady();
    }

private:
    NaiveBayesQdaWindow::ContentComponent& owner_;
};

//==============================================================================
NaiveBayesQdaWindow::ContentComponent::ContentComponent(Recording* initialRecording)
    : currentRecording(initialRecording)
{
    setOpaque(true);

    juce::Component::SafePointer<ContentComponent> safe(this);
    auto trainHandler = [safe](const juce::var& payload) {
        juce::MessageManager::callAsync([safe, payload]() {
            if (safe == nullptr || safe->jobRunning_.load())
                return;
            safe->trainClassifier(safe->paramsFromPayload(payload));
        });
    };
    auto predictHandler = [safe](const juce::var& payload) {
        juce::MessageManager::callAsync([safe, payload]() {
            if (safe == nullptr || safe->jobRunning_.load())
                return;
            safe->runPrediction(safe->paramsFromPayload(payload));
        });
    };

    panelBrowser_ = std::make_unique<NbQdaPanelBrowser>(
        makeNbQdaPanelBrowserOptions(std::move(trainHandler), std::move(predictHandler)), *this);
    addAndMakeVisible(*panelBrowser_);

    modelTrained_ = (currentRecording != nullptr && currentRecording->nbQdaModelPath.isNotEmpty()
                     && juce::File(currentRecording->nbQdaModelPath).existsAsFile());
    statusText_ = modelTrained_ ? "Model loaded - Classify or re-Train."
                                : "Ready - load a recording, then Train.";

    setRecording(initialRecording);
    loadPanelPage();
}

NaiveBayesQdaWindow::ContentComponent::~ContentComponent()
{
    if (workerThread_.joinable())
        workerThread_.join();

    if (panelBrowser_ != nullptr)
        panelBrowser_->goToURL("about:blank");
}

void NaiveBayesQdaWindow::ContentComponent::loadPanelPage()
{
    panelReady_ = false;
    if (panelBrowser_ == nullptr)
        return;

    const juce::File html = findNbQdaPanelHtml();
    if (html.existsAsFile())
    {
        juce::URL page(html);
        page = page.withParameter("_k", juce::String(html.getLastModificationTime().toMilliseconds()));
        panelBrowser_->goToURL(page.toString(true));
    }
    else
    {
        juce::Logger::writeToLog("NB/QDA: Resources/NbQda/nbqda_panel.html introuvable.");
        statusText_ = "Panel HTML missing - rebuild app.";
    }
}

void NaiveBayesQdaWindow::ContentComponent::onPanelPageReady()
{
    panelReady_ = true;
    pushHostState();
}

juce::var NaiveBayesQdaWindow::ContentComponent::parseVizJson(const juce::String& json) const
{
    if (json.isEmpty())
        return juce::var();
    return juce::JSON::parse(json);
}

juce::var NaiveBayesQdaWindow::ContentComponent::buildHostState() const
{
    juce::DynamicObject::Ptr o = new juce::DynamicObject();
    o->setProperty("recording_name", recordingDisplayName(currentRecording));
    o->setProperty("busy", jobRunning_.load());
    o->setProperty("model_trained", modelTrained_);
    o->setProperty("status", statusText_);
    o->setProperty("results_text", resultsSummary_);
    o->setProperty("left_tab", activeVizTabLeft_);
    o->setProperty("right_tab", activeVizTabRight_);
    o->setProperty("active_tab", activeVizTabLeft_);

    if (currentRecording != nullptr)
    {
        o->setProperty("gaussian_viz", parseVizJson(currentRecording->nbQdaGaussianVizJson));
        o->setProperty("confusion_matrix_viz", parseVizJson(currentRecording->nbQdaConfusionVizJson));
        o->setProperty("covariance_scatter_viz", parseVizJson(currentRecording->nbQdaScatterVizJson));
        o->setProperty("roc_curve_viz", parseVizJson(currentRecording->nbQdaRocVizJson));
        o->setProperty("log_proba_trials_viz", parseVizJson(currentRecording->nbQdaLogProbaVizJson));
        o->setProperty("feature_importance_viz", parseVizJson(currentRecording->nbQdaFeatureImportanceVizJson));
        o->setProperty("calibration_viz", parseVizJson(currentRecording->nbQdaCalibrationVizJson));

        if (currentRecording->nbQdaGaussianVizJson.isNotEmpty())
        {
            const auto gv = parseVizJson(currentRecording->nbQdaGaussianVizJson);
            if (auto* go = gv.getDynamicObject())
                o->setProperty("viz_meta", go->getProperty("viz_meta"));
        }
    }

    return juce::var(o.get());
}

void NaiveBayesQdaWindow::ContentComponent::pushHostState()
{
    if (panelBrowser_ == nullptr || !panelReady_)
        return;

    const juce::String json = juce::JSON::toString(buildHostState());
    const juce::String b64 = juce::Base64::toBase64(json.toRawUTF8(), json.getNumBytesAsUTF8());
    const juce::String js = "if(window.__nbqdaHost){window.__nbqdaHost.applyStateB64("
                            + juce::JSON::toString(juce::var(b64)) + ");}";
    panelBrowser_->evaluateJavascript(js, nullptr);
}

void NaiveBayesQdaWindow::ContentComponent::setRecording(Recording* newRecording)
{
    currentRecording = newRecording;
    modelTrained_ = (newRecording != nullptr && newRecording->nbQdaModelPath.isNotEmpty()
                     && juce::File(newRecording->nbQdaModelPath).existsAsFile());

    if (modelTrained_)
        statusText_ = "Model loaded from cache - Classify or re-Train.";
    else
        statusText_ = "Ready - Train to fit sklearn model on imported EEG.";

    pushHostState();
}

juce::String NaiveBayesQdaWindow::ContentComponent::formatResultSummary(
    const NaiveBayesQdaResult& result, bool wasTrain) const
{
    juce::String out = result.summary;
    if (out.isEmpty())
        out = wasTrain ? "Training complete." : "Classification complete.";
    out << " - " << juce::String((int)result.predictions.size()) << " epochs.";
    if (result.modelPath.isNotEmpty())
        out << " Model: " << result.modelPath;
    return out;
}

NaiveBayesQdaClassifier::Params NaiveBayesQdaWindow::ContentComponent::paramsFromPayload(
    const juce::var& payload) const
{
    NaiveBayesQdaClassifier::Params p;
    if (const auto* o = payload.getDynamicObject())
    {
        const juce::String model = o->getProperty("model").toString();
        p.model = model.equalsIgnoreCase("qda") ? "qda" : "gnb";
        const juce::String feat = o->getProperty("feature_mode").toString();
        p.featureMode = feat.equalsIgnoreCase("channel_rms") ? "channel_rms" : "band_power";
        const juce::String lab = o->getProperty("label_mode").toString();
        p.labelMode = lab.equalsIgnoreCase("markers") ? "markers" : "time_segments";
        p.numClasses = juce::jlimit(kMinClasses, kMaxClasses, (int)o->getProperty("num_classes"));
        const auto epochVar = o->getProperty("epoch_length_sec");
        p.epochLengthSec = epochVar.isVoid() ? 1.0 : (double)epochVar;
    }
    return p;
}

void NaiveBayesQdaWindow::ContentComponent::setBusy(bool busy, const juce::String& status)
{
    jobRunning_ = busy;
    statusText_ = status;
    pushHostState();
}

void NaiveBayesQdaWindow::ContentComponent::applyResult(const NaiveBayesQdaResult& result, bool wasTrain)
{
    resultsSummary_ = formatResultSummary(result, wasTrain);

    if (wasTrain)
    {
        modelTrained_ = true;
        if (result.trainAccuracy >= 0.0f)
            statusText_ = "Train OK - accuracy " + juce::String(result.trainAccuracy * 100.0f, 1)
                            + "% (resubstitution).";
        else
            statusText_ = "Train OK - model saved.";
    }
    else
    {
        statusText_ = "Classification OK - " + juce::String((int)result.predictions.size()) + " epochs.";
    }

    setBusy(false, statusText_);
}

void NaiveBayesQdaWindow::ContentComponent::trainClassifier(const NaiveBayesQdaClassifier::Params& params)
{
    if (currentRecording == nullptr)
    {
        setBusy(false, "No recording loaded.");
        return;
    }

    setBusy(true, "Training (MNE + sklearn)…");

    auto* rec = currentRecording;
    juce::Component::SafePointer<ContentComponent> safe(this);

    if (workerThread_.joinable())
        workerThread_.join();

    workerThread_ = std::thread([safe, rec, params]() {
        NaiveBayesQdaClassifier classifier;
        NaiveBayesQdaResult result;
        juce::String err;
        const bool ok = classifier.train(*rec, params, result, err);

        juce::MessageManager::callAsync([safe, ok, result, err]() {
            if (safe == nullptr)
                return;
            if (!ok)
            {
                safe->setBusy(false, "Train failed: " + err);
                return;
            }
            safe->applyResult(result, true);
        });
    });
}

void NaiveBayesQdaWindow::ContentComponent::runPrediction(const NaiveBayesQdaClassifier::Params& params)
{
    if (currentRecording == nullptr)
        return;
    if (!modelTrained_)
    {
        setBusy(false, "Train the model first.");
        return;
    }

    setBusy(true, "Classifying (sklearn)…");

    auto* rec = currentRecording;
    juce::Component::SafePointer<ContentComponent> safe(this);

    if (workerThread_.joinable())
        workerThread_.join();

    workerThread_ = std::thread([safe, rec, params]() {
        NaiveBayesQdaClassifier classifier;
        NaiveBayesQdaResult result;
        juce::String err;
        const bool ok = classifier.predict(*rec, params, result, err);

        juce::MessageManager::callAsync([safe, ok, result, err]() {
            if (safe == nullptr)
                return;
            if (!ok)
            {
                safe->setBusy(false, "Classify failed: " + err);
                return;
            }
            safe->applyResult(result, false);
        });
    });
}

void NaiveBayesQdaWindow::ContentComponent::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0a0b0d));
}

void NaiveBayesQdaWindow::ContentComponent::resized()
{
    if (panelBrowser_ != nullptr)
        panelBrowser_->setBounds(getLocalBounds());
}

//==============================================================================
NaiveBayesQdaWindow::NaiveBayesQdaWindow(const juce::String& name, Recording* initialRecording)
    : juce::DocumentWindow(name.isNotEmpty() ? name : NaiveBayesQdaTool::displayName(),
                           juce::Colour(0xff0a0b0d),
                           juce::DocumentWindow::allButtons)
{
    setUsingNativeTitleBar(false);
    auto* content = new ContentComponent(initialRecording);
    setContentOwned(content, true);
    const auto displays = juce::Desktop::getInstance().getDisplays();
    const auto* display = displays.getPrimaryDisplay();
    const int maxSide = display != nullptr
                            ? juce::jmax(560, (int)(display->userArea.getHeight() * 0.82f))
                            : 760;
    const int panelSide = juce::jmin(736, maxSide);
    setResizable(false, false);
    centreWithSize(panelSide, panelSide);
    setVisible(true);
    setAlwaysOnTop(false);
    setWantsKeyboardFocus(false);
    toBack();
    setMinimised(false);
}

NaiveBayesQdaWindow::~NaiveBayesQdaWindow() = default;

void NaiveBayesQdaWindow::closeButtonPressed()
{
    if (onClose)
        onClose();
}

void NaiveBayesQdaWindow::minimiseButtonPressed()
{
    setMinimised(true);
}
