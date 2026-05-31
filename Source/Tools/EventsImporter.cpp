#include "EventsImporter.h"
#include "HDF5Serializer.h"
#include "DebugLog.h"
#include "SignalStudioPython.h"
#include <cstring>
#include <cstdlib>

namespace EventsImporter
{
void finalizeImportResult (Result& result);
}

namespace
{
juce::File resolveEventsLoaderScript()
{
    if (const char* env = std::getenv ("SIGNALSTUDIO_EVENTS_SCRIPT"))
    {
        const juce::File f (juce::String::fromUTF8 (env));
        if (f.existsAsFile())
            return f;
    }
#if JUCE_MAC || JUCE_IOS
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    const juce::File bundled = exe.getParentDirectory().getParentDirectory()
                                   .getChildFile ("Resources/scripts/events_loader.py");
    if (bundled.existsAsFile())
        return bundled;
#endif
    const juce::File fromProject = juce::File::getSpecialLocation (juce::File::currentApplicationFile)
                                       .getParentDirectory()
                                       .getParentDirectory()
                                       .getParentDirectory()
                                       .getParentDirectory()
                                       .getChildFile ("scripts")
                                       .getChildFile ("events_loader.py");
    if (fromProject.existsAsFile())
        return fromProject;

    const juce::File cwdScript = juce::File::getCurrentWorkingDirectory().getChildFile ("scripts/events_loader.py");
    if (cwdScript.existsAsFile())
        return cwdScript;

    return {};
}

bool extensionNeedsPython (const juce::String& extLower)
{
    return extLower == ".edf" || extLower == ".bdf" || extLower == ".set" || extLower == ".xdf"
           || extLower == ".fif" || extLower == ".mat";
}

bool isDataOnlyExtension (const juce::String& extLower)
{
    return extLower == ".eeg" || extLower == ".dat" || extLower == ".fdt";
}

juce::String readTextFileWithEncoding (const juce::File& file)
{
    juce::MemoryBlock mb;
    if (! file.loadFileAsData (mb) || mb.getSize() == 0)
        return {};

    const char* data = static_cast<const char*> (mb.getData());
    const size_t size = mb.getSize();
    size_t start = 0;
    if (size >= 3 && (uint8_t) data[0] == 0xef && (uint8_t) data[1] == 0xbb && (uint8_t) data[2] == 0xbf)
        start = 3;

    const int utf8Len = (int) (size - start);
    if (utf8Len > 0 && juce::CharPointer_UTF8::isValidString (data + start, utf8Len))
        return juce::String::fromUTF8 (data + start, utf8Len);

    juce::String out;
    out.preallocateBytes ((int) (size - start));
    for (size_t i = start; i < size; ++i)
    {
        const auto byte = (uint8_t) data[i];
        if (byte == '\r')
            continue;
        out += juce::String::charToString ((juce::juce_wchar) byte);
    }
    return out;
}

juce::StringArray readTextFileLines (const juce::File& file)
{
    juce::StringArray lines;
    lines.addLines (readTextFileWithEncoding (file).replace ("\r\n", "\n"));
    return lines;
}

juce::String cleanTextString (juce::String text, bool emptyFallbackToEvent)
{
    text = text.trim();
    if (text.isNotEmpty() && text[0] == 0xfeff)
        text = text.substring (1).trim();

    juce::String cleaned;
    cleaned.preallocateBytes (text.length() * 2);

    for (auto c : text)
    {
        const int code = (int) c;
        if (code < 32 && c != '\t')
            continue;
        if (code == 0xfffd)
            continue;
        if (code >= 0xd800 && code <= 0xdfff)
            continue;
        cleaned += juce::String::charToString (c);
    }

    cleaned = cleaned.trim();
    while (cleaned.contains ("  "))
        cleaned = cleaned.replace ("  ", " ");

    if (cleaned.isEmpty())
        return emptyFallbackToEvent ? juce::String ("event") : juce::String();

    return cleaned;
}

std::vector<Recording::Marker> parseMarkersFromJson (const juce::var& root)
{
    std::vector<Recording::Marker> out;
    const auto* arr = root.getProperty ("markers", juce::var()).getArray();
    if (arr == nullptr)
        return out;

    for (const auto& item : *arr)
    {
        if (! item.isObject())
            continue;
        Recording::Marker m;
        m.time = (double) item.getProperty ("time", 0.0);
        m.text = item.getProperty ("text", juce::String()).toString().trim();
        if (m.text.isEmpty())
            m.text = "event";
        if (m.time >= 0.0)
            out.push_back (std::move (m));
    }
    return out;
}

EventsImporter::Result runPythonEventsLoader (const juce::File& file, double sampleRate, double duration)
{
    EventsImporter::Result result;
    const juce::File script = resolveEventsLoaderScript();
    if (! script.existsAsFile())
    {
        result.error = "events_loader.py not found.";
        return result;
    }

    const juce::File py = SignalStudioPython::resolveInterpreter();
    juce::StringArray args;
    args.add (py.getFullPathName());
    args.add ("-u");
    args.add (script.getFullPathName());
    args.add (file.getFullPathName());
    args.add (juce::String (sampleRate, 6));
    args.add (juce::String (duration, 6));

    juce::ChildProcess proc;
    if (! proc.start (args))
    {
        result.error = "Failed to start Python events_loader.";
        return result;
    }

    const juce::String output = proc.readAllProcessOutput();
    const int exitCode = proc.getExitCode();

    juce::String jsonString;
    juce::StringArray lines;
    lines.addLines (output.replace ("\r\n", "\n"));
    for (const auto& line : lines)
    {
        if (line.startsWith ("DEBUG:") || line.startsWith ("ERROR:")
            || line.startsWith ("PYTHON_ERROR_LOG_PATH:"))
            continue;
        jsonString << line << "\n";
    }
    jsonString = jsonString.trim();

    if (exitCode != 0 || jsonString.isEmpty())
    {
        result.error = "events_loader failed"
                       + (exitCode != 0 ? juce::String (" (exit ") + juce::String (exitCode) + ")" : juce::String());
        DBG_TO_FILE ("[EventsImporter] " << result.error << " file=" << file.getFullPathName());
        return result;
    }

    const juce::var parsed = juce::JSON::parse (jsonString);
    const juce::String errField = parsed.getProperty ("error", "").toString();
    if (errField.isNotEmpty())
    {
        result.error = errField;
        return result;
    }

    result.markers = parseMarkersFromJson (parsed);
    result.source = parsed.getProperty ("source", "").toString();
    EventsImporter::finalizeImportResult (result);
    return result;
}

juce::File resolveBrainVisionVmrk (const juce::File& vhdrOrVmrk)
{
    if (vhdrOrVmrk.getFileExtension().equalsIgnoreCase (".vmrk"))
        return vhdrOrVmrk;

    if (! vhdrOrVmrk.getFileExtension().equalsIgnoreCase (".vhdr"))
        return {};

    juce::String markerFileName;
    juce::StringArray lines;
    vhdrOrVmrk.readLines (lines);
    for (auto line : lines)
    {
        line = line.trim();
        if (line.startsWithIgnoreCase ("MarkerFile"))
        {
            markerFileName = line.fromFirstOccurrenceOf ("=", false, false).trim();
            break;
        }
    }
    if (markerFileName.isEmpty())
        return vhdrOrVmrk.withFileExtension (".vmrk");

    auto vmrk = vhdrOrVmrk.getSiblingFile (markerFileName);
    if (! vmrk.existsAsFile() && ! markerFileName.endsWithIgnoreCase (".txt"))
        vmrk = vhdrOrVmrk.getSiblingFile (markerFileName + ".txt");
    return vmrk;
}

bool fileNameEndsWithEdfEvent (const juce::File& file)
{
    return file.getFileName().toLowerCase().endsWith (".edf.event");
}

juce::File physioNetEdfEventSidecarForEdf (const juce::File& edfFile)
{
    if (! edfFile.existsAsFile())
        return {};

    if (! edfFile.getFileExtension().equalsIgnoreCase (".edf"))
        return {};

    const juce::File sidecar (edfFile.getFullPathName() + ".event");
    return sidecar.existsAsFile() ? sidecar : juce::File();
}

} // namespace

namespace EventsImporter
{

juce::String markerFileExtensionLower (const juce::File& file)
{
    if (fileNameEndsWithEdfEvent (file))
        return ".edf.event";

    return file.getFileExtension().toLowerCase();
}

juce::File physioNetEdfEventSidecarForEdf (const juce::File& edfFile)
{
    return ::physioNetEdfEventSidecarForEdf (edfFile);
}

Result importPhysioNetEdfEventMarkers (const juce::File& edfEventFile)
{
    Result result;
    if (! edfEventFile.existsAsFile())
    {
        result.error = "File not found.";
        return result;
    }

    if (! fileNameEndsWithEdfEvent (edfEventFile))
    {
        result.error = "Not a PhysioNet .edf.event file.";
        return result;
    }

    juce::MemoryBlock mb;
    if (! edfEventFile.loadFileAsData (mb) || mb.getSize() == 0)
    {
        result.error = "Cannot read .edf.event file.";
        return result;
    }

    const auto* bytes = static_cast<const char*> (mb.getData());
    const size_t n = mb.getSize();
    double t = 0.0;

    for (size_t i = 0; i + 14 < n; ++i)
    {
        if (bytes[i] != 'T')
            continue;

        const char code = bytes[i + 1];
        if (code < '0' || code > '2')
            continue;

        if (std::memcmp (bytes + i + 2, " duration: ", 11) != 0)
            continue;

        size_t j = i + 13;
        while (j < n && (bytes[j] == ' ' || bytes[j] == '\t'))
            ++j;

        const size_t numStart = j;
        while (j < n)
        {
            const char c = bytes[j];
            if ((c >= '0' && c <= '9') || c == '.')
            {
                ++j;
                continue;
            }
            break;
        }

        if (j == numStart)
            continue;

        const double dur = juce::String::fromUTF8 (bytes + (int) numStart, (int) (j - numStart)).getDoubleValue();
        if (dur <= 0.0)
            continue;

        result.markers.push_back ({ t, juce::String ("T") + juce::String::charToString ((juce::juce_wchar) code) });
        t += dur;
    }

    result.source = "physionet_edf_event";
    finalizeImportResult (result);
    return result;
}

juce::String sanitizeMarkerText (const juce::String& text)
{
    return cleanTextString (text, true);
}

juce::String sanitizeUiText (const juce::String& text)
{
    const auto cleaned = cleanTextString (text, false);
    return cleaned.isEmpty() ? juce::String ("—") : cleaned;
}

void finalizeImportResult (Result& result)
{
    if (! result.ok())
        return;

    for (auto& m : result.markers)
        m.text = sanitizeMarkerText (m.text);
}

Result importBrainVisionMarkers (const juce::File& vhdrOrVmrkFile, double sampleRateHz)
{
    Result result;
    const juce::File vmrk = resolveBrainVisionVmrk (vhdrOrVmrkFile);
    if (! vmrk.existsAsFile())
    {
        result.error = "BrainVision .vmrk not found.";
        return result;
    }

    if (sampleRateHz <= 0.0)
        sampleRateHz = 250.0;

    const juce::StringArray mLines = readTextFileLines (vmrk);
    for (auto ml : mLines)
    {
        juce::String m = ml.trim();
        if (! m.startsWithIgnoreCase ("Mk"))
            continue;
        const juce::String info = m.fromFirstOccurrenceOf ("=", false, false);
        const juce::StringArray tokens = juce::StringArray::fromTokens (info, ",", "");
        if (tokens.size() < 3)
            continue;
        const int pos = tokens[2].getIntValue();
        juce::String label = sanitizeMarkerText (tokens[1].trim());
        const juce::String markerType = sanitizeMarkerText (tokens[0].trim());
        if ((label.isEmpty() || label == "event") && markerType.isNotEmpty() && markerType != "event")
            label = markerType;
        if (label.isEmpty())
            label = "Mk";
        result.markers.push_back ({ (double) pos / sampleRateHz, label });
    }

    result.source = "brainvision_vmrk";
    finalizeImportResult (result);
    return result;
}

Result importCsvMarkers (const juce::File& csvFile, double sampleRateHint)
{
    Result result;
    const juce::StringArray fileLines = readTextFileLines (csvFile);
    if (fileLines.isEmpty())
    {
        result.error = "Cannot open CSV.";
        return result;
    }

    int lineIndex = 0;
    const juce::String headerLine = fileLines[lineIndex++];
    const juce::StringArray headers = juce::StringArray::fromTokens (headerLine, ",;", "");
    int markerColumnIndex = -1;
    int timeColumnIndex = -1;
    for (int k = 0; k < headers.size(); ++k)
    {
        const juce::String h = headers[k].trim().toLowerCase();
        if (h.contains ("marker") || h.contains ("trigger") || h.contains ("event") || h.contains ("status"))
            markerColumnIndex = k;
        else if (h.contains ("time") || h.contains ("sec") || h.contains ("timestamp"))
            if (timeColumnIndex < 0)
                timeColumnIndex = k;
    }

    if (markerColumnIndex < 0)
    {
        result.error = "No marker/trigger/event column in CSV.";
        return result;
    }

    double sampleRate = sampleRateHint > 0.0 ? sampleRateHint : 250.0;
    int samplesLoaded = 0;
    float lastMarkerValue = 0.0f;
    double t0 = 0.0, t1 = 0.0;
    bool sampleRateInferred = sampleRateHint > 0.0;

    while (lineIndex < fileLines.size())
    {
        const juce::String line = fileLines[lineIndex++];
        if (line.isEmpty())
            continue;
        const juce::StringArray values = juce::StringArray::fromTokens (line, ",;", "");
        if (values.size() <= markerColumnIndex)
            continue;

        if (timeColumnIndex >= 0 && timeColumnIndex < values.size())
        {
            const double t = values[timeColumnIndex].trim().getDoubleValue();
            if (samplesLoaded == 0)
                t0 = t;
            else if (samplesLoaded == 1 && ! sampleRateInferred)
            {
                t1 = t;
                const double dt = t1 - t0;
                if (dt > 0.0)
                {
                    sampleRate = 1.0 / dt;
                    sampleRateInferred = true;
                }
            }
        }

        const float markerVal = values[markerColumnIndex].trim().getFloatValue();
        if (markerVal != 0.0f && markerVal != lastMarkerValue)
        {
            const double timeSec = (timeColumnIndex >= 0 && timeColumnIndex < values.size())
                                       ? values[timeColumnIndex].trim().getDoubleValue()
                                       : (double) samplesLoaded / sampleRate;
            result.markers.push_back ({ timeSec, "EVT: " + juce::String (markerVal, 0) });
        }
        lastMarkerValue = markerVal;
        ++samplesLoaded;
    }

    result.source = "csv_column";
    finalizeImportResult (result);
    return result;
}

Result importHdf5Markers (const juce::File& hdf5File)
{
    Result result;
    if (! HDF5Serializer::importMarkersOnly (result.markers, hdf5File.getFullPathName().toStdString()))
    {
        result.error = "HDF5 markers read failed.";
        return result;
    }
    result.source = "hdf5";
    finalizeImportResult (result);
    return result;
}

namespace
{
int findTableColumn (const juce::StringArray& headers, const juce::StringArray& names)
{
    for (int k = 0; k < headers.size(); ++k)
    {
        const juce::String h = headers[k].trim().toLowerCase();
        for (const auto& n : names)
            if (h == n || h.contains (n))
                return k;
    }
    return -1;
}

bool looksLikeSampleIndexColumn (const juce::StringArray& values, int col)
{
    if (col < 0)
        return false;
    int nHigh = 0;
    int n = 0;
    for (const auto& line : values)
    {
        juce::StringArray row = juce::StringArray::fromTokens (line, ",;\t", "");
        if (col >= row.size())
            continue;
        const double v = row[col].trim().getDoubleValue();
        ++n;
        if (v > 500.0)
            ++nHigh;
    }
    return n > 2 && nHigh > n / 2;
}
} // namespace

Result importTableMarkers (const juce::File& tableFile, double sampleRateHint)
{
    Result result;
    juce::StringArray allLines;
    for (auto line : readTextFileLines (tableFile))
    {
        line = line.trim();
        if (line.isEmpty() || line.startsWithChar ('#'))
            continue;
        allLines.add (line);
    }

    if (allLines.isEmpty())
    {
        result.error = "Table file is empty.";
        return result;
    }

    const juce::StringArray headers = juce::StringArray::fromTokens (allLines[0], ",;\t", "");
    juce::StringArray onsetNames;
    onsetNames.addTokens ("onset,time,latency,timestamp,t,seconds,sec", ",", "");
    juce::StringArray typeNames;
    typeNames.addTokens ("trial_type,type,event,label,description,value,code,name", ",", "");
    juce::StringArray sampleNames;
    sampleNames.addTokens ("sample,samples,point,index", ",", "");
    const int onsetCol = findTableColumn (headers, onsetNames);
    const int typeCol = findTableColumn (headers, typeNames);
    const int sampleCol = findTableColumn (headers, sampleNames);

    const int dataStart = (onsetCol >= 0 || typeCol >= 0 || sampleCol >= 0) ? 1 : 0;
    const double sampleRate = sampleRateHint > 0.0 ? sampleRateHint : 250.0;

    if (onsetCol < 0 && sampleCol < 0 && dataStart == 1)
    {
        result.error = "No onset/time or sample column in table (expected BIDS events.tsv or similar).";
        return result;
    }

    if (dataStart == 0 && headers.size() >= 2)
    {
        for (int row = 0; row < allLines.size(); ++row)
        {
            const juce::StringArray cols = juce::StringArray::fromTokens (allLines[row], ",;\t", "");
            if (cols.size() < 2)
                continue;
            const double t = cols[0].trim().getDoubleValue();
            juce::String text = cols[1].trim();
            if (text.isEmpty())
                text = "event";
            if (t >= 0.0)
                result.markers.push_back ({ t, text });
        }
        if (! result.markers.empty())
        {
            result.source = "table_2col";
            finalizeImportResult (result);
            return result;
        }
    }

    juce::StringArray dataOnly;
    for (int i = dataStart; i < allLines.size(); ++i)
        dataOnly.add (allLines[i]);

    const bool onsetIsSamples = onsetCol >= 0 && looksLikeSampleIndexColumn (dataOnly, onsetCol);

    for (int i = 0; i < dataOnly.size(); ++i)
    {
        const juce::StringArray cols = juce::StringArray::fromTokens (dataOnly[i], ",;\t", "");
        if (cols.isEmpty())
            continue;

        double t = 0.0;
        if (onsetCol >= 0 && onsetCol < cols.size())
        {
            t = cols[onsetCol].trim().getDoubleValue();
            if (onsetIsSamples && sampleRate > 0.0)
                t /= sampleRate;
        }
        else if (sampleCol >= 0 && sampleCol < cols.size())
        {
            t = cols[sampleCol].trim().getDoubleValue() / sampleRate;
        }
        else
            continue;

        juce::String text = "event";
        if (typeCol >= 0 && typeCol < cols.size())
            text = cols[typeCol].trim();
        if (text.isEmpty())
            text = "event";

        result.markers.push_back ({ t, text });
    }

    if (result.markers.empty() && dataStart == 1)
        return importCsvMarkers (tableFile, sampleRateHint);

    if (result.markers.empty())
        result.error = "No event rows parsed from table.";
    else
        result.source = "table_bids";
    finalizeImportResult (result);
    return result;
}

Result importJsonMarkers (const juce::File& jsonFile)
{
    Result result;
    const juce::var root = juce::JSON::parse (readTextFileWithEncoding (jsonFile));
    if (root.isVoid())
    {
        result.error = "Invalid JSON.";
        return result;
    }

    const auto* arr = root.getArray();
    if (arr != nullptr)
    {
        for (const auto& item : *arr)
        {
            if (! item.isObject())
                continue;
            const double t = (double) item.getProperty ("time",
                                                           item.getProperty ("onset", item.getProperty ("latency", 0.0)));
            juce::String text = item.getProperty ("text",
                                                  item.getProperty ("trial_type",
                                                                    item.getProperty ("label",
                                                                                      item.getProperty ("type", "event")))).toString().trim();
            if (text.isEmpty())
                text = "event";
            if (t >= 0.0)
                result.markers.push_back ({ t, text });
        }
    }
    else if (auto* obj = root.getDynamicObject())
    {
        if (auto* markersArr = obj->getProperty ("markers").getArray())
        {
            for (const auto& item : *markersArr)
            {
                if (! item.isObject())
                    continue;
                const double t = (double) item.getProperty ("time", item.getProperty ("onset", 0.0));
                juce::String text = item.getProperty ("text", item.getProperty ("label", "event")).toString().trim();
                if (text.isEmpty())
                    text = "event";
                result.markers.push_back ({ t, text });
            }
        }
    }

    if (result.markers.empty())
        result.error = "No markers array in JSON.";
    else
        result.source = "json";
    finalizeImportResult (result);
    return result;
}

Result importTextMarkers (const juce::File& textFile, double sampleRateHint)
{
    Result result;
    const juce::StringArray lines = readTextFileLines (textFile);
    const double sampleRate = sampleRateHint > 0.0 ? sampleRateHint : 250.0;

    for (auto line : lines)
    {
        line = line.trim();
        if (line.isEmpty() || line.startsWithChar ('#'))
            continue;

        juce::StringArray parts = juce::StringArray::fromTokens (line, " \t", "");
        if (parts.size() < 1)
            continue;

        double t = parts[0].getDoubleValue();
        juce::String text = parts.size() > 1 ? parts[1].trim() : "event";
        for (int i = 2; i < parts.size(); ++i)
            text << " " << parts[i].trim();

        if (t > 1e6 && sampleRate > 0.0)
            t /= sampleRate;

        if (text.isEmpty())
            text = "event";
        result.markers.push_back ({ t, text });
    }

    if (result.markers.empty())
        result.error = "No events in text file.";
    else
        result.source = "text";
    finalizeImportResult (result);
    return result;
}

juce::String supportedExternalFormatsDescription()
{
    return "BrainVision (.vmrk, .vhdr), BIDS/CSV/TSV tables (onset + label), "
           "JSON, plain text, HDF5, PhysioNet (.edf.event), EDF/BDF, EEGLAB (.set), XDF, FIFF (.fif), MATLAB (.mat)";
}

juce::String externalMarkerFileChooserWildcard()
{
    return "*.vmrk;*.vhdr;*.csv;*.tsv;*.txt;*.json;*.log;*.edf.event;*.edf;*.bdf;*.set;*.xdf;*.h5;*.hdf5;*.fif;*.mat";
}

bool isSupportedExternalMarkerExtension (const juce::String& extLower)
{
    return extLower == ".vmrk" || extLower == ".vhdr" || extLower == ".csv" || extLower == ".tsv"
           || extLower == ".txt" || extLower == ".json" || extLower == ".log" || extLower == ".edf.event"
           || extLower == ".edf" || extLower == ".bdf" || extLower == ".set" || extLower == ".xdf"
           || extLower == ".h5" || extLower == ".hdf5" || extLower == ".fif" || extLower == ".mat";
}

namespace
{
void mergePhysioNetSidecarIfRicher (EventsImporter::Result& result, const juce::File& edfFile)
{
    const juce::File sidecar = EventsImporter::physioNetEdfEventSidecarForEdf (edfFile);
    if (! sidecar.existsAsFile())
        return;

    auto sidecarResult = EventsImporter::importPhysioNetEdfEventMarkers (sidecar);
    if (! sidecarResult.ok() || sidecarResult.markers.empty())
        return;

    const size_t nEdf = result.markers.size();
    const size_t nSidecar = sidecarResult.markers.size();
    if (nSidecar > nEdf || (nEdf <= 1 && nSidecar > 0))
    {
        result.markers = std::move (sidecarResult.markers);
        result.source = sidecarResult.source;
    }
}
} // namespace

Result importFromEegCompanionFile (const juce::File& file, double sampleRateHint, double totalDurationHint)
{
    Result result;
    if (! file.existsAsFile())
    {
        result.error = "File not found.";
        return result;
    }

    const juce::String ext = markerFileExtensionLower (file);

    if (ext == ".edf.event")
        return importPhysioNetEdfEventMarkers (file);

    if (ext == ".vhdr" || ext == ".vmrk")
        return importBrainVisionMarkers (file, sampleRateHint);

    if (ext == ".csv" || ext == ".tsv")
    {
        auto r = importTableMarkers (file, sampleRateHint);
        if (r.ok() && ! r.markers.empty())
            return r;
        return importCsvMarkers (file, sampleRateHint);
    }

    if (ext == ".txt" || ext == ".log")
        return importTextMarkers (file, sampleRateHint);

    if (ext == ".json")
        return importJsonMarkers (file);

    if (ext == ".h5" || ext == ".hdf5")
        return importHdf5Markers (file);

    if (extensionNeedsPython (ext))
    {
        auto pyResult = runPythonEventsLoader (file, sampleRateHint, totalDurationHint);
        if (ext == ".edf" && pyResult.ok())
            mergePhysioNetSidecarIfRicher (pyResult, file);
        return pyResult;
    }

    if (ext == ".eeg" || ext == ".dat")
    {
        const juce::File vhdr = file.withFileExtension (".vhdr");
        if (vhdr.existsAsFile())
            return importBrainVisionMarkers (vhdr, sampleRateHint);
        result.error = "No .vhdr sibling for BrainVision data file.";
        return result;
    }

    result.error = "No events importer for this extension.";
    return result;
}

Result importExternalMarkerFile (const juce::File& file, double sampleRateHint, double totalDurationHint)
{
    Result result;
    if (! file.existsAsFile())
    {
        result.error = "File not found.";
        return result;
    }

    const juce::String ext = markerFileExtensionLower (file);

    if (! isSupportedExternalMarkerExtension (ext))
    {
        result.error = "Unsupported marker file format ("
                       + (ext.isEmpty() ? "no extension" : ext)
                       + "). Supported: "
                       + supportedExternalFormatsDescription();
        return result;
    }

    if (isDataOnlyExtension (ext))
    {
        result.error = "This file type is EEG data, not a marker file. Use .vmrk, events.tsv, or .csv with onset/label columns.";
        return result;
    }

    result = importFromEegCompanionFile (file, sampleRateHint, totalDurationHint);

    if (result.ok() && result.markers.empty())
    {
        result.error = "No events found in file (empty or unrecognized layout).";
        result.source.clear();
    }
    else if (result.ok())
        finalizeImportResult (result);

    return result;
}

Result importFromFile (const juce::File& file, double sampleRateHint, double totalDurationHint)
{
    return importFromEegCompanionFile (file, sampleRateHint, totalDurationHint);
}

} // namespace EventsImporter
