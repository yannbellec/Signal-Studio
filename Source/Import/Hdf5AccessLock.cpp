#include "Hdf5AccessLock.h"

namespace Hdf5AccessLock
{
std::recursive_mutex& mutex()
{
    static std::recursive_mutex m;
    return m;
}

ScopedLock::ScopedLock()
    : guard_ (mutex())
{
}
} // namespace Hdf5AccessLock
