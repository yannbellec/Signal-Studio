#include "ElectrodeRegistry.h"
#include <BinaryData.h>
#include <cmath>

namespace
{
juce::File findRegistryJson()
{
    // 1) Workspace-style layout (when running from build dir / IDE)
    {
        const auto f = juce::File::getCurrentWorkingDirectory()
                           .getChildFile("Resources")
                           .getChildFile("electrode_registry.json");
        if (f.existsAsFile())
            return f;
    }

    // 1b) Common dev location on this project: ~/Documents/Signal Studio/Resources/
    {
        const auto f = juce::File::getSpecialLocation(juce::File::userDocumentsDirectory)
                           .getChildFile("Signal Studio")
                           .getChildFile("Resources")
                           .getChildFile("electrode_registry.json");
        if (f.existsAsFile())
            return f;
    }

    // 2) Next to executable (or app bundle) if user copies Resources/
    {
        const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const auto f = exeDir.getChildFile("Resources").getChildFile("electrode_registry.json");
        if (f.existsAsFile())
            return f;
    }

    // 3) macOS .app bundle conventional location: Contents/Resources
    {
        const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const auto contentsDir = exeDir.getParentDirectory(); // Contents/
        const auto f = contentsDir.getChildFile("Resources").getChildFile("electrode_registry.json");
        if (f.existsAsFile())
            return f;
    }

    // 4) Last resort: walk up parents looking for Resources/electrode_registry.json
    {
        auto dir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        for (int i = 0; i < 8 && dir.getParentDirectory() != dir; ++i)
        {
            const auto f = dir.getChildFile("Resources").getChildFile("electrode_registry.json");
            if (f.existsAsFile())
                return f;
            dir = dir.getParentDirectory();
        }
    }

    return {};
}
} // namespace

ElectrodeRegistry& ElectrodeRegistry::getInstance()
{
    static ElectrodeRegistry inst;
    return inst;
}

ElectrodeRegistry::ElectrodeRegistry()
{
    load();
}

juce::String ElectrodeRegistry::normalizeNameForLookup(const juce::String& raw)
{
    // Case-insensitive match, but also be tolerant of separators/spaces.
    juce::String s = raw.trim();
    if (s.isEmpty())
        return {};

    juce::String out;
    out.preallocateBytes(s.getNumBytesAsUTF8());
    for (auto c : s)
    {
        if (juce::CharacterFunctions::isLetterOrDigit(c))
            out << juce::String::charToString(juce::CharacterFunctions::toUpperCase(c));
    }

    // Legacy 10-20 nomenclature and common mastoid aliases.
    if (out == "T3") return juce::String("T7");
    if (out == "T4") return juce::String("T8");
    if (out == "T5") return juce::String("P7");
    if (out == "T6") return juce::String("P8");
    if (out == "A1") return juce::String("M1");
    if (out == "A2") return juce::String("M2");

    return out;
}

void ElectrodeRegistry::load()
{
    const juce::ScopedLock lock(mutex_);
    if (loaded_)
        return;

    loaded_ = true;

    juce::String jsonText;
    if (BinaryData::electrode_registry_jsonSize > 0 && BinaryData::electrode_registry_json != nullptr)
        jsonText = juce::String::createStringFromData(BinaryData::electrode_registry_json,
                                                       BinaryData::electrode_registry_jsonSize);

    // CMake n’historisait pas Resources/ dans le bundle : sans binaire embarqué, seuls des chemins
    // fragiles (CWD, ~/Documents/...) trouvaient le fichier — carte 2D vide hors dev local.
    if (jsonText.isEmpty())
    {
        const auto jsonFile = findRegistryJson();
        if (jsonFile.existsAsFile())
            jsonText = jsonFile.loadFileAsString();
    }

    if (jsonText.isEmpty())
    {
        loadError_ = "electrode_registry.json not found";
        return;
    }
    const auto var = juce::JSON::parse(jsonText);

    if (!var.isObject())
    {
        loadError_ = "electrode_registry.json is not a JSON object";
        return;
    }

    auto* obj = var.getDynamicObject();
    if (obj == nullptr)
    {
        loadError_ = "electrode_registry.json parse failed";
        return;
    }

    const auto props = obj->getProperties();
    for (int i = 0; i < props.size(); ++i)
    {
        const auto key = props.getName(i).toString();
        const auto canonicalKey = normalizeNameForLookup(key);
        const auto entryVar = props.getValueAt(i);
        if (!entryVar.isObject() || canonicalKey.isEmpty())
            continue;

        auto* eobj = entryVar.getDynamicObject();
        if (eobj == nullptr)
            continue;

        ElectrodeCoords e{};

        // 3D is stored directly (unit sphere, MNE_head).
        if (const auto v3 = eobj->getProperty("coords_3d"); v3.isObject())
        {
            if (auto* o3 = v3.getDynamicObject())
            {
                e.x3d = (float) (double) o3->getProperty("x");
                e.y3d = (float) (double) o3->getProperty("y");
                e.z3d = (float) (double) o3->getProperty("z");
            }
        }

        // Angular raw (theta/phi degrees).
        if (const auto v2 = eobj->getProperty("coords_2d"); v2.isObject())
        {
            if (auto* o2 = v2.getDynamicObject())
            {
                e.theta = (float) (double) o2->getProperty("theta");
                e.phi   = (float) (double) o2->getProperty("phi");
            }
        }

        // Projected 2D (azimuthal equidistant).
        if (const auto v2p = eobj->getProperty("coords_2d_projected"); v2p.isObject())
        {
            if (auto* o2p = v2p.getDynamicObject())
            {
                e.x2d = (float) (double) o2p->getProperty("x");
                e.y2d = (float) (double) o2p->getProperty("y");
            }
        }

        entriesByCanonical_.set(canonicalKey, e);

        // canonical key itself is a valid alias
        canonicalByAlias_.set(canonicalKey, canonicalKey);

        if (const auto aliasesVar = eobj->getProperty("aliases"); aliasesVar.isArray())
        {
            const auto* arr = aliasesVar.getArray();
            if (arr != nullptr)
            {
                for (const auto& av : *arr)
                {
                    if (!av.isString())
                        continue;
                    const auto a = normalizeNameForLookup(av.toString());
                    if (a.isNotEmpty())
                        canonicalByAlias_.set(a, canonicalKey);
                }
            }
        }
    }
}

juce::String ElectrodeRegistry::canonicalize(const juce::String& rawName) const
{
    const juce::ScopedLock lock(mutex_);
    return canonicalizeUnlocked(rawName);
}

juce::String ElectrodeRegistry::canonicalizeUnlocked(const juce::String& rawName) const
{
    auto tryKey = [this](const juce::String& k) -> juce::String
    {
        if (k.isEmpty())
            return {};
        if (canonicalByAlias_.contains(k))
            return canonicalByAlias_[k];
        if (entriesByCanonical_.contains(k))
            return k;
        return {};
    };

    const auto k = normalizeNameForLookup(rawName);
    auto c = tryKey(k);
    if (c.isNotEmpty())
        return c;

    // "EEG FP1" / "EKG H1" -> letters-only "EEGFP1"; strip common modality prefix.
    if (k.startsWithIgnoreCase("EEG") && k.length() > 3)
    {
        c = tryKey(k.substring(3));
        if (c.isNotEmpty())
            return c;
    }
    if (k.startsWithIgnoreCase("EKG") && k.length() > 3)
    {
        c = tryKey(k.substring(3));
        if (c.isNotEmpty())
            return c;
    }

    return {};
}

bool ElectrodeRegistry::resolve(const juce::String& rawName, ElectrodeCoords& out) const
{
    const juce::ScopedLock lock(mutex_);
    const auto canonical = canonicalizeUnlocked(rawName);
    if (canonical.isEmpty())
        return false;

    if (!entriesByCanonical_.contains(canonical))
        return false;

    out = entriesByCanonical_[canonical];
    return true;

}

bool ElectrodeRegistry::resolve(const juce::String& rawName,
                                float& outX, float& outY,
                                float& outX3d, float& outY3d, float& outZ3d) const
{
    ElectrodeCoords c{};
    if (!resolve(rawName, c))
        return false;

    outX = c.x2d;
    outY = c.y2d;
    outX3d = c.x3d;
    outY3d = c.y3d;
    outZ3d = c.z3d;
    return true;
}

bool ElectrodeRegistry::get3DPosition(const juce::String& rawName, float& x, float& y, float& z) const
{
    ElectrodeCoords c{};
    if (!resolve(rawName, c))
        return false;
    x = c.x3d;
    y = c.y3d;
    z = c.z3d;
    return true;
}

