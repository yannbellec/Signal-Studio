#include "HDF5Serializer.h"
#include "../Import/Hdf5AccessLock.h"
#include <highfive/H5DataSet.hpp>
#include <highfive/H5DataSpace.hpp>

bool HDF5Serializer::exportRecording(const Recording& rec, const std::string& filePath, bool exportProcessed)
{
    const Hdf5AccessLock::ScopedLock hdf5Lock;
    try
    {
        HighFive::File file(filePath, HighFive::File::Overwrite);

        const auto& dataChannels = exportProcessed ? rec.channels : rec.originalChannels;

        // Métadonnées
        auto meta = file.createGroup("metadata");
        meta.createAttribute("sampleRate", rec.sampleRate);
        meta.createAttribute("totalDuration", rec.totalDuration);
        if (rec.kestrelUiStateJson.isNotEmpty())
            meta.createAttribute("kestrelUiStateJson", rec.kestrelUiStateJson.toStdString());

        // Noms des canaux
        std::vector<std::string> channelNames;
        for (auto& ch : dataChannels)
            channelNames.push_back(ch.name.toStdString());
        meta.createDataSet("channelNames", channelNames);

        // Données (processed ou brutes selon exportProcessed)
        auto dataGroup = file.createGroup("data");
        for (auto& ch : dataChannels)
        {
            std::vector<float> samples(ch.samples.begin(), ch.samples.end());
            dataGroup.createDataSet(ch.name.toStdString(), samples);
        }

        // Markers
        auto markersGroup = file.createGroup("markers");
        std::vector<double> markerTimes;
        std::vector<std::string> markerTexts;
        for (auto& m : rec.markers)
        {
            markerTimes.push_back(m.time);
            markerTexts.push_back(m.text.toStdString());
        }
        if (!markerTimes.empty())
        {
            markersGroup.createDataSet("times", markerTimes);
            markersGroup.createDataSet("texts", markerTexts);
        }

        // Tools appliqués (seulement si export brut, pas pour signal traité)
        if (!exportProcessed)
        {
            auto toolsGroup = file.createGroup("tools");
            for (int i = 0; i < (int)rec.appliedTools.size(); ++i)
            {
                auto& t = rec.appliedTools[i];
                auto tg = toolsGroup.createGroup(std::to_string(i));
                tg.createAttribute("name",       t.name.toStdString());
                tg.createAttribute("value",      t.value);
                tg.createAttribute("filterType", t.filterType.toStdString());
                tg.createAttribute("order",      t.order);
                tg.createAttribute("orderLow",   t.orderLow);
                tg.createAttribute("orderHigh",  t.orderHigh);
                tg.createAttribute("q",          t.q);
                tg.createAttribute("gain",       t.gain);
                tg.createAttribute("slope",      t.slope);
                tg.createAttribute("harmonics",  t.harmonics);
                tg.createAttribute("inputGain",  t.inputGain);
                tg.createAttribute("outputGain", t.outputGain);
            }
        }

        return true;
    }
    catch (const std::exception& e)
    {
        DBG("HDF5 export error: " << e.what());
        return false;
    }
}

bool HDF5Serializer::importRecording(Recording& rec, const std::string& filePath)
{
    const Hdf5AccessLock::ScopedLock hdf5Lock;
    try
    {
        HighFive::File file(filePath, HighFive::File::ReadOnly);

        // Métadonnées
        auto meta = file.getGroup("metadata");
        meta.getAttribute("sampleRate").read(rec.sampleRate);
        meta.getAttribute("totalDuration").read(rec.totalDuration);
        rec.kestrelUiStateJson.clear();
        if (meta.hasAttribute("kestrelUiStateJson"))
        {
            std::string uiStateJson;
            meta.getAttribute("kestrelUiStateJson").read(uiStateJson);
            rec.kestrelUiStateJson = juce::String(uiStateJson);
        }

        std::vector<std::string> channelNames;
        meta.getDataSet("channelNames").read(channelNames);

        // Données
        auto dataGroup = file.getGroup("data");
        rec.channels.clear();
        rec.originalChannels.clear();
        for (auto& name : channelNames)
        {
            std::vector<float> samples;
            dataGroup.getDataSet(name).read(samples);

            Recording::Channel ch;
            ch.name = juce::String(name);
            ch.samples = std::vector<float>(samples.begin(), samples.end());
            rec.channels.push_back(ch);
            rec.originalChannels.push_back(ch);
        }
        rec.totalSamples = rec.channels.empty() ? 0 : (int)rec.channels[0].samples.size();

        // Markers
        rec.markers.clear();
        if (file.exist("markers"))
        {
            auto markersGroup = file.getGroup("markers");
            if (markersGroup.exist("times"))
            {
                std::vector<double> times;
                std::vector<std::string> texts;
                markersGroup.getDataSet("times").read(times);
                markersGroup.getDataSet("texts").read(texts);
                for (int i = 0; i < (int)times.size(); ++i)
                {
                    Recording::Marker m;
                    m.time = times[i];
                    m.text = juce::String(texts[i]);
                    rec.markers.push_back(m);
                }
            }
        }

        // Tools
        rec.appliedTools.clear();
        if (file.exist("tools"))
        {
            auto toolsGroup = file.getGroup("tools");
            for (int i = 0; ; ++i)
            {
                std::string key = std::to_string(i);
                if (!toolsGroup.exist(key)) break;
                auto tg = toolsGroup.getGroup(key);
                Recording::ToolInstance t;
                std::string name, filterType;
                tg.getAttribute("name").read(name);
                tg.getAttribute("value").read(t.value);
                tg.getAttribute("filterType").read(filterType);
                tg.getAttribute("order").read(t.order);
                // Règle de compatibilité descendante (non définie dans la spec additive, critique) :
                // À l'ouverture d'un fichier qui ne contient que le champ "order" (ancienne version),
                // initialiser orderLow = orderHigh = order. Ne pas supprimer cette migration sous peine
                // de corrompre les projets/presets existants.
                if (tg.hasAttribute("orderLow"))  tg.getAttribute("orderLow").read(t.orderLow);
                else t.orderLow = t.order;
                if (tg.hasAttribute("orderHigh")) tg.getAttribute("orderHigh").read(t.orderHigh);
                else t.orderHigh = t.order;
                tg.getAttribute("q").read(t.q);
                tg.getAttribute("gain").read(t.gain);
                tg.getAttribute("slope").read(t.slope);
                if (tg.hasAttribute("harmonics")) tg.getAttribute("harmonics").read(t.harmonics);
                if (tg.hasAttribute("inputGain"))  tg.getAttribute("inputGain").read(t.inputGain);
                if (tg.hasAttribute("outputGain")) tg.getAttribute("outputGain").read(t.outputGain);
                t.name = juce::String(name);
                t.filterType = juce::String(filterType);
                rec.appliedTools.push_back(t);
            }
        }

        return true;
    }
    catch (const std::exception& e)
    {
        DBG("HDF5 import error: " << e.what());
        return false;
    }
}

bool HDF5Serializer::importMarkersOnly(std::vector<Recording::Marker>& markers, const std::string& filePath)
{
    const Hdf5AccessLock::ScopedLock hdf5Lock;
    markers.clear();
    try
    {
        HighFive::File file(filePath, HighFive::File::ReadOnly);
        if (! file.exist("markers"))
            return true;

        auto markersGroup = file.getGroup("markers");
        if (! markersGroup.exist("times"))
            return true;

        std::vector<double> times;
        std::vector<std::string> texts;
        markersGroup.getDataSet("times").read(times);
        markersGroup.getDataSet("texts").read(texts);
        for (int i = 0; i < (int) times.size(); ++i)
        {
            Recording::Marker m;
            m.time = times[i];
            m.text = juce::String (i < (int) texts.size() ? texts[(size_t) i] : "");
            markers.push_back (m);
        }
        return true;
    }
    catch (const std::exception& e)
    {
        DBG("HDF5 markers import error: " << e.what());
        return false;
    }
}