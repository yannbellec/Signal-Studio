#include "LicenseValidator.h"
#include "CardRegistry.h"

extern "C" {
#include "ed25519.h"
}

namespace
{
// Dev/test publisher public key (Ed25519). Replace for production marketplace signing.
constexpr uint8_t kPublisherPublicKey[32] = {
    0x43, 0xfd, 0x9e, 0x2d, 0x48, 0xd4, 0xe1, 0x26, 0x1e, 0x6f, 0x39, 0x8b, 0x38, 0x2e, 0x05, 0x33,
    0x6f, 0xda, 0x16, 0x84, 0x19, 0xfa, 0x08, 0xaf, 0x35, 0xf4, 0x39, 0x75, 0xcd, 0x6d, 0xe3, 0xe7,
};

juce::CriticalSection cacheLock;
juce::HashMap<juce::String, bool> validProductCache;

juce::String safeLicenseFileName (const juce::String& productId)
{
    return productId.replaceCharacter ('/', '_').replaceCharacter ('\\', '_');
}

bool decodeBase64 (const juce::String& b64, juce::MemoryBlock& out)
{
    out.setSize (0);
    if (b64.isEmpty())
        return false;
    juce::MemoryOutputStream stream;
    if (! juce::Base64::convertFromBase64 (stream, b64.removeCharacters (" \t\r\n")))
        return false;
    out = stream.getMemoryBlock();
    return out.getSize() > 0;
}

LicenseCheckResult verifyTokenObject (const juce::var& token)
{
    if (! token.isObject())
        return { false, "malformed", "License token is malformed." };

    const int version = (int) token.getProperty ("token_version", 0);
    if (version != LicenseValidator::kTokenVersion)
        return { false, "malformed", "Unsupported license token version." };

    const juce::String productId = token.getProperty ("product_id", juce::String()).toString().trim();
    const juce::String licenseId = token.getProperty ("license_id", juce::String()).toString().trim();
    const int64_t issuedAt = (int64_t) token.getProperty ("issued_at", (int64_t) 0);
    const int64_t expiresAt = (int64_t) token.getProperty ("expires_at", (int64_t) 0);
    const juce::String sigB64 = token.getProperty ("signature_b64", juce::String()).toString().trim();

    if (productId.isEmpty() || licenseId.isEmpty() || sigB64.isEmpty())
        return { false, "malformed", "License token is missing required fields." };

    if (expiresAt > 0)
    {
        const int64_t nowSec = (int64_t) (juce::Time::getCurrentTime().toMilliseconds() / 1000);
        if (nowSec > expiresAt)
            return { false, "expired", "License has expired." };
    }

    juce::MemoryBlock sig;
    if (! decodeBase64 (sigB64, sig) || sig.getSize() != 64)
        return { false, "invalid_signature", "License signature is invalid." };

    const auto payload = LicenseValidator::buildSigningPayload (version, productId, licenseId, issuedAt, expiresAt);
    const auto payloadUtf8 = payload.toUTF8();
    const int verified = ed25519_verify (static_cast<const unsigned char*> (sig.getData()),
                                         reinterpret_cast<const unsigned char*> (payloadUtf8.getAddress()),
                                         (size_t) payloadUtf8.sizeInBytes(),
                                         kPublisherPublicKey);
    if (verified != 1)
        return { false, "invalid_signature", "License signature verification failed." };

    return LicenseCheckResult::success();
}

void scanLicenseDirectory()
{
    validProductCache.clear();
    const auto dir = LicenseValidator::licensesDirectory();
    if (! dir.isDirectory())
        return;

    for (const auto& entry : juce::RangedDirectoryIterator (dir, false, "*.json"))
    {
        const auto parsed = juce::JSON::parse (entry.getFile());
        if (! parsed.isObject())
            continue;
        const auto result = verifyTokenObject (parsed);
        if (! result.ok)
            continue;
        const juce::String productId = parsed.getProperty ("product_id", juce::String()).toString();
        if (productId.isNotEmpty())
            validProductCache.set (productId, true);
    }
}
} // namespace

namespace LicenseValidator
{
juce::File licensesDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("licenses");
}

void reloadCache()
{
    const juce::ScopedLock lock (cacheLock);
    scanLicenseDirectory();
}

bool isAllowed (const juce::String& cardId)
{
    if (! kEnforceLicenses)
        return true;

    if (cardId.isEmpty())
        return true;

    auto& reg = CardRegistry::instance();
    if (! reg.isLoaded())
        reg.reload();

    const auto* manifest = reg.findById (cardId);
    if (manifest == nullptr || ! manifest->license.isRequired())
        return true;

    return hasValidLicense (manifest->license.productId);
}

bool hasValidLicense (const juce::String& productId)
{
    if (productId.isEmpty())
        return false;

    const juce::ScopedLock lock (cacheLock);
    if (validProductCache.size() == 0 && licensesDirectory().isDirectory())
        scanLicenseDirectory();

    return validProductCache.contains (productId);
}

LicenseCheckResult checkProduct (const juce::String& productId)
{
    if (productId.isEmpty())
        return { false, "malformed", "License product_id is empty." };

    if (hasValidLicense (productId))
        return LicenseCheckResult::success();

    return { false, "license_required", "License required." };
}

LicenseCheckResult checkCard (const CardManifest& manifest)
{
    if (! manifest.license.isRequired())
        return LicenseCheckResult::success();
    return checkProduct (manifest.license.productId);
}

juce::String buildSigningPayload (const int tokenVersion,
                                  const juce::String& productId,
                                  const juce::String& licenseId,
                                  const int64_t issuedAt,
                                  const int64_t expiresAt)
{
    return "v" + juce::String (tokenVersion) + "\n"
           + productId + "\n"
           + licenseId + "\n"
           + juce::String (issuedAt) + "\n"
           + juce::String (expiresAt) + "\n";
}

bool installTokenFromJson (const juce::var& tokenObj, juce::String& errorOut)
{
    errorOut = {};
    const auto verified = verifyTokenObject (tokenObj);
    if (! verified.ok)
    {
        errorOut = verified.message;
        return false;
    }

    const juce::String productId = tokenObj.getProperty ("product_id", juce::String()).toString();
    const auto dir = licensesDirectory();
    dir.createDirectory();
    const auto dest = dir.getChildFile (safeLicenseFileName (productId) + ".json");
    dest.replaceWithText (juce::JSON::toString (tokenObj, true));

    reloadCache();
    return true;
}
} // namespace LicenseValidator
