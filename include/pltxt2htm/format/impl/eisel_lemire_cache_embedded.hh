/**
 * @file eisel_lemire_cache_embedded.hh
 * @brief Embedded power-of-five cache for decimal-to-binary conversion.
 * @note Included by eisel_lemire_cache.hh on little-endian targets with #embed.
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
/// Return the cached powers for decimal exponents [-342, 308], stored as
/// little-endian 64-bit low/high limb pairs.
[[nodiscard]]
consteval auto eisel_lemire_cache_table() noexcept
    -> ::pltxt2htm::container::Array<::pltxt2htm::numeric::UInt128, 651> {
    return ::std::bit_cast<::pltxt2htm::container::Array<::pltxt2htm::numeric::UInt128, 651>>(
        ::pltxt2htm::container::Array<unsigned char, 651 * 16>{
#embed "eisel_lemire_cache.bin"
        });
}
#if defined(__clang__)
    #pragma clang diagnostic pop
#elif defined(__GNUC__)
    #pragma GCC diagnostic pop
#endif

} // namespace pltxt2htm::format::details
