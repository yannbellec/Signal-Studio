#pragma once

#include <JuceHeader.h>

namespace BuilderSnnRasterRenderer
{
struct PlotData
{
    bool valid = false;
    juce::String plotKind;
    juce::String layerLabel;
    std::vector<std::vector<float>> raster;
    std::vector<float> membrane;
    std::vector<std::pair<int, int>> spikeTimes;
};

PlotData loadFromJson (const juce::File& jsonFile);
bool render (const PlotData& data, int widthPx, int heightPx, juce::Image& outImage);
} // namespace BuilderSnnRasterRenderer
