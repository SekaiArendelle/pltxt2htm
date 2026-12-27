#pragma once

#include <concepts>
#include <cstdint>
#include <limits>

#include <doctest/doctest.h>
#include <pltxt2htm/numeric/bit.hh>
#include <pltxt2htm/numeric/ubitint.hh>

#include "details/integer_test_support.hh"

namespace pltxt2htm_test::numeric_details {

template<typename T>
concept bit_width_available = requires(T const value) { numeric::bit_width(value); };

} // namespace pltxt2htm_test::numeric_details

TEST_SUITE("numeric_integers") {
    TEST_CASE("uint128-operations") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm_test::numeric_details::high64;
        using ::pltxt2htm_test::numeric_details::low64;

        auto const product = UInt128{0xFFFFFFFFFFFFFFFFull} * 0xFFFFFFFFFFFFFFFFull;
        CHECK(low64(product) == 1);
        CHECK(high64(product) == 0xFFFFFFFFFFFFFFFEull);
        CHECK(static_cast<bool>(product));
        CHECK_FALSE(static_cast<bool>(UInt128{}));
        CHECK_FALSE(static_cast<bool>(UInt128{0}));
        auto const high_only = UInt128{0x100000000ull} * 0x100000000ull;
        CHECK(low64(high_only) == 0);
        CHECK(high64(high_only) == 1);
        CHECK(static_cast<bool>(high_only));

        CHECK(high64(product >> 0) == 0xFFFFFFFFFFFFFFFEull);
        CHECK(low64(product >> 0) == 1);
        CHECK(high64(product >> 63) == 1);
        CHECK(low64(product >> 63) == 0xFFFFFFFFFFFFFFFCull);
        CHECK(high64(product >> 64) == 0);
        CHECK(low64(product >> 64) == 0xFFFFFFFFFFFFFFFEull);
        CHECK(high64(product >> 127) == 0);
        CHECK(low64(product >> 127) == 1);
        static_assert(((UInt128{1} << 127) >> 127) == 1);
    }

    TEST_CASE("bitwise-and") {
        using ::pltxt2htm::numeric::UInt192;
        using ::pltxt2htm_test::numeric_details::make;

        auto const value = make(0x1111222233334444ull, 0x5555666677778888ull, 0x9999AAAABBBBCCCCull);
        CHECK((value & make(0xFFFFFFFFFFFFFFFFull)) == make(0x1111222233334444ull));
        CHECK((value & make(0, 0xFFFFFFFFFFFFFFFFull)) == make(0, 0x5555666677778888ull));
        CHECK((value & make(0, 0, 0xFFFFFFFFFFFFFFFFull)) == make(0, 0, 0x9999AAAABBBBCCCCull));
        CHECK((value & make(0xFFFF0000FFFF0000ull, 0x00FF00FF00FF00FFull, 0xF0F0F0F0F0F0F0F0ull)) ==
              make(0x1111000033330000ull, 0x0055006600770088ull, 0x9090A0A0B0B0C0C0ull));
        CHECK((value & UInt192{}) == UInt192{});
    }

    TEST_CASE("full-width-192-bitwise-and-negation") {
        using namespace ::pltxt2htm_test::numeric_details;
        auto const value = make(0x1111222233334444ull, 0x5555666677778888ull, 0x9999aaaabbbbccccull);
        auto const mask = make(0xff00ff00ff00ff00ull, 0x00ff00ff00ff00ffull, 0xf0f0f0f0f0f0f0f0ull);
        CHECK((value ^ mask) == make(0xee11dd22cc33bb44ull, 0x55aa669977888877ull, 0x69695a5a4b4b3c3cull));
        CHECK(~value == make(0xeeeeddddccccbbbbull, 0xaaaa999988887777ull, 0x6666555544443333ull));
        CHECK(-(UInt192{1} << 128) == make(0, 0, 0xffffffffffffffffull));
        CHECK(-make(0, 0, 0x8000000000000000ull) == make(0, 0, 0x8000000000000000ull));
        CHECK(make(0, 0, 1) > make(0xffffffffffffffffull, 0xffffffffffffffffull, 0));
        CHECK(make(0, 1, 1) > make(0xffffffffffffffffull, 0, 1));
    }

    TEST_CASE("bittest") {
        using ::pltxt2htm::numeric::bittest;
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm::numeric::UInt192;
        using ::pltxt2htm_test::numeric_details::make;

        static_assert(bittest(false, 0) == false);
        static_assert(bittest(true, 0));
        static_assert(bittest(static_cast<::std::int8_t>(-2), 1));
        static_assert(!bittest(static_cast<::std::int8_t>(-2), 0));
        static_assert(bittest(UInt128{1} << 127, 127));
        static_assert(!bittest(UInt128{1} << 127, 126));
        static_assert(bittest(make(0, 0, 0x8000000000000000ull), 191));
        static_assert(!bittest(make(0, 0, 0x8000000000000000ull), 190));
        static_assert(noexcept(bittest(UInt192{}, 0)));
        static_assert(bittest(static_cast<::std::int8_t>(-1), 7));
#if defined(__SIZEOF_INT128__)
        static_assert(bittest(::pltxt2htm_test::numeric_details::NativeUInt128{1} << 127, 127));
        static_assert(bittest(::pltxt2htm_test::numeric_details::NativeInt128{-1}, 127));
#endif

        CHECK(bittest(::std::uint64_t{1} << 63, 63));
        CHECK_FALSE(bittest(::std::uint64_t{1} << 63, 62));
        CHECK(bittest(UInt128{1} << 63, 63));
        CHECK(bittest(UInt128{1} << 64, 64));
        CHECK(bittest(UInt128{1} << 127, 127));

        auto const wide = make(0x8000000000000001ull, 0x8000000000000001ull, 0x8000000000000001ull);
        CHECK(bittest(wide, 0));
        CHECK(bittest(wide, 63));
        CHECK(bittest(wide, 64));
        CHECK(bittest(wide, 127));
        CHECK(bittest(wide, 128));
        CHECK(bittest(wide, 191));
    }

    TEST_CASE("bit-width") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm::numeric::UInt192;
        using ::pltxt2htm::numeric::bit_width;
        using ::pltxt2htm_test::numeric_details::make;

        static_assert(bit_width(::std::uint64_t{0}) == 0);
        static_assert(bit_width(::std::uint64_t{1}) == 1);
        static_assert(bit_width(::std::uint64_t{0x8000000000000000ull}) == 64);
        static_assert(bit_width(UInt128{}) == 0);
        static_assert(bit_width(UInt128{1}) == 1);
        static_assert(bit_width(UInt128{1} << 64) == 65);
        static_assert(bit_width(UInt128{1} << 127) == 128);
        static_assert(bit_width(make(0)) == 0);
        static_assert(bit_width(make(1)) == 1);
        static_assert(bit_width(make(2)) == 2);
        static_assert(bit_width(make(0x8000000000000000ull)) == 64);
        static_assert(bit_width(make(0, 1)) == 65);
        static_assert(bit_width(make(0, 0x8000000000000000ull)) == 128);
        static_assert(bit_width(make(0, 0, 1)) == 129);
        static_assert(bit_width(make(0, 0, 0x8000000000000000ull)) == 192);
        static_assert(::std::same_as<decltype(bit_width(UInt192{})), int>);
        static_assert(noexcept(bit_width(UInt192{})));
        static_assert(!::pltxt2htm_test::numeric_details::bit_width_available<bool>);
        static_assert(!::pltxt2htm_test::numeric_details::bit_width_available<int>);
        static_assert(!::pltxt2htm_test::numeric_details::bit_width_available<char>);
        static_assert(!::pltxt2htm_test::numeric_details::bit_width_available<wchar_t>);
        static_assert(!::pltxt2htm_test::numeric_details::bit_width_available<char8_t>);
        static_assert(!::pltxt2htm_test::numeric_details::bit_width_available<char16_t>);
        static_assert(!::pltxt2htm_test::numeric_details::bit_width_available<char32_t>);
#if defined(__SIZEOF_INT128__)
        static_assert(bit_width(::pltxt2htm_test::numeric_details::NativeUInt128{1} << 127) == 128);
#endif

        CHECK(bit_width(make(0)) == 0);
        CHECK(bit_width(make(0, 1)) == 65);
        CHECK(bit_width(make(0, 0, 0x8000000000000000ull)) == 192);
    }

    TEST_CASE("shifts") {
        using ::pltxt2htm_test::numeric_details::make;

        CHECK((make(1) << 0) == make(1));
        CHECK((make(1) << 63) == make(0x8000000000000000ull));
        CHECK((make(1) << 64) == make(0, 1));
        CHECK((make(1) << 65) == make(0, 2));
        CHECK((make(1) << 128) == make(0, 0, 1));
        CHECK((make(1) << 191) == make(0, 0, 0x8000000000000000ull));
        CHECK((make(0) << 191) == make(0));

        CHECK((make(0x8000000000000000ull) >> 63) == make(1));
        CHECK((make(0, 1) >> 64) == make(1));
        CHECK((make(0, 2) >> 65) == make(1));
        CHECK((make(0, 0, 1) >> 128) == make(1));
        CHECK((make(0, 0, 0x8000000000000000ull) >> 191) == make(1));
        CHECK((make(0) >> 191) == make(0));
    }

    TEST_CASE_TEMPLATE("shift-count-types-and-boundaries", T, ::pltxt2htm::numeric::UInt128,
                       ::pltxt2htm::numeric::UInt192) {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm::numeric::UInt192;

        constexpr auto last = static_cast<unsigned>(sizeof(T) * 8 - 1);
        auto const high_bit = T{1} << last;
        CHECK((T{7} << T{3}) == 56);
        CHECK((T{56} >> UInt192{3}) == 7);
        CHECK((T{7} << UInt128{0}) == 7);
        CHECK((T{7} >> UInt192{0}) == 7);
        CHECK((T{7} << false) == 7);
        CHECK((T{7} << true) == 14);
        CHECK((T{7} >> true) == 3);
        CHECK((T{1} << static_cast<unsigned char>(last)) == high_bit);
        CHECK((~T{} >> static_cast<unsigned char>(last)) == 1);
        CHECK((~T{} >> ::std::uint64_t{last}) == 1);
        CHECK((high_bit >> UInt128{last}) == 1);
        CHECK((high_bit >> UInt192{last}) == 1);
        CHECK((T{} << UInt192{last}) == 0);
        CHECK((T{} >> UInt128{last}) == 0);

        auto value = ~T{};
        value >>= UInt128{last};
        CHECK(value == 1);
        value <<= UInt192{last};
        CHECK(value == high_bit);
        value >>= UInt128{last};
        CHECK(value == 1);
        static_assert((~T{} >> T{last}) == 1);
        static_assert(((T{1} << ::std::uint64_t{last}) >> T{last}) == 1);
#if defined(__SIZEOF_INT128__)
        using ::pltxt2htm_test::numeric_details::NativeInt128;
        using ::pltxt2htm_test::numeric_details::NativeUInt128;
        CHECK((~T{} >> NativeInt128{last}) == 1);
        CHECK((T{1} << NativeUInt128{last}) == high_bit);
        CHECK((high_bit >> NativeUInt128{last}) == 1);
#endif
    }

    TEST_CASE_TEMPLATE("shift-integral-promotion", T, ::pltxt2htm::numeric::UInt128, ::pltxt2htm::numeric::UInt192,
                       ::pltxt2htm::numeric::UBitInt<192>) {
        static_assert(::std::same_as<decltype(static_cast<unsigned char>(1) << T{8}), int>);
        static_assert(::std::same_as<decltype(static_cast<unsigned char>(128) >> T{8}), int>);
        static_assert((static_cast<unsigned char>(1) << T{8}) == 256);
        CHECK((static_cast<unsigned char>(1) << T{8}) == 256);
        CHECK((static_cast<unsigned char>(128) >> T{8}) == 0);
        CHECK((1u << T{3}) == 8u);
        CHECK((64u >> T{3}) == 8u);
        CHECK((-8 >> T{2}) == -2);
        static_assert((1u << T{3}) == 8u);

        constexpr auto last = ::std::numeric_limits<unsigned>::digits - 1;
        constexpr auto high_bit = 1u << last;
        CHECK((1u << T{last}) == high_bit);
        CHECK((high_bit >> T{last}) == 1u);
        static_assert((high_bit >> T{last}) == 1u);

        unsigned value = 1;
        value <<= T{last};
        CHECK(value == high_bit);
        value >>= T{last};
        CHECK(value == 1);
    }
}
