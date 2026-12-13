#pragma once

namespace ember
{
    // Returns "major.minor.patch". This is a function rather than a macro so
    // a game reports the version of Ember it actually linked, not the headers
    // it happened to be compiled against.
    [[nodiscard]] const char* version() noexcept;
}
