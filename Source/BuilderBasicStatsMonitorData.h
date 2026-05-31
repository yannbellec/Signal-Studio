#pragma once

#include <JuceHeader.h>

/** Basic Stats (T-Test) monitor: t, p, df and significance for report viewer. */
struct BuilderBasicStatsMonitorData
{
    juce::String channel;
    float tminMs = 250.0f;
    float tmaxMs = 350.0f;
    juce::String testType;
    int nEpochsA = 0;
    int nEpochsB = 0;
    float meanA = 0.0f;
    float meanB = 0.0f;
    float stdA = 0.0f;
    float stdB = 0.0f;
    float tStatistic = 0.0f;
    float pValue = 1.0f;
    float df = 0.0f;
    float alpha = 0.05f;
    bool significant = false;
    juce::String conditionA;
    juce::String conditionB;

    bool valid = false;

    static BuilderBasicStatsMonitorData fromJsonFile (const juce::File& path);
};
