/**
 * @file dragonbox_cache_embedded.hh
 * @brief Embedded Binary64 power-of-ten cache for the Dragonbox conversion algorithm.
 * @note Included by dragonbox_cache.hh when #embed is available on a little-endian
 *       target. scripts/gen_dragonbox_cache.py generates both the embedded
 *       binary and the textual fallback from its Python cache table.
 * @details Embeds dragonbox_cache.bin when #embed is available on a little-endian
 *          target; otherwise includes dragonbox_cache_fallback.hh.
 */

#pragma once

#include <bit>
#include <type_traits>

#include "../../container/array.hh"
#include "../../numeric/uint128.hh"

namespace pltxt2htm::format::details {

static_assert(sizeof(::pltxt2htm::numeric::UInt128) == 16, "the embedded cache expects a 16-byte UInt128");
static_assert(::std::is_trivially_copyable_v<::pltxt2htm::numeric::UInt128>,
              "the embedded cache requires a trivially copyable UInt128");
static_assert(::std::has_unique_object_representations_v<::pltxt2htm::numeric::UInt128>,
              "the embedded cache requires a unique UInt128 representation");

#if defined(__clang__)
    #pragma clang diagnostic push
    #pragma clang diagnostic ignored "-Wc23-extensions"
#elif defined(__GNUC__)
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wc++26-extensions"
#endif
/// Return the rounded 128-bit reciprocals for decimal exponents [-292, 326],
/// stored as little-endian 64-bit low/high limb pairs.
[[nodiscard]]
consteval auto dragonbox_cache_table() noexcept -> ::pltxt2htm::container::Array<::pltxt2htm::numeric::UInt128, 619> {
    return ::std::bit_cast<::pltxt2htm::container::Array<::pltxt2htm::numeric::UInt128, 619>>(
        ::pltxt2htm::container::Array<unsigned char, 619 * 16>{
#embed "dragonbox_cache.bin"
        });
}
#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#endif

} // namespace pltxt2htm::format::details
