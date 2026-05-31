#!/usr/bin/env python3
"""One-shot: rewrite BuilderToolLibrary.cpp card folder layout."""
from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CPP = ROOT / "Source" / "BuilderToolLibrary.cpp"

CAT = {
    "01": "01_Data_&_Events",
    "02t": "02_Preprocessing/1_Temporal_Filters",
    "02s": "02_Preprocessing/2_Spatial_Filters",
    "02a": "02_Preprocessing/3_Artifacts",
    "03": "03_Epoching_&_Rejection",
    "04t": "04_Analysis_Features/1_Time_Domain_(ERP)",
    "04f": "04_Analysis_Features/2_Frequency_Domain",
    "04s": "04_Analysis_Features/3_Spatial_&_Source",
    "04c": "04_Analysis_Features/4_Connectivity",
    "05": "05_Statistics",
    "06": "06_Export",
    "07r": "07_Viewers/1_Realtime_&_Raw",
    "07q": "07_Viewers/2_Quality_Control",
    "07d": "07_Viewers/3_Results_2D",
    "073": "07_Viewers/4_Results_3D",
}

# filename -> (dir key, category override optional)
TOOL_HOME = {
    "common-average-reference.sbuilder": ("02s", CAT["02s"]),
    "laplacian-csd.sbuilder": ("02s", CAT["02s"]),
    "common-spatial-pattern.sbuilder": ("04s", CAT["04s"]),
    "independent-component-analysis.sbuilder": ("02a", CAT["02a"]),
    "notch.sbuilder": ("02t", CAT["02t"]),
    "high-pass.sbuilder": ("02t", CAT["02t"]),
    "low-pass.sbuilder": ("02t", CAT["02t"]),
    "band-pass.sbuilder": ("02t", CAT["02t"]),
    "poly-band-pass.sbuilder": ("02t", CAT["02t"]),
    "read.sbuilder": ("01", CAT["01"]),
    "mapper.sbuilder": ("01", CAT["01"]),
    "timeshift.sbuilder": ("01", CAT["01"]),
    "sequence-linker.sbuilder": ("01", CAT["01"]),
    "concatenate.sbuilder": ("01", CAT["01"]),
    "resample.sbuilder": ("02a", CAT["02a"]),
    "drop-channels.sbuilder": ("02s", CAT["02s"]),
    "manual-interpolation.sbuilder": ("02s", CAT["02s"]),
    "forward-model.sbuilder": ("04s", CAT["04s"]),
    "source-estimate-loreta.sbuilder": ("04s", CAT["04s"]),
    "baseline-correction.sbuilder": ("03", CAT["03"]),
    "cluster-permutation.sbuilder": ("05", CAT["05"]),
    "epoching.sbuilder": ("03", CAT["03"]),
    "autoreject.sbuilder": ("03", CAT["03"]),
    "mne-threshold.sbuilder": ("03", CAT["03"]),
    "averaging.sbuilder": ("04t", CAT["04t"]),
    "psd-welch.sbuilder": ("04f", CAT["04f"]),
    "morlet-tfr.sbuilder": ("04f", CAT["04f"]),
    "channel-math.sbuilder": ("04t", CAT["04t"]),
    "functional-connectivity.sbuilder": ("04c", CAT["04c"]),
    "basic-stats-ttest.sbuilder": ("05", CAT["05"]),
    "export-data.sbuilder": ("06", CAT["06"]),
    "monitor.sbuilder": ("07r", CAT["07r"]),
    "topo-monitor.sbuilder": ("07r", CAT["07r"]),
    "spectrogram-monitor.sbuilder": ("07r", CAT["07r"]),
    "psd-monitor.sbuilder": ("07r", CAT["07r"]),
    "events-stem-monitor.sbuilder": ("07r", CAT["07r"]),
    "mne-threshold-monitor.sbuilder": ("07q", CAT["07q"]),
    "reject-log-monitor.sbuilder": ("07q", CAT["07q"]),
    "resample-monitor.sbuilder": ("07q", CAT["07q"]),
    "concatenate-monitor.sbuilder": ("07q", CAT["07q"]),
    "drop-channels-monitor.sbuilder": ("07q", CAT["07q"]),
    "baseline-correction-monitor.sbuilder": ("07q", CAT["07q"]),
    "forward-model-monitor.sbuilder": ("07q", CAT["07q"]),
    "epochs-image-monitor.sbuilder": ("07d", CAT["07d"]),
    "erp-trial-map.sbuilder": ("07d", CAT["07d"]),
    "erp-monitor.sbuilder": ("07d", CAT["07d"]),
    "averaging-joint-monitor.sbuilder": ("07d", CAT["07d"]),
    "channel-math-joint-monitor.sbuilder": ("07d", CAT["07d"]),
    "psd-welch-monitor.sbuilder": ("07d", CAT["07d"]),
    "morlet-tfr-monitor.sbuilder": ("07d", CAT["07d"]),
    "scatter-monitor.sbuilder": ("07d", CAT["07d"]),
    "source-estimate-brain-monitor.sbuilder": ("073", CAT["073"]),
}

MIGRATIONS = [
    ("Events/read.sbuilder", f"{CAT['01']}/read.sbuilder"),
    ("Events/mapper.sbuilder", f"{CAT['01']}/mapper.sbuilder"),
    ("Events/timeshift.sbuilder", f"{CAT['01']}/timeshift.sbuilder"),
    ("Events/sequence-linker.sbuilder", f"{CAT['01']}/sequence-linker.sbuilder"),
    ("reject/concatenate.sbuilder", f"{CAT['01']}/concatenate.sbuilder"),
    (f"filters/Frequency Filters/notch.sbuilder", f"{CAT['02t']}/notch.sbuilder"),
    (f"filters/Frequency Filters/high-pass.sbuilder", f"{CAT['02t']}/high-pass.sbuilder"),
    (f"filters/Frequency Filters/low-pass.sbuilder", f"{CAT['02t']}/low-pass.sbuilder"),
    (f"filters/Frequency Filters/band-pass.sbuilder", f"{CAT['02t']}/band-pass.sbuilder"),
    (f"filters/Frequency Filters/poly-band-pass.sbuilder", f"{CAT['02t']}/poly-band-pass.sbuilder"),
    ("Traitement Spatial/common-average-reference.sbuilder", f"{CAT['02s']}/common-average-reference.sbuilder"),
    (f"filters/Spatial Filters/laplacian-csd.sbuilder", f"{CAT['02s']}/laplacian-csd.sbuilder"),
    ("reject/drop-channels.sbuilder", f"{CAT['02s']}/drop-channels.sbuilder"),
    ("reject/resample.sbuilder", f"{CAT['02a']}/resample.sbuilder"),
    ("Traitement Spatial/independent-component-analysis.sbuilder", f"{CAT['02a']}/independent-component-analysis.sbuilder"),
    ("reject/epoching.sbuilder", f"{CAT['03']}/epoching.sbuilder"),
    ("reject/baseline-correction.sbuilder", f"{CAT['03']}/baseline-correction.sbuilder"),
    ("reject/mne-threshold.sbuilder", f"{CAT['03']}/mne-threshold.sbuilder"),
    ("reject/autoreject.sbuilder", f"{CAT['03']}/autoreject.sbuilder"),
    ("reject/averaging.sbuilder", f"{CAT['04t']}/averaging.sbuilder"),
    ("reject/channel-math.sbuilder", f"{CAT['04t']}/channel-math.sbuilder"),
    ("reject/psd-welch.sbuilder", f"{CAT['04f']}/psd-welch.sbuilder"),
    ("reject/morlet-tfr.sbuilder", f"{CAT['04f']}/morlet-tfr.sbuilder"),
    (f"filters/Spatial Filters/common-spatial-pattern.sbuilder", f"{CAT['04s']}/common-spatial-pattern.sbuilder"),
    ("source/forward-model.sbuilder", f"{CAT['04s']}/forward-model.sbuilder"),
    ("source/source-estimate-loreta.sbuilder", f"{CAT['04s']}/source-estimate-loreta.sbuilder"),
    ("reject/cluster-permutation.sbuilder", f"{CAT['05']}/cluster-permutation.sbuilder"),
    ("viewers/plots/monitor.sbuilder", f"{CAT['07r']}/monitor.sbuilder"),
    ("viewers/plots/topo-monitor.sbuilder", f"{CAT['07r']}/topo-monitor.sbuilder"),
    ("viewers/plots/spectrogram-monitor.sbuilder", f"{CAT['07r']}/spectrogram-monitor.sbuilder"),
    ("viewers/plots/psd-monitor.sbuilder", f"{CAT['07r']}/psd-monitor.sbuilder"),
    ("viewers/events/events-stem-monitor.sbuilder", f"{CAT['07r']}/events-stem-monitor.sbuilder"),
    ("viewers/plots/mne-threshold-monitor.sbuilder", f"{CAT['07q']}/mne-threshold-monitor.sbuilder"),
    ("viewers/plots/reject-log-monitor.sbuilder", f"{CAT['07q']}/reject-log-monitor.sbuilder"),
    ("viewers/plots/resample-monitor.sbuilder", f"{CAT['07q']}/resample-monitor.sbuilder"),
    ("viewers/plots/concatenate-monitor.sbuilder", f"{CAT['07q']}/concatenate-monitor.sbuilder"),
    ("viewers/plots/drop-channels-monitor.sbuilder", f"{CAT['07q']}/drop-channels-monitor.sbuilder"),
    ("viewers/plots/baseline-correction-monitor.sbuilder", f"{CAT['07q']}/baseline-correction-monitor.sbuilder"),
    ("viewers/plots/forward-model-monitor.sbuilder", f"{CAT['07q']}/forward-model-monitor.sbuilder"),
    ("viewers/plots/epochs-image-monitor.sbuilder", f"{CAT['07d']}/epochs-image-monitor.sbuilder"),
    ("viewers/plots/erp-trial-map.sbuilder", f"{CAT['07d']}/erp-trial-map.sbuilder"),
    ("viewers/plots/erp-monitor.sbuilder", f"{CAT['07d']}/erp-monitor.sbuilder"),
    ("viewers/plots/averaging-joint-monitor.sbuilder", f"{CAT['07d']}/averaging-joint-monitor.sbuilder"),
    ("viewers/plots/channel-math-joint-monitor.sbuilder", f"{CAT['07d']}/channel-math-joint-monitor.sbuilder"),
    ("viewers/plots/psd-welch-monitor.sbuilder", f"{CAT['07d']}/psd-welch-monitor.sbuilder"),
    ("viewers/plots/morlet-tfr-monitor.sbuilder", f"{CAT['07d']}/morlet-tfr-monitor.sbuilder"),
    ("viewers/plots/scatter-monitor.sbuilder", f"{CAT['07d']}/scatter-monitor.sbuilder"),
    ("viewers/plots/source-estimate-brain-monitor.sbuilder", f"{CAT['073']}/source-estimate-brain-monitor.sbuilder"),
    ("3D/source-estimate-brain-monitor.sbuilder", f"{CAT['073']}/source-estimate-brain-monitor.sbuilder"),
]

NEW_HEADER = r'''constexpr const char* kToolExtension = ".sbuilder";

/** Numbered BUILDER card library (Cards panel tree). */
constexpr const char* kCat01DataEvents = "01_Data_&_Events";
constexpr const char* kCat02PreprocTemporal = "02_Preprocessing/1_Temporal_Filters";
constexpr const char* kCat02PreprocSpatial = "02_Preprocessing/2_Spatial_Filters";
constexpr const char* kCat02PreprocArtifacts = "02_Preprocessing/3_Artifacts";
constexpr const char* kCat03EpochingReject = "03_Epoching_&_Rejection";
constexpr const char* kCat04AnalysisTime = "04_Analysis_Features/1_Time_Domain_(ERP)";
constexpr const char* kCat04AnalysisFreq = "04_Analysis_Features/2_Frequency_Domain";
constexpr const char* kCat04AnalysisSpatial = "04_Analysis_Features/3_Spatial_&_Source";
constexpr const char* kCat04AnalysisConn = "04_Analysis_Features/4_Connectivity";
constexpr const char* kCat05Statistics = "05_Statistics";
constexpr const char* kCat06Export = "06_Export";
constexpr const char* kCat07ViewersRealtime = "07_Viewers/1_Realtime_&_Raw";
constexpr const char* kCat07ViewersQC = "07_Viewers/2_Quality_Control";
constexpr const char* kCat07Viewers2D = "07_Viewers/3_Results_2D";
constexpr const char* kCat07Viewers3D = "07_Viewers/4_Results_3D";

'''

MIGRATE_FN = r'''
void migrateCardFile (const juce::File& root, const char* fromRel, const char* toRel)
{
    const auto from = root.getChildFile (fromRel);
    if (! from.existsAsFile())
        return;
    const auto to = root.getChildFile (toRel);
    to.getParentDirectory().createDirectory();
    if (! to.existsAsFile())
        from.moveFileTo (to);
    else
        from.deleteFile();
}

void migrateNumberedCardLibraryLayout (const juce::File& root)
{
'''

for a, b in MIGRATIONS:
    MIGRATE_FN += f'    migrateCardFile (root, "{a}", "{b}");\n'

MIGRATE_FN += r'''
    for (const char* legacy : { "filters", "Events", "reject", "source", "viewers",
                                 "Traitement Spatial", "3D", "Blueprints", "Audio",
                                 "Image", "Text", "Video" })
    {
        const auto dir = root.getChildFile (legacy);
        if (! dir.isDirectory())
            continue;
        bool hasTools = false;
        for (const auto& entry : juce::RangedDirectoryIterator (dir, true, "*.sbuilder", juce::File::findFiles))
        {
            juce::ignoreUnused (entry);
            hasTools = true;
            break;
        }
        if (! hasTools)
            dir.deleteRecursively();
    }
}

void ensureAllCategoryDirs (const juce::File& root)
{
    for (const char* cat : { kCat01DataEvents, kCat02PreprocTemporal, kCat02PreprocSpatial,
                             kCat02PreprocArtifacts, kCat03EpochingReject, kCat04AnalysisTime,
                             kCat04AnalysisFreq, kCat04AnalysisSpatial, kCat04AnalysisConn,
                             kCat05Statistics, kCat06Export, kCat07ViewersRealtime,
                             kCat07ViewersQC, kCat07Viewers2D, kCat07Viewers3D })
        root.getChildFile (cat).createDirectory();
}

'''

PLACEHOLDER_TOOLS = r'''
    auto writePlaceholderCard = [] (const juce::File& path, const char* category,
                                    const char* id, const char* displayName,
                                    const char* builtinId, const char* description)
    {
        path.getParentDirectory().createDirectory();
        path.replaceWithText (
            juce::String (
                "{\n"
                "  \"format\": \"signal-studio.builder-tool\",\n"
                "  \"version\": 2,\n"
                "  \"id\": \"") + id + "\",\n"
            "  \"displayName\": \"" + displayName + "\",\n"
            "  \"category\": \"" + category + "\",\n"
            "  \"kind\": \"builtin\",\n"
            "  \"builtinId\": \"" + builtinId + "\",\n"
            "  \"execution\": \"manual\",\n"
            "  \"defaults\": { \"filterType\": \"Placeholder\", \"name\": \"" + displayName + "\" },\n"
            "  \"ui\": { \"icon\": \"filter\", \"description\": \"" + description + "\" }\n"
            "}\n",
            false, false, "\n");
    };

    writePlaceholderCard (
        root.getChildFile (kCat02PreprocSpatial).getChildFile ("manual-interpolation.sbuilder"),
        kCat02PreprocSpatial, "preprocessing.manual-interpolation",
        "Manual Interpolation", "MANUAL INTERPOLATION",
        "Coming soon: interpolate bad channels (MNE interpolate_bads).");
    writePlaceholderCard (
        root.getChildFile (kCat04AnalysisConn).getChildFile ("functional-connectivity.sbuilder"),
        kCat04AnalysisConn, "analysis.functional-connectivity",
        "Functional Connectivity", "FUNCTIONAL CONNECTIVITY",
        "Coming soon: sensor/spectral connectivity matrices.");
    writePlaceholderCard (
        root.getChildFile (kCat05Statistics).getChildFile ("basic-stats-ttest.sbuilder"),
        kCat05Statistics, "statistics.basic-ttest",
        "Basic Stats (T-Test)", "BASIC STATS TTEST",
        "Coming soon: paired/independent t-tests on ERP features.");
    writePlaceholderCard (
        root.getChildFile (kCat06Export).getChildFile ("export-data.sbuilder"),
        kCat06Export, "export.data",
        "Export Data (CSV/EDF)", "EXPORT DATA",
        "Coming soon: export processed EEG/epochs/evoked to CSV or EDF.");
'''

def main():
    text = CPP.read_text()
    # Replace old filter constants block
    text = re.sub(
        r'constexpr const char\* kToolExtension = "\.sbuilder";\n.*?juce::String filtersCategoryPath.*?\n\}\n',
        NEW_HEADER,
        text,
        count=1,
        flags=re.DOTALL,
    )
    # Remove old migration helpers that conflict
    for fn in (
        "migrateLegacyToolsFromFiltersRoot",
        "migrateCarAndIcaToSpatialTreatment",
        "migrateFrenchFilterSubfolderNames",
        "migrateViewerLayout",
        "filtersCategoryPath",
    ):
        if fn == "filtersCategoryPath":
            continue
        text = re.sub(
            rf"void {fn}\s*\([^)]*\)\s*\{{[^{{}}]*(?:\{{[^{{}}]*\}}[^{{}}]*)*\}}\n",
            "",
            text,
            count=1,
        )

    # Insert migration before closing anonymous namespace before getDefaultRootDirectory
    if "migrateNumberedCardLibraryLayout" not in text:
        text = text.replace(
            "} // namespace\n\njuce::File BuilderToolLibrary::getDefaultRootDirectory",
            MIGRATE_FN + "} // namespace\n\njuce::File BuilderToolLibrary::getDefaultRootDirectory",
        )

    # Replace ensureDefaultLibraryOnDisk preamble
    old_preamble = re.search(
        r"void BuilderToolLibrary::ensureDefaultLibraryOnDisk\(\)\s*\{\s*const auto root = getDefaultRootDirectory\(\);\s*root\.createDirectory\(\);.*?(?=const auto carTool)",
        text,
        re.DOTALL,
    )
    if old_preamble:
        new_preamble = '''void BuilderToolLibrary::ensureDefaultLibraryOnDisk()
{
    const auto root = getDefaultRootDirectory();
    root.createDirectory();
    migrateNumberedCardLibraryLayout (root);
    ensureAllCategoryDirs (root);

    const auto dataEventsDir = root.getChildFile (kCat01DataEvents);
    const auto preprocTemporalDir = root.getChildFile (kCat02PreprocTemporal);
    const auto preprocSpatialDir = root.getChildFile (kCat02PreprocSpatial);
    const auto preprocArtifactsDir = root.getChildFile (kCat02PreprocArtifacts);
    const auto epochingRejectDir = root.getChildFile (kCat03EpochingReject);
    const auto analysisTimeDir = root.getChildFile (kCat04AnalysisTime);
    const auto analysisFreqDir = root.getChildFile (kCat04AnalysisFreq);
    const auto analysisSpatialDir = root.getChildFile (kCat04AnalysisSpatial);
    const auto analysisConnDir = root.getChildFile (kCat04AnalysisConn);
    const auto statisticsDir = root.getChildFile (kCat05Statistics);
    const auto exportDir = root.getChildFile (kCat06Export);
    const auto viewersRealtimeDir = root.getChildFile (kCat07ViewersRealtime);
    const auto viewersQcDir = root.getChildFile (kCat07ViewersQC);
    const auto viewers2dDir = root.getChildFile (kCat07Viewers2D);
    const auto viewers3dDir = root.getChildFile (kCat07Viewers3D);

'''
        text = text[: old_preamble.start()] + new_preamble + text[old_preamble.end() :]

    # Directory variable renames
    replacements = [
        ("spatialTreatmentDir", "preprocSpatialDir"),
        ("freqFiltersDir", "preprocTemporalDir"),
        ("spatialFiltersDir", "analysisSpatialDir"),  # CSP only - careful
        ("eventsDir", "dataEventsDir"),
        ("rejectDir", "epochingRejectDir"),  # wrong for many - fix per file below
        ("sourceDir", "analysisSpatialDir"),
        ("viewersPlotsDir", "viewers2dDir"),  # default, fix subsets
        ("viewersEventsDir", "viewersRealtimeDir"),
    ]
    # Do targeted replacements instead
    dir_map = {
        "spatialTreatmentDir": "preprocSpatialDir",
        "freqFiltersDir": "preprocTemporalDir",
        "eventsDir": "dataEventsDir",
    }
    for old, new in dir_map.items():
        text = text.replace(old, new)

    # Per-file dir fixes (rejectDir used for many - replace getChildFile targets)
    file_dir = {
        "resample.sbuilder": "preprocArtifactsDir",
        "drop-channels.sbuilder": "preprocSpatialDir",
        "forward-model.sbuilder": "analysisSpatialDir",
        "source-estimate-loreta.sbuilder": "analysisSpatialDir",
        "baseline-correction.sbuilder": "epochingRejectDir",
        "cluster-permutation.sbuilder": "statisticsDir",
        "concatenate.sbuilder": "dataEventsDir",
        "epoching.sbuilder": "epochingRejectDir",
        "autoreject.sbuilder": "epochingRejectDir",
        "mne-threshold.sbuilder": "epochingRejectDir",
        "averaging.sbuilder": "analysisTimeDir",
        "psd-welch.sbuilder": "analysisFreqDir",
        "morlet-tfr.sbuilder": "analysisFreqDir",
        "channel-math.sbuilder": "analysisTimeDir",
        "laplacian-csd.sbuilder": "preprocSpatialDir",
        "common-spatial-pattern.sbuilder": "analysisSpatialDir",
        "independent-component-analysis.sbuilder": "preprocArtifactsDir",
        "monitor.sbuilder": "viewersRealtimeDir",
        "topo-monitor.sbuilder": "viewersRealtimeDir",
        "spectrogram-monitor.sbuilder": "viewersRealtimeDir",
        "psd-monitor.sbuilder": "viewersRealtimeDir",
        "events-stem-monitor.sbuilder": "viewersRealtimeDir",
        "mne-threshold-monitor.sbuilder": "viewersQcDir",
        "reject-log-monitor.sbuilder": "viewersQcDir",
        "resample-monitor.sbuilder": "viewersQcDir",
        "concatenate-monitor.sbuilder": "viewersQcDir",
        "drop-channels-monitor.sbuilder": "viewersQcDir",
        "baseline-correction-monitor.sbuilder": "viewersQcDir",
        "forward-model-monitor.sbuilder": "viewersQcDir",
        "epochs-image-monitor.sbuilder": "viewers2dDir",
        "erp-trial-map.sbuilder": "viewers2dDir",
        "erp-monitor.sbuilder": "viewers2dDir",
        "averaging-joint-monitor.sbuilder": "viewers2dDir",
        "channel-math-joint-monitor.sbuilder": "viewers2dDir",
        "psd-welch-monitor.sbuilder": "viewers2dDir",
        "morlet-tfr-monitor.sbuilder": "viewers2dDir",
        "scatter-monitor.sbuilder": "viewers2dDir",
        "source-estimate-brain-monitor.sbuilder": "viewers3dDir",
    }
    for fname, var in file_dir.items():
        text = re.sub(
            rf"(epochingRejectDir|dataEventsDir|preprocArtifactsDir|preprocSpatialDir|analysisSpatialDir|statisticsDir|analysisTimeDir|analysisFreqDir|viewersRealtimeDir|viewersQcDir|viewers2dDir|viewers3dDir|preprocTemporalDir|rejectDir|sourceDir|viewersPlotsDir|viewersEventsDir|spatialFiltersDir)\.getChildFile \(\"{re.escape(fname)}\"\)",
            f"{var}.getChildFile (\"{fname}\")",
            text,
        )

    # Update categories in JSON for each tool
    for fname, (_, cat) in TOOL_HOME.items():
        # find display block near filename - replace category line after that file's getChildFile
        pattern = (
            rf'getChildFile \("{re.escape(fname)}"\)\.replaceWithText \(\s*\n'
            rf'(?:.*?\n)*?'
            rf'(\s*"  \\"category\\": \\")[^\\"]+(\\",\\n")'
        )
        text, n = re.subn(pattern, rf'\1{cat}\2', text, count=1)
        if n == 0:
            # alternate: .getChildFile ("x") without replaceWithText on same line
            pass

    # Simpler global category replacements
    cat_repl = [
        ('"category": "Traitement Spatial"', f'"category": "{CAT["02s"]}"'),
        ('"category": "filters/Spatial Filters"', f'"category": "{CAT["02s"]}"'),  # CSP wrong
        ('"category": "filters/Frequency Filters"', f'"category": "{CAT["02t"]}"'),
        ('"category": "Events"', f'"category": "{CAT["01"]}"'),
        ('"category": "Reject"', f'"category": "{CAT["03"]}"'),  # bulk wrong
        ('"category": "Source"', f'"category": "{CAT["04s"]}"'),
        ('"category": "viewers/plots"', f'"category": "{CAT["07d"]}"'),
        ('"category": "viewers/events"', f'"category": "{CAT["07r"]}"'),
        ('"category": "3D"', f'"category": "{CAT["073"]}"'),
    ]
    # Don't do bulk Reject - do per-tool after

    per_cat = {
        "resample.sbuilder": CAT["02a"],
        "drop-channels.sbuilder": CAT["02s"],
        "cluster-permutation.sbuilder": CAT["05"],
        "concatenate.sbuilder": CAT["01"],
        "averaging.sbuilder": CAT["04t"],
        "channel-math.sbuilder": CAT["04t"],
        "psd-welch.sbuilder": CAT["04f"],
        "morlet-tfr.sbuilder": CAT["04f"],
        "common-spatial-pattern.sbuilder": CAT["04s"],
    }
    for fname, cat in per_cat.items():
        text = re.sub(
            rf'(getChildFile \("{fname}"\)\.replaceWithText \(\s*\n(?:.*?\n)*?\s*"  \\"category\\": \\")[^\\"]+',
            rf'\1{cat}',
            text,
            count=1,
        )

    # Fix CSP category (was spatial filters)
    text = re.sub(
        r'(getChildFile \("common-spatial-pattern\.sbuilder"\)\.replaceWithText \(\s*\n(?:.*?\n)*?\s*"  \\"category\\": \\")[^"]+',
        rf'\1{CAT["04s"]}',
        text,
        count=1,
    )

    # Remaining Reject -> correct cats by proximity - manual pass on leftover
    for fname, cat in TOOL_HOME.items():
        text = re.sub(
            rf'(getChildFile \("{re.escape(fname)}"\)\.replaceWithText \(\s*\n(?:.*?\n)*?\s*"  \\"category\\": \\")[^\\"]+',
            rf'\1{cat}',
            text,
            count=1,
        )

    # Remove obsolete README blocks referencing old layout; update root readme
    text = re.sub(
        r'const auto filtersDir = root\.getChildFile \(kFiltersRootFolder\);.*?removeEmptyLegacyRootFolders \(root\);\s*\n\s*\n',
        "",
        text,
        count=1,
        flags=re.DOTALL,
    )
    text = re.sub(
        r'const auto viewersDir = root\.getChildFile \("viewers"\);\s*viewersDir\.createDirectory\(\);\s*migrateViewerLayout \(viewersDir\);\s*\n\s*const auto viewersPlotsDir.*?\n\s*const auto viewersEventsDir.*?\n',
        "",
        text,
        count=1,
        flags=re.DOTALL,
    )

    # Remove spatialFiltersDir csp block duplicate path - csp should use analysisSpatialDir
    text = text.replace("spatialFiltersDir.getChildFile", "analysisSpatialDir.getChildFile")

    # Insert placeholders before closing brace of ensureDefaultLibraryOnDisk
    if "writePlaceholderCard" not in text:
        text = text.replace(
            "    const auto readme = root.getChildFile (\"README.txt\");",
            PLACEHOLDER_TOOLS + "\n\n    const auto readme = root.getChildFile (\"README.txt\");",
        )

    readme = '''            "Signal Studio - BUILDER tool library (numbered layout)\\n"
            "01_Data_&_Events - markers, merge runs\\n"
            "02_Preprocessing - temporal/spatial filters, artifacts (ICA, resample)\\n"
            "03_Epoching_&_Rejection - epochs, baseline, autoreject\\n"
            "04_Analysis_Features - ERP, spectral, source, connectivity\\n"
            "05_Statistics - cluster permutation, t-tests\\n"
            "06_Export - CSV/EDF export\\n"
            "07_Viewers - realtime, QC, 2D/3D result monitors\\n"'''
    text = re.sub(
        r'"Signal Studio - BUILDER tool library\\n".*?"Viewers: viewers/plots/.*?\\n"\);',
        readme + ");",
        text,
        count=1,
        flags=re.DOTALL,
    )

    CPP.write_text(text)
    print("Updated", CPP)

if __name__ == "__main__":
    main()
