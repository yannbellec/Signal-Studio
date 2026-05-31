#include "BuilderParamUi.h"
#include "BuilderGraphIca.h"
#include "Builder/BuilderIcaParams.h"
#include "BuilderStrings.h"

namespace
{
constexpr int kActive = 0;
constexpr int kAlgorithm = 1;
constexpr int kDeflation = 2;
constexpr int kExtended = 3;
constexpr int kContrast = 4;
constexpr int kNonlinearity = 5;
constexpr int kLogcoshBeta = 6;
constexpr int kAnneal = 7;
constexpr int kAnnealSched = 8;
constexpr int kBatchMode = 9;
constexpr int kBatchSize = 10;
constexpr int kNWorkers = 11;
constexpr int kOptimizer = 12;
constexpr int kLearningRate = 13;
constexpr int kAdaptiveLr = 14;
constexpr int kLrSchedule = 15;
constexpr int kMomentum = 16;
constexpr int kAdamEps = 17;
constexpr int kWeightDecay = 18;
constexpr int kGradClip = 19;
constexpr int kGradClipVal = 20;
constexpr int kMaxIter = 21;
constexpr int kTolerance = 22;
constexpr int kPatience = 23;
constexpr int kNesterov = 24;
constexpr int kInit = 25;
constexpr int kSeedAuto = 26;
constexpr int kSeed = 27;
constexpr int kRestartsAuto = 28;
constexpr int kRestarts = 29;
constexpr int kAmpAuto = 30;
constexpr int kAmpScale = 31;
constexpr int kStabF32 = 32;
constexpr int kStabDevice = 33;
constexpr int kStabWReg = 34;
constexpr int kCondMon = 35;
constexpr int kCondTh = 36;
constexpr int kOrtho = 37;
constexpr int kSymDec = 38;
constexpr int kSignFlip = 39;
constexpr int kSort = 40;
constexpr int kRejStrat = 41;
constexpr int kRejAuto = 42;
constexpr int kRejManual = 43;
constexpr int kRejSoft = 44;
constexpr int kRejFmin = 45;
constexpr int kRejFmax = 46;
constexpr int kRejReref = 47;
constexpr int kRejInterp = 48;
constexpr int kRejWave = 49;
constexpr int kRejWaveLv = 50;
constexpr int kRejBase = 51;
constexpr int kRejHp = 52;
constexpr int kOutput = 53;

const juce::StringArray kContrastKeys { "logcosh", "exp", "cube", "pow3", "skew", "gauss", "user-defined" };
const juce::StringArray kNlKeys { "tanh", "sigmoid", "atanh", "relu", "leaky_relu", "elu", "swish", "gelu" };
const juce::StringArray kAnnealSchedKeys { "cosine", "linear", "exponential" };
const juce::StringArray kBatchKeys { "full", "mini", "stochastic" };
const juce::StringArray kOptimizerKeys { "adam", "sgd", "rmsprop", "adagrad", "adamw", "lbfgs" };
const juce::StringArray kLrSchedKeys { "constant", "cosine", "exponential", "step" };
const juce::StringArray kInitKeys { "default", "random", "pca", "ica", "svd", "uniform", "orthogonal" };
const juce::StringArray kDeviceKeys { "cpu", "cuda" };
const juce::StringArray kWRegKeys { "none", "l2", "ridge", "elastic" };
const juce::StringArray kOrthoKeys { "none", "symmetric", "deflation", "gram-schmidt" };
const juce::StringArray kSignKeys { "none", "abs", "variance", "kurtosis" };
const juce::StringArray kSortKeys { "user", "variance", "kurtosis", "entropy" };
const juce::StringArray kRejStratLabels { "None", "Hard zero", "Soft", "Band-stop", "Interp", "Wavelet" };
const juce::StringArray kRerefLabels { "None", "Avg", "Linked" };
const juce::StringArray kInterpLabels { "Zero", "Linear", "Spline" };
const juce::StringArray kManualPresets { "", "1", "2", "3", "1,2", "1-3", "1,3,5" };
const juce::StringArray kOutputLabels { "IC channels", "EEG restore" };

int indexIn (const juce::StringArray& keys, const juce::String& key, int fallback = 0)
{
    const int i = keys.indexOf (key.trim().toLowerCase());
    return i >= 0 ? i : fallback;
}

void stepKey (juce::String& key, const juce::StringArray& keys, bool next)
{
    int i = indexIn (keys, key, 0);
    i = next ? (i + 1) % keys.size() : (i + keys.size() - 1) % keys.size();
    key = keys[i];
}

void stepIndex (int& idx, int count, bool next)
{
    idx = next ? (idx + 1) % count : (idx + count - 1) % count;
}

juce::String onOff (bool v)
{
    return v ? BuilderStrings::icaOn() : BuilderStrings::icaOff();
}

juce::String truncAlgo (const juce::String& label)
{
    if (label.length() <= 22)
        return label;
    return label.substring (0, 19) + "...";
}
} // namespace

bool BuilderGraphIca::isIcaToolNode (const BuilderGraph::Node& node)
{
    if (node.kind != BuilderGraph::NodeKind::tool)
        return false;
    if (node.builtinId.equalsIgnoreCase ("ICA")
        || node.toolInstance.name.equalsIgnoreCase ("ICA")
        || node.toolInstance.name.containsIgnoreCase ("COMPOSANTES")
        || node.sbuilderPath.containsIgnoreCase ("independent-component")
        || node.sbuilderPath.containsIgnoreCase ("ica.sbuilder"))
        return true;
    return false;
}

BuilderIcaParams BuilderGraphIca::loadParams (const BuilderGraph::Node& node)
{
    auto p = BuilderIcaParams::fromToolFilterType (node.toolInstance.filterType);
    p.active = node.toolInstance.order != 0;
    return p;
}

void BuilderGraphIca::saveParams (BuilderGraph::Node& node, const BuilderIcaParams& params)
{
    node.toolInstance.order = params.active ? 1 : 0;
    node.toolInstance.filterType = params.toJson();
    if (node.builtinId.isEmpty())
        node.builtinId = "ICA";
    node.toolInstance.name = "ICA";
}

void BuilderGraphIca::syncIcaNodeState (BuilderGraph::Node& node)
{
    if (! isIcaToolNode (node))
        return;
    auto p = loadParams (node);
    if (node.toolInstance.filterType.isEmpty())
        p.loadDefaultsForAlgorithm (p.algorithmKey);
    saveParams (node, p);
}

void BuilderGraphIca::syncAllIcaNodes (std::vector<BuilderGraph::Node>& nodes)
{
    for (auto& n : nodes)
        syncIcaNodeState (n);
}

std::vector<std::pair<juce::String, juce::String>> BuilderGraphIca::paramsRows (const BuilderGraph::Node& node)
{
    const auto p = loadParams (node);
    const int algoIdx = BuilderIcaParams::algorithmIndexForKey (p.algorithmKey);
    return {
        { paramLabel (kActive), onOff (p.active) },
        { paramLabel (kAlgorithm), truncAlgo (BuilderIcaParams::algorithmLabelAt (algoIdx)) },
        { paramLabel (kDeflation), onOff (p.fasticaDeflation) },
        { paramLabel (kExtended), onOff (p.fasticaExtendedSubgaussian) },
        { paramLabel (kContrast), p.contrastFun },
        { paramLabel (kNonlinearity), p.nonlinearity },
        { paramLabel (kLogcoshBeta), juce::String (p.logcoshBeta, 2) },
        { paramLabel (kAnneal), onOff (p.annealEnabled) },
        { paramLabel (kAnnealSched), p.annealSchedule },
        { paramLabel (kBatchMode), p.batchMode },
        { paramLabel (kBatchSize), juce::String (p.batchSize) },
        { paramLabel (kNWorkers), juce::String (p.nWorkers) },
        { paramLabel (kOptimizer), p.optimizer },
        { paramLabel (kLearningRate), juce::String (p.learningRate, 4) },
        { paramLabel (kAdaptiveLr), onOff (p.adaptiveLr) },
        { paramLabel (kLrSchedule), p.lrSchedule },
        { paramLabel (kMomentum), juce::String (p.momentum, 3) },
        { paramLabel (kAdamEps), juce::String (p.adamEpsilon, 1, true) },
        { paramLabel (kWeightDecay), juce::String (p.weightDecay, 4) },
        { paramLabel (kGradClip), onOff (p.gradientClipping) },
        { paramLabel (kGradClipVal), juce::String (p.gradientClipValue, 2) },
        { paramLabel (kMaxIter), juce::String (p.maxIterations) },
        { paramLabel (kTolerance), juce::String (p.tolerance, 1, true) },
        { paramLabel (kPatience), juce::String (p.patience) },
        { paramLabel (kNesterov), onOff (p.nesterovMomentum) },
        { paramLabel (kInit), p.initialization },
        { paramLabel (kSeedAuto), onOff (p.randomSeedAuto) },
        { paramLabel (kSeed), juce::String (p.randomSeed) },
        { paramLabel (kRestartsAuto), onOff (p.nRestartsAuto) },
        { paramLabel (kRestarts), juce::String (p.nRestarts) },
        { paramLabel (kAmpAuto), onOff (p.initAmplitudeScaleAuto) },
        { paramLabel (kAmpScale), juce::String (p.initAmplitudeScale, 2) },
        { paramLabel (kStabF32), onOff (p.stabilityPrecisionFloat32) },
        { paramLabel (kStabDevice), p.stabilityDevice },
        { paramLabel (kStabWReg), p.stabilityWReg },
        { paramLabel (kCondMon), onOff (p.stabilityCondMonitor) },
        { paramLabel (kCondTh), juce::String (p.stabilityCondThreshold, 1, true) },
        { paramLabel (kOrtho), p.stabilityOrthogonalization },
        { paramLabel (kSymDec), onOff (p.stabilitySymmetricDecorrelation) },
        { paramLabel (kSignFlip), p.stabilitySignFlip },
        { paramLabel (kSort), p.stabilitySort },
        { paramLabel (kRejStrat),
          kRejStratLabels[juce::jlimit (0, kRejStratLabels.size() - 1, p.rejectionStrategyIndex)] },
        { paramLabel (kRejAuto), onOff (p.rejectionComponentsAuto) },
        { paramLabel (kRejManual), p.rejectionManualIndices.isEmpty() ? "(auto)" : p.rejectionManualIndices },
        { paramLabel (kRejSoft), juce::String (p.rejectionSoftAlpha, 2) },
        { paramLabel (kRejFmin), juce::String (p.rejectionBandFmin, 1) + " Hz" },
        { paramLabel (kRejFmax), juce::String (p.rejectionBandFmax, 1) + " Hz" },
        { paramLabel (kRejReref),
          kRerefLabels[juce::jlimit (0, kRerefLabels.size() - 1, p.rejectionRerefIndex)] },
        { paramLabel (kRejInterp),
          kInterpLabels[juce::jlimit (0, kInterpLabels.size() - 1, p.rejectionInterpIndex)] },
        { paramLabel (kRejWave), onOff (p.rejectionWaveletOn) },
        { paramLabel (kRejWaveLv), juce::String (p.rejectionWaveletLevel) },
        { paramLabel (kRejBase), onOff (p.rejectionBaselineOn) },
        { paramLabel (kRejHp), juce::String (p.rejectionPostHighpassHz, 2) + " Hz" },
        { paramLabel (kOutput), kOutputLabels[juce::jlimit (0, 1, p.outputMode)] },
    };
}

juce::String BuilderGraphIca::paramLabel (int paramIndex)
{
    static const char* labels[] = {
        "Active", "Method", "Deflation", "Extended", "Contrast", "Nonlin.",
        "Logcosh β", "Anneal", "Anneal sched", "Batch", "Batch size", "Workers",
        "Optimizer", "LR", "Adapt LR", "LR sched", "Momentum", "Adam ε", "Weight dec",
        "Grad clip", "Clip val", "Max iter", "Tolerance", "Patience", "Nesterov",
        "Init", "Seed auto", "Seed", "Restarts auto", "Restarts", "Amp auto", "Amp scale",
        "Float32", "Device", "W reg", "Cond mon", "Cond thr", "Ortho", "Sym dec",
        "Sign flip", "Sort", "Reject", "Rej auto", "Rej indices", "Soft α",
        "Band fmin", "Band fmax", "Reref", "Interp", "Wavelet", "Wv level",
        "Baseline", "Post HP", "Output"
    };
    return labels[juce::jlimit (0, icaLastParamIndex, paramIndex)];
}

bool BuilderGraphIca::paramIsToggle (int paramIndex)
{
    switch (paramIndex)
    {
        case kActive:
        case kDeflation:
        case kExtended:
        case kAnneal:
        case kAdaptiveLr:
        case kGradClip:
        case kNesterov:
        case kSeedAuto:
        case kRestartsAuto:
        case kAmpAuto:
        case kStabF32:
        case kCondMon:
        case kSymDec:
        case kRejAuto:
        case kRejWave:
        case kRejBase:
            return true;
        default:
            return false;
    }
}

bool BuilderGraphIca::paramIsDropdown (int paramIndex)
{
    switch (paramIndex)
    {
        case kAlgorithm:
        case kContrast:
        case kNonlinearity:
        case kAnnealSched:
        case kBatchMode:
        case kOptimizer:
        case kLrSchedule:
        case kInit:
        case kStabDevice:
        case kStabWReg:
        case kOrtho:
        case kSignFlip:
        case kSort:
        case kRejStrat:
        case kRejReref:
        case kRejInterp:
        case kOutput:
            return true;
        default:
            return false;
    }
}

juce::Rectangle<int> BuilderGraphIca::toggleBounds (const BuilderGraph::Node& node, int paramIndex)
{
    const auto control = BuilderGraph::paramControlBounds (node, paramIndex);
    const int w = juce::jmin (BuilderGraph::carToggleTrackWidth, control.getWidth());
    const int h = juce::jmin (BuilderGraph::carToggleTrackHeight, control.getHeight());
    return { control.getX(), control.getCentreY() - h / 2, w, h };
}

BuilderGraph::NotchParamHitResult BuilderGraphIca::findParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    BuilderGraph::NotchParamHitResult result;
    if (! isIcaToolNode (node) || node.collapsed)
        return result;

    for (int paramIndex = 0; paramIndex <= icaLastParamIndex; ++paramIndex)
    {
        if (paramIsToggle (paramIndex))
        {
            if (toggleBounds (node, paramIndex).contains (p))
            {
                result.paramIndex = paramIndex;
                result.kind = BuilderGraph::NotchParamHitKind::toggle;
                return result;
            }
            continue;
        }

        if (BuilderParamUi::tryAssignParamControlHit (result, node, paramIndex, p, paramIsDropdown (paramIndex)))


            return result;
    }
    return result;
}

bool BuilderGraphIca::anyParamHit (const BuilderGraph::Node& node, juce::Point<int> p)
{
    return isIcaToolNode (node) && ! node.collapsed && findParamHit (node, p).valid();
}

void BuilderGraphIca::stepParam (BuilderGraph::Node& node, int paramIndex, bool next)
{
    auto p = loadParams (node);

    switch (paramIndex)
    {
        case kActive: p.active = ! p.active; break;
        case kAlgorithm:
        {
            int idx = BuilderIcaParams::algorithmIndexForKey (p.algorithmKey);
            stepIndex (idx, BuilderIcaParams::algorithmCount(), next);
            p.algorithmKey = BuilderIcaParams::algorithmKeyAt (idx);
            p.loadDefaultsForAlgorithm (p.algorithmKey);
            break;
        }
        case kDeflation: p.fasticaDeflation = ! p.fasticaDeflation; break;
        case kExtended: p.fasticaExtendedSubgaussian = ! p.fasticaExtendedSubgaussian; break;
        case kContrast: stepKey (p.contrastFun, kContrastKeys, next); break;
        case kNonlinearity: stepKey (p.nonlinearity, kNlKeys, next); break;
        case kLogcoshBeta:
            p.logcoshBeta = juce::jlimit (0.05, 4.0, p.logcoshBeta + (next ? 0.25 : -0.25));
            break;
        case kAnneal: p.annealEnabled = ! p.annealEnabled; break;
        case kAnnealSched: stepKey (p.annealSchedule, kAnnealSchedKeys, next); break;
        case kBatchMode: stepKey (p.batchMode, kBatchKeys, next); break;
        case kBatchSize:
            p.batchSize = juce::jlimit (8, 4096, p.batchSize + (next ? 8 : -8));
            break;
        case kNWorkers:
            p.nWorkers = juce::jlimit (1, 16, p.nWorkers + (next ? 1 : -1));
            break;
        case kOptimizer: stepKey (p.optimizer, kOptimizerKeys, next); break;
        case kLearningRate:
            p.learningRate = juce::jlimit (1.0e-6, 1.0, p.learningRate * (next ? 1.5 : (1.0 / 1.5)));
            break;
        case kAdaptiveLr: p.adaptiveLr = ! p.adaptiveLr; break;
        case kLrSchedule: stepKey (p.lrSchedule, kLrSchedKeys, next); break;
        case kMomentum:
            p.momentum = juce::jlimit (0.0, 0.999, p.momentum + (next ? 0.05 : -0.05));
            break;
        case kAdamEps:
            p.adamEpsilon = juce::jlimit (1.0e-12, 1.0e-2, p.adamEpsilon * (next ? 10.0 : 0.1));
            break;
        case kWeightDecay:
            p.weightDecay = juce::jlimit (0.0, 1.0, p.weightDecay + (next ? 0.001 : -0.001));
            break;
        case kGradClip: p.gradientClipping = ! p.gradientClipping; break;
        case kGradClipVal:
            p.gradientClipValue = juce::jlimit (0.01, 100.0, p.gradientClipValue + (next ? 0.5 : -0.5));
            break;
        case kMaxIter:
            p.maxIterations = juce::jlimit (10, 5000, p.maxIterations + (next ? 10 : -10));
            break;
        case kTolerance:
            p.tolerance = juce::jlimit (1.0e-12, 1.0e-2, p.tolerance * (next ? 10.0 : 0.1));
            break;
        case kPatience:
            p.patience = juce::jlimit (1, 100, p.patience + (next ? 1 : -1));
            break;
        case kNesterov: p.nesterovMomentum = ! p.nesterovMomentum; break;
        case kInit: stepKey (p.initialization, kInitKeys, next); break;
        case kSeedAuto: p.randomSeedAuto = ! p.randomSeedAuto; break;
        case kSeed:
            p.randomSeed = juce::jlimit (0, 999999, p.randomSeed + (next ? 1 : -1));
            break;
        case kRestartsAuto: p.nRestartsAuto = ! p.nRestartsAuto; break;
        case kRestarts:
            p.nRestarts = juce::jlimit (1, 50, p.nRestarts + (next ? 1 : -1));
            break;
        case kAmpAuto: p.initAmplitudeScaleAuto = ! p.initAmplitudeScaleAuto; break;
        case kAmpScale:
            p.initAmplitudeScale = juce::jlimit (0.01, 10.0, p.initAmplitudeScale + (next ? 0.1 : -0.1));
            break;
        case kStabF32: p.stabilityPrecisionFloat32 = ! p.stabilityPrecisionFloat32; break;
        case kStabDevice: stepKey (p.stabilityDevice, kDeviceKeys, next); break;
        case kStabWReg: stepKey (p.stabilityWReg, kWRegKeys, next); break;
        case kCondMon: p.stabilityCondMonitor = ! p.stabilityCondMonitor; break;
        case kCondTh:
            p.stabilityCondThreshold = juce::jlimit (1.0e6, 1.0e15,
                                                     p.stabilityCondThreshold * (next ? 10.0 : 0.1));
            break;
        case kOrtho: stepKey (p.stabilityOrthogonalization, kOrthoKeys, next); break;
        case kSymDec: p.stabilitySymmetricDecorrelation = ! p.stabilitySymmetricDecorrelation; break;
        case kSignFlip: stepKey (p.stabilitySignFlip, kSignKeys, next); break;
        case kSort: stepKey (p.stabilitySort, kSortKeys, next); break;
        case kRejStrat:
            stepIndex (p.rejectionStrategyIndex, kRejStratLabels.size(), next);
            break;
        case kRejAuto: p.rejectionComponentsAuto = ! p.rejectionComponentsAuto; break;
        case kRejManual:
            stepKey (p.rejectionManualIndices, kManualPresets, next);
            break;
        case kRejSoft:
            p.rejectionSoftAlpha = juce::jlimit (0.0, 1.0, p.rejectionSoftAlpha + (next ? 0.05 : -0.05));
            break;
        case kRejFmin:
            p.rejectionBandFmin = juce::jlimit (0.1, 200.0, p.rejectionBandFmin + (next ? 1.0 : -1.0));
            break;
        case kRejFmax:
            p.rejectionBandFmax = juce::jlimit (0.1, 500.0, p.rejectionBandFmax + (next ? 1.0 : -1.0));
            if (p.rejectionBandFmax < p.rejectionBandFmin + 0.5)
                p.rejectionBandFmax = p.rejectionBandFmin + 0.5;
            break;
        case kRejReref:
            stepIndex (p.rejectionRerefIndex, kRerefLabels.size(), next);
            break;
        case kRejInterp:
            stepIndex (p.rejectionInterpIndex, kInterpLabels.size(), next);
            break;
        case kRejWave: p.rejectionWaveletOn = ! p.rejectionWaveletOn; break;
        case kRejWaveLv:
            p.rejectionWaveletLevel = juce::jlimit (1, 16, p.rejectionWaveletLevel + (next ? 1 : -1));
            break;
        case kRejBase: p.rejectionBaselineOn = ! p.rejectionBaselineOn; break;
        case kRejHp:
            p.rejectionPostHighpassHz = juce::jlimit (0.0, 50.0, p.rejectionPostHighpassHz + (next ? 0.1 : -0.1));
            break;
        case kOutput:
            p.outputMode = next ? 1 : 0;
            break;
        default:
            break;
    }

    saveParams (node, p);
}

bool BuilderGraphIca::dropdownChoices (const BuilderGraph::Node& node, int paramIndex,
                                       juce::StringArray& choices, int& current)
{
    if (! isIcaToolNode (node))
        return false;
    if (! paramIsDropdown (paramIndex))
        return false;

    auto p = loadParams (node);

    switch (paramIndex)
    {
        case kAlgorithm:
            for (int i = 0; i < BuilderIcaParams::algorithmCount(); ++i)
                choices.add (BuilderIcaParams::algorithmLabelAt (i));
            current = BuilderIcaParams::algorithmIndexForKey (p.algorithmKey);
            return true;
        case kContrast:
            choices = kContrastKeys;
            current = indexIn (kContrastKeys, p.contrastFun);
            return true;
        case kNonlinearity:
            choices = kNlKeys;
            current = indexIn (kNlKeys, p.nonlinearity);
            return true;
        case kAnnealSched:
            choices = kAnnealSchedKeys;
            current = indexIn (kAnnealSchedKeys, p.annealSchedule);
            return true;
        case kBatchMode:
            choices = kBatchKeys;
            current = indexIn (kBatchKeys, p.batchMode);
            return true;
        case kOptimizer:
            choices = kOptimizerKeys;
            current = indexIn (kOptimizerKeys, p.optimizer);
            return true;
        case kLrSchedule:
            choices = kLrSchedKeys;
            current = indexIn (kLrSchedKeys, p.lrSchedule);
            return true;
        case kInit:
            choices = kInitKeys;
            current = indexIn (kInitKeys, p.initialization);
            return true;
        case kStabDevice:
            choices = kDeviceKeys;
            current = indexIn (kDeviceKeys, p.stabilityDevice);
            return true;
        case kStabWReg:
            choices = kWRegKeys;
            current = indexIn (kWRegKeys, p.stabilityWReg);
            return true;
        case kOrtho:
            choices = kOrthoKeys;
            current = indexIn (kOrthoKeys, p.stabilityOrthogonalization);
            return true;
        case kSignFlip:
            choices = kSignKeys;
            current = indexIn (kSignKeys, p.stabilitySignFlip);
            return true;
        case kSort:
            choices = kSortKeys;
            current = indexIn (kSortKeys, p.stabilitySort);
            return true;
        case kRejStrat:
            choices = kRejStratLabels;
            current = juce::jlimit (0, kRejStratLabels.size() - 1, p.rejectionStrategyIndex);
            return true;
        case kRejReref:
            choices = kRerefLabels;
            current = juce::jlimit (0, kRerefLabels.size() - 1, p.rejectionRerefIndex);
            return true;
        case kRejInterp:
            choices = kInterpLabels;
            current = juce::jlimit (0, kInterpLabels.size() - 1, p.rejectionInterpIndex);
            return true;
        case kOutput:
            choices = kOutputLabels;
            current = juce::jlimit (0, kOutputLabels.size() - 1, p.outputMode);
            return true;
        default:
            return false;
    }
}

void BuilderGraphIca::applyDropdownChoice (BuilderGraph::Node& node, int paramIndex, int choiceIndex)
{
    if (! isIcaToolNode (node))
        return;

    auto p = loadParams (node);

    switch (paramIndex)
    {
        case kAlgorithm:
            p.algorithmKey = BuilderIcaParams::algorithmKeyAt (choiceIndex);
            break;
        case kContrast:
            p.contrastFun = kContrastKeys[juce::jlimit (0, kContrastKeys.size() - 1, choiceIndex)];
            break;
        case kNonlinearity:
            p.nonlinearity = kNlKeys[juce::jlimit (0, kNlKeys.size() - 1, choiceIndex)];
            break;
        case kAnnealSched:
            p.annealSchedule = kAnnealSchedKeys[juce::jlimit (0, kAnnealSchedKeys.size() - 1, choiceIndex)];
            break;
        case kBatchMode:
            p.batchMode = kBatchKeys[juce::jlimit (0, kBatchKeys.size() - 1, choiceIndex)];
            break;
        case kOptimizer:
            p.optimizer = kOptimizerKeys[juce::jlimit (0, kOptimizerKeys.size() - 1, choiceIndex)];
            break;
        case kLrSchedule:
            p.lrSchedule = kLrSchedKeys[juce::jlimit (0, kLrSchedKeys.size() - 1, choiceIndex)];
            break;
        case kInit:
            p.initialization = kInitKeys[juce::jlimit (0, kInitKeys.size() - 1, choiceIndex)];
            break;
        case kStabDevice:
            p.stabilityDevice = kDeviceKeys[juce::jlimit (0, kDeviceKeys.size() - 1, choiceIndex)];
            break;
        case kStabWReg:
            p.stabilityWReg = kWRegKeys[juce::jlimit (0, kWRegKeys.size() - 1, choiceIndex)];
            break;
        case kOrtho:
            p.stabilityOrthogonalization = kOrthoKeys[juce::jlimit (0, kOrthoKeys.size() - 1, choiceIndex)];
            break;
        case kSignFlip:
            p.stabilitySignFlip = kSignKeys[juce::jlimit (0, kSignKeys.size() - 1, choiceIndex)];
            break;
        case kSort:
            p.stabilitySort = kSortKeys[juce::jlimit (0, kSortKeys.size() - 1, choiceIndex)];
            break;
        case kRejStrat:
            p.rejectionStrategyIndex = juce::jlimit (0, kRejStratLabels.size() - 1, choiceIndex);
            break;
        case kRejReref:
            p.rejectionRerefIndex = juce::jlimit (0, kRerefLabels.size() - 1, choiceIndex);
            break;
        case kRejInterp:
            p.rejectionInterpIndex = juce::jlimit (0, kInterpLabels.size() - 1, choiceIndex);
            break;
        case kOutput:
            p.outputMode = juce::jlimit (0, kOutputLabels.size() - 1, choiceIndex);
            break;
        default:
            return;
    }

    saveParams (node, p);
}
