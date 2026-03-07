#pragma once
#include "Recording.h"
#include <JuceHeader.h>
#include <string>
#include <vector>

class PresetManager
{
public:
    static bool savePreset(const std::vector<Recording::ToolInstance>& tools,
                           const std::vector<juce::Point<int>>& toolPositions,
                           const std::string& filePath);
    static bool loadPreset(std::vector<Recording::ToolInstance>& tools,
                          std::vector<juce::Point<int>>& toolPositions,
                          const std::string& filePath);
};
