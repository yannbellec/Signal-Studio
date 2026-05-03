#pragma once

#include <JuceHeader.h>

/**
 * User-visible text: always pass u8"..." literals (UTF-8 bytes in the object file).
 * Wrap with str() so JUCE decodes UTF-8 correctly even when the compiler narrow execution
 * charset is not UTF-8 (classic mojibake: Mojibake examples avoided here).
 */
namespace SignalStudioUtf8
{
[[nodiscard]] inline juce::String str (const char* utf8FromULiteral) noexcept
{
    return juce::String::fromUTF8 (utf8FromULiteral);
}
}
