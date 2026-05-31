#include "BuilderLibraryWorkflowVideo.h"

namespace
{
bool isVideoExtension (const juce::String& ext)
{
    const auto e = ext.toLowerCase();
    return e == ".mp4" || e == ".m4v" || e == ".mov" || e == ".m3u8" || e == ".webm";
}

juce::File firstMotorVideoInDirectory (const juce::File& dir)
{
    if (! dir.isDirectory())
        return {};

    static const char* kPreferred[] = {
        "hand.mp4", "hand.mov", "hand.m4v", "hand.webm",
        "motor.mp4", "motor.mov", "motor.m4v", "motor.m3u8", "motor.webm", "motor"
    };

    for (const char* name : kPreferred)
    {
        const auto f = dir.getChildFile (name);
        if (f.existsAsFile())
            return f;
    }

    for (const auto& f : dir.findChildFiles (juce::File::findFiles, false))
    {
        const auto base = f.getFileNameWithoutExtension().toLowerCase();
        if ((base == "hand" || base.startsWith ("hand.") || base.startsWith ("motor"))
            && isVideoExtension (f.getFileExtension()))
            return f;
    }

    return {};
}

void collectVideoSearchDirs (juce::Array<juce::File>& dirs)
{
    const auto addDir = [&] (const juce::File& d)
    {
        if (d.isDirectory() && ! dirs.contains (d))
            dirs.add (d);
    };

    addDir (juce::File::getCurrentWorkingDirectory().getChildFile ("Videos"));

    auto appFile = juce::File::getSpecialLocation (juce::File::currentApplicationFile);
    if (appFile.existsAsFile())
    {
        addDir (appFile.getChildFile ("Contents/Resources/Videos"));
        auto probe = appFile.getParentDirectory();
        for (int i = 0; i < 8; ++i)
        {
            addDir (probe.getChildFile ("Resources/Videos"));
            addDir (probe.getChildFile ("Videos"));
            probe = probe.getParentDirectory();
        }
    }

    const auto exeFile = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    if (exeFile.existsAsFile())
        addDir (exeFile.getParentDirectory().getChildFile ("Resources/Videos"));
}
} // namespace

namespace BuilderLibraryWorkflowVideo
{
juce::File resolveMotorImageryPreviewFile()
{
    juce::Array<juce::File> dirs;
    collectVideoSearchDirs (dirs);

    for (const auto& dir : dirs)
    {
        const auto found = firstMotorVideoInDirectory (dir);
        if (found.existsAsFile())
            return found;
    }

    return {};
}

bool itemUsesMotorPreview (const juce::String& title,
                           const juce::String& workflowId,
                           const juce::String& datasetId)
{
    if (workflowId == "motor_imagery" || datasetId == "bci_motor_imagery")
        return true;
    return title.containsIgnoreCase ("Motor Imagery");
}
} // namespace BuilderLibraryWorkflowVideo

WorkflowCardVideoLayer::WorkflowCardVideoLayer()
{
    addAndMakeVisible (video_);
    setInterceptsMouseClicks (false, false);
    video_.setInterceptsMouseClicks (false, false);
    video_.setOpaque (true);

    video_.onPlaybackStopped = [this]
    {
        if (loaded_)
            restartLoop();
    };
}

WorkflowCardVideoLayer::~WorkflowCardVideoLayer()
{
    stopTimer();
    stopAndClose();
}

void WorkflowCardVideoLayer::loadMotorPreview (const juce::File& videoFile)
{
    stopAndClose();

    if (! videoFile.existsAsFile())
        return;

    const auto finishOk = [this]
    {
        loaded_ = true;
        video_.setAudioVolume (0.0f);
        video_.play();
        startTimerHz (12);
        repaint();
        if (onLoaded)
            onLoaded();
    };

    const auto result = video_.load (videoFile);
    if (result.wasOk() && video_.isVideoOpen())
    {
        finishOk();
        return;
    }

    video_.loadAsync (juce::URL (videoFile), [this, finishOk] (const juce::URL&, juce::Result r)
    {
        if (r.wasOk() && video_.isVideoOpen())
            finishOk();
    });
}

void WorkflowCardVideoLayer::stopAndClose()
{
    stopTimer();
    loaded_ = false;
    video_.closeVideo();
}

void WorkflowCardVideoLayer::restartLoop()
{
    if (! loaded_ || ! video_.isVideoOpen())
        return;

    video_.setPlayPosition (0.0);
    video_.play();
}

void WorkflowCardVideoLayer::timerCallback()
{
    if (! loaded_ || ! video_.isVideoOpen())
        return;

    const double duration = video_.getVideoDuration();
    if (duration > 0.05 && video_.getPlayPosition() >= duration - 0.12)
        restartLoop();
}

void WorkflowCardVideoLayer::resized()
{
    video_.setBounds (getLocalBounds());
}
