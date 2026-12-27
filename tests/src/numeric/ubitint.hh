#pragma once

#include <compare>
#include <concepts>
#include <cstdint>
#include <limits>
#include <memory>
#include <type_traits>

#include <doctest/doctest.h>
#include <pltxt2htm/numeric/bit.hh>
#include <pltxt2htm/numeric/ubitint.hh>

namespace pltxt2htm_test::numeric_details {

template<typename L, typename R>
concept bitint_addition_available = requires(L const& left, R const& right) { left + right; };

template<typename L, typename R>
concept bitint_equality_available = requires(L const& left, R const& right) { left == right; };

template<typename L, typename R>
concept bitint_assignment_available = requires(L& left, R const& right) { left = right; };

template<typename L, typename R>
concept bitint_shift_available = requires(L const& left, R const& right) { left << right; };

template<::std::size_t N>
[[nodiscard]]
constexpr auto make_bitint(::std::uint64_t const low, ::std::uint64_t const high = 0)
    -> ::pltxt2htm::numeric::UBitInt<N> {
    using ::pltxt2htm::numeric::UBitInt;
    if constexpr (N <= 64) {
        return UBitInt<N>{low};
    }
    else {
        return UBitInt<N>{low} | (UBitInt<N>{high} << 64);
    }
}

} // namespace pltxt2htm_test::numeric_details

TEST_SUITE("numeric_integers") {
    TEST_CASE("ubitint-construction-and-conversion") {
        using ::pltxt2htm::numeric::UBitInt;
        using ::pltxt2htm_test::numeric_details::make_bitint;
        using U1 = UBitInt<1>;
        using U12 = UBitInt<12>;
        using U100 = UBitInt<100>;

        static_assert(!::std::is_convertible_v<unsigned, U12>);
        static_assert(::std::is_convertible_v<unsigned char, U12>);
        static_assert(!::std::is_convertible_v<int, U12>);
        static_assert(::std::is_convertible_v<U12, unsigned>);
        static_assert(::std::is_convertible_v<U12, int>);
        static_assert(!::std::is_convertible_v<U12, unsigned char>);
        static_assert(!::std::is_convertible_v<U12, bool>);
        static_assert(::std::is_convertible_v<bool, U1>);
        static_assert(::std::is_convertible_v<UBitInt<7>, signed char>);
        static_assert(!::std::is_convertible_v<UBitInt<8>, signed char>);
        static_assert(::std::is_convertible_v<UBitInt<8>, unsigned char>);
        static_assert(!::std::is_convertible_v<UBitInt<9>, unsigned char>);
        static_assert(::std::is_constructible_v<U12, int>);
        static_assert(::std::is_constructible_v<U12, unsigned>);
        static_assert(!::std::is_constructible_v<U12, double>);
        static_assert(::std::is_convertible_v<U12, UBitInt<16>>);
        static_assert(!::std::is_convertible_v<UBitInt<16>, U12>);
        static_assert(::std::is_constructible_v<U12, UBitInt<16>>);
        static_assert(::std::is_assignable_v<UBitInt<16>&, U12>);
        static_assert(!::std::is_assignable_v<U12&, UBitInt<16>>);
        static_assert(::std::is_assignable_v<U12&, ::std::uint8_t>);
        static_assert(!::std::is_assignable_v<U12&, ::std::uint16_t>);
        static_assert(!::std::is_assignable_v<U12&, int>);

        CHECK(U12{0x1abc} == U12{0xabc});
        CHECK(U12{-1} == U12{0xfff});
        CHECK(U12{static_cast<::std::int64_t>(-1)} == U12{0xfff});
        CHECK(~U12{} == U12{0xfff});
        CHECK(static_cast<unsigned>(U12{0xfff}) == 0xfffu);
        CHECK(static_cast<unsigned char>(U12{0x1ff}) == 0xffu);
        CHECK(static_cast<bool>(U12{0x100}));
        CHECK_FALSE(static_cast<bool>(U12{}));
        CHECK_FALSE(!U12{0x100});
        CHECK(!U12{});

        CHECK(U1{0x3} == U1{1});
        CHECK(U1{-1} == U1{1});
        CHECK(~U1{} == U1{1});

        unsigned const widened = U12{0xabc};
        CHECK(widened == 0xabcu);
        unsigned char const narrowed = static_cast<unsigned char>(U12{0xabc});
        CHECK(narrowed == 0xbcu);
        U12 const from_narrow_source = static_cast<unsigned char>(0xab);
        CHECK(from_narrow_source == 0xabu);
        UBitInt<16> const widened_width = U12{0xabc};
        CHECK(widened_width == UBitInt<16>{0xabc});
        auto const narrowed_width = static_cast<U12>(UBitInt<16>{0x1abc});
        CHECK(narrowed_width == U12{0xabc});
        CHECK(UBitInt<100>{U12{0xabc}} == UBitInt<100>{0xabc});
        CHECK(static_cast<U12>((UBitInt<100>{1} << 90) | UBitInt<100>{0x1abc}) == U12{0xabc});

        auto const max100 = ~U100{};
        CHECK(static_cast<::std::uint64_t>(max100) == 0xFFFFFFFFFFFFFFFFull);
        CHECK(static_cast<::std::uint64_t>(max100 >> 64) == 0xFFFFFFFFFull);
        CHECK(static_cast<::std::uint32_t>(max100) == 0xFFFFFFFFu);
        CHECK(static_cast<::std::uint8_t>(max100) == 0xFFu);

        auto const high_bit = U100{1} << 99;
        CHECK(static_cast<bool>(high_bit));
        CHECK(static_cast<::std::uint64_t>(high_bit) == 0);
        CHECK(static_cast<::std::uint64_t>(high_bit >> 64) == 0x800000000ull);
        CHECK(make_bitint<100>(0xabcdef0123456789ull, 0x123456789ull) ==
              (U100{0xabcdef0123456789ull} | (U100{0x123456789ull} << 64)));
    }

    TEST_CASE("ubitint-arithmetic") {
        using ::pltxt2htm::numeric::UBitInt;
        using U12 = UBitInt<12>;

        CHECK(U12{0xfff} + U12{1} == 0);
        CHECK(U12{0xfff} + U12{1} == U12{0});
        CHECK(1 + U12{0xfff} == UBitInt<32>{0x1000});
        CHECK(U12{1} + 0x1000u == UBitInt<32>{0x1001});
        CHECK(0x1000u + U12{1} == UBitInt<32>{0x1001});
        CHECK(U12{1} != 0x1001u);
        CHECK(U12{0xfff} + static_cast<signed char>(1) == U12{0});
        CHECK(U12{0xfff} + 1 == UBitInt<32>{0x1000});
        static_assert(U12{0xfff} != static_cast<signed char>(-1));
        static_assert(static_cast<signed char>(-1) != U12{0xfff});
        static_assert(U12{0xfff} != -1);
        static_assert(U12{0} > -1 && -1 < U12{0});
        static_assert(!(U12{0} < -1));
        static_assert(U12{0xfff} > static_cast<signed char>(-1));
        static_assert(-1 < UBitInt<100>{0});
        static_assert(U12{0} == 0 && 4096 > U12{0xfff});
        CHECK((U12{0x10} & static_cast<unsigned short>(0x1f)) == U12{0x10});
        CHECK((U12{0x30} / static_cast<unsigned short>(3)) == UBitInt<16>{0x10});
        CHECK((static_cast<signed char>(-1) + U12{1}) == U12{0});
        CHECK((U12{0xfff} <=> -1) == ::std::strong_ordering::greater);
        CHECK(U12{0} - U12{1} == U12{0xfff});
        CHECK(U12{0x7ff} * U12{2} == U12{0xffe});
        CHECK(U12{0x800} * U12{2} == U12{0});
        CHECK(U12{0xabc} / U12{0x12} == U12{0x98});
        CHECK(U12{0xabc} % U12{0x12} == U12{0xc});
        CHECK(U12{0xabc} % U12{0x10} == U12{0xc});
        CHECK(U12{5} / 2 == 2);
        CHECK(5 / U12{2} == 2);
        CHECK(U12{5} % 2 == 1);
        CHECK(5 % U12{2} == 1);

        CHECK(U12{5} + -2 == 3);
        CHECK(-2 + U12{5} == 3);
        CHECK(U12{5} - -2 == 7);
        CHECK(U12{5} * -2 == (U12{0} - 10));
        CHECK(-2 * U12{5} == (U12{0} - 10));
        CHECK(-U12{1} == U12{0xfff});
        CHECK(+U12{5} == 5);
        CHECK(~U12{0} == U12{0xfff});

        auto const n = (U12{0x80} * U12{0x20});
        CHECK(n == 0);

        auto value = U12{12};
        value += U12{5};
        value -= U12{2};
        value *= U12{3};
        value /= U12{4};
        value %= U12{7};
        CHECK(value == 4);
        value = U12{3};
        value <<= 4;
        CHECK(value == 48);
        value >>= 2;
        CHECK(value == 12);
        value = U12{12};
        value |= U12{0x18};
        value &= U12{0x1e};
        value ^= U12{0x1c};
        CHECK(value == 0);

        value = U12{0xfff};
        CHECK(value++ == U12{0xfff});
        CHECK(value == 0);
        CHECK(++value == 1);
        CHECK(value-- == 1);
        CHECK(value == 0);
        CHECK(--value == U12{0xfff});
    }

    TEST_CASE("ubitint-large-width-arithmetic") {
        using ::pltxt2htm::numeric::UBitInt;
        using ::pltxt2htm_test::numeric_details::make_bitint;
        using U100 = UBitInt<100>;
        using U192 = UBitInt<192>;

        auto const max100 = ~U100{};
        CHECK(max100 + 1 == 0);
        CHECK(U100{0} - 1 == max100);
        CHECK(max100 / U100{7} == make_bitint<100>(0x2492492492492492ull, 0x249249249ull));
        CHECK(max100 % U100{7} == 1);

        auto const a = (U100{1} << 80) + 3;
        auto const b = (U100{1} << 70) + 5;
        CHECK(a * b == (U100{5} << 80) + (U100{3} << 70) + 15);

        auto const numerator = make_bitint<100>(0xabcdef0123456789ull, 0x123456789ull);
        auto const divisor = U100{0xfedcba9876543ull};
        auto const quotient = U100{0x124924924924ull};
        auto const remainder = U100{0x91b7584250f1dull};
        CHECK(numerator / divisor == quotient);
        CHECK(numerator % divisor == remainder);
        CHECK(quotient * divisor + remainder == numerator);
        CHECK(numerator % (U100{1} << 80) == make_bitint<100>(0xabcdef0123456789ull, 0x6789ull));

        auto const wide_left = (U192{1} << 128) + 3;
        auto const wide_right = (U192{1} << 100) + 5;
        CHECK(wide_left * wide_right == (U192{5} << 128) + (U192{3} << 100) + 15);
        CHECK(~U192{} + 1 == 0);
        CHECK(((U192{1} << 191) >> 191) == 1);
    }

    TEST_CASE("ubitint-shifts-and-bit-queries") {
        using ::pltxt2htm::numeric::bit_width;
        using ::pltxt2htm::numeric::bittest;
        using ::pltxt2htm::numeric::UBitInt;
        using ::pltxt2htm_test::numeric_details::make_bitint;
        using U100 = UBitInt<100>;

        auto const value = U100{0xabcdef0123456789ull};
        CHECK((value << 63) == make_bitint<100>(0x8000000000000000ull, 0x91a2b3c4ull));
        CHECK((value >> 1) == U100{0x55e6f78091a2b3c4ull});
        CHECK((value << 64) == make_bitint<100>(0, 0x123456789ull));
        CHECK(((value << 64) >> 64) == U100{0x123456789ull});
        CHECK((value << 99) == (U100{1} << 99));
        CHECK((value >> 99) == 0);
        CHECK((U100{1} << 99) == (U100{1} << U100{99}));
        CHECK((value << U100{64}) == make_bitint<100>(0, 0x123456789ull));
        CHECK((U100{156} >> U100{3}) == 19);
        CHECK((U100{1} << 0) == 1);
        CHECK((U100{1} >> 0) == 1);

        static_assert(::std::same_as<decltype(1u << U100{3}), unsigned>);
        static_assert(::std::same_as<decltype(static_cast<unsigned char>(1) << U100{8}), int>);
        CHECK((1u << U100{3}) == 8u);
        CHECK((64u >> U100{3}) == 8u);
        CHECK((static_cast<unsigned char>(1) << U100{8}) == 256);

        auto shifted = value;
        shifted <<= U100{64};
        CHECK(shifted == make_bitint<100>(0, 0x123456789ull));
        shifted >>= U100{64};
        CHECK(shifted == U100{0x123456789ull});

        CHECK(bit_width(U100{}) == 0);
        CHECK(bit_width(value) == 64);
        CHECK(bit_width(U100{1} << 99) == 100);
        CHECK(bittest(U100{1} << 99, 99));
        CHECK_FALSE(bittest(U100{1} << 99, 98));
        CHECK(bittest(value, 0));
        CHECK(bittest(value, 63));
        CHECK_FALSE(bittest(value, 64));
        CHECK((~U100{} >> 99) == 1);
    }

    TEST_CASE("ubitint-single-bit") {
        using ::pltxt2htm::numeric::bit_width;
        using ::pltxt2htm::numeric::bittest;
        using ::pltxt2htm::numeric::UBitInt;
        using U1 = UBitInt<1>;

        CHECK(U1{1} + U1{1} == 0);
        CHECK(U1{0} - U1{1} == 1);
        CHECK(U1{1} * U1{1} == 1);
        CHECK(U1{1} / U1{1} == 1);
        CHECK(U1{1} % U1{1} == 0);
        CHECK((U1{1} << U1{0}) == 1);
        CHECK((U1{1} >> U1{0}) == 1);
        CHECK(~U1{0} == 1);
        CHECK(U1{1} == true);
        CHECK(false == U1{0});
        CHECK(static_cast<bool>(U1{1}));
        CHECK(bit_width(U1{1}) == 1);
        CHECK(bittest(U1{1}, 0));

        auto value = U1{1};
        value++;
        CHECK(value == 0);
        value--;
        CHECK(value == 1);
    }

    TEST_CASE("ubitint-built-in-destinations") {
        using ::pltxt2htm::numeric::UBitInt;
        using U32 = UBitInt<32>;
        using U100 = UBitInt<100>;
        auto wide = U100{2};
        wide += -1;
        CHECK(wide == 1);
        int shifted = 2;
        shifted <<= U100{1};
        CHECK(shifted == 4);
        shifted >>= U100{1};
        CHECK(shifted == 2);

        unsigned narrow = 0xffffffffu;
        CHECK(::std::addressof(narrow += U32{2}) == ::std::addressof(narrow));
        CHECK(narrow == 1);
        narrow -= U32{3};
        CHECK(narrow == 0xfffffffeu);
        narrow *= U32{3};
        CHECK(narrow == 0xfffffffau);
        narrow /= U32{4};
        CHECK(narrow == 0x3ffffffeu);
        narrow %= U32{0x10};
        CHECK(narrow == 0xeu);
        narrow |= U32{0x10};
        narrow &= U32{0x1e};
        narrow ^= U32{0x1c};
        CHECK(narrow == 2);
        narrow <<= U100{2};
        CHECK(narrow == 8);
        narrow >>= U100{1};
        CHECK(narrow == 4);

        ::std::uint8_t byte{255};
        byte += UBitInt<8>{1};
        CHECK(byte == 0);
        byte = 0x81;
        CHECK((byte << U100{1}) == 0x102);
        CHECK(::std::addressof(byte <<= U100{1}) == ::std::addressof(byte));
        CHECK(byte == 2);
        byte >>= UBitInt<8>{1};
        CHECK(byte == 1);
        byte <<= U100{8};
        CHECK(byte == 0);

        ::std::int8_t signed_byte = 64;
        signed_byte <<= U100{1};
        CHECK(signed_byte == -128);
        signed_byte >>= U100{1};
        CHECK(signed_byte == -64);

        bool flag = true;
        flag <<= U100{1};
        CHECK(flag);
        flag >>= U100{1};
        CHECK_FALSE(flag);
    }

    TEST_CASE("ubitint-class-contract") {
        using ::pltxt2htm::numeric::UBitInt;
        using ::pltxt2htm_test::numeric_details::bitint_addition_available;
        using ::pltxt2htm_test::numeric_details::bitint_assignment_available;
        using ::pltxt2htm_test::numeric_details::bitint_equality_available;
        using ::pltxt2htm_test::numeric_details::bitint_shift_available;
        using U100 = UBitInt<100>;

        constexpr auto limb_bits = ::std::numeric_limits<::std::size_t>::digits;
        constexpr auto limb_count = 100 / limb_bits + (100 % limb_bits != 0 ? 1 : 0);
        static_assert(sizeof(U100) == limb_count * sizeof(::std::size_t));
        static_assert(::std::is_trivially_copyable_v<U100>);
        static_assert(::std::is_standard_layout_v<U100>);
        static_assert(!::std::is_assignable_v<U100, int>);
        static_assert(!::std::is_assignable_v<U100&, int>);
        static_assert(::std::is_assignable_v<U100&, unsigned>);
        static_assert(::std::is_convertible_v<unsigned, U100>);
        static_assert(!::std::is_convertible_v<U100, unsigned>);
        static_assert(!::std::is_convertible_v<U100, ::std::uint64_t>);
        static_assert(!::std::is_convertible_v<int, U100>);
        static_assert(!::std::is_convertible_v<U100, int>);
        static_assert(!::std::is_convertible_v<U100, bool>);
        static_assert(::std::same_as<decltype(U100{} + 1), UBitInt<100>>);
        static_assert(::std::same_as<decltype(1 + U100{}), UBitInt<100>>);
        static_assert(::std::same_as<decltype(UBitInt<12>{} + 1), UBitInt<32>>);
        static_assert(::std::same_as<decltype(UBitInt<12>{} + 1u), UBitInt<32>>);
        static_assert(::std::same_as<decltype(UBitInt<12>{} + static_cast<signed char>(1)), UBitInt<12>>);
        static_assert(::std::same_as<decltype(static_cast<unsigned short>(1) + UBitInt<12>{}), UBitInt<16>>);
        static_assert(::std::same_as<decltype(UBitInt<12>{} / static_cast<unsigned short>(1)), UBitInt<16>>);
        static_assert(::std::same_as<decltype(U100{} + U100{}), U100>);
        static_assert(::std::same_as<decltype(1u << U100{0}), unsigned>);
        static_assert(noexcept(U100{} + 1));
        static_assert(noexcept(1 + U100{}));
        static_assert(noexcept(U100{} + U100{}));
        static_assert(noexcept(U100{} << U100{0}));
        static_assert(noexcept(1u << U100{0}));
        static_assert(bitint_addition_available<U100, UBitInt<101>>);
        static_assert(bitint_equality_available<U100, UBitInt<101>>);
        static_assert(!bitint_assignment_available<U100, UBitInt<101>>);
        static_assert(bitint_shift_available<U100, UBitInt<101>>);
        static_assert(bitint_addition_available<UBitInt<12>, UBitInt<13>>);
        static_assert(bitint_equality_available<UBitInt<12>, UBitInt<13>>);
        static_assert(bitint_shift_available<UBitInt<12>, UBitInt<13>>);
        static_assert(::std::same_as<decltype(U100{} + UBitInt<101>{}), UBitInt<101>>);
        static_assert(::std::same_as<decltype(UBitInt<101>{} + U100{}), UBitInt<101>>);
        static_assert(::std::same_as<decltype(U100{} << UBitInt<101>{0}), U100>);
        static_assert(::std::same_as<decltype(UBitInt<101>{} >> U100{0}), UBitInt<101>>);
        static_assert(!bitint_addition_available<U100, double>);
        static_assert(!bitint_addition_available<double, U100>);
        static_assert(!bitint_addition_available<U100, void*>);
    }

    TEST_CASE("ubitint-mixed-widths") {
        using ::pltxt2htm::numeric::UBitInt;
        using U8 = UBitInt<8>;
        using U12 = UBitInt<12>;
        using U13 = UBitInt<13>;
        using U16 = UBitInt<16>;
        using U100 = UBitInt<100>;

        static_assert(::std::same_as<decltype(U12{} + U13{}), U13>);
        static_assert(::std::same_as<decltype(U13{} + U12{}), U13>);
        static_assert(::std::same_as<decltype(U12{} - U13{}), U13>);
        static_assert(::std::same_as<decltype(U12{} * U13{}), U13>);
        static_assert(::std::same_as<decltype(U12{} / U13{}), U13>);
        static_assert(::std::same_as<decltype(U12{} % U13{}), U13>);
        static_assert(::std::same_as<decltype(U12{} & U13{}), U13>);
        static_assert(::std::same_as<decltype(U12{} | U13{}), U13>);
        static_assert(::std::same_as<decltype(U12{} ^ U13{}), U13>);
        static_assert(::std::same_as<decltype(U12{} == U13{}), bool>);
        static_assert(::std::same_as<decltype(U12{} <=> U13{}), ::std::strong_ordering>);
        static_assert(::std::same_as<decltype(U12{} << U13{0}), U12>);
        static_assert(::std::same_as<decltype(U13{} >> U12{0}), U13>);
        static_assert(U12{0xfff} + U13{1} == U13{0x1000});
        static_assert(U12{0xabc} / U13{0x12} == U13{0x98});
        static_assert(U13{U12{0xabc}} == U13{0xabc});

        CHECK(U12{0xfff} + U13{1} == U13{0x1000});
        CHECK(U12{0xfff} - U13{1} == U13{0xffe});
        CHECK(U12{0} - U13{1} == U13{0x1fff});
        CHECK(U8{0xff} * U16{0x101} == U16{0xffff});
        CHECK(U12{0xabc} / U13{0x12} == U13{0x98});
        CHECK(U12{0xabc} % U13{0x12} == U13{0xc});
        CHECK((U12{0xfff} & U13{0x100}) == U13{0x100});
        CHECK((U12{0x100} | U13{0x1}) == U13{0x101});
        CHECK((U12{0x1ff} ^ U13{0x100}) == U13{0xff});
        CHECK(U12{5} == U13{5});
        CHECK(U12{5} != U13{6});
        CHECK(U12{5} < U13{7});
        CHECK(U13{7} >= U12{7});
        CHECK(U12{0xfff} < U13{0x1000});
        CHECK_FALSE(U12{0xfff} == U13{0x1fff});
        CHECK(U13{0x1000} / U12{0x10} == U13{0x100});
        CHECK(U12{5} / (U100{1} << 80) == U100{0});
        CHECK(U12{5} % (U100{1} << 80) == U100{5});
        CHECK((U12{0x1} << U13{4}) == U12{0x10});
        CHECK((U13{0x10} >> U12{4}) == U13{1});
        CHECK((U12{0x1} << U100{4}) == U12{0x10});
        CHECK((U100{0x1} << U12{4}) == U100{0x10});

        auto compound = U12{0xff0};
        static_assert(::std::same_as<decltype(compound += U8{}), U12&>);
        compound += U8{0x20};
        CHECK(compound == U12{0x10});
        compound >>= U13{4};
        CHECK(compound == U12{0x1});
        compound = U12{0xfff};
        compound -= U8{0x1};
        CHECK(compound == U12{0xffe});
        compound = U12{0x800};
        compound *= U8{2};
        CHECK(compound == U12{0});
        compound = U12{0xabc};
        compound /= U8{0x12};
        CHECK(compound == U12{0x98});
        compound = U12{0xabc};
        compound %= U8{0x12};
        CHECK(compound == U12{0xc});
        compound = U12{0xfff};
        compound &= UBitInt<9>{0x100};
        CHECK(compound == U12{0x100});
        compound = U12{0x100};
        compound |= U8{0x1};
        CHECK(compound == U12{0x101});
        compound = U12{0x1ff};
        compound ^= UBitInt<9>{0x100};
        CHECK(compound == U12{0xff});
        compound = U12{0x1};
        compound <<= U13{4};
        CHECK(compound == U12{0x10});
    }

#if defined(__SIZEOF_INT128__)
    TEST_CASE("ubitint-native-128-interoperability") {
        using ::pltxt2htm::numeric::details::NativeInt128;
        using ::pltxt2htm::numeric::details::NativeUInt128;
        using ::pltxt2htm::numeric::UBitInt;
        using U192 = UBitInt<192>;

        constexpr auto source = (NativeUInt128{0xFEDCBA9876543210ull} << 64) | NativeUInt128{0x123456789ABCDEF0ull};
        constexpr U192 value = source;
        static_assert(static_cast<NativeUInt128>(value) == source);
        static_assert((value >> 128) == 0);
        static_assert(static_cast<NativeInt128>(~U192{}) == -1);

        constexpr auto signed_min = -(NativeInt128{1} << 126) - (NativeInt128{1} << 126);
        constexpr U192 negative{signed_min};
        static_assert(static_cast<NativeInt128>(negative) == signed_min);
        static_assert(static_cast<NativeInt128>(U192{-1}) == -1);
        static_assert(static_cast<NativeUInt128>(U192{source}) == source);
    }
#endif
}
