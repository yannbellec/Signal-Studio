#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderClassificationReportMonitorData
{
    struct PerClass
    {
        int classId = 0;
        double precision = 0.0;
        double recall = 0.0;
        double f1 = 0.0;
        int support = 0;
    };

    bool valid = false;
    juce::String error;
    int nEvalEpochs = 0;
    double accuracy = 0.0;
    double macroF1 = 0.0;
    double weightedF1 = 0.0;
    double macroPrecision = 0.0;
    double macroRecall = 0.0;
    std::vector<int> classLabels;
    std::vector<PerClass> perClass;
    juce::String sklearnReport;

    static BuilderClassificationReportMonitorData fromJsonFile (const juce::File& file);
};
