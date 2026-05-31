#include "EegImportFacade.h"
#include "CanonicalHdf5Importer.h"
#include "Hdf5AccessLock.h"
#include "PythonBridgeRunner.h"
#include "Tools/HDF5Serializer.h"
#include "DebugLog.h"
#include <highfive/H5File.hpp>
#include <cstdlib>

namespace
{
bool keepTempH5()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_KEEP_IMPORT_H5"))
        return env[0] == '1' || env[0] == 'y' || env[0] == 'Y';
    return false;
}

bool isStudioExportHdf5 (const juce::File& file)
{
    const Hdf5AccessLock::ScopedLock hdf5Lock;
    if (CanonicalHdf5Importer::isCanonicalImportFile (file))
        return false;
    try
    {
        HighFive::File h5 (file.getFullPathName().toStdString(), HighFive::File::ReadOnly);
        return h5.exist ("metadata") && h5.exist ("data");
    }
    catch (...)
    {
        return false;
    }
}
} // namespace

bool EegImportFacade::isHdf5Extension (const juce::String& extLower)
{
    return extLower == ".h5" || extLower == ".hdf5";
}

bool EegImportFacade::isSupportedSourceExtension (const juce::String& extLower)
{
    return extLower == ".csv"
        || extLower == ".xdf"
        || extLower == ".edf"
        || extLower == ".bdf"
        || extLower == ".vhdr"
        || extLower == ".eeg"
        || extLower == ".dat"
        || extLower == ".vmrk"
        || extLower == ".set"
        || extLower == ".fdt"
        || extLower == ".fif"
        || extLower == ".h5"
        || extLower == ".hdf5"
        || extLower == ".cnt"
        || extLower == ".gdf";
}

EegImportFacade::ImportResult EegImportFacade::importFileSync (const juce::File& source,
                                                                 const int fdtNbchan,
                                                                 const double fdtSrate)
{
    ImportResult out;
    if (! source.existsAsFile())
    {
        out.error = "File not found.";
        return out;
    }

    const juce::String ext = source.getFileExtension().toLowerCase();

    if (isHdf5Extension (ext))
    {
        if (CanonicalHdf5Importer::isCanonicalImportFile (source))
        {
            out.recording = CanonicalHdf5Importer::loadRecording (source, out.error);
            out.ok = out.recording != nullptr;
            return out;
        }

        if (isStudioExportHdf5 (source))
        {
            out.recording = std::make_unique<Recording>();
            out.recording->fileName = source.getFileName();
            out.recording->sourceFilePath = source.getFullPathName();
            if (HDF5Serializer::importRecording (*out.recording, source.getFullPathName().toStdString()))
            {
                out.recording->calculateHealthScores();
                out.ok = true;
                out.error.clear();
            }
            else
            {
                out.error = "Failed to import Signal Studio HDF5 export.";
                out.recording.reset();
            }
            return out;
        }

        out.error = "Unrecognized HDF5 format (expected Signal Studio export or import bridge file).";
        return out;
    }

    const juce::File tempOut = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                     .getChildFile ("signal_studio_import_" + juce::Uuid().toString() + ".h5");

    auto pyResult = PythonBridgeRunner::runConversion (source, tempOut, fdtNbchan, fdtSrate, nullptr);
    if (! pyResult.ok)
    {
        if (pyResult.errorCode == "OUT_OF_MEMORY")
            out.error = pyResult.errorMessage;
        else
            out.error = pyResult.errorMessage.isNotEmpty() ? pyResult.errorMessage
                                                           : ("Import failed: " + pyResult.errorCode);
        return out;
    }

    out.recording = CanonicalHdf5Importer::loadRecording (pyResult.hdf5Path, out.error);
    if (out.recording != nullptr)
    {
        if (out.recording->sourceFilePath.isEmpty())
            out.recording->sourceFilePath = source.getFullPathName();
        out.recording->fileName = source.getFileName();
        out.ok = true;
    }

    if (! keepTempH5() && pyResult.hdf5Path.existsAsFile())
        pyResult.hdf5Path.deleteFile();

    return out;
}

void EegImportFacade::importFileAsync (const juce::File& source,
                                       const int fdtNbchan,
                                       const double fdtSrate,
                                       ProgressCallback onProgress,
                                       CompleteCallback onComplete)
{
    juce::Thread::launch ([source, fdtNbchan, fdtSrate, onProgress, onComplete]()
    {
        auto dispatchProgress = [onProgress] (float p, const juce::String& stage)
        {
            if (! onProgress)
                return;
            juce::MessageManager::callAsync ([onProgress, p, stage]()
            {
                onProgress (p, stage);
            });
        };

        EegImportFacade facade;
        ImportResult result;

        if (isHdf5Extension (source.getFileExtension().toLowerCase()))
        {
            result = facade.importFileSync (source, fdtNbchan, fdtSrate);
        }
        else
        {
            const juce::File tempOut = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                           .getChildFile ("signal_studio_import_" + juce::Uuid().toString() + ".h5");

            auto pyResult = PythonBridgeRunner::runConversion (
                source, tempOut, fdtNbchan, fdtSrate,
                [&dispatchProgress] (float p, const juce::String& stage)
                {
                    dispatchProgress (p, stage);
                });

            if (! pyResult.ok)
            {
                result.error = (pyResult.errorCode == "OUT_OF_MEMORY" && pyResult.errorMessage.isNotEmpty())
                                   ? pyResult.errorMessage
                                   : (pyResult.errorMessage.isNotEmpty() ? pyResult.errorMessage
                                                                         : pyResult.errorCode);
            }
            else
            {
                result.recording = CanonicalHdf5Importer::loadRecording (pyResult.hdf5Path, result.error);
                if (result.recording != nullptr)
                {
                    if (result.recording->sourceFilePath.isEmpty())
                        result.recording->sourceFilePath = source.getFullPathName();
                    result.recording->fileName = source.getFileName();
                    result.ok = true;
                }
                if (! keepTempH5())
                    pyResult.hdf5Path.deleteFile();
            }
        }

        if (onComplete)
        {
            juce::MessageManager::callAsync ([onComplete, result = std::move (result)]() mutable
            {
                onComplete (std::move (result));
            });
        }
    });
}
