#pragma once

#include <JuceHeader.h>

/**
 * Decodes an animated GIF into individual frames and provides
 * Timer-based frame cycling for smooth animation display.
 */
class GifAnimator : private juce::Timer
{
public:
    GifAnimator();
    ~GifAnimator() override;

    /** Load from raw GIF bytes (e.g. BinaryData). Returns true if at least one frame decoded. */
    bool loadFromData (const void* data, size_t sizeInBytes);

    /** Load from a file on disk. */
    bool loadFromFile (const juce::File& file);

    /** Stop animation and clear all frames. */
    void clear();

    /** Start cycling frames. Call after loading. */
    void start();

    /** Stop cycling. */
    void stop();

    bool isAnimating() const noexcept { return isTimerRunning(); }
    bool hasFrames() const noexcept { return frames_.size() > 1; }
    int frameCount() const noexcept { return (int) frames_.size(); }

    /** Get the current frame to paint. Always valid after a successful load. */
    juce::Image getCurrentFrame() const;

    /** Get just the first frame (static fallback). */
    juce::Image getFirstFrame() const;

    /** Set a callback to be invoked when the frame changes (for repaint). */
    std::function<void()> onFrameChanged;

private:
    struct Frame
    {
        juce::Image image;
        int delayMs = 100;
    };

    void timerCallback() override;
    bool decodeGif (juce::InputStream& stream);

    std::vector<Frame> frames_;
    int currentIndex_ = 0;
};
