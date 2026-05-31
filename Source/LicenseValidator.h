#pragma once

#include "CardManifest.h"
#include <JuceHeader.h>

struct LicenseCheckResult
{
    bool ok = false;
    juce::String errorCode; // license_required | expired | invalid_signature | malformed
    juce::String message;

    static LicenseCheckResult success() { return { true, {}, {} }; }
};

/** Execution license gate (cards always load on canvas; Run calls isAllowed). */
namespace LicenseValidator
{
constexpr int kTokenVersion = 1;

/** Beta: false — isAllowed() always permits Run. Flip to true when marketplace billing goes live. */
constexpr bool kEnforceLicenses = false;

juce::File licensesDirectory();

void reloadCache();

/** Primary CardRunner hook. Beta: always true. When kEnforceLicenses, checks manifest license block. */
bool isAllowed (const juce::String& cardId);

/** True when a valid, unexpired token exists for product_id. */
bool hasValidLicense (const juce::String& productId);

LicenseCheckResult checkProduct (const juce::String& productId);

/** No-op when manifest.license is not required. */
LicenseCheckResult checkCard (const CardManifest& manifest);

/** Install token JSON into licenses dir (activation UI / manual drop-in). */
bool installTokenFromJson (const juce::var& tokenObj, juce::String& errorOut);

/** Canonical signed payload bytes for token v1. */
juce::String buildSigningPayload (int tokenVersion,
                                  const juce::String& productId,
                                  const juce::String& licenseId,
                                  int64_t issuedAt,
                                  int64_t expiresAt);

} // namespace LicenseValidator
