#include "BuilderClassificationReportMonitorData.h"

BuilderClassificationReportMonitorData BuilderClassificationReportMonitorData::fromJsonFile (const juce::File& file)
{
    BuilderClassificationReportMonitorData d;
    if (! file.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (file);
    if (! parsed.isObject())
        return d;

    d.valid = (bool) parsed.getProperty ("ok", false);
    d.error = parsed.getProperty ("error", juce::var()).toString();
    d.nEvalEpochs = (int) parsed.getProperty ("n_eval_epochs", 0);
    d.accuracy = (double) parsed.getProperty ("accuracy", 0.0);
    d.macroF1 = (double) parsed.getProperty ("macro_f1", 0.0);
    d.weightedF1 = (double) parsed.getProperty ("weighted_f1", 0.0);
    d.macroPrecision = (double) parsed.getProperty ("macro_precision", 0.0);
    d.macroRecall = (double) parsed.getProperty ("macro_recall", 0.0);
    d.sklearnReport = parsed.getProperty ("sklearn_classification_report", juce::var()).toString();

    if (const auto* labels = parsed.getProperty ("class_labels", juce::var()).getArray())
        for (const auto& lv : *labels)
            d.classLabels.push_back ((int) lv);

    if (const auto* pc = parsed.getProperty ("per_class", juce::var()).getArray())
    {
        for (const auto& pv : *pc)
        {
            PerClass m;
            m.classId = (int) pv.getProperty ("class_id", 0);
            m.precision = (double) pv.getProperty ("precision", 0.0);
            m.recall = (double) pv.getProperty ("recall", 0.0);
            m.f1 = (double) pv.getProperty ("f1", 0.0);
            m.support = (int) pv.getProperty ("support", 0);
            d.perClass.push_back (m);
        }
    }

    d.valid = d.valid && d.nEvalEpochs > 0;
    return d;
}
