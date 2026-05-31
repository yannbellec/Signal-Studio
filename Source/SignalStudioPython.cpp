#include "SignalStudioPython.h"
#include <cstdlib>
#include <mutex>
#if JUCE_WINDOWS
 #include <stdlib.h>
#endif

namespace SignalStudioPython
{

namespace
{

juce::File interpreterFromMarkerFile (const juce::File& marker)
{
    if (! marker.existsAsFile())
        return {};

    const juce::File p (marker.loadFileAsString().trim());
    return p.existsAsFile() ? p : juce::File();
}

juce::File venvPythonInDirectory (const juce::File& venvRoot)
{
    if (! venvRoot.isDirectory())
        return {};

#if JUCE_WINDOWS
    const juce::File py = venvRoot.getChildFile ("Scripts/python.exe");
#else
    const juce::File py = venvRoot.getChildFile ("bin/python");
#endif
    return py.existsAsFile() ? py : juce::File();
}

juce::File bundledVenvPython()
{
#if JUCE_MAC || JUCE_IOS
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File contents = exe.getParentDirectory().getParentDirectory();
    if (const juce::File py = venvPythonInDirectory (contents.getChildFile ("Resources/signalstudio_venv"));
        py.existsAsFile())
        return py;
#elif JUCE_WINDOWS
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    if (const juce::File py = venvPythonInDirectory (exe.getParentDirectory().getChildFile ("Resources/signalstudio_venv"));
        py.existsAsFile())
        return py;
#elif JUCE_LINUX
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    if (const juce::File py = venvPythonInDirectory (exe.getParentDirectory().getChildFile ("Resources/signalstudio_venv"));
        py.existsAsFile())
        return py;
#endif
    return {};
}

juce::File devCheckoutVenvPython()
{
    if (const juce::File fromCwd = venvPythonInDirectory (
            juce::File::getCurrentWorkingDirectory().getChildFile ("third_party/signalstudio_venv"));
        fromCwd.existsAsFile())
        return fromCwd;

#if JUCE_MAC || JUCE_IOS || JUCE_LINUX
    juce::File dir = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    for (int depth = 0; depth < 12; ++depth)
    {
        if (const juce::File py = venvPythonInDirectory (dir.getChildFile ("third_party/signalstudio_venv"));
            py.existsAsFile())
            return py;
        if (dir.isRoot())
            break;
        dir = dir.getParentDirectory();
    }
#endif

    return {};
}

juce::File interpreterFromEnvVar (const char* name)
{
    if (name == nullptr)
        return {};
    if (const char* env = std::getenv (name))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
    return {};
}

juce::File resolveInterpreterImpl()
{
    // 1. Bundled app venv (Release .app / installed bundle) — always preferred over env overrides.
    if (const juce::File bundled = bundledVenvPython(); bundled.existsAsFile())
        return bundled;

    // 2. Dev checkout venv (running from build tree / project root).
    if (const juce::File devVenv = devCheckoutVenvPython(); devVenv.existsAsFile())
        return devVenv;

    // 3. Explicit dev overrides (only when no bundled/dev venv is present).
    if (const juce::File fromEnv = interpreterFromEnvVar ("SIGNALSTUDIO_PYTHON"); fromEnv.existsAsFile())
        return fromEnv;
    if (const juce::File fromIca = interpreterFromEnvVar ("SIGNALSTUDIO_ICA_PYTHON"); fromIca.existsAsFile())
        return fromIca;

    if (const juce::File fromCwdMarker = interpreterFromMarkerFile (
            juce::File::getCurrentWorkingDirectory().getChildFile ("third_party/signalstudio_python_executable.txt"));
        fromCwdMarker.existsAsFile())
        return fromCwdMarker;

#if JUCE_MAC || JUCE_IOS
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    if (const juce::File fromBundleMarker = interpreterFromMarkerFile (
            exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/signalstudio_python_executable.txt"));
        fromBundleMarker.existsAsFile())
        return fromBundleMarker;

    const juce::File projectRootMarker = exe.getParentDirectory()
                                             .getParentDirectory()
                                             .getParentDirectory()
                                             .getParentDirectory()
                                             .getChildFile ("third_party/signalstudio_python_executable.txt");
    if (const juce::File fromProjectMarker = interpreterFromMarkerFile (projectRootMarker);
        fromProjectMarker.existsAsFile())
        return fromProjectMarker;
#elif JUCE_WINDOWS || JUCE_LINUX
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    if (const juce::File fromBundleMarker = interpreterFromMarkerFile (
            exe.getParentDirectory().getChildFile ("Resources/signalstudio_python_executable.txt"));
        fromBundleMarker.existsAsFile())
        return fromBundleMarker;
#endif

    return {};
}

juce::File venvRootForPython (const juce::File& pythonExe)
{
    if (! pythonExe.existsAsFile())
        return {};

    const juce::File binDir = pythonExe.getParentDirectory();
    const juce::File venvRoot = binDir.getParentDirectory();
    if (venvRoot.getChildFile ("pyvenv.cfg").existsAsFile())
        return venvRoot;

    return {};
}

void setProcessEnv (const char* key, const juce::String& value)
{
#if JUCE_WINDOWS
    _putenv_s (key, value.toRawUTF8());
#else
    setenv (key, value.toRawUTF8(), 1);
#endif
}

juce::File resolveScriptsDirectoryImpl()
{
#if JUCE_MAC || JUCE_IOS
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File bundleScripts = exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/scripts");
    if (bundleScripts.isDirectory() && exe.getFullPathName().containsIgnoreCase (".app/"))
        return bundleScripts;

    if (bundleScripts.isDirectory())
        return bundleScripts;

    juce::File dir = exe.getParentDirectory();
    for (int depth = 0; depth < 12; ++depth)
    {
        const juce::File scripts = dir.getChildFile ("scripts");
        if (scripts.isDirectory())
            return scripts;
        if (dir.isRoot())
            break;
        dir = dir.getParentDirectory();
    }
#endif

    const juce::File cwdScripts = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts");
    if (cwdScripts.isDirectory())
        return cwdScripts;

    return {};
}

void prependScriptsDirToPythonPath (const juce::File& scriptsDir)
{
    if (! scriptsDir.isDirectory())
        return;

    const juce::String scriptsPath = scriptsDir.getFullPathName();
    juce::String pathValue = scriptsPath;

    if (const char* existing = std::getenv ("PYTHONPATH"))
    {
        const juce::String cur (existing);
        if (cur.isEmpty() || cur == scriptsPath)
            pathValue = scriptsPath;
        else if (cur.startsWith (scriptsPath + ":") || cur.startsWith (scriptsPath + ";")
                 || cur.contains (":" + scriptsPath) || cur.contains (";" + scriptsPath))
            pathValue = cur;
        else
        {
#if JUCE_WINDOWS
            pathValue = scriptsPath + ";" + cur;
#else
            pathValue = scriptsPath + ":" + cur;
#endif
        }
    }

    setProcessEnv ("PYTHONPATH", pathValue);
}

void applyEnvironmentForInterpreter (const juce::File& pythonExe)
{
    static std::mutex envMutex;
    static juce::String preparedForPath;

    const juce::String pathKey = pythonExe.getFullPathName();
    {
        const std::lock_guard<std::mutex> lock (envMutex);
        if (pathKey == preparedForPath)
            return;
        preparedForPath = pathKey;
    }

    if (std::getenv ("PYTHONHASHSEED") == nullptr)
        setProcessEnv ("PYTHONHASHSEED", "0");

    setProcessEnv ("PYTHONNOUSERSITE", "1");

    if (const juce::File venvRoot = venvRootForPython (pythonExe); venvRoot.isDirectory())
    {
        setProcessEnv ("VIRTUAL_ENV", venvRoot.getFullPathName());

        const juce::String binDir = pythonExe.getParentDirectory().getFullPathName();
        juce::String pathValue = binDir;
        if (const char* curPath = std::getenv ("PATH"))
        {
            const juce::String cur (curPath);
            if (! cur.startsWith (binDir))
            {
#if JUCE_WINDOWS
                pathValue += ";";
#else
                pathValue += ":";
#endif
                pathValue += cur;
            }
        }
        setProcessEnv ("PATH", pathValue);
    }

    prependScriptsDirToPythonPath (resolveScriptsDirectoryImpl());
}

} // namespace

juce::File resolveScriptsDirectory()
{
    return resolveScriptsDirectoryImpl();
}

juce::File resolveInterpreter()
{
    const juce::File py = resolveInterpreterImpl();
    if (py.existsAsFile())
        applyEnvironmentForInterpreter (py);
    return py;
}

bool hasConfiguredInterpreter()
{
    return resolveInterpreter().existsAsFile();
}

juce::String missingInterpreterHelpText()
{
    return "Python Signal Studio non configur\u00e9.\n\n"
           "Depuis la racine du projet, ex\u00e9cutez :\n"
           "  bash scripts/install_signalstudio_python.sh\n\n"
           "Puis recompilez l\u2019application (le build copie third_party/signalstudio_venv "
           "dans le bundle).";
}

void ensureDeterministicPythonHashSeed()
{
    if (const juce::File py = resolveInterpreter(); py.existsAsFile())
        applyEnvironmentForInterpreter (py);
    else if (std::getenv ("PYTHONHASHSEED") == nullptr)
        setProcessEnv ("PYTHONHASHSEED", "0");
}

} // namespace SignalStudioPython
