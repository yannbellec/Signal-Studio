#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderConfusionMatrixMonitorData
{
    struct PerClass
    {
        int classId = 0;
        int tp = 0, fp = 0, fn = 0, tn = 0, support = 0;
        double precision = 0.0, recall = 0.0, f1 = 0.0;
    };

    bool valid = false;
    bool normalize = false;
    juce::String error;
    int nEvalEpochs = 0;
    double accuracy = 0.0;
    double macroF1 = 0.0;
    std::vector<int> classLabels;
    std::vector<std::vector<int>> matrixCounts;
    std::vector<std::vector<double>> matrixRowNormalized;
    std::vector<std::vector<double>> matrixDisplay;
    std::vector<PerClass> perClass;

    static BuilderConfusionMatrixMonitorData fromJsonFile (const juce::File& file);
};
