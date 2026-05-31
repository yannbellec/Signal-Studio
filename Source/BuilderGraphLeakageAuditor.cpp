#include "BuilderGraphLeakageAuditor.h"
#include "BuilderGraphMl.h"
#include "BuilderGraphMlPorts.h"
#include "BuilderParamUi.h"

namespace BuilderGraphLeakageAuditor
{
namespace
{
constexpr int kStatusTemporal = 0;
constexpr int kStatusScaler = 1;
constexpr int kStatusDuplicates = 2;
constexpr int kStatusClasses = 3;
constexpr int kMarginSlider = 4;
constexpr int kImbalanceSlider = 5;
constexpr int kStrictScalerToggle = 6;
constexpr int kBlockOnRedToggle = 7;
constexpr int kCheckTemporalToggle = 8;
constexpr int kCheckScalerToggle = 9;
constexpr int kCheckDuplicatesToggle = 10;
constexpr int kCheckClassesToggle = 11;
constexpr int kLastParamIndex = 11;

juce::String statusGlyph (const int status)
{
    if (status == 0)
        return "GREEN";
    if (status == 1)
        return "ORANGE";
    if (status == 2)
        return "RED";
    return "—";
}

juce::String statusRowLabel (const int row)
{
    switch (row)
    {
        case kStatusTemporal: return "Temporal";
        case kStatusScaler: return "Scaler leak";
        case kStatusDuplicates: return "Duplicates";
        case kStatusClasses: return "Class balance";
        default: return {};
    }
}

int statusForRow (const BuilderGraph::Node& node, const int row)
{
    switch (row)
    {
        case kStatusTemporal: return node.leakageStatusTemporal;
        case kStatusScaler: return node.leakageStatusScaler;
        case kStatusDuplicates: return node.leakageStatusDuplicates;
        case kStatusClasses: return node.leakageStatusClasses;
        default: return -1;
    }
}

int countLeftPorts (const BuilderGraph::Node& node)
{
    juce::ignoreUnused (node);
    return 3;
}

int countRightPorts (const BuilderGraph::Node& node)
{
    juce::ignoreUnused (node);
    return 4;
}
} // namespace

bool isLeakageAuditorToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("LEAKAGE AUDITOR")
        || node.builtinId.equalsIgnoreCase ("LEAKAGE INTEGRITY AUDITOR"))
        return true;
    if (node.toolInstance.filterType.equalsIgnoreCase ("MlLeakageAuditor"))
        return true;
    if (node.toolInstance.name.containsIgnoreCase ("Leakage")
        && node.toolInstance.name.containsIgnoreCase ("Auditor"))
        return true;
    return node.sbuilderPath.containsIgnoreCase ("leakage-auditor");
}

bool acceptsMlDataInput (const BuilderGraph::Node& node) { return isLeakageAuditorToolNode (node); }
bool acceptsMlTestDataInput (const BuilderGraph::Node& node) { return isLeakageAuditorToolNode (node); }
bool acceptsMlTargetInput (const BuilderGraph::Node& node) { return isLeakageAuditorToolNode (node); }
bool canEmitMlDataOut (const BuilderGraph::Node& node) { return isLeakageAuditorToolNode (node); }
bool canEmitMlTargetOut (const BuilderGraph::Node& node) { return isLeakageAuditorToolNode (node); }
int mlDataOutPortCount (const BuilderGraph::Node&) { return 2; }
int mlTargetOutPortCount (const BuilderGraph::Node&) { return 2; }

juce::String mlDataOutPortLabel (const int portIndex)
{
    return portIndex == 0 ? "X tr" : (portIndex == 1 ? "X te" : "DATA");
}

juce::String mlTargetOutPortLabel (const int portIndex)
{
    return portIndex == 0 ? "y tr" : (portIndex == 1 ? "y te" : "TARGET");
}

int mlPortStripHeight (const BuilderGraph::Node& node, const Recording* recording)
{
    if (! isLeakageAuditorToolNode (node))
        return 0;
    return BuilderGraphMlPorts::stripHeightForRowCount (juce::jmax (countLeftPorts (node), countRightPorts (node)));
}

void syncLeakageAuditorNodeState (BuilderGraph::Node& node)
{
    if (! isLeakageAuditorToolNode (node))
        return;
    node.builtinId = "LEAKAGE AUDITOR";
    node.toolInstance.name = "Leakage & Integrity Auditor";
    node.toolInstance.filterType = "MlLeakageAuditor";
    node.leakageTemporalMarginSec = juce::jlimit (0.0f, 120.0f, node.leakageTemporalMarginSec);
    node.leakageClassImbalanceThreshold = juce::jlimit (0.5f, 0.99f, node.leakageClassImbalanceThreshold);
}

int paramRowCount (const BuilderGraph::Node& node)
{
    return isLeakageAuditorToolNode (node) ? kLastParamIndex + 1 : 0;
}

std::vector<std::pair<juce::String, juce::String>> paramsRows (const BuilderGraph::Node& node)
{
    if (! isLeakageAuditorToolNode (node))
        return {};
    std::vector<std::pair<juce::String, juce::String>> rows;
    rows.reserve ((size_t) (kLastParamIndex + 1));
    for (int i = 0; i <= kLastParamIndex; ++i)
    {
        juce::String value;
        if (i <= kStatusClasses)
            value = statusGlyph (statusForRow (node, i));
        else if (i == kMarginSlider)
            value = juce::String (node.leakageTemporalMarginSec, 1) + " s";
        else if (i == kImbalanceSlider)
            value = juce::String ((int) std::lround (node.leakageClassImbalanceThreshold * 100.0f)) + "%";
        else if (i == kStrictScalerToggle)
            value = node.leakageStrictScalerCheck ? "On" : "Off";
        else if (i == kBlockOnRedToggle)
            value = node.leakageBlockOnRed ? "On" : "Off";
        else if (i == kCheckTemporalToggle)
            value = node.leakageCheckTemporal ? "On" : "Off";
        else if (i == kCheckScalerToggle)
            value = node.leakageCheckScaler ? "On" : "Off";
        else if (i == kCheckDuplicatesToggle)
            value = node.leakageCheckDuplicates ? "On" : "Off";
        else if (i == kCheckClassesToggle)
            value = node.leakageCheckClassBalance ? "On" : "Off";
        rows.push_back ({ paramLabel (i), value });
    }
    return rows;
}

juce::String paramLabel (const int paramIndex)
{
    switch (paramIndex)
    {
        case kStatusTemporal: return "1 Temporal";
        case kStatusScaler: return "2 Scaler";
        case kStatusDuplicates: return "3 Duplicates";
        case kStatusClasses: return "4 Classes";
        case kMarginSlider: return "Temporal margin";
        case kImbalanceSlider: return "Imbalance warn";
        case kStrictScalerToggle: return "Strict scaler";
        case kBlockOnRedToggle: return "Block Model Fit";
        case kCheckTemporalToggle: return "Check temporal";
        case kCheckScalerToggle: return "Check scaler";
        case kCheckDuplicatesToggle: return "Check duplicates";
        case kCheckClassesToggle: return "Check classes";
        default: return {};
    }
}

bool paramIsSlider (const int paramIndex)
{
    return paramIndex == kMarginSlider || paramIndex == kImbalanceSlider;
}

bool paramIsToggle (const int paramIndex)
{
    return paramIndex >= kStrictScalerToggle && paramIndex <= kCheckClassesToggle;
}

float sliderNormalised (const BuilderGraph::Node& node, const int paramIndex)
{
    if (paramIndex == kMarginSlider)
        return node.leakageTemporalMarginSec / 120.0f;
    if (paramIndex == kImbalanceSlider)
        return (node.leakageClassImbalanceThreshold - 0.5f) / 0.49f;
    return 0.0f;
}

void setSliderFromNormalised (BuilderGraph::Node& node, const int paramIndex, const float t)
{
    if (paramIndex == kMarginSlider)
        node.leakageTemporalMarginSec = juce::jlimit (0.0f, 120.0f, t * 120.0f);
    else if (paramIndex == kImbalanceSlider)
        node.leakageClassImbalanceThreshold = juce::jlimit (0.5f, 0.99f, 0.5f + t * 0.49f);
    node.mlArtifactPath.clear();
    node.leakageReportJsonPath.clear();
}

void stepParam (BuilderGraph::Node& node, const int paramIndex, const bool next)
{
    juce::ignoreUnused (next);
    if (! paramIsToggle (paramIndex))
        return;
    switch (paramIndex)
    {
        case kStrictScalerToggle: node.leakageStrictScalerCheck = ! node.leakageStrictScalerCheck; break;
        case kBlockOnRedToggle: node.leakageBlockOnRed = ! node.leakageBlockOnRed; break;
        case kCheckTemporalToggle: node.leakageCheckTemporal = ! node.leakageCheckTemporal; break;
        case kCheckScalerToggle: node.leakageCheckScaler = ! node.leakageCheckScaler; break;
        case kCheckDuplicatesToggle: node.leakageCheckDuplicates = ! node.leakageCheckDuplicates; break;
        case kCheckClassesToggle: node.leakageCheckClassBalance = ! node.leakageCheckClassBalance; break;
        default: break;
    }
    node.mlArtifactPath.clear();
}

BuilderGraph::NotchParamHitResult findParamHit (const BuilderGraph::Node& node, const juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult hit;
    if (! isLeakageAuditorToolNode (node) || node.collapsed)
        return hit;
    for (int i = 0; i <= kLastParamIndex; ++i)
    {
        if (paramIsSlider (i) && sliderBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::slider;
            return hit;
        }
        if (paramIsToggle (i) && toggleBounds (node, i).contains (p))
        {
            hit.paramIndex = i;
            hit.kind = BuilderGraph::NotchParamHitKind::toggle;
            return hit;
        }
    }
    return hit;
}

juce::Rectangle<int> sliderBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsSlider (paramIndex))
        return {};
    return BuilderGraph::paramControlBounds (node, paramIndex);
}

juce::Rectangle<int> toggleBounds (const BuilderGraph::Node& node, const int paramIndex)
{
    if (! paramIsToggle (paramIndex))
        return {};
    return BuilderGraphMl::mlToggleBounds (node, paramIndex);
}

int statusBannerHeight (const BuilderGraph::Node& node)
{
    if (! hasStatusBanner (node))
        return 0;
    return 22;
}

bool hasStatusBanner (const BuilderGraph::Node& node)
{
    return isLeakageAuditorToolNode (node)
           && (node.rejectLastError.isNotEmpty() || node.rejectLastMessage.isNotEmpty());
}

juce::String statusBannerText (const BuilderGraph::Node& node)
{
    if (node.rejectLastError.isNotEmpty())
        return node.rejectLastError;
    return node.rejectLastMessage;
}

juce::Rectangle<int> statusBannerBounds (const BuilderGraph::Node& node)
{
    const int h = statusBannerHeight (node);
    if (h <= 0)
        return {};
    const int left = (int) std::floor (BuilderGraph::bodyContentLeftX (node));
    const int right = (int) std::ceil (BuilderGraph::bodyContentRightX (node));
    const int y = BuilderGraph::bodyContentStartY (node);
    return { left, y, juce::jmax (1, right - left), h };
}

void setRunStatus (BuilderGraph::Node& node, const juce::String& message)
{
    node.rejectLastError.clear();
    node.rejectLastMessage = message;
}

void setRunError (BuilderGraph::Node& node, const juce::String& error)
{
    node.rejectLastError = error;
    node.rejectLastMessage.clear();
    node.leakageAuditPassed = false;
}

void clearStatusBanner (BuilderGraph::Node& node)
{
    node.rejectLastError.clear();
    node.rejectLastMessage.clear();
}

void applyAuditResult (BuilderGraph::Node& node, const juce::var& resultObj)
{
    if (! resultObj.isObject())
        return;
    const auto* o = resultObj.getDynamicObject();
    if (o == nullptr)
        return;
    const auto tests = o->getProperty ("tests");
    auto parseFromTests = [&] (const char* key, int& statusOut) {
        if (! tests.isObject())
            return;
        const auto t = tests.getProperty (key, juce::var());
        if (! t.isObject())
            return;
        const auto st = t.getProperty ("status", "").toString().toLowerCase();
        if (st == "green" || st == "pass" || st == "ok")
            statusOut = 0;
        else if (st == "orange" || st == "warn" || st == "warning")
            statusOut = 1;
        else if (st == "red" || st == "fail" || st == "error")
            statusOut = 2;
        else if (st == "skip" || st == "skipped")
            statusOut = -1;
    };
    parseFromTests ("temporal", node.leakageStatusTemporal);
    parseFromTests ("scaler", node.leakageStatusScaler);
    parseFromTests ("duplicates", node.leakageStatusDuplicates);
    parseFromTests ("classes", node.leakageStatusClasses);
    node.leakageAuditPassed = (bool) o->getProperty ("passed");
    const auto& summaryVar = o->getProperty ("summary");
    const auto summary = summaryVar.isVoid() ? juce::String() : summaryVar.toString();
    if (summary.isNotEmpty())
        setRunStatus (node, summary);
    else if (node.leakageAuditPassed)
        setRunStatus (node, "Integrity checks passed.");
    else
        setRunError (node, "Integrity audit failed — review traffic lights.");
}

void setArtifactPath (BuilderGraph::Node& node, const juce::File& manifestPath)
{
    node.mlArtifactPath = manifestPath.getFullPathName();
    if (const auto report = manifestPath.getParentDirectory().getChildFile ("leakage_report.json");
        report.existsAsFile())
        node.leakageReportJsonPath = report.getFullPathName();
}

juce::Point<int> trainDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, countLeftPorts (node), countRightPorts (node), recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 0, band);
}

juce::Point<int> testDataInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, countLeftPorts (node), countRightPorts (node), recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 1, band);
}

juce::Point<int> targetInPortPosition (const BuilderGraph::Node& node, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, countLeftPorts (node), countRightPorts (node), recording);
    return BuilderGraphMlPorts::leftPortAtRow (node, 2, band);
}

juce::Point<int> dataOutPortPosition (const BuilderGraph::Node& node, const int portIndex, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, countLeftPorts (node), countRightPorts (node), recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, juce::jlimit (0, 1, portIndex), band);
}

juce::Point<int> targetOutPortPosition (const BuilderGraph::Node& node, const int portIndex, const Recording* recording)
{
    const auto band = BuilderGraphMlPorts::computeBand (node, countLeftPorts (node), countRightPorts (node), recording);
    return BuilderGraphMlPorts::rightPortAtRow (node, 2 + juce::jlimit (0, 1, portIndex), band);
}

juce::String pythonStepName() { return "leakage_auditor"; }

juce::var buildRunParamsJson (const BuilderGraph& graph, const BuilderGraph::Node& node)
{
    juce::ignoreUnused (graph);
    juce::DynamicObject::Ptr o (new juce::DynamicObject());
    o->setProperty ("temporal_margin_sec", (double) node.leakageTemporalMarginSec);
    o->setProperty ("strict_scaler_check", node.leakageStrictScalerCheck);
    o->setProperty ("block_on_red", node.leakageBlockOnRed);
    o->setProperty ("check_temporal", node.leakageCheckTemporal);
    o->setProperty ("check_scaler", node.leakageCheckScaler);
    o->setProperty ("check_duplicates", node.leakageCheckDuplicates);
    o->setProperty ("check_classes", node.leakageCheckClassBalance);
    o->setProperty ("class_imbalance_threshold", (double) node.leakageClassImbalanceThreshold);
    o->setProperty ("scaler_mean_tol", (double) node.leakageScalerMeanTol);
    o->setProperty ("scaler_var_tol", (double) node.leakageScalerVarTol);
    o->setProperty ("duplicate_max_rows", node.leakageDuplicateMaxRows);
    o->setProperty ("train_data_port", node.mlDataInputSourceOutPort);
    o->setProperty ("test_data_port", node.mlTestDataInputSourceOutPort);
    o->setProperty ("target_port", node.mlTargetInputSourceOutPort);
    return juce::var (o.get());
}

juce::String linkBlockedReasonTrainData (const BuilderGraph& graph, const int targetId, const int sourceId, const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlDataInput (*target))
        return "Target has no TRAIN DATA IN.";
    if (! BuilderGraphMl::canEmitMlDataOut (*src))
        return "Source has no DATA OUT.";
    if (sourceOutPort != 0)
        return "Connect TRAIN DATA to split port 0 (X tr).";
    return {};
}

juce::String linkBlockedReasonTestData (const BuilderGraph& graph, const int targetId, const int sourceId, const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlTestDataInput (*target))
        return "Target has no TEST DATA IN.";
    if (! BuilderGraphMl::canEmitMlDataOut (*src))
        return "Source has no DATA OUT.";
    if (sourceOutPort != 1)
        return "Connect TEST DATA to split port 1 (X te).";
    return {};
}

juce::String linkBlockedReasonTarget (const BuilderGraph& graph, const int targetId, const int sourceId, const int sourceOutPort)
{
    const auto* target = graph.findNode (targetId);
    const auto* src = graph.findNode (sourceId);
    if (target == nullptr || src == nullptr)
        return "Invalid nodes.";
    if (! acceptsMlTargetInput (*target))
        return "Target has no TARGET IN.";
    if (! BuilderGraphMl::canEmitMlTargetOut (*src))
        return "Source has no TARGET OUT.";
    if (sourceOutPort != 0 && sourceOutPort != 2)
        return "Connect TARGET to y tr (port 0 or 2).";
    return {};
}

bool upstreamLeakageBlocksModelFit (const BuilderGraph& graph, const int modelFitNodeId)
{
    const auto* fit = graph.findNode (modelFitNodeId);
    if (fit == nullptr || BuilderGraphMl::cardKind (*fit) != BuilderGraphMl::CardKind::modelFit)
        return false;

    auto auditorBlocks = [&] (const BuilderGraph::Node& auditor) -> bool
    {
        if (! auditor.leakageBlockOnRed)
            return false;
        if (auditor.leakageAuditPassed)
            return false;
        return auditor.leakageStatusTemporal == 2 || auditor.leakageStatusScaler == 2
               || auditor.leakageStatusDuplicates == 2;
    };

    std::function<bool(int)> walk;
    walk = [&] (const int nodeId) -> bool
    {
        for (const auto& n : graph.getNodes())
        {
            if (! isLeakageAuditorToolNode (n))
                continue;
            if (n.mlDataInputFromNodeId == nodeId || n.mlTestDataInputFromNodeId == nodeId
                || n.mlTargetInputFromNodeId == nodeId)
            {
                if (auditorBlocks (n))
                    return true;
            }
        }
        if (const auto* node = graph.findNode (nodeId))
        {
            if (node->mlDataInputFromNodeId >= 0 && walk (node->mlDataInputFromNodeId))
                return true;
            if (node->mlTargetInputFromNodeId >= 0 && walk (node->mlTargetInputFromNodeId))
                return true;
            if (node->modelInputFromNodeId >= 0 && walk (node->modelInputFromNodeId))
                return true;
        }
        return false;
    };

    if (fit->mlDataInputFromNodeId >= 0 && walk (fit->mlDataInputFromNodeId))
        return true;
    if (fit->mlTargetInputFromNodeId >= 0 && walk (fit->mlTargetInputFromNodeId))
        return true;
    return false;
}
} // namespace BuilderGraphLeakageAuditor
