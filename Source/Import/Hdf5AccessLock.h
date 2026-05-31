#pragma once

#include <mutex>

/** Serializes all HDF5 / HighFive calls (vcpkg hdf5 is built without THREADSAFE). */
namespace Hdf5AccessLock
{
std::recursive_mutex& mutex();

class ScopedLock
{
public:
    ScopedLock();
    ~ScopedLock() = default;

    ScopedLock (const ScopedLock&) = delete;
    ScopedLock& operator= (const ScopedLock&) = delete;

private:
    std::lock_guard<std::recursive_mutex> guard_;
};
} // namespace Hdf5AccessLock
