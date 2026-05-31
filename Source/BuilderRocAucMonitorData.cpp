#include "BuilderRocAucMonitorData.h"

namespace
{
std::vector<BuilderRocAucMonitorData::CurvePoint> parseCurve (const juce::var& arr)
{
    std::vector<BuilderRocAucMonitorData::CurvePoint> pts;
    if (const auto* a = arr.getArray())
    {
        for (const auto& pv : *a)
        {
            BuilderRocAucMonitorData::CurvePoint p;
            p.fpr = (double) pv.getProperty ("fpr", 0.0);
            p.tpr = (double) pv.getProperty ("tpr", 0.0);
            if (auto* blo = pv.getProperty ("band_lo", juce::var()).getArray())
                for (const auto& v : *blo)
                    p.bandLo.push_back ((double) v);
            if (auto* bhi = pv.getProperty ("band_hi", juce::var()).getArray())
                for (const auto& v : *bhi)
                    p.bandHi.push_back ((double) v);
            pts.push_back (p);
        }
    }
    return pts;
}
} // namespace

BuilderRocAucMonitorData BuilderRocAucMonitorData::fromJsonFile (const juce::File& file)
{
    BuilderRocAucMonitorData d;
    if (! file.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (file);
    if (! parsed.isObject())
        return d;

    d.valid = (bool) parsed.getProperty ("ok", false);
    d.error = parsed.getProperty ("error", juce::var()).toString();
    d.nEvalEpochs = (int) parsed.getProperty ("n_eval_epochs", 0);
    d.primaryCurveIndex = (int) parsed.getProperty ("primary_curve_index", 0);

    const auto displayAucVar = parsed.getProperty ("display_auc", juce::var());
    if (! displayAucVar.isVoid())
    {
        d.displayAuc = (double) displayAucVar;
        d.displayAucValid = true;
    }

    const auto macroVar = parsed.getProperty ("macro_auc_ovr", juce::var());
    if (! macroVar.isVoid())
    {
        d.macroAucOvr = (double) macroVar;
        d.macroAucValid = true;
    }

    if (const auto* labels = parsed.getProperty ("class_labels", juce::var()).getArray())
        for (const auto& lv : *labels)
            d.classLabels.push_back ((int) lv);

    if (const auto* curves = parsed.getProperty ("curves_ovr", juce::var()).getArray())
    {
        for (const auto& cv : *curves)
        {
            OvrCurve c;
            c.classId = (int) cv.getProperty ("class_id", 0);
            c.classIndex = (int) cv.getProperty ("class_index", 0);
            const auto aucVar = cv.getProperty ("auc", juce::var());
            if (! aucVar.isVoid())
            {
                c.auc = (double) aucVar;
                c.aucValid = true;
            }
            c.curve = parseCurve (cv.getProperty ("curve", juce::var()));
            d.curvesOvr.push_back (c);
        }
    }

    d.chanceLine = parseCurve (parsed.getProperty ("chance_line", juce::var()));

    d.valid = d.valid && d.nEvalEpochs > 0 && ! d.curvesOvr.empty();
    return d;
}
