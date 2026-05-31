#pragma once

#include <JuceHeader.h>
#include <vector>

struct DomainAlignmentData
{
    bool valid = false;
    juce::String title;
    juce::String projection;
    bool colorizeByDomain = true;
    std::vector<std::array<float, 2>> points;
    std::vector<int> domains;
    std::vector<int> labels;
};

class BuilderDomainAlignmentRenderer
{
public:
    static DomainAlignmentData loadFromJson (const juce::File& jsonFile);
    static bool render (const DomainAlignmentData& data, int plotW, int plotH, juce::Image& out);
};
