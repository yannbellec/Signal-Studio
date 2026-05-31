#include "GifAnimator.h"

namespace
{
struct GifColorEntry { uint8_t r, g, b; };

struct GifPalette
{
    std::vector<GifColorEntry> colors;
};

bool readPalette (juce::InputStream& s, GifPalette& pal, int count)
{
    pal.colors.resize ((size_t) count);
    for (int i = 0; i < count; ++i)
    {
        uint8_t rgb[3];
        if (s.read (rgb, 3) != 3) return false;
        pal.colors[(size_t) i] = { rgb[0], rgb[1], rgb[2] };
    }
    return true;
}

bool lzwDecompress (juce::InputStream& s, int minCodeSize, std::vector<uint8_t>& out, int pixelCount)
{
    if (minCodeSize < 2 || minCodeSize > 11)
        return false;

    const int clearCode = 1 << minCodeSize;
    const int eoiCode = clearCode + 1;
    int codeSize = minCodeSize + 1;
    int nextCode = eoiCode + 1;
    const int maxTableSize = 4096;

    struct Entry { int prev; uint8_t value; int length; };
    std::vector<Entry> table ((size_t) maxTableSize);

    auto resetTable = [&]()
    {
        for (int i = 0; i < clearCode; ++i)
            table[(size_t) i] = { -1, (uint8_t) i, 1 };
        nextCode = eoiCode + 1;
        codeSize = minCodeSize + 1;
    };
    resetTable();

    uint32_t bitBuffer = 0;
    int bitsInBuffer = 0;
    uint8_t subBlock[256];
    int subBlockSize = 0;
    int subBlockPos = 0;

    auto readBits = [&](int n) -> int
    {
        while (bitsInBuffer < n)
        {
            if (subBlockPos >= subBlockSize)
            {
                uint8_t sz = 0;
                if (s.read (&sz, 1) != 1) return -1;
                subBlockSize = (int) sz;
                subBlockPos = 0;
                if (subBlockSize == 0) return -1;
                if (s.read (subBlock, subBlockSize) != subBlockSize) return -1;
            }
            bitBuffer |= ((uint32_t) subBlock[subBlockPos++]) << bitsInBuffer;
            bitsInBuffer += 8;
        }
        int code = (int) (bitBuffer & ((1u << n) - 1));
        bitBuffer >>= n;
        bitsInBuffer -= n;
        return code;
    };

    auto outputString = [&](int code)
    {
        int len = table[(size_t) code].length;
        int pos = (int) out.size() + len - 1;
        out.resize (out.size() + (size_t) len);
        int c = code;
        while (c >= 0 && pos >= 0)
        {
            out[(size_t) pos--] = table[(size_t) c].value;
            c = table[(size_t) c].prev;
        }
    };

    int prevCode = -1;
    out.reserve ((size_t) pixelCount);

    for (;;)
    {
        int code = readBits (codeSize);
        if (code < 0) break;
        if (code == eoiCode) break;
        if (code == clearCode) { resetTable(); prevCode = -1; continue; }

        if (code < nextCode)
        {
            outputString (code);
            if (prevCode >= 0 && nextCode < maxTableSize)
            {
                int c = code;
                while (table[(size_t) c].prev >= 0) c = table[(size_t) c].prev;
                table[(size_t) nextCode] = { prevCode, table[(size_t) c].value,
                                              table[(size_t) prevCode].length + 1 };
                nextCode++;
            }
        }
        else
        {
            if (prevCode < 0) break;
            int c = prevCode;
            while (table[(size_t) c].prev >= 0) c = table[(size_t) c].prev;
            table[(size_t) nextCode] = { prevCode, table[(size_t) c].value,
                                          table[(size_t) prevCode].length + 1 };
            nextCode++;
            outputString (code);
        }

        if (nextCode >= (1 << codeSize) && codeSize < 12)
            codeSize++;
        prevCode = code;
        if ((int) out.size() >= pixelCount) break;
    }

    while (true)
    {
        uint8_t sz = 0;
        if (s.read (&sz, 1) != 1) break;
        if (sz == 0) break;
        s.skipNextBytes (sz);
    }

    return ! out.empty();
}
} // namespace

GifAnimator::GifAnimator() = default;
GifAnimator::~GifAnimator() { stopTimer(); }

bool GifAnimator::loadFromData (const void* data, size_t sizeInBytes)
{
    clear();
    juce::MemoryInputStream stream (data, sizeInBytes, false);
    return decodeGif (stream);
}

bool GifAnimator::loadFromFile (const juce::File& file)
{
    clear();
    juce::FileInputStream stream (file);
    if (! stream.openedOk()) return false;
    return decodeGif (stream);
}

void GifAnimator::clear()
{
    stopTimer();
    frames_.clear();
    currentIndex_ = 0;
}

void GifAnimator::start()
{
    if (frames_.size() <= 1) return;
    currentIndex_ = 0;
    int delay = frames_[0].delayMs;
    if (delay < 20) delay = 100;
    startTimer (delay);
}

void GifAnimator::stop() { stopTimer(); }

juce::Image GifAnimator::getCurrentFrame() const
{
    if (frames_.empty()) return {};
    return frames_[(size_t) currentIndex_].image;
}

juce::Image GifAnimator::getFirstFrame() const
{
    if (frames_.empty()) return {};
    return frames_[0].image;
}

void GifAnimator::timerCallback()
{
    if (frames_.size() <= 1) { stopTimer(); return; }
    currentIndex_ = (currentIndex_ + 1) % (int) frames_.size();
    int delay = frames_[(size_t) currentIndex_].delayMs;
    if (delay < 20) delay = 100;
    startTimer (delay);
    if (onFrameChanged) onFrameChanged();
}

bool GifAnimator::decodeGif (juce::InputStream& s)
{
    char header[6];
    if (s.read (header, 6) != 6) return false;
    if (std::memcmp (header, "GIF87a", 6) != 0 && std::memcmp (header, "GIF89a", 6) != 0)
        return false;

    uint16_t screenW = (uint16_t) s.readShort();
    uint16_t screenH = (uint16_t) s.readShort();
    uint8_t packed = (uint8_t) s.readByte();
    s.readByte(); // bg color index
    s.readByte(); // pixel aspect ratio

    bool hasGlobalTable = (packed & 0x80) != 0;
    int globalTableSize = 1 << ((packed & 0x07) + 1);
    int globalTransparent = -1;

    GifPalette globalPalette;
    if (hasGlobalTable)
        if (! readPalette (s, globalPalette, globalTableSize))
            return false;

    juce::Image canvas (juce::Image::ARGB, screenW, screenH, true);
    int frameDelay = 100;
    int disposalMethod = 0;
    int transparentIndex = -1;
    juce::ignoreUnused (globalTransparent);

    for (;;)
    {
        uint8_t blockType = 0;
        if (s.read (&blockType, 1) != 1) break;

        if (blockType == 0x3B) // trailer
            break;

        if (blockType == 0x21) // extension
        {
            uint8_t extLabel = 0;
            if (s.read (&extLabel, 1) != 1) break;

            if (extLabel == 0xF9) // graphics control
            {
                uint8_t sz = 0;
                s.read (&sz, 1);
                if (sz >= 4)
                {
                    uint8_t gcPacked = (uint8_t) s.readByte();
                    uint16_t delay = (uint16_t) s.readShort();
                    uint8_t transIdx = (uint8_t) s.readByte();
                    disposalMethod = (gcPacked >> 2) & 0x07;
                    frameDelay = (int) delay * 10;
                    if (frameDelay <= 0) frameDelay = 100;
                    transparentIndex = (gcPacked & 0x01) ? (int) transIdx : -1;
                    if (sz > 4) s.skipNextBytes (sz - 4);
                }
                else
                    s.skipNextBytes (sz);
                uint8_t term = 0;
                s.read (&term, 1);
            }
            else
            {
                for (;;)
                {
                    uint8_t sz = 0;
                    if (s.read (&sz, 1) != 1) break;
                    if (sz == 0) break;
                    s.skipNextBytes (sz);
                }
            }
            continue;
        }

        if (blockType == 0x2C) // image descriptor
        {
            uint16_t imgLeft = (uint16_t) s.readShort();
            uint16_t imgTop = (uint16_t) s.readShort();
            uint16_t imgW = (uint16_t) s.readShort();
            uint16_t imgH = (uint16_t) s.readShort();
            uint8_t imgPacked = (uint8_t) s.readByte();

            bool hasLocal = (imgPacked & 0x80) != 0;
            bool interlaced = (imgPacked & 0x40) != 0;
            int localTableSize = hasLocal ? (1 << ((imgPacked & 0x07) + 1)) : 0;

            GifPalette localPalette;
            if (hasLocal)
                if (! readPalette (s, localPalette, localTableSize))
                    return ! frames_.empty();

            const GifPalette& palette = hasLocal ? localPalette : globalPalette;

            uint8_t minCodeSize = (uint8_t) s.readByte();
            std::vector<uint8_t> pixels;
            int pixelCount = (int) imgW * (int) imgH;
            if (! lzwDecompress (s, minCodeSize, pixels, pixelCount))
                return ! frames_.empty();

            juce::Image prevCanvas = canvas.createCopy();

            juce::Image::BitmapData bmp (canvas, juce::Image::BitmapData::readWrite);
            for (int py = 0; py < (int) imgH; ++py)
            {
                int destY = py;
                if (interlaced)
                {
                    static const int passStart[] = { 0, 4, 2, 1 };
                    static const int passStep[] = { 8, 8, 4, 2 };
                    int pass = 0, row = 0;
                    for (pass = 0; pass < 4; ++pass)
                    {
                        int count = 0;
                        for (int r = passStart[pass]; r < (int) imgH; r += passStep[pass])
                            count++;
                        if (py < row + count) { destY = passStart[pass] + (py - row) * passStep[pass]; break; }
                        row += count;
                    }
                }
                for (int px = 0; px < (int) imgW; ++px)
                {
                    int srcIdx = py * (int) imgW + px;
                    if (srcIdx >= (int) pixels.size()) continue;
                    int colorIdx = (int) pixels[(size_t) srcIdx];
                    if (colorIdx == transparentIndex) continue;
                    if (colorIdx >= (int) palette.colors.size()) continue;
                    int dx = (int) imgLeft + px;
                    int dy = (int) imgTop + destY;
                    if (dx < 0 || dx >= (int) screenW || dy < 0 || dy >= (int) screenH) continue;
                    auto& c = palette.colors[(size_t) colorIdx];
                    bmp.setPixelColour (dx, dy, juce::Colour (c.r, c.g, c.b));
                }
            }

            frames_.push_back ({ canvas.createCopy(), frameDelay });

            if (disposalMethod == 2)
                canvas.clear (juce::Rectangle<int> ((int) imgLeft, (int) imgTop, (int) imgW, (int) imgH),
                              juce::Colours::transparentBlack);
            else if (disposalMethod == 3)
                canvas = prevCanvas;

            frameDelay = 100;
            disposalMethod = 0;
            transparentIndex = -1;
            continue;
        }

        // Unknown block - skip sub-blocks
        for (;;)
        {
            uint8_t sz = 0;
            if (s.read (&sz, 1) != 1) break;
            if (sz == 0) break;
            s.skipNextBytes (sz);
        }
    }

    return ! frames_.empty();
}
