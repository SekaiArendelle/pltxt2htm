/**
 * @file dragonbox_cache.hh
 * @brief Binary64 power-of-ten cache for the Dragonbox conversion algorithm.
 * @details Embeds dragonbox_cache.bin when #embed is available on a little-endian
 *          target; uses dragonbox_cache_fallback.hh when #embed is unavailable,
 *          and fails compilation if #embed is supported but the binary is missing.
 *
 * Dragonbox algorithm credit: Junekey Jeon.
 */

#pragma once

#if defined(__has_embed)
    #if !__has_embed("dragonbox_cache.bin")
        #error "dragonbox_cache.bin is missing"
    #endif

    #if defined(__BYTE_ORDER__) && defined(__ORDER_LITTLE_ENDIAN__) && (__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
        #include "dragonbox_cache_embedded.hh"
    #else
        #include "dragonbox_cache_fallback.hh"
    #endif
#else
    #include "dragonbox_cache_fallback.hh"
#endif
