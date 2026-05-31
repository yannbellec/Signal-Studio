#pragma once

#include <JuceHeader.h>
#include <vector>

struct BuilderRocAucMonitorData
{
    struct CurvePoint
    {
        double fpr = 0.0;
        double tpr = 0.0;
        std::vector<double> bandLo;
        std::vector<double> bandHi;
    };

    struct OvrCurve
    {
        int classId = 0;
        int classIndex = 0;
        double auc = -1.0;
        bool aucValid = false;
        std::vector<CurvePoint> curve;
    };

    bool valid = false;
    juce::String error;
    int nEvalEpochs = 0;
    std::vector<int> classLabels;
    std::vector<OvrCurve> curvesOvr;
    int primaryCurveIndex = 0;
    double displayAuc = -1.0;
    bool displayAucValid = false;
    double macroAucOvr = -1.0;
    bool macroAucValid = false;
    std::vector<CurvePoint> chanceLine;

    static BuilderRocAucMonitorData fromJsonFile (const juce::File& file);
};
