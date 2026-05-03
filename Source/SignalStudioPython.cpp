#include "SignalStudioPython.h"
#include <cstdlib>

namespace SignalStudioPython
{

static juce::File interpreterFromMarkerFile (const juce::File& marker)
{
    if (! marker.existsAsFile())
        return {};
    const juce::File p (marker.loadFileAsString().trim());
    return p.existsAsFile() ? p : juce::File();
}

juce::File resolveInterpreter()
{
    if (const char* icaPy = std::getenv ("SIGNALSTUDIO_ICA_PYTHON"))
    {
        const juce::File f (juce::String::fromUTF8 (icaPy));
        if (f.existsAsFile()) return f;
    }
    if (const char* env = std::getenv ("SIGNALSTUDIO_PYTHON"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile()) return f;
    }

    if (const juce::File fromCwd = interpreterFromMarkerFile (
            juce::File::getCurrentWorkingDirectory().getChildFile ("third_party/signalstudio_python_executable.txt"));
        fromCwd.existsAsFile())
        return fromCwd;

#if JUCE_MAC || JUCE_IOS
    auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    if (const juce::File fromBundle = interpreterFromMarkerFile (
            exe.getParentDirectory().getParentDirectory().getChildFile ("Resources/signalstudio_python_executable.txt"));
        fromBundle.existsAsFile())
        return fromBundle;

    const juce::File projectRootMarker = exe.getParentDirectory()
                                             .getParentDirectory()
                                             .getParentDirectory()
                                             .getParentDirectory()
                                             .getChildFile ("third_party/signalstudio_python_executable.txt");
    if (const juce::File fromProject = interpreterFromMarkerFile (projectRootMarker); fromProject.existsAsFile())
        return fromProject;
#endif

#if JUCE_MAC || JUCE_IOS
    const juce::File brewArm ("/opt/homebrew/bin/python3");
    if (brewArm.existsAsFile()) return brewArm;
    const juce::File brewIntel ("/usr/local/bin/python3");
    if (brewIntel.existsAsFile()) return brewIntel;
#endif

    const juce::File clt ("/Library/Developer/CommandLineTools/usr/bin/python3");
    if (clt.existsAsFile()) return clt;

#if JUCE_WINDOWS
    return juce::File ("python");
#else
    return juce::File ("/usr/bin/python3");
#endif
}

} // namespace SignalStudioPython
