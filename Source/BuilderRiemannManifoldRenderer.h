#pragma once

#include <JuceHeader.h>
#include <vector>

struct RiemannManifoldMonitorData
{
    bool valid = false;
    int viewMode = 0;
    bool showMeans = true;
    int nChannels = 0;
    int trialIndex = 0;
    int trialLabel = -1;
    int bandIndex = 0;
    std::vector<std::vector<float>> matrix;
    std::vector<std::pair<float, float>> scatter;
    std::vector<int> scatterLabels;
    std::vector<std::pair<float, float>> classMeansScatter;
    std::vector<int> classMeansLabels;
    juce::String error;
};

namespace BuilderRiemannManifoldRenderer
{
RiemannManifoldMonitorData loadFromJson (const juce::File& jsonFile);
bool render (const RiemannManifoldMonitorData& data, int plotW, int plotH, juce::Image& out);
} // namespace BuilderRiemannManifoldRenderer
