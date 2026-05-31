#include "CanonicalHdf5Importer.h"
#include "Hdf5AccessLock.h"
#include "ImportSanityChecks.h"
#include "MontageResolver.h"
#include <highfive/H5Attribute.hpp>
#include <highfive/H5DataSet.hpp>
#include <highfive/H5File.hpp>

namespace
{
bool readRootStringAttr (const HighFive::File& file, const std::string& key, std::string& out)
{
    if (! file.hasAttribute (key))
        return false;
    file.getAttribute (key).read (out);
    return true;
}
} // namespace

namespace CanonicalHdf5Importer
{

bool isCanonicalImportFile (const juce::File& h5File)
{
    if (! h5File.existsAsFile())
        return false;
    try
    {
        HighFive::File file (h5File.getFullPathName().toStdString(), HighFive::File::ReadOnly);
        std::string schema;
        if (! readRootStringAttr (file, "schema_version", schema))
            return false;
        return schema == kSchemaVersion;
    }
    catch (...)
    {
        return false;
    }
}

bool importFromFile (const juce::File& h5File, Recording& rec, juce::String& outError)
{
    const Hdf5AccessLock::ScopedLock hdf5Lock;
    outError.clear();
    if (! h5File.existsAsFile())
    {
        outError = "HDF5 file not found.";
        return false;
    }

    try
    {
        HighFive::File file (h5File.getFullPathName().toStdString(), HighFive::File::ReadOnly);

        std::string schema;
        if (! readRootStringAttr (file, "schema_version", schema) || schema != kSchemaVersion)
        {
            outError = "Not a signal_studio_import_v1 file.";
            return false;
        }

        std::string sourcePath;
        readRootStringAttr (file, "source_path", sourcePath);
        rec.sourceFilePath = juce::String (sourcePath);

        auto meta = file.getGroup ("metadata");
        meta.getAttribute ("sample_rate").read (rec.sampleRate);
        int nChannels = 0;
        int nSamples = 0;
        meta.getAttribute ("n_channels").read (nChannels);
        meta.getAttribute ("n_samples").read (nSamples);
        meta.getAttribute ("total_duration").read (rec.totalDuration);
        rec.totalSamples = nSamples;

        std::vector<std::string> channelNames;
        meta.getDataSet ("channel_names").read (channelNames);

        if (! file.exist ("data/eeg"))
        {
            outError = "Missing data/eeg dataset.";
            return false;
        }

        auto eegDs = file.getDataSet ("data/eeg");
        const auto dims = eegDs.getDimensions();
        if (dims.size() != 2)
        {
            outError = "data/eeg must be 2D [n_channels, n_samples].";
            return false;
        }
        if ((int) dims[0] != nChannels || (int) dims[1] != nSamples)
        {
            outError = "data/eeg dimensions do not match metadata.";
            return false;
        }

        std::vector<std::vector<float>> eegByChannel ((size_t) nChannels);
        for (auto& row : eegByChannel)
            row.resize ((size_t) nSamples);
        eegDs.read (eegByChannel);

        rec.channels.clear();
        rec.channels.reserve ((size_t) nChannels);
        for (int c = 0; c < nChannels; ++c)
        {
            Recording::Channel ch;
            ch.name = c < (int) channelNames.size() ? juce::String (channelNames[(size_t) c]) : ("EEG " + juce::String (c + 1));
            ch.originalName = ch.name;
            ch.samples.assign (eegByChannel[(size_t) c].begin(), eegByChannel[(size_t) c].end());
            rec.channels.push_back (std::move (ch));
        }

        rec.markers.clear();
        if (file.exist ("markers/times"))
        {
            auto markersGroup = file.getGroup ("markers");
            std::vector<double> times;
            std::vector<std::string> descs;
            markersGroup.getDataSet ("times").read (times);
            if (markersGroup.exist ("descriptions"))
                markersGroup.getDataSet ("descriptions").read (descs);
            for (size_t i = 0; i < times.size(); ++i)
            {
                Recording::Marker m;
                m.time = times[i];
                m.text = i < descs.size() ? juce::String (descs[i]) : juce::String();
                rec.markers.push_back (m);
            }
        }

        if (file.exist ("montage/positions"))
        {
            auto posDs = file.getDataSet ("montage/positions");
            const auto pdims = posDs.getDimensions();
            if (pdims.size() == 2 && pdims[0] == (size_t) nChannels)
            {
                std::vector<std::vector<float>> posByChannel;
                posDs.read (posByChannel);
                for (int c = 0; c < nChannels && c < (int) rec.channels.size(); ++c)
                {
                    const auto& row = posByChannel[(size_t) c];
                    if (row.size() >= 2)
                    {
                        const float x = row[0];
                        const float y = row[1];
                        if (std::isfinite (x) && std::isfinite (y))
                        {
                            rec.channels[(size_t) c].positionX = x;
                            rec.channels[(size_t) c].positionY = y;
                            rec.channels[(size_t) c].hasPosition = true;
                        }
                    }
                }
            }
        }

        MontageResolver::resolveRecordingPositions (rec);
        rec.originalChannels = rec.channels;

        if (auto sanity = ImportSanityChecks::validate (rec); sanity.isNotEmpty())
        {
            outError = sanity;
            return false;
        }

        rec.calculateHealthScores();
        return true;
    }
    catch (const std::exception& e)
    {
        outError = juce::String ("HDF5 import error: ") + e.what();
        return false;
    }
}

std::unique_ptr<Recording> loadRecording (const juce::File& h5File, juce::String& outError)
{
    auto rec = std::make_unique<Recording>();
    rec->fileName = h5File.getFileName();
    if (! importFromFile (h5File, *rec, outError))
        return nullptr;
    return rec;
}

} // namespace CanonicalHdf5Importer
