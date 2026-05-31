#pragma once

#include <JuceHeader.h>
#include <functional>

/** Looping muted preview for Motor Imagery library cards (Workflows / Datasets). */
class WorkflowCardVideoLayer : public juce::Component,
                               private juce::Timer
{
public:
    WorkflowCardVideoLayer();
    ~WorkflowCardVideoLayer() override;

    void loadMotorPreview (const juce::File& videoFile);
    void stopAndClose();
    bool isLoaded() const noexcept { return loaded_; }

    std::function<void()> onLoaded;

private:
    void timerCallback() override;
    void resized() override;
    void restartLoop();

    juce::VideoComponent video_ { false };
    bool loaded_ = false;
};

namespace BuilderLibraryWorkflowVideo
{
juce::File resolveMotorImageryPreviewFile();

bool itemUsesMotorPreview (const juce::String& title,
                           const juce::String& workflowId,
                           const juce::String& datasetId = {});
} // namespace BuilderLibraryWorkflowVideo
