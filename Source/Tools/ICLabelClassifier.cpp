#include "ICLabelClassifier.h"
#include <array>
#include <cmath>
#include <vector>

#if SIGNALSTUDIO_WITH_ONNXRUNTIME
#include <onnxruntime_cxx_api.h>
#endif

namespace
{
    static juce::String classIndexToString (int idx)
    {
        static const char* kIclabel7[] = {
            "Brain", "Muscle", "Eye", "Heart", "Line", "Channel", "Other" };
        if (idx >= 0 && idx < 7) return juce::String (kIclabel7[(size_t) idx]);
        return "Class " + juce::String (idx);
    }

#if SIGNALSTUDIO_WITH_ONNXRUNTIME
    static int64_t tensorElementCount (const std::vector<int64_t>& shape)
    {
        int64_t n = 1;
        for (auto s : shape) n *= s;
        return n;
    }

    /** Remplace 0 (après <0) et dims dynamiques par (C, T) : [1,C,T] ou [1,1,C,T]. */
    static bool resolveIcaInputShape (std::vector<int64_t>& shape, int C, int T, juce::String& err)
    {
        for (size_t d = 0; d < shape.size(); ++d) if (shape[d] < 0) shape[d] = 0;

        if (shape.size() == 3)
        {
            if (shape[0] == 0) shape[0] = 1;
            if (shape[1] == 0) shape[1] = (int64_t) C;
            if (shape[2] == 0) shape[2] = (int64_t) T;
        }
        else if (shape.size() == 4)
        {
            if (shape[0] == 0) shape[0] = 1;
            if (shape[1] == 0) shape[1] = 1;
            if (shape[2] == 0) shape[2] = (int64_t) C;
            if (shape[3] == 0) shape[3] = (int64_t) T;
        }
        else
        {
            err = "ONNX: expected input rank 3 (N,C,T) or 4 (N,1,C,T), got " + juce::String ((int) shape.size());
            return false;
        }
        return true;
    }
#endif
}

struct ICLabelClassifier::Pimpl
{
#if SIGNALSTUDIO_WITH_ONNXRUNTIME
    std::unique_ptr<Ort::Env> env;
    std::unique_ptr<Ort::Session> session;
    std::vector<std::string> inputNames;
    std::vector<std::string> outputNames;
    std::vector<const char*> inputNamePtrs;
    std::vector<const char*> outputNamePtrs;
    Ort::MemoryInfo memory = Ort::MemoryInfo::CreateCpu (OrtArenaAllocator, OrtMemTypeDefault);
#endif
    juce::File currentModel;
};

ICLabelClassifier::ICLabelClassifier() : pimpl (std::make_unique<Pimpl>()) {}
ICLabelClassifier::~ICLabelClassifier() = default;
ICLabelClassifier::ICLabelClassifier (ICLabelClassifier&&) noexcept = default;
ICLabelClassifier& ICLabelClassifier::operator= (ICLabelClassifier&&) noexcept = default;

juce::File ICLabelClassifier::defaultModelFile()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("Signal Studio")
        .getChildFile ("models")
        .getChildFile ("iclabel_dnn.onnx");
}

bool ICLabelClassifier::isModelLoaded() const
{
#if SIGNALSTUDIO_WITH_ONNXRUNTIME
    return pimpl != nullptr && pimpl->session != nullptr;
#else
    return false;
#endif
}

bool ICLabelClassifier::loadModel (const juce::File& onnxFile, juce::String& errorMessage)
{
#if SIGNALSTUDIO_WITH_ONNXRUNTIME
    pimpl->currentModel = juce::File();
    if (! onnxFile.existsAsFile())
    {
        errorMessage = "ONNX not found: " + onnxFile.getFullPathName();
        pimpl->session.reset();
        return false;
    }

    try
    {
        if (! pimpl->env) pimpl->env = std::make_unique<Ort::Env> (ORT_LOGGING_LEVEL_WARNING, "SignalStudio");

        Ort::SessionOptions opts;
        opts.SetIntraOpNumThreads (1);
        opts.SetInterOpNumThreads (1);
        opts.SetGraphOptimizationLevel (ORT_ENABLE_EXTENDED);

        const std::string path = onnxFile.getFullPathName().toStdString();
        pimpl->session = std::make_unique<Ort::Session> (*pimpl->env, path.c_str(), opts);

        Ort::AllocatorWithDefaultOptions alloc;
        pimpl->inputNames.clear();
        pimpl->outputNames.clear();
        pimpl->inputNamePtrs.clear();
        pimpl->outputNamePtrs.clear();
        for (size_t i = 0; i < pimpl->session->GetInputCount(); ++i)
        {
            auto name = pimpl->session->GetInputNameAllocated (i, alloc);
            pimpl->inputNames.push_back (name.get());
        }
        for (size_t i = 0; i < pimpl->session->GetOutputCount(); ++i)
        {
            auto name = pimpl->session->GetOutputNameAllocated (i, alloc);
            pimpl->outputNames.push_back (name.get());
        }
        for (const auto& s : pimpl->inputNames) pimpl->inputNamePtrs.push_back (s.c_str());
        for (const auto& s : pimpl->outputNames) pimpl->outputNamePtrs.push_back (s.c_str());
        pimpl->currentModel = onnxFile;
        errorMessage = {};
        return true;
    }
    catch (const Ort::Exception& e)
    {
        pimpl->session.reset();
        errorMessage = e.what();
        return false;
    }
    catch (const std::exception& e)
    {
        pimpl->session.reset();
        errorMessage = e.what();
        return false;
    }
#else
    juce::ignoreUnused (onnxFile);
    errorMessage = "ONNX Runtime not linked (SIGNALSTUDIO_WITH_ONNXRUNTIME=0).";
    return false;
#endif
}

bool ICLabelClassifier::classify (Recording& rec, juce::String& errorMessage)
{
    if (! rec.icaDecompositionValid || rec.icaTimeCourses.size() < 2)
    {
        errorMessage = "Aucune décomposition ICA valide. Lancez d’abord NEURICA (RUN).";
        return false;
    }

    const int C = (int) rec.icaTimeCourses.size();
    int T = 0;
    for (int c = 0; c < C; ++c)
    {
        const int n = (int) rec.icaTimeCourses[(size_t) c].size();
        if (n < 2) { errorMessage = "IC time course trop courte"; return false; }
        if (T == 0) T = n;
        else if (T != n) { errorMessage = "Toutes les IC doivent avoir la même longueur"; return false; }
    }

    rec.icaClassifierLabels.clear();
    rec.icaClassifierLabels.resize ((size_t) C, juce::String());

#if ! SIGNALSTUDIO_WITH_ONNXRUNTIME
    for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = "—";
    errorMessage = {};
    return true;
#else
    if (! pimpl->session)
    {
        if (! loadModel (defaultModelFile(), errorMessage))
        {
            for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = "DNN: no .onnx";
            errorMessage = {};
            return true;
        }
    }

    try
    {
        const size_t inIdx = 0;
        auto typeInfo = pimpl->session->GetInputTypeInfo (inIdx);
        const auto tensorInfo = typeInfo.GetTensorTypeAndShapeInfo();
        std::vector<int64_t> shape = tensorInfo.GetShape();

        juce::String shapeErr;
        if (! resolveIcaInputShape (shape, C, T, shapeErr))
        {
            errorMessage = shapeErr;
            for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = "?";
            return false;
        }

        const int64_t count = tensorElementCount (shape);
        if (count <= 0)
        {
            errorMessage = "Invalid input tensor size";
            return false;
        }

        if (count != (int64_t) C * (int64_t) T)
        {
            errorMessage = "ONNX input element count " + juce::String ((int) count) + " != C*T (" + juce::String (C * T) + ")";
            for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = "?";
            return false;
        }

        std::vector<float> inputData ((size_t) count);
        for (int c = 0; c < C; ++c)
            for (int t = 0; t < T; ++t)
            {
                const int64_t off = (int64_t) c * (int64_t) T + (int64_t) t;
                inputData[(size_t) off] = rec.icaTimeCourses[(size_t) c][(size_t) t];
            }

        auto inputTensor = Ort::Value::CreateTensor<float> (pimpl->memory, inputData.data(), inputData.size(), shape.data(), shape.size());
        if (pimpl->inputNamePtrs.empty() || pimpl->outputNamePtrs.empty())
        {
            errorMessage = "ONNX: missing I/O names";
            return false;
        }

        std::array<const char*, 1> inNames = { pimpl->inputNamePtrs[0] };
        std::array<const char*, 1> outNames = { pimpl->outputNamePtrs[0] };
        std::array<Ort::Value, 1> inputs = { std::move (inputTensor) };

        auto out = pimpl->session->Run (Ort::RunOptions { nullptr },
                                          inNames.data(), inputs.data(), inputs.size(),
                                          outNames.data(), outNames.size());
        if (out.empty() || ! out[0].IsTensor())
        {
            errorMessage = "ONNX: no tensor output";
            return false;
        }

        const float* outData = out[0].GetTensorData<float>();
        const auto oinfo = out[0].GetTensorTypeAndShapeInfo();
        const std::vector<int64_t> oShape = oinfo.GetShape();
        const int64_t oCount = oinfo.GetElementCount();

        if (oShape.size() == 2)
        {
            const int nClass = oShape[1] > 0 ? (int) oShape[1] : (oCount > 0 && C > 0 ? (int) (oCount / (int64_t) C) : 0);
            for (int c = 0; c < C; ++c)
            {
                int best = 0;
                float bestV = -1.0e30f;
                for (int k = 0; k < nClass; ++k)
                {
                    const size_t i = (size_t) c * (size_t) nClass + (size_t) k;
                    if (i < (size_t) oCount)
                    {
                        const float v = outData[i];
                        if (v > bestV) { bestV = v; best = k; }
                    }
                }
                rec.icaClassifierLabels[(size_t) c] = classIndexToString (best);
            }
        }
        else if (oShape.size() == 3)
        {
            const int nClass = oShape[2] > 0 ? (int) oShape[2] : 0;
            for (int c = 0; c < C; ++c)
            {
                int best = 0;
                float bestV = -1.0e30f;
                for (int k = 0; k < nClass; ++k)
                {
                    const size_t i = (size_t) c * (size_t) nClass + (size_t) k;
                    if (i < (size_t) oCount)
                    {
                        const float v = outData[i];
                        if (v > bestV) { bestV = v; best = k; }
                    }
                }
                rec.icaClassifierLabels[(size_t) c] = classIndexToString (best);
            }
        }
        else if (oShape.size() == 1)
        {
            int best = 0;
            float bestV = -1.0e30f;
            for (int k = 0; k < (int) oShape[0] && (int64_t) k < oCount; ++k)
            {
                const float v = outData[(size_t) k];
                if (v > bestV) { bestV = v; best = k; }
            }
            for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = classIndexToString (best);
        }
        else
        {
            errorMessage = "ONNX: adapt output shape in ICLabelClassifier for this model";
            for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = "?";
            return false;
        }

        errorMessage = {};
        return true;
    }
    catch (const Ort::Exception& e)
    {
        errorMessage = e.what();
        for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = "err";
        return false;
    }
    catch (const std::exception& e)
    {
        errorMessage = e.what();
        for (int c = 0; c < C; ++c) rec.icaClassifierLabels[(size_t) c] = "err";
        return false;
    }
#endif
}
