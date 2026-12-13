#include <ember/core/version.h>

namespace ember
{
    const char* version() noexcept
    {
        // Injected by CMake from project(Ember VERSION ...)
        return EMBER_VERSION_STRING;
    }
}
