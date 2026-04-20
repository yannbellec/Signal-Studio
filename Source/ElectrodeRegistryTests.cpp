#include <JuceHeader.h>
#include "ElectrodeRegistry.h"

#if JUCE_UNIT_TESTS

namespace
{
juce::File findRegistryJsonForTest()
{
    // Prefer workspace layout
    {
        const auto f = juce::File::getCurrentWorkingDirectory()
                           .getChildFile("Resources")
                           .getChildFile("electrode_registry.json");
        if (f.existsAsFile())
            return f;
    }

    // Try relative to executable
    {
        const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const auto f = exeDir.getChildFile("Resources").getChildFile("electrode_registry.json");
        if (f.existsAsFile())
            return f;
    }

    // macOS .app bundle: Contents/Resources
    {
        const auto exeDir = juce::File::getSpecialLocation(juce::File::currentExecutableFile).getParentDirectory();
        const auto contentsDir = exeDir.getParentDirectory();
        const auto f = contentsDir.getChildFile("Resources").getChildFile("electrode_registry.json");
        if (f.existsAsFile())
            return f;
    }

    return {};
}

static bool readExpected3d(const juce::String& canonicalKey, float& x, float& y, float& z)
{
    const auto file = findRegistryJsonForTest();
    if (!file.existsAsFile())
        return false;

    const auto var = juce::JSON::parse(file.loadFileAsString());
    if (!var.isObject())
        return false;

    auto* obj = var.getDynamicObject();
    if (obj == nullptr)
        return false;

    const auto entryVar = obj->getProperty(canonicalKey);
    if (!entryVar.isObject())
        return false;

    auto* eobj = entryVar.getDynamicObject();
    if (eobj == nullptr)
        return false;

    const auto c3 = eobj->getProperty("coords_3d");
    if (!c3.isObject())
        return false;

    auto* o3 = c3.getDynamicObject();
    if (o3 == nullptr)
        return false;

    x = (float)(double)o3->getProperty("x");
    y = (float)(double)o3->getProperty("y");
    z = (float)(double)o3->getProperty("z");
    return true;
}
} // namespace

class ElectrodeRegistryUnitTest final : public juce::UnitTest
{
public:
    ElectrodeRegistryUnitTest() : juce::UnitTest("ElectrodeRegistry", "registry") {}

    void runTest() override
    {
        beginTest("Loads registry and resolves aliases / legacy / unknown");

        auto& reg = ElectrodeRegistry::getInstance();

        // Alias
        expectEquals(reg.canonicalize("Fp1"), juce::String("FP1"));

        float ex = 0, ey = 0, ez = 0;
        expect(readExpected3d("FP1", ex, ey, ez));

        float x = 0, y = 0, z = 0;
        expect(reg.get3DPosition("Fp1", x, y, z));
        expectWithinAbsoluteError(x, ex, 1.0e-5f);
        expectWithinAbsoluteError(y, ey, 1.0e-5f);
        expectWithinAbsoluteError(z, ez, 1.0e-5f);

        // Legacy name (T3 -> T7)
        expectEquals(reg.canonicalize("T3"), juce::String("T7"));
        expect(readExpected3d("T7", ex, ey, ez));
        expect(reg.get3DPosition("T3", x, y, z));
        expectWithinAbsoluteError(x, ex, 1.0e-5f);
        expectWithinAbsoluteError(y, ey, 1.0e-5f);
        expectWithinAbsoluteError(z, ez, 1.0e-5f);

        // Mastoid alias (A1 -> M1)
        expectEquals(reg.canonicalize("A1"), juce::String("M1"));
        expect(readExpected3d("M1", ex, ey, ez));
        expect(reg.get3DPosition("A1", x, y, z));
        expectWithinAbsoluteError(x, ex, 1.0e-5f);
        expectWithinAbsoluteError(y, ey, 1.0e-5f);
        expectWithinAbsoluteError(z, ez, 1.0e-5f);

        // Unknown
        expectEquals(reg.canonicalize("EXG1"), juce::String());
        float x2d = 0, y2d = 0;
        float x3 = 0, y3 = 0, z3 = 0;
        expect(!reg.resolve("EXG1", x2d, y2d, x3, y3, z3));
        expect(!reg.get3DPosition("EXG1", x3, y3, z3));
    }
};

static ElectrodeRegistryUnitTest electrodeRegistryUnitTest;

#endif

