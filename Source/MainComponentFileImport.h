#pragma once

#include <juce_core/juce_core.h>
#include <optional>
#include "Import/EegImportFacade.h"

inline bool isSupportedSignalDataExtension (const juce::String& extLower)
{
    return EegImportFacade::isSupportedSourceExtension (extLower);
}

/** Formats à importer depuis un scan de dossier (sans satellites BrainVision .eeg/.dat/.vmrk). */
inline bool isAcceptedSignalFileForFolderScan (const juce::String& extLower)
{
    return extLower == ".vhdr"
        || extLower == ".csv"
        || extLower == ".xdf"
        || extLower == ".edf"
        || extLower == ".bdf"
        || extLower == ".set"
        || extLower == ".fdt"
        || extLower == ".fif"
        || extLower == ".h5"
        || extLower == ".hdf5"
        || extLower == ".gdf"
        || extLower == ".cnt";
}

/** Finder / exports BIDS : « fichier.vhdr.txt » donne getFileExtension() == .txt. */
inline juce::String normalizeBrainVisionExtensionFromFileName (const juce::File& f, const juce::String& extLower)
{
    const juce::String nom = f.getFileName().toLowerCase();
    if (nom.endsWithIgnoreCase (".vhdr.txt"))
        return ".vhdr";
    if (nom.endsWithIgnoreCase (".vmrk.txt"))
        return ".vmrk";
    return extLower;
}

/** Détail des chemins pour les journaux glisser-déposer. */
inline juce::String summarizeFileDropPaths (const juce::StringArray& files)
{
    juce::String s;
    for (int i = 0; i < files.size(); ++i)
    {
        const juce::File file (files[i]);
        s << "\n    [" << i << "] « " << files[i] << " » ";
        if (file.isDirectory())
            s << "(dossier)";
        else if (file.existsAsFile())
            s << "(fichier ext=\"" << file.getFileExtension() << "\")";
        else
            s << "(chemin non résolu ou inexistant)";
    }
    return s;
}

juce::File resolveBrainVisionHeaderFile (const juce::File& selected);

/** Dossier Finder / macOS : isDirectory() peut échouer pendant le survol du drag. */
inline bool isPathLikelyDirectoryForFileDrag (const juce::String& path)
{
    const juce::String trimmed = path.trim();
    if (trimmed.isEmpty())
        return false;
    if (trimmed.endsWithChar ('/'))
        return true;

    const juce::File f (trimmed);
    if (f.isDirectory())
        return true;

    if (f.existsAsFile())
        return false;

    // Nom sans extension : souvent un dossier avant résolution complète du chemin.
    if (f.getFileExtension().isEmpty() && f.getFileName().isNotEmpty())
        return true;

    return false;
}

inline bool isInterestedInEegFileDrag (const juce::StringArray& files)
{
    for (int i = 0; i < files.size(); ++i)
    {
        if (isPathLikelyDirectoryForFileDrag (files[i]))
            return true;

        const juce::File f (files[i]);
        if (f.isDirectory())
            return true;

        juce::String ext = f.getFileExtension().toLowerCase();
        ext = normalizeBrainVisionExtensionFromFileName (f, ext);
        if (isSupportedSignalDataExtension (ext))
            return true;
    }
    return false;
}

/** Si le OS livre les fichiers d'un dossier à plat, retrouve le dossier parent commun. */
inline std::optional<juce::File> inferDatasetDirectoryFromDroppedFiles (const juce::StringArray& files)
{
    if (files.isEmpty())
        return std::nullopt;

    for (int i = 0; i < files.size(); ++i)
    {
        if (isPathLikelyDirectoryForFileDrag (files[i]))
            return juce::File (files[i]);

        const juce::File f (files[i]);
        if (f.isDirectory())
            return f;
    }

    juce::File commonParent;
    bool haveParent = false;
    int importableCount = 0;

    for (int i = 0; i < files.size(); ++i)
    {
        const juce::File f (files[i]);
        if (! f.existsAsFile())
            continue;

        juce::String ext = f.getFileExtension().toLowerCase();
        ext = normalizeBrainVisionExtensionFromFileName (f, ext);
        if (! isSupportedSignalDataExtension (ext))
            continue;

        ++importableCount;
        const juce::File parent = f.getParentDirectory();
        if (! haveParent)
        {
            commonParent = parent;
            haveParent = true;
        }
        else if (! parent.getFullPathName().equalsIgnoreCase (commonParent.getFullPathName()))
        {
            return std::nullopt;
        }
    }

    if (importableCount > 0 && haveParent && commonParent.isDirectory() && files.size() >= 2)
        return commonParent;

    return std::nullopt;
}
