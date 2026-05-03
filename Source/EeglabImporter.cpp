#include "EeglabImporter.h"
#include "DebugLog.h"
#include "SignalStudioPython.h"
#include <cstdlib>

namespace
{
    juce::File resolveEeglabLoaderScript()
    {
        if (const char* env = std::getenv ("SIGNALSTUDIO_EEGLAB_SCRIPT"))
        {
            const juce::File f (juce::String::fromUTF8 (env));
            if (f.existsAsFile()) return f;
        }
#if JUCE_MAC || JUCE_IOS
        auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
        const juce::File bundled = exe.getParentDirectory().getParentDirectory()
            .getChildFile ("Resources/scripts/eeglab_loader.py");
        if (bundled.existsAsFile()) return bundled;
#endif
        juce::File fromProject = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                                     .getParentDirectory()
                                     .getParentDirectory()
                                     .getParentDirectory()
                                     .getParentDirectory()
                                     .getChildFile ("scripts")
                                     .getChildFile ("eeglab_loader.py");
        if (fromProject.existsAsFile()) return fromProject;

        const juce::File cwdScript = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/eeglab_loader.py");
        if (cwdScript.existsAsFile()) return cwdScript;

        return {};
    }
} // namespace

namespace EeglabImporter
{

bool loadSetFileToJson (const juce::File& setFile, juce::var& outParsedJson, juce::String& outErrorMessage)
{
    outParsedJson = juce::var();
    outErrorMessage.clear();

    const juce::File pythonScript = resolveEeglabLoaderScript();

    DBG_TO_FILE ("[EEGLAB importer] eeglab_loader.py: " << pythonScript.getFullPathName());

    if (! pythonScript.existsAsFile())
    {
        outErrorMessage = "Error: eeglab_loader.py not found (bundle Resources/scripts, projet scripts/, ou SIGNALSTUDIO_EEGLAB_SCRIPT).";
        DBG_TO_FILE ("ERROR (EeglabImporter): " << outErrorMessage);
        return false;
    }

    const juce::File pythonExeFile = SignalStudioPython::resolveInterpreter();
    juce::StringArray pyArgs;
    pyArgs.add (pythonExeFile.getFullPathName());
    pyArgs.add ("-u");
    pyArgs.add (pythonScript.getFullPathName());
    pyArgs.add (setFile.getFullPathName());

    juce::ChildProcess pythonProcess;
    if (! pythonProcess.start (pyArgs))
    {
        outErrorMessage = "EEGLAB: failed to start Python loader.";
        DBG_TO_FILE ("ERROR (EeglabImporter): " << outErrorMessage);
        return false;
    }

    juce::String pythonOutput = pythonProcess.readAllProcessOutput();
    int exitCode = pythonProcess.getExitCode();

    int logPathPos = pythonOutput.indexOf ("PYTHON_ERROR_LOG_PATH:");
    if (logPathPos != -1)
    {
        int endOfLinePos = pythonOutput.indexOf (logPathPos, "\n");
        if (endOfLinePos == -1)
            endOfLinePos = pythonOutput.length();
        juce::String pythonErrorLogPath = pythonOutput.substring (
            logPathPos + juce::String ("PYTHON_ERROR_LOG_PATH: ").length(), endOfLinePos).trim();
        DBG_TO_FILE ("PYTHON ERROR LOG PATH (EEGLAB): " << pythonErrorLogPath);
    }

    juce::StringArray pythonOutputLines;
    pythonOutputLines.addLines (pythonOutput.replace ("\r\n", "\n"));
    juce::String jsonString;

    for (const auto& line : pythonOutputLines)
    {
        if (line.startsWith ("DEBUG:"))
        {
            DBG_TO_FILE ("PYTHON DEBUG (EEGLAB): " << line);
        }
        else if (line.startsWith ("ERROR:"))
        {
            DBG_TO_FILE ("PYTHON ERROR (EEGLAB): " << line);
        }
        else if (! line.startsWith ("PYTHON_ERROR_LOG_PATH:"))
        {
            jsonString << line << "\n";
        }
    }

    jsonString = jsonString.trim();

    if (exitCode != 0 || jsonString.isEmpty())
    {
        outErrorMessage = "EEGLAB: Python loader failed"
                          + (exitCode != 0 ? juce::String (" (exit ") + juce::String (exitCode) + ")" : juce::String());
        DBG_TO_FILE ("ERROR (EeglabImporter): " << outErrorMessage << " rawLen=" << pythonOutput.length());
        return false;
    }

    juce::var preCheck = juce::JSON::parse (jsonString);
    juce::String pythonErrField = preCheck.getProperty ("error", "").toString();
    if (pythonErrField.isNotEmpty())
    {
        outErrorMessage = "EEGLAB: " + pythonErrField;
        DBG_TO_FILE ("ERROR (EeglabImporter): JSON error field: " << pythonErrField);
        return false;
    }

    outParsedJson = juce::JSON::parse (jsonString);
    if (! outParsedJson.isObject())
    {
        outErrorMessage = "EEGLAB: invalid JSON from Python.";
        DBG_TO_FILE ("ERROR (EeglabImporter): parsed JSON is not an object.");
        return false;
    }

    return true;
}

} // namespace EeglabImporter
