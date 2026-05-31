#include "PythonBridgeRunner.h"
#include "SignalStudioPython.h"
#include "DebugLog.h"
#include <cstdlib>

namespace
{
/** macOS/Linux OOM killer typically exits with 128 + SIGKILL(9) = 137. */
bool isLikelyOomProcessExit (int exitCode)
{
    return exitCode == 137 || exitCode == -9 || exitCode == 9;
}

bool accumulatedSuggestsOom (const juce::String& accumulated)
{
    return accumulated.containsIgnoreCase ("OUT_OF_MEMORY")
        || accumulated.containsIgnoreCase ("MemoryError")
        || accumulated.containsIgnoreCase ("Cannot allocate memory")
        || accumulated.containsIgnoreCase ("Unable to allocate");
}

juce::String outOfMemoryUserMessage()
{
    return "Ce fichier est trop volumineux pour la mémoire vive de votre ordinateur. "
           "Fermez d'autres applications ou importez un fichier plus court / découpé.";
}

void applyFailureFromExitAndOutput (PythonBridgeRunner::RunResult& result,
                                    int exitCode,
                                    const juce::String& accumulated)
{
    if (result.errorCode == "OUT_OF_MEMORY" || isLikelyOomProcessExit (exitCode)
        || accumulatedSuggestsOom (accumulated))
    {
        result.ok = false;
        result.errorCode = "OUT_OF_MEMORY";
        result.errorMessage = outOfMemoryUserMessage();
        return;
    }

    if (! result.ok && result.errorMessage.isEmpty())
    {
        result.errorCode = result.errorCode.isEmpty() ? "IMPORT_FAILED" : result.errorCode;
        result.errorMessage = "Échec de l'import Python (code de sortie " + juce::String (exitCode) + ").";
    }
}

juce::File resolveScriptFromEnv()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_UNIVERSAL_EEG_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    return {};
}

void parseNdjsonLine (const juce::String& line,
                      PythonBridgeRunner::RunResult& result,
                      std::function<void (float, const juce::String&)> onProgress)
{
    if (line.trim().isEmpty())
        return;

    juce::var parsed = juce::JSON::parse (line);
    if (! parsed.isObject())
        return;

    const juce::String type = parsed.getProperty ("type", "").toString();

    if (type == "progress")
    {
        const float pct = (float) (double) parsed.getProperty ("percent", 0.0);
        const juce::String stage = parsed.getProperty ("stage", "").toString();
        if (onProgress)
            onProgress (pct, stage);
        return;
    }

    if (type == "error")
    {
        result.ok = false;
        result.errorCode = parsed.getProperty ("code", "IMPORT_FAILED").toString();
        result.errorMessage = parsed.getProperty ("message", "Unknown error").toString();
        return;
    }

    if (type == "done")
    {
        result.ok = true;
        result.hdf5Path = juce::File (parsed.getProperty ("hdf5_path", "").toString());
        result.nChannels = (int) parsed.getProperty ("n_channels", 0);
        result.nSamples = (int) parsed.getProperty ("n_samples", 0);
        result.sampleRate = (double) parsed.getProperty ("sample_rate", 0.0);
    }
}
} // namespace

namespace PythonBridgeRunner
{

juce::File resolveUniversalLoaderScript()
{
    if (const auto fromEnv = resolveScriptFromEnv(); fromEnv.existsAsFile())
        return fromEnv;

#if JUCE_MAC || JUCE_IOS
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                    .getChildFile ("Resources/scripts/universal_eeg_loader.py");
    if (bundled.existsAsFile())
        return bundled;
#endif

    juce::File fromProject = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                                 .getParentDirectory()
                                 .getParentDirectory()
                                 .getParentDirectory()
                                 .getParentDirectory()
                                 .getChildFile ("scripts")
                                 .getChildFile ("universal_eeg_loader.py");
    if (fromProject.existsAsFile())
        return fromProject;

    const juce::File cwdScript = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/universal_eeg_loader.py");
    if (cwdScript.existsAsFile())
        return cwdScript;

    return {};
}

RunResult runConversion (const juce::File& sourceFile,
                         const juce::File& optionalOutputH5,
                         const int fdtNbchan,
                         const double fdtSrate,
                         std::function<void (float, const juce::String&)> onProgress)
{
    RunResult result;

    const juce::File script = resolveUniversalLoaderScript();
    if (! script.existsAsFile())
    {
        result.errorCode = "SCRIPT_NOT_FOUND";
        result.errorMessage = "universal_eeg_loader.py not found (bundle Resources/scripts or SIGNALSTUDIO_UNIVERSAL_EEG_SCRIPT).";
        return result;
    }

    const juce::File pyExe = SignalStudioPython::resolveInterpreter();
    if (! pyExe.existsAsFile())
    {
        result.errorCode = "PYTHON_NOT_FOUND";
        result.errorMessage = SignalStudioPython::missingInterpreterHelpText();
        return result;
    }

    juce::StringArray args;
    args.add (pyExe.getFullPathName());
    args.add ("-u");
    args.add (script.getFullPathName());
    args.add (sourceFile.getFullPathName());
    if (optionalOutputH5.getFullPathName().isNotEmpty())
    {
        args.add ("--output");
        args.add (optionalOutputH5.getFullPathName());
    }
    if (fdtNbchan > 0)
    {
        args.add ("--nbchan");
        args.add (juce::String (fdtNbchan));
    }
    if (fdtSrate > 0.0)
    {
        args.add ("--srate");
        args.add (juce::String (fdtSrate, 8));
    }

    DBG_TO_FILE ("[EegImport] Python: " << args.joinIntoString (" "));

    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        result.errorCode = "PROCESS_START_FAILED";
        result.errorMessage = "Failed to start universal_eeg_loader.py.";
        return result;
    }

    juce::String accumulated;
    char buf[8192];
    const int pollMs = 50;
    while (proc.isRunning())
    {
        const int n = proc.readProcessOutput (buf, (int) sizeof (buf));
        if (n > 0)
            accumulated += juce::String::fromUTF8 (buf, n);
        juce::Thread::sleep (pollMs);
    }

    for (;;)
    {
        const int n = proc.readProcessOutput (buf, (int) sizeof (buf));
        if (n <= 0)
            break;
        accumulated += juce::String::fromUTF8 (buf, n);
    }
    const int exitCode = proc.getExitCode();

    juce::StringArray lines;
    lines.addLines (accumulated.replace ("\r\n", "\n"));
    for (const auto& line : lines)
    {
        if (line.startsWithIgnoreCase ("DEBUG:"))
        {
            DBG_TO_FILE ("[EegImport Py] " << line);
        }
        else
        {
            parseNdjsonLine (line, result, onProgress);
        }
    }

    if (! result.ok || exitCode != 0)
    {
        if (result.ok && exitCode != 0)
            result.ok = false;
        applyFailureFromExitAndOutput (result, exitCode, accumulated);
        return result;
    }

    if (! result.hdf5Path.existsAsFile())
    {
        result.ok = false;
        result.errorCode = "HDF5_MISSING";
        result.errorMessage = "Loader finished but HDF5 output file is missing.";
    }

    return result;
}

} // namespace PythonBridgeRunner
