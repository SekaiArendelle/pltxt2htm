#pragma once

#include <cstdint>
#include <limits>
#include <type_traits>

#include <doctest/doctest.h>
#include <pltxt2htm/numeric/uint128.hh>
#include <pltxt2htm/numeric/uint192.hh>
#include <pltxt2htm/numeric/ubitint.hh>

#include "details/integer_test_support.hh"

namespace pltxt2htm_test::numeric_details {

/// True when the 128-bit conversion keeps the low 128 bits.
[[nodiscard]] constexpr auto low_128_bits_match(numeric::UInt192 const value) noexcept -> bool {
    auto const low_bits = static_cast<numeric::UInt128>(value);
    return low64(low_bits) == 0x1111222233334444ull && high64(low_bits) == 0x5555666677778888ull;
}

} // namespace pltxt2htm_test::numeric_details

TEST_SUITE("numeric_integers") {
    TEST_CASE("signed-construction") {
        using ::pltxt2htm::numeric::UInt192;
        using ::pltxt2htm_test::numeric_details::make;

        auto const all_ones = make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull);
        UInt192 const from_unsigned = 5u;
        CHECK(from_unsigned == make(5));
        CHECK(UInt192{-1} == all_ones);
        CHECK(UInt192{-2} == (make(0) - make(2)));
        CHECK(UInt192{5} == make(5));
        CHECK(UInt192{static_cast<::std::int64_t>(-1)} == all_ones);

        using ::pltxt2htm::numeric::UInt128;
        UInt128 const from_unsigned_128 = 5u;
        CHECK(static_cast<::std::uint64_t>(from_unsigned_128) == 5);
        auto const wide_source = UInt128{1} << 64;
        UInt192 const from_wide = wide_source;
        CHECK(from_wide == make(0, 1));
        CHECK(UInt192{wide_source} == make(0, 1));
        auto const wide_product = UInt128{0xFFFFFFFFFFFFFFFFull} * 0xFFFFFFFFFFFFFFFFull;
        CHECK(UInt192{wide_product} == make(1, 0xFFFFFFFFFFFFFFFEull, 0));

        auto const negative = UInt128{-1};
        CHECK(static_cast<::std::uint64_t>(negative) == 0xFFFFFFFFFFFFFFFFull);
        CHECK(static_cast<::std::uint64_t>(negative >> 64) == 0xFFFFFFFFFFFFFFFFull);
        CHECK(UInt192{negative} == make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0));
    }

    TEST_CASE("explicit-conversion") {
        using ::pltxt2htm_test::numeric_details::make;

        auto const value = make(0x1111222233334444ull, 0x5555666677778888ull, 0xFEDCBA9876543210ull);
        CHECK(static_cast<::std::uint64_t>(value) == 0x1111222233334444ull);
        CHECK(static_cast<::std::uint32_t>(value) == 0x33334444u);
        CHECK(static_cast<::std::uint8_t>(value) == 0x44u);
        CHECK(static_cast<bool>(value));
        CHECK_FALSE(static_cast<bool>(make(0)));
        CHECK(static_cast<bool>(make(0, 1)));
        CHECK(static_cast<bool>(make(0, 0, 1)));
        CHECK(::pltxt2htm_test::numeric_details::low_128_bits_match(value));
        constexpr auto wide = make(0x1111222233334444ull, 0x5555666677778888ull, 0xFEDCBA9876543210ull);
        static_assert(::pltxt2htm_test::numeric_details::low_128_bits_match(wide));
        CHECK(::pltxt2htm::numeric::UInt192{static_cast<::pltxt2htm::numeric::UInt128>(value)} ==
              make(0x1111222233334444ull, 0x5555666677778888ull));
    }

    TEST_CASE_TEMPLATE("signed-explicit-conversions", T, ::pltxt2htm::numeric::UInt128, ::pltxt2htm::numeric::UInt192,
                       ::pltxt2htm::numeric::UBitInt<192>) {
        CHECK(static_cast<::std::int8_t>(T{0xff}) == -1);
        CHECK(static_cast<::std::int16_t>(T{0x8000}) == (::std::numeric_limits<::std::int16_t>::min)());
        CHECK(static_cast<::std::int32_t>(T{1} << 31) == (::std::numeric_limits<::std::int32_t>::min)());
        CHECK(static_cast<::std::int64_t>(T{1} << 63) == (::std::numeric_limits<::std::int64_t>::min)());
        CHECK(static_cast<::std::int64_t>(~T{}) == -1);
        CHECK(static_cast<::std::int64_t>((T{1} << 64) + 7) == 7);
        static_assert(static_cast<int>(~T{}) == -1);
#if defined(__SIZEOF_INT128__)
        using ::pltxt2htm_test::numeric_details::NativeInt128;
        constexpr auto signed_min = -(NativeInt128{1} << 126) - (NativeInt128{1} << 126);
        CHECK(static_cast<NativeInt128>(T{1} << 127) == signed_min);
        CHECK(static_cast<NativeInt128>(~T{}) == -1);
        static_assert(static_cast<NativeInt128>(T{1} << 127) == signed_min);
#endif
    }

#if defined(__SIZEOF_INT128__)
    TEST_CASE("uint128-native-interoperability") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm::numeric::UInt192;
        using ::pltxt2htm_test::numeric_details::make;
        using ::pltxt2htm_test::numeric_details::native_128_matches;
        using ::pltxt2htm_test::numeric_details::NativeInt128;
        using ::pltxt2htm_test::numeric_details::NativeUInt128;

        static_assert(::std::is_convertible_v<NativeUInt128, UInt128>);
        static_assert(!::std::is_convertible_v<NativeInt128, UInt128>);
        static_assert(!::std::is_convertible_v<UInt128, NativeUInt128>);

        constexpr auto source = (NativeUInt128{0xFEDCBA9876543210ull} << 64) | NativeUInt128{0x123456789ABCDEF0ull};
        constexpr UInt128 from_unsigned = source;
        static_assert(native_128_matches(from_unsigned, source));
        static_assert(static_cast<NativeUInt128>(from_unsigned) == source);
        static_assert(noexcept(static_cast<NativeUInt128>(from_unsigned)));
        CHECK(native_128_matches(from_unsigned, source));
        CHECK(static_cast<NativeUInt128>(from_unsigned) == source);

        constexpr auto negative = -(NativeInt128{1} << 100) + 7;
        static_assert(native_128_matches(UInt128{negative}, static_cast<NativeUInt128>(negative)));
        CHECK(native_128_matches(UInt128{negative}, static_cast<NativeUInt128>(negative)));
        constexpr auto signed_min = -(NativeInt128{1} << 126) - (NativeInt128{1} << 126);
        static_assert(native_128_matches(UInt128{signed_min}, NativeUInt128{1} << 127));
        static_assert(native_128_matches(UInt128{2} * signed_min, 0));

        auto const high_bit = NativeUInt128{1} << 64;
        CHECK(native_128_matches(UInt128{3} * high_bit, NativeUInt128{3} << 64));
        CHECK(native_128_matches(high_bit * UInt128{3}, NativeUInt128{3} << 64));
        CHECK(native_128_matches(UInt128{3} * negative, NativeUInt128{3} * static_cast<NativeUInt128>(negative)));
        CHECK(native_128_matches(negative * UInt128{3}, NativeUInt128{3} * static_cast<NativeUInt128>(negative)));

        CHECK(UInt192{source} == make(0x123456789ABCDEF0ull, 0xFEDCBA9876543210ull));
        CHECK(UInt192{NativeInt128{-1}} == make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull));
        CHECK((make(1) * high_bit) == make(0, 1));
        CHECK((high_bit * make(1)) == make(0, 1));
        CHECK((make(3) * NativeInt128{-2}) == (make(0) - make(6)));
        CHECK((NativeInt128{-2} * make(3)) == (make(0) - make(6)));
        CHECK(static_cast<NativeUInt128>(make(0x123456789ABCDEF0ull, 0xFEDCBA9876543210ull, 1)) == source);
    }
#endif
}
