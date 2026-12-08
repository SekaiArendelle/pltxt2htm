#pragma once

#include <cstdint>

#include <pltxt2htm/numeric/details/integer_operator_support.hh>
#include <pltxt2htm/numeric/uint128.hh>
#include <pltxt2htm/numeric/uint192.hh>

namespace pltxt2htm_test::numeric_details {

namespace numeric = ::pltxt2htm::numeric;
using ::pltxt2htm::numeric::UInt128;
using ::pltxt2htm::numeric::UInt192;

[[nodiscard]] constexpr auto make(::std::uint64_t const low, ::std::uint64_t const middle = 0,
                                  ::std::uint64_t const high = 0) -> numeric::UInt192 {
    return numeric::UInt192{low} | (numeric::UInt192{middle} << 64) | (numeric::UInt192{high} << 128);
}

[[nodiscard]] constexpr auto low64(numeric::UInt128 const value) -> ::std::uint64_t {
    return static_cast<::std::uint64_t>(value);
}

[[nodiscard]] constexpr auto high64(numeric::UInt128 const value) -> ::std::uint64_t {
    return static_cast<::std::uint64_t>(value >> 64);
}

#if defined(__SIZEOF_INT128__)
using ::pltxt2htm::numeric::details::NativeInt128;
using ::pltxt2htm::numeric::details::NativeUInt128;

[[nodiscard]] constexpr auto native_128_matches(numeric::UInt128 const actual, NativeUInt128 const expected) noexcept
    -> bool {
    return low64(actual) == static_cast<::std::uint64_t>(expected) &&
           high64(actual) == static_cast<::std::uint64_t>(expected >> 64);
}
#endif

} // namespace pltxt2htm_test::numeric_details
