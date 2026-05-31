#pragma once
#include "Recording.h"
#include <highfive/H5File.hpp>
#include <string>

class HDF5Serializer
{
public:
    static bool exportRecording(const Recording& rec, const std::string& filePath, bool exportProcessed = false);
    static bool importRecording(Recording& rec, const std::string& filePath);
    /** Markers group only (no channel data). */
    static bool importMarkersOnly(std::vector<Recording::Marker>& markers, const std::string& filePath);
};