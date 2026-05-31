#pragma once

#include <JuceHeader.h>
#include "../Utf8Literal.h"
#include "Recording.h"
#include "NaiveBayesQdaClassifier.h"
#include "SignalProcessorLayout.h"
#include <atomic>
#include <memory>

namespace NaiveBayesQdaTool
{
inline juce::String displayName()
{
    return SignalStudioUtf8::str(u8"NA\u00cfVE BAYES / QDA");
}
} // namespace NaiveBayesQdaTool

//==============================================================================
class NaiveBayesQdaWindow : public juce::DocumentWindow
{
public:
    NaiveBayesQdaWindow(const juce::String& name, Recording* initialRecording);
    ~NaiveBayesQdaWindow() override;

    void closeButtonPressed() override;
    void minimiseButtonPressed() override;

    class NbQdaPanelBrowser;

    class ContentComponent : public juce::Component
    {
    public:
        ContentComponent(Recording* initialRecording);
        ~ContentComponent() override;

        void paint(juce::Graphics& g) override;
        void resized() override;

        void setRecording(Recording* newRecording);

    private:
        friend class NbQdaPanelBrowser;

        void loadPanelPage();
        void onPanelPageReady();
        void pushHostState();
        juce::var buildHostState() const;
        juce::var parseVizJson(const juce::String& json) const;

        NaiveBayesQdaClassifier::Params paramsFromPayload(const juce::var& payload) const;
        void setBusy(bool busy, const juce::String& status);
        void trainClassifier(const NaiveBayesQdaClassifier::Params& params);
        void runPrediction(const NaiveBayesQdaClassifier::Params& params);
        void applyResult(const NaiveBayesQdaResult& result, bool wasTrain);
        juce::String formatResultSummary(const NaiveBayesQdaResult& result, bool wasTrain) const;

        Recording* currentRecording = nullptr;
        std::unique_ptr<NbQdaPanelBrowser> panelBrowser_;
        std::atomic<bool> jobRunning_ { false };
        std::thread workerThread_;
        bool modelTrained_ = false;
        bool panelReady_ = false;
        int activeVizTabLeft_ = 0;
        int activeVizTabRight_ = 1;
        juce::String statusText_;
        juce::String resultsSummary_;
    };

    std::function<void()> onClose;

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NaiveBayesQdaWindow)
};
