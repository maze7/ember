#pragma once

// Compiler attributes and low-level checks shared across Ember. Keep
// dependencies minimal since this header is included widely.

// Separation for independently written data to reduce false sharing. Override
// for targets that need more than 64 bytes.
#ifndef EMBER_CACHE_LINE
    #define EMBER_CACHE_LINE 64
#endif

static_assert((EMBER_CACHE_LINE & (EMBER_CACHE_LINE - 1)) == 0,
              "EMBER_CACHE_LINE must be a power of two");
