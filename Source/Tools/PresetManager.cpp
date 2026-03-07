#include "PresetManager.h"
#include <juce_core/juce_core.h>

bool PresetManager::savePreset(const std::vector<Recording::ToolInstance>& tools,
                               const std::vector<juce::Point<int>>& toolPositions,
                               const std::string& filePath)
{
    juce::Array<juce::var> toolsArray;
    for (const auto& t : tools)
    {
        auto* obj = new juce::DynamicObject();
        obj->setProperty("name", t.name);
        obj->setProperty("value", t.value);
        obj->setProperty("filterType", t.filterType);
        obj->setProperty("order", t.order);
        obj->setProperty("orderLow", t.orderLow);
        obj->setProperty("orderHigh", t.orderHigh);
        obj->setProperty("q", t.q);
        obj->setProperty("gain", t.gain);
        obj->setProperty("slope", t.slope);
        obj->setProperty("harmonics", t.harmonics);
        obj->setProperty("inputGain", t.inputGain);
        obj->setProperty("outputGain", t.outputGain);
        toolsArray.add(juce::var(obj));
    }
    juce::Array<juce::var> positionsArray;
    for (const auto& p : toolPositions)
    {
        auto* posObj = new juce::DynamicObject();
        posObj->setProperty("x", p.x);
        posObj->setProperty("y", p.y);
        positionsArray.add(juce::var(posObj));
    }
    juce::var root(new juce::DynamicObject());
    root.getDynamicObject()->setProperty("tools", juce::var(toolsArray));
    root.getDynamicObject()->setProperty("toolPositions", juce::var(positionsArray));
    juce::String json = juce::JSON::toString(root, true);
    juce::File file(filePath);
    return file.replaceWithText(json);
}

bool PresetManager::loadPreset(std::vector<Recording::ToolInstance>& tools,
                               std::vector<juce::Point<int>>& toolPositions,
                               const std::string& filePath)
{
    juce::File file(filePath);
    if (!file.existsAsFile()) return false;
    juce::String content = file.loadFileAsString();
    juce::var parsed;
    if (!juce::JSON::parse(content, parsed).wasOk()) return false;
    auto* toolsVar = parsed.getProperty("tools", juce::var()).getArray();
    if (toolsVar == nullptr) return false;
    tools.clear();
    tools.reserve(static_cast<size_t>(toolsVar->size()));
    for (int i = 0; i < toolsVar->size(); ++i)
    {
        juce::var item = toolsVar->getUnchecked(i);
        Recording::ToolInstance t;
        t.name       = item.getProperty("name", juce::String()).toString();
        t.value      = item.getProperty("value", 0.0);
        t.filterType = item.getProperty("filterType", "Low-Pass").toString();
        t.order      = static_cast<int>(item.getProperty("order", 2));
        // Règle de compatibilité descendante (non définie dans la spec additive, critique) :
        // À l'ouverture d'un preset qui ne contient que le champ "order" (ancienne version),
        // initialiser orderLow = orderHigh = order. Ne pas supprimer cette migration sous peine
        // de corrompre les presets existants.
        const int orderLegacy = t.order;
        t.orderLow   = static_cast<int>(item.getProperty("orderLow", orderLegacy));
        t.orderHigh  = static_cast<int>(item.getProperty("orderHigh", orderLegacy));
        t.q          = static_cast<float>(item.getProperty("q", 0.707));
        t.gain       = static_cast<float>(item.getProperty("gain", 0.0));
        t.slope      = static_cast<float>(item.getProperty("slope", 12.0f));
        t.harmonics  = static_cast<int>(item.getProperty("harmonics", 1));
        t.inputGain   = static_cast<float>(item.getProperty("inputGain", 0.0f));
        t.outputGain  = static_cast<float>(item.getProperty("outputGain", 0.0f));
        tools.push_back(t);
    }
    toolPositions.clear();
    auto* positionsVar = parsed.getProperty("toolPositions", juce::var()).getArray();
    if (positionsVar != nullptr)
    {
        toolPositions.reserve(static_cast<size_t>(positionsVar->size()));
        for (int i = 0; i < positionsVar->size(); ++i)
        {
            juce::var posItem = positionsVar->getUnchecked(i);
            int x = static_cast<int>(posItem.getProperty("x", 0));
            int y = static_cast<int>(posItem.getProperty("y", 0));
            toolPositions.push_back(juce::Point<int>(x, y));
        }
    }
    return true;
}
