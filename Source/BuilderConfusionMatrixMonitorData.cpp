#include "BuilderConfusionMatrixMonitorData.h"

namespace
{
void parseMatrixInt (const juce::var& v, std::vector<std::vector<int>>& out)
{
    out.clear();
    if (! v.isArray())
        return;
    for (const auto& rowVar : *v.getArray())
    {
        std::vector<int> row;
        if (const auto* rowArr = rowVar.getArray())
            for (const auto& cell : *rowArr)
                row.push_back ((int) cell);
        if (! row.empty())
            out.push_back (std::move (row));
    }
}

void parseMatrixDouble (const juce::var& v, std::vector<std::vector<double>>& out)
{
    out.clear();
    if (! v.isArray())
        return;
    for (const auto& rowVar : *v.getArray())
    {
        std::vector<double> row;
        if (const auto* rowArr = rowVar.getArray())
            for (const auto& cell : *rowArr)
                row.push_back ((double) cell);
        if (! row.empty())
            out.push_back (std::move (row));
    }
}
} // namespace

BuilderConfusionMatrixMonitorData BuilderConfusionMatrixMonitorData::fromJsonFile (const juce::File& file)
{
    BuilderConfusionMatrixMonitorData d;
    if (! file.existsAsFile())
        return d;

    const auto parsed = juce::JSON::parse (file);
    if (! parsed.isObject())
        return d;

    d.valid = (bool) parsed.getProperty ("valid", parsed.getProperty ("ok", false));
    d.error = parsed.getProperty ("error", juce::var()).toString();
    d.normalize = (bool) parsed.getProperty ("normalize", parsed.getProperty ("show_percent", false));
    d.nEvalEpochs = (int) parsed.getProperty ("n_eval_epochs", 0);
    d.accuracy = (double) parsed.getProperty ("accuracy", 0.0);
    d.macroF1 = (double) parsed.getProperty ("macro_f1", 0.0);

    if (const auto* labels = parsed.getProperty ("labels", juce::var()).getArray())
        for (const auto& lv : *labels)
            d.classLabels.push_back ((int) lv);
    else if (const auto* labels = parsed.getProperty ("class_labels", juce::var()).getArray())
        for (const auto& lv : *labels)
            d.classLabels.push_back ((int) lv);

    parseMatrixInt (parsed.getProperty ("confusion_matrix", juce::var()), d.matrixCounts);
    if (d.matrixCounts.empty())
        parseMatrixInt (parsed.getProperty ("matrix_counts", juce::var()), d.matrixCounts);
    parseMatrixDouble (parsed.getProperty ("confusion_matrix_normalized", juce::var()), d.matrixRowNormalized);
    if (d.matrixRowNormalized.empty())
        parseMatrixDouble (parsed.getProperty ("matrix_row_normalized", juce::var()), d.matrixRowNormalized);
    parseMatrixDouble (parsed.getProperty ("matrix_display", juce::var()), d.matrixDisplay);

    if (d.matrixDisplay.empty() && ! d.matrixCounts.empty())
    {
        if (d.normalize && ! d.matrixRowNormalized.empty())
            d.matrixDisplay = d.matrixRowNormalized;
        else
        {
            d.matrixDisplay.resize (d.matrixCounts.size());
            for (size_t i = 0; i < d.matrixCounts.size(); ++i)
            {
                d.matrixDisplay[i].resize (d.matrixCounts[i].size());
                for (size_t j = 0; j < d.matrixCounts[i].size(); ++j)
                    d.matrixDisplay[i][j] = (double) d.matrixCounts[(size_t) i][(size_t) j];
            }
        }
    }

    if (const auto* pc = parsed.getProperty ("per_class", juce::var()).getArray())
    {
        for (const auto& pv : *pc)
        {
            PerClass m;
            m.classId = (int) pv.getProperty ("class_id", 0);
            m.tp = (int) pv.getProperty ("tp", 0);
            m.fp = (int) pv.getProperty ("fp", 0);
            m.fn = (int) pv.getProperty ("fn", 0);
            m.tn = (int) pv.getProperty ("tn", 0);
            m.support = (int) pv.getProperty ("support", 0);
            m.precision = (double) pv.getProperty ("precision", 0.0);
            m.recall = (double) pv.getProperty ("recall", 0.0);
            m.f1 = (double) pv.getProperty ("f1", 0.0);
            d.perClass.push_back (m);
        }
    }

    if (! d.valid && ! d.matrixCounts.empty())
        d.valid = true;
    d.valid = d.valid && ! d.matrixCounts.empty();
    return d;
}
