/**
 * @file eisel_lemire_cache.hh
 * @brief Power-of-five cache for the Eisel-Lemire conversion algorithm.
 * @details Embeds eisel_lemire_cache.bin when #embed is available on a little-endian
 *          target; otherwise uses the equivalent textual table.
 */

#pragma once

#if defined(__has_embed)
    #if !__has_embed("eisel_lemire_cache.bin")
        #error "eisel_lemire_cache.bin is missing"
    #endif

    #if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
        #include "eisel_lemire_cache_embedded.hh"
    #else
        #include "eisel_lemire_cache_fallback.hh"
    #endif
#else
    #include "eisel_lemire_cache_fallback.hh"
#endif
