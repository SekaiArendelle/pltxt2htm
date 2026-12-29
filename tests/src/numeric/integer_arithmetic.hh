#pragma once

#include <array>
#include <compare>
#include <concepts>
#include <cstdint>
#include <limits>
#include <memory>

#include <doctest/doctest.h>
#include <pltxt2htm/numeric/uint128.hh>
#include <pltxt2htm/numeric/uint192.hh>

#include "details/integer_test_support.hh"

namespace pltxt2htm_test::numeric_details {

template<typename T>
[[nodiscard]]
constexpr auto mutation_checks() noexcept -> bool {
    auto value = T{12};
    if (::std::addressof(value = -1) != ::std::addressof(value) || value != ~T{}) {
        return false;
    }
    value = 12;
    if (::std::addressof(value += 5) != ::std::addressof(value) || value != 17) {
        return false;
    }
    value -= 2;
    value *= 3;
    value /= 4;
    value %= 7;
    if (value != 4) {
        return false;
    }
    value |= 0x18;
    value &= 0x1e;
    value ^= 0x1c;
    if (value != 0) {
        return false;
    }
    value = 3;
    value <<= 4;
    value >>= 2;
    if (value != 12) {
        return false;
    }
    value = ~T{};
    auto const previous_increment = value++;
    if (previous_increment != ~T{} || value != 0 || ::std::addressof(++value) != ::std::addressof(value) ||
        value != 1) {
        return false;
    }
    auto const previous_decrement = value--;
    if (previous_decrement != 1 || value != 0 || ::std::addressof(--value) != ::std::addressof(value) ||
        value != ~T{}) {
        return false;
    }
    value = 3;
    value += value;
    value *= value;
    if (value != 36) {
        return false;
    }
    value -= value;
    if (value != 0) {
        return false;
    }
    value = 5;
    value /= value;
    if (value != 1) {
        return false;
    }
    value %= value;
    if (value != 0) {
        return false;
    }
    value = 7;
    value ^= value;
    if (value != 0) {
        return false;
    }
    value = 2;
    value <<= value;
    if (value != 8) {
        return false;
    }
    value >>= value;
    return value == 0;
}

template<typename T>
[[nodiscard]]
constexpr auto short_circuit_checks() noexcept -> bool {
    unsigned evaluated{};
    if (T{} && ++evaluated) {
        return false;
    }
    if (!(T{1} || ++evaluated)) {
        return false;
    }
    return evaluated == 0 && !T{} && !!T{1};
}

/// Checks both operand orders against independently specified result limbs.
template<typename T>
[[nodiscard]] constexpr auto product_128_matches(numeric::UInt128 const left, T const right, ::std::uint64_t const low,
                                                 ::std::uint64_t const high) noexcept -> bool {
    auto const forward = left * right;
    auto const reverse = right * left;
    static_assert(::std::same_as<decltype(forward), numeric::UInt128 const>);
    static_assert(::std::same_as<decltype(reverse), numeric::UInt128 const>);
    return low64(forward) == low && high64(forward) == high && low64(reverse) == low && high64(reverse) == high;
}

#if defined(__SIZEOF_INT128__)
[[nodiscard]] constexpr auto next_numeric_random(::std::uint64_t& state) noexcept -> ::std::uint64_t {
    state ^= state << 13;
    state ^= state >> 7;
    state ^= state << 17;
    return state;
}

struct native_division_case {
    NativeUInt128 left;
    NativeUInt128 right;
    NativeUInt128 quotient;
    NativeUInt128 remainder;
    NativeUInt128 narrow_quotient;
    NativeUInt128 narrow_remainder;
    NativeUInt128 signed_quotient;
    NativeUInt128 signed_remainder;
};

// Constant evaluation keeps this oracle independent without requiring __udivti3/__umodti3
// at link time on Clang's MSVC targets.
[[nodiscard]]
consteval auto native_division_cases() -> ::std::array<native_division_case, 1024> {
    ::std::array<native_division_case, 1024> cases{};
    ::std::uint64_t state{0x243f6a8885a308d3ull};
    for (auto& item : cases) {
        auto const left_low = next_numeric_random(state);
        auto const left_high = next_numeric_random(state);
        auto const right_low = next_numeric_random(state);
        auto const right_high = next_numeric_random(state);
        auto const left = NativeUInt128{left_low} | (NativeUInt128{left_high} << 64);
        auto const right = NativeUInt128{right_low | 1u} | (NativeUInt128{right_high} << 64);
        auto const narrow = (right_low & 0x7fffffffffffffffull) | 1u;
        auto const signed_right = static_cast<NativeUInt128>(static_cast<::std::int64_t>(right_low | 1u));
        item = native_division_case{left,          right,         left / right,        left % right,
                                    left / narrow, left % narrow, left / signed_right, signed_right % right};
    }
    return cases;
}
#endif

} // namespace pltxt2htm_test::numeric_details

TEST_SUITE("numeric_integers") {
    TEST_CASE("multiply-128") {
        using ::pltxt2htm_test::numeric_details::high64;
        using ::pltxt2htm_test::numeric_details::low64;

        auto result = ::pltxt2htm::numeric::UInt128{1234567890123456789ull} * 9876543210987654321ull;
        CHECK(high64(result) == 660998117878163465ull);
        CHECK(low64(result) == 5547335688409725829ull);

        result = ::pltxt2htm::numeric::UInt128{9007199254740993ull} * 2;
        CHECK(high64(result) == 0);
        CHECK(low64(result) == 18014398509481986ull);

        result = ::pltxt2htm::numeric::UInt128{0x100000000ull} * 0x100000000ull;
        CHECK(high64(result) == 1);
        CHECK(low64(result) == 0);

        result = ::pltxt2htm::numeric::UInt128{0xFFFFFFFFFFFFFFFFull} * 0xFFFFFFFFFFFFFFFFull;
        CHECK(high64(result) == 0xFFFFFFFFFFFFFFFEull);
        CHECK(low64(result) == 1);

        result = ::pltxt2htm::numeric::UInt128{0xFFFFFFFFFFFFFFFFull} * 3;
        CHECK(high64(result) == 2);
        CHECK(low64(result) == 18446744073709551613ull);

        // Multiplication is modulo 2^128, like the UInt192 operators.
        result = (::pltxt2htm::numeric::UInt128{0xFFFFFFFFFFFFFFFFull} * 0xFFFFFFFFFFFFFFFFull) * 2;
        CHECK(high64(result) == 0xFFFFFFFFFFFFFFFCull);
        CHECK(low64(result) == 2);
    }

    TEST_CASE("multiply-128-signed-operands") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm_test::numeric_details::product_128_matches;

        auto const high_bit = UInt128{1} << 64;
        auto const all_ones = UInt128{0xFFFFFFFFFFFFFFFFull} + (UInt128{0xFFFFFFFFFFFFFFFFull} << 64);

        CHECK(product_128_matches(UInt128{}, -1, 0, 0));
        CHECK(product_128_matches(UInt128{1}, -1, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull));
        CHECK(product_128_matches(UInt128{3}, -2, 0xFFFFFFFFFFFFFFFAull, 0xFFFFFFFFFFFFFFFFull));
        CHECK(product_128_matches(high_bit, -1, 0, 0xFFFFFFFFFFFFFFFFull));
        CHECK(product_128_matches(all_ones, -1, 1, 0));

        CHECK(product_128_matches(UInt128{2}, (::std::numeric_limits<::std::int8_t>::min)(), 0xFFFFFFFFFFFFFF00ull,
                                  0xFFFFFFFFFFFFFFFFull));
        CHECK(product_128_matches(UInt128{2}, (::std::numeric_limits<::std::int16_t>::min)(), 0xFFFFFFFFFFFF0000ull,
                                  0xFFFFFFFFFFFFFFFFull));
        CHECK(product_128_matches(UInt128{2}, (::std::numeric_limits<::std::int32_t>::min)(), 0xFFFFFFFF00000000ull,
                                  0xFFFFFFFFFFFFFFFFull));
        CHECK(
            product_128_matches(UInt128{2}, (::std::numeric_limits<::std::int64_t>::min)(), 0, 0xFFFFFFFFFFFFFFFFull));
        CHECK(product_128_matches(high_bit, (::std::numeric_limits<::std::int64_t>::min)(), 0, 0x8000000000000000ull));
        CHECK(product_128_matches(all_ones, (::std::numeric_limits<::std::int64_t>::min)(), 0x8000000000000000ull, 0));
        CHECK(
            product_128_matches(UInt128{2}, (::std::numeric_limits<::std::int64_t>::max)(), 0xFFFFFFFFFFFFFFFEull, 0));

        CHECK(product_128_matches(high_bit, 0, 0, 0));
        CHECK(product_128_matches(high_bit, 1, 0, 1));
        CHECK(product_128_matches(high_bit, false, 0, 0));
        CHECK(product_128_matches(high_bit, true, 0, 1));
        CHECK(
            product_128_matches(UInt128{2}, (::std::numeric_limits<::std::uint64_t>::max)(), 0xFFFFFFFFFFFFFFFEull, 1));
    }

    TEST_CASE("multiply-128-wide-operands") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm_test::numeric_details::product_128_matches;

        auto const high_bit = UInt128{1} << 64;
        auto const both_limbs = high_bit + UInt128{1};
        auto const low_ones = UInt128{0xFFFFFFFFFFFFFFFFull};
        auto const all_ones = low_ones + (low_ones << 64);

        CHECK(product_128_matches(both_limbs, UInt128{}, 0, 0));
        CHECK(product_128_matches(both_limbs, UInt128{1}, 1, 1));
        CHECK(product_128_matches(high_bit, high_bit, 0, 0));
        CHECK(product_128_matches(both_limbs, both_limbs, 1, 2));
        CHECK(product_128_matches(low_ones, low_ones, 1, 0xFFFFFFFFFFFFFFFEull));
        CHECK(product_128_matches(all_ones, all_ones, 1, 0));
        CHECK(product_128_matches(high_bit + low_ones, high_bit + low_ones, 1, 0xFFFFFFFFFFFFFFFCull));
        CHECK(product_128_matches(all_ones, UInt128{2}, 0xFFFFFFFFFFFFFFFEull, 0xFFFFFFFFFFFFFFFFull));
    }

    TEST_CASE("multiply-128-constexpr") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm_test::numeric_details::product_128_matches;

        constexpr auto high_bit = UInt128{1} << 64;
        static_assert(product_128_matches(UInt128{1}, -1, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull));
        static_assert(
            product_128_matches(UInt128{2}, (::std::numeric_limits<::std::int64_t>::min)(), 0, 0xFFFFFFFFFFFFFFFFull));
        static_assert(product_128_matches(high_bit + UInt128{1}, high_bit + UInt128{1}, 1, 2));
        static_assert(product_128_matches(high_bit, high_bit, 0, 0));
    }

    TEST_CASE("uint128-arithmetic") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm_test::numeric_details::high64;
        using ::pltxt2htm_test::numeric_details::low64;

        auto const one = UInt128{1};
        auto const max = UInt128{0xFFFFFFFFFFFFFFFFull};

        auto const sum = max + one;
        CHECK(low64(sum) == 0);
        CHECK(high64(sum) == 1);

        auto const doubled = max + max;
        CHECK(low64(doubled) == 0xFFFFFFFFFFFFFFFEull);
        CHECK(high64(doubled) == 1);

        auto const difference = UInt128{} - one;
        CHECK(low64(difference) == 0xFFFFFFFFFFFFFFFFull);
        CHECK(high64(difference) == 0xFFFFFFFFFFFFFFFFull);

        auto const borrowed = (one << 64) - one;
        CHECK(low64(borrowed) == 0xFFFFFFFFFFFFFFFFull);
        CHECK(high64(borrowed) == 0);

        CHECK(low64(one << 0) == 1);
        CHECK(high64(one << 0) == 0);
        CHECK(low64(one << 63) == 0x8000000000000000ull);
        CHECK(high64(one << 63) == 0);
        CHECK(low64(one << 64) == 0);
        CHECK(high64(one << 64) == 1);
        CHECK(low64(one << 65) == 0);
        CHECK(high64(one << 65) == 2);
        CHECK(low64(one << 127) == 0);
        CHECK(high64(one << 127) == 0x8000000000000000ull);
        CHECK((UInt128{} << 127) == 0);
        CHECK((UInt128{} >> 127) == 0);
        static_assert((UInt128{1} << 127) != 0);
        static_assert((UInt128{1} >> 127) == 0);
    }

    TEST_CASE_TEMPLATE("unary-comparison-and-mixed-values", T, ::pltxt2htm::numeric::UInt128,
                       ::pltxt2htm::numeric::UInt192) {
        auto const all_ones = ~T{};
        auto const bit64 = T{1} << 64;
        CHECK(+bit64 == bit64);
        CHECK(-T{1} == all_ones);
        CHECK(-all_ones == 1);
        CHECK(~all_ones == 0);
        CHECK((~bit64 ^ all_ones) == bit64);
        CHECK(-bit64 == (~bit64 + 1u));
        CHECK((bit64 | 3) == bit64 + 3);
        CHECK((3 | bit64) == bit64 + 3);
        CHECK((bit64 & -1) == bit64);
        CHECK((-1 & bit64) == bit64);
        CHECK((bit64 ^ -1) == ~bit64);
        CHECK((-1 ^ bit64) == ~bit64);
        CHECK(T{5} + -2 == 3);
        CHECK(-2 + T{5} == 3);
        CHECK(T{5} - -2 == 7);
        CHECK(2 - T{5} == -T{3});
        CHECK(T{} < -1);
        CHECK(-1 > T{});
        CHECK(T{-1} == -1);
        CHECK(-1 == T{-1});
        CHECK_FALSE(T{-1} < 0);
        CHECK_FALSE(0 > T{-1});
        CHECK(T{1} <= 1);
        CHECK(T{1} >= 1);
        CHECK(T{1} != 2);
        CHECK((T{1} <=> 2) == ::std::strong_ordering::less);
        CHECK((2 <=> T{1}) == ::std::strong_ordering::greater);
        CHECK(bit64 > T{0xffffffffffffffffull});
        CHECK((T{1} << (sizeof(T) * 8 - 1)) > bit64);
        static_assert((T{5} + -2) == 3);
        static_assert(~T{} == -1);
        static_assert(T{} < -1);
    }

    TEST_CASE_TEMPLATE("modifying-and-short-circuit-operators", T, ::pltxt2htm::numeric::UInt128,
                       ::pltxt2htm::numeric::UInt192) {
        using namespace ::pltxt2htm_test::numeric_details;
        static_assert(mutation_checks<T>());
        static_assert(short_circuit_checks<T>());
        CHECK(mutation_checks<T>());
        CHECK(short_circuit_checks<T>());
        auto copy = T{9};
        auto const original = T{17};
        copy = original;
        CHECK(copy == 17);
        copy = T{23};
        CHECK(copy == 23);
    }

    TEST_CASE("add-subtract-compare") {
        using ::pltxt2htm_test::numeric_details::make;

        CHECK((make(0xFFFFFFFFFFFFFFFFull) + make(1)) == make(0, 1));
        CHECK((make(0, 0xFFFFFFFFFFFFFFFFull) + make(0, 1)) == make(0, 0, 1));
        CHECK((make(0, 1) - make(1)) == make(0xFFFFFFFFFFFFFFFFull));
        CHECK((make(0, 0, 1) - make(0, 1)) == make(0, 0xFFFFFFFFFFFFFFFFull));
        CHECK(make(0, 0, 1) > make(0, 1));
        CHECK(make(0, 1) < make(0, 0, 1));
        CHECK(make(1, 2, 3) == make(1, 2, 3));
    }

    TEST_CASE("multiply") {
        using ::pltxt2htm_test::numeric_details::make;

        CHECK((make(1, 2, 3) * 2) == make(2, 4, 6));
        CHECK((make(1, 2, 3) * 0) == make(0));
        CHECK((make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull) * 1) ==
              make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull));
    }

    TEST_CASE("wide-operands") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm_test::numeric_details::make;

        auto const all_ones = make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull);

        CHECK((make(0) + (-1)) == all_ones);
        CHECK(((-1) + make(0)) == all_ones);
        CHECK((make(1) - 2) == all_ones);
        CHECK(((-1) - make(0)) == all_ones);
        CHECK((make(3) * (-2)) == (make(0) - make(6)));
        CHECK(((-2) * make(3)) == (make(0) - make(6)));

        CHECK((make(0, 1) * make(0, 1)) == make(0, 0, 1));
        CHECK((make(0xFFFFFFFFFFFFFFFFull) * make(0xFFFFFFFFFFFFFFFFull)) == make(1, 0xFFFFFFFFFFFFFFFEull, 0));
        CHECK((make(0, 0, 1) * make(0xFFFFFFFFFFFFFFFFull)) == make(0, 0, 0xFFFFFFFFFFFFFFFFull));
        CHECK((make(1, 1, 1) * make(1, 1, 1)) == make(1, 2, 3));

        auto const high_bit = UInt128{1} << 64;
        CHECK((make(1) + high_bit) == make(1, 1));
        CHECK((high_bit + make(1)) == make(1, 1));
        CHECK((make(1) * high_bit) == make(0, 1));
        CHECK((high_bit * make(1)) == make(0, 1));

        auto const both_limbs = UInt128{1} + (UInt128{1} << 64);
        CHECK((make(1) * both_limbs) == make(1, 1));
        CHECK((both_limbs * make(1)) == make(1, 1));

        CHECK((make(0xFFFFFFFFFFFFFFFFull) & (-1)) == make(0xFFFFFFFFFFFFFFFFull));
        CHECK((make(1) | (-1)) == all_ones);
    }

#if defined(__SIZEOF_INT128__)
    TEST_CASE("uint128-all-operators-native-differential") {
        using namespace ::pltxt2htm_test::numeric_details;
        static constexpr auto cases = native_division_cases();
        for (unsigned i{}; i < cases.size(); ++i) {
            auto const& expected = cases[i];
            auto const native_left = expected.left;
            auto const native_right = expected.right;
            auto const left_low = static_cast<::std::uint64_t>(native_left);
            auto const left_high = static_cast<::std::uint64_t>(native_left >> 64);
            auto const right_low = static_cast<::std::uint64_t>(native_right);
            auto const right_high = static_cast<::std::uint64_t>(native_right >> 64);
            auto const left = UInt128{native_left};
            auto const right = UInt128{native_right};
            CAPTURE(i);
            CAPTURE(left_low);
            CAPTURE(left_high);
            CAPTURE(right_low);
            CAPTURE(right_high);
            CHECK(native_128_matches(left + right, native_left + native_right));
            CHECK(native_128_matches(left - right, native_left - native_right));
            CHECK(native_128_matches(left * right, native_left * native_right));
            CHECK(native_128_matches(left * right_high, native_left * right_high));
            auto const signed_factor = static_cast<::std::int64_t>(right_high);
            CHECK(native_128_matches(left * signed_factor, native_left * static_cast<NativeUInt128>(signed_factor)));
            CHECK(native_128_matches(signed_factor * left, native_left * static_cast<NativeUInt128>(signed_factor)));
            CHECK(native_128_matches(left / right, expected.quotient));
            CHECK(native_128_matches(left % right, expected.remainder));
            CHECK(native_128_matches(left & right, native_left & native_right));
            CHECK(native_128_matches(left | right, native_left | native_right));
            CHECK(native_128_matches(left ^ right, native_left ^ native_right));
            CHECK(native_128_matches(-left, -native_left));
            CHECK(native_128_matches(~left, ~native_left));
            CHECK((left <=> right) == (native_left <=> native_right));
            CHECK((left == right) == (native_left == native_right));
            CHECK((left != right) == (native_left != native_right));
            CHECK((left < right) == (native_left < native_right));
            CHECK((left <= right) == (native_left <= native_right));
            CHECK((left > right) == (native_left > native_right));
            CHECK((left >= right) == (native_left >= native_right));
            auto value = left;
            value += right;
            CHECK(native_128_matches(value, native_left + native_right));
            value = left;
            value -= right;
            CHECK(native_128_matches(value, native_left - native_right));
            value = left;
            value *= right;
            CHECK(native_128_matches(value, native_left * native_right));
            value = left;
            value /= right;
            CHECK(native_128_matches(value, expected.quotient));
            value = left;
            value %= right;
            CHECK(native_128_matches(value, expected.remainder));
            value = left;
            value &= right;
            CHECK(native_128_matches(value, native_left & native_right));
            value = left;
            value |= right;
            CHECK(native_128_matches(value, native_left | native_right));
            value = left;
            value ^= right;
            CHECK(native_128_matches(value, native_left ^ native_right));
            auto const count = static_cast<unsigned>(right_high % 128);
            CHECK(native_128_matches(left << count, native_left << count));
            CHECK(native_128_matches(left >> count, native_left >> count));
            value = left;
            value <<= right_high % 128;
            CHECK(native_128_matches(value, native_left << count));
            value = left;
            value >>= UInt128{count};
            CHECK(native_128_matches(value, native_left >> count));

            // Exercise every quotient limb against a divisor that is small enough for a large quotient.
            auto const narrow_divisor = (right_low & 0x7fffffffffffffffull) | 1u;
            CHECK(native_128_matches(left / narrow_divisor, expected.narrow_quotient));
            CHECK(native_128_matches(left % narrow_divisor, expected.narrow_remainder));
            auto const signed_right = static_cast<::std::int64_t>(right_low | 1u);
            auto const unsigned_right = static_cast<NativeUInt128>(signed_right);
            CHECK(native_128_matches(left + signed_right, native_left + unsigned_right));
            CHECK(native_128_matches(signed_right - left, unsigned_right - native_left));
            CHECK(native_128_matches(left / signed_right, expected.signed_quotient));
            CHECK(native_128_matches(signed_right % right, expected.signed_remainder));
        }
        constexpr auto numerator = (NativeUInt128{0xfedcba9876543210ull} << 64) | 0x0123456789abcdefull;
        static_assert(
            native_128_matches(UInt128{numerator} / 0x9e3779b97f4a7c15ull, numerator / 0x9e3779b97f4a7c15ull));
        static_assert(
            native_128_matches(UInt128{numerator} % 0x9e3779b97f4a7c15ull, numerator % 0x9e3779b97f4a7c15ull));
    }
#endif

    TEST_CASE_TEMPLATE("division-integer-boundaries", T, ::pltxt2htm::numeric::UInt128, ::pltxt2htm::numeric::UInt192) {
        auto const maximum = ~T{};
        auto const high_bit = T{1} << (sizeof(T) * 8 - 1);
        CHECK(T{} / 7 == 0);
        CHECK(T{} % 7 == 0);
        CHECK(T{7} / 100 == 0);
        CHECK(T{7} % 100 == 7);
        CHECK(maximum / maximum == 1);
        CHECK(maximum % maximum == 0);
        CHECK(maximum / 1 == maximum);
        CHECK(maximum % 1 == 0);
        CHECK(maximum / high_bit == 1);
        CHECK(maximum % high_bit == high_bit - 1);
        CHECK(maximum / (high_bit + 1) == 1);
        CHECK(maximum % (high_bit + 1) == high_bit - 2);
        CHECK(T{17} / -5 == 0);
        CHECK(T{17} % -5 == 17);
        CHECK((-1 / T{3}) == maximum / 3);
        CHECK((-1 % T{3}) == 0);
        for (unsigned bit{}; bit < sizeof(T) * 8; ++bit) {
            auto const power = T{1} << bit;
            CHECK(maximum / power == maximum >> bit);
            CHECK(maximum % power == power - 1);
        }
        static_assert(T{100} / 7 == 14);
        static_assert(T{100} % 7 == 2);
        static_assert(~T{} % 3 == 0);
    }

    TEST_CASE("divide-operators") {
        using ::pltxt2htm_test::numeric_details::make;

        CHECK((make(100) / make(7)) == make(14));
        CHECK((make(100) % make(7)) == make(2));
        CHECK((make(7) % make(7)) == make(0));
        CHECK((make(7) / make(100)) == make(0));
        CHECK((make(7) % make(100)) == make(7));

        CHECK((make(100) / 7u) == make(14));
        CHECK((make(100) % 7u) == make(2));
        CHECK((100u / make(7)) == make(14));
        CHECK((100u % make(7)) == make(2));
        CHECK((make(17) % -5) == make(17));
        CHECK((-5 % make(3)) == make(2));

        auto const all_ones = make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull);
        auto const power_of_two = make(0, 0, 0x1000000000000000ull);
        CHECK((all_ones % power_of_two) == make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0x0FFFFFFFFFFFFFFFull));
        CHECK((all_ones % make(1)) == make(0));

        auto const numerator = make(0xFFFFFFFFFFFFFFFFull, 0x0123456789ABCDEFull, 0xFEDCBA9876543210ull);
        auto const divisor = make(0x9E3779B97F4A7C15ull);
        // Precomputed quotient and remainder are an independent oracle; dividing and comparing
        // against divide()'s own result would be a tautology.
        auto const expected_quotient = make(0xC4871CA04BA57AD1ull, 0x9C60305DA68C2512ull, 0x1ull);
        auto const expected_remainder = make(0x60A682697485B0DAull);
        CHECK((numerator / divisor) == expected_quotient);
        CHECK((numerator % divisor) == expected_remainder);
        CHECK(((expected_quotient * divisor) + expected_remainder) == numerator);
        CHECK(expected_remainder < divisor);
    }

    TEST_CASE("uint192-independent-division-vectors") {
        using namespace ::pltxt2htm_test::numeric_details;

        struct division_case {
            UInt192 numerator;
            UInt192 divisor;
            UInt192 quotient;
            UInt192 remainder;
        };

        // Generated independently with Python integer // and %, seed 192. The divisors span
        // one, two, and three limbs; expected values do not use the implementation under test.
        constexpr ::std::array cases{
            division_case{make(0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull), make(3, 0, 1),
                          make(0xffffffffffffffffull, 0, 0), make(2, 0xfffffffffffffffdull, 0)},
            division_case{make(0xffffffffffffcfc7ull, 0xffffffffffffffffull, 0xffffffffffffffffull), make(17, 1, 0),
                          make(0x120, 0xffffffffffffffefull, 0), make(0xffffffffffffbca7ull, 0, 0)},
            division_case{make(0x558622a86cb621d9ull, 0x6d1cd107e7ef14bcull, 0xae82b14346f5432dull),
                          make(0x2f8bc0ad3beaf573ull, 0, 0), make(0xba8fc509bdda2088ull, 0xab9c98befa53f2b8ull, 3),
                          make(0x0f0f81cd4e475cc1ull, 0, 0)},
            division_case{make(0xc570dc402fbdcf0aull, 0xf72434292066352eull, 0x2f3366d165b13336ull),
                          make(0x2b5ccf62b8af133full, 0, 0), make(0x763e6796f26a80f0ull, 0x16a8f04d4102480eull, 1),
                          make(0x2ab17ac1fbe643faull, 0, 0)},
            division_case{make(0x741ff60444793a96ull, 0xc944bb6033a02fb2ull, 0xe4babe43a564859full),
                          make(0x5747822742e0da5bull, 1, 0), make(0x9849d4e575461caeull, 0xaa931aad7146522aull, 0),
                          make(0x73127755ebe0dcbcull, 0, 0)},
            division_case{make(0x7f6ce12149007859ull, 0x64450c3eb36da789ull, 0x3c583a6aa15e32d6ull),
                          make(0xa2b11742daceaab1ull, 0x20305d063a685641ull, 0), make(0xdfec7d7427cb5a9eull, 1, 0),
                          make(0x997041db4415e51bull, 0x1190c407d93bc3d3ull, 0)},
            division_case{make(0xfb64f2fafdf4c815ull, 0x8397f526dfcbf7a9ull, 0xc9cbec1532d07437ull),
                          make(0x40c22bad39766243ull, 0xa84a454728937407ull, 0), make(0x32f82c9b8fc18a52ull, 1, 0),
                          make(0x767d1ed0438e309full, 0x9c7e1face9cf37c0ull, 0)},
            division_case{make(0xc2441e575c35d5fdull, 0xcf34c40c396b7455ull, 0x50e3a39567c0cb3aull),
                          make(0x864f56afb4f01e97ull, 0x1ac66dbfbc9ae21full, 1), make(0x493ae558254041b2ull, 0, 0),
                          make(0x2de5b3df1cbc39ffull, 0x0f3840c3c9ccbd92ull, 0)},
            division_case{make(0x0d31e98c635677e6ull, 0x98c227d732c37a77ull, 0x80437871b29fd013ull),
                          make(0x204d180287124f87ull, 0xa610a8bbe56c9c4full, 0x380b143b4e39b6acull), make(2, 0, 0),
                          make(0xcc97b9875531d8d8ull, 0x4ca0d65f67ea41d8ull, 0x102d4ffb162c62baull)},
            division_case{make(0x8f1e77285e08f1e6ull, 0xa6f36e5995cb6301ull, 0x087520b6f0dfae41ull),
                          make(0x6dd07ea132bfd9d5ull, 0x90cb5d5c2247da0dull, 0xb1e4ffad4d663441ull), UInt192{},
                          make(0x8f1e77285e08f1e6ull, 0xa6f36e5995cb6301ull, 0x087520b6f0dfae41ull)},
        };
        for (auto const& item : cases) {
            CHECK(item.numerator / item.divisor == item.quotient);
            CHECK(item.numerator % item.divisor == item.remainder);
            auto value = item.numerator;
            value /= item.divisor;
            CHECK(value == item.quotient);
            value = item.numerator;
            value %= item.divisor;
            CHECK(value == item.remainder);
        }
        static_assert(cases[0].numerator / cases[0].divisor == cases[0].quotient);
        static_assert(cases[4].numerator % cases[4].divisor == cases[4].remainder);
    }

    TEST_CASE("powers-and-divide") {
        using ::pltxt2htm::numeric::divide;
        using ::pltxt2htm::numeric::pow;
        using ::pltxt2htm::numeric::UInt192;
        using ::pltxt2htm_test::numeric_details::make;

        CHECK(pow(UInt192{5}, 0) == make(1));
        CHECK(pow(UInt192{5}, 3) == make(125));
        CHECK(pow(UInt192{10}, 0) == make(1));
        CHECK(pow(UInt192{10}, 19) == make(10000000000000000000ull));
        CHECK((pow(UInt192{10}, 19) * 10) == pow(UInt192{10}, 20));
        CHECK((pow(UInt192{10}, 38) * 10) == pow(UInt192{10}, 39));

        // q * d + r == n and r < d for a large numerator and a 64-bit divisor.
        auto const numerator = pow(UInt192{10}, 38);
        auto const divisor = pow(UInt192{5}, 19);
        auto const division = divide(numerator, divisor);
        CHECK(((division.quotient * static_cast<::std::uint64_t>(divisor)) + division.remainder) == numerator);
        CHECK(division.remainder < divisor);
        CHECK(divide(divisor, divisor).quotient == make(1));
        CHECK(divide(divisor, divisor).remainder == make(0));
        CHECK(divide(make(5), make(7)).quotient == make(0));
        CHECK(divide(make(5), make(7)).remainder == make(5));

        // A full-width numerator with a 64-bit divisor exercises every limb of the quotient.
        auto const wide_numerator = make(0xFFFFFFFFFFFFFFFFull, 0x0123456789ABCDEFull, 0xFEDCBA9876543210ull);
        auto const wide_divisor = make(0x9E3779B97F4A7C15ull);
        auto const wide_division = divide(wide_numerator, wide_divisor);
        CHECK(((wide_division.quotient * static_cast<::std::uint64_t>(wide_divisor)) + wide_division.remainder) ==
              wide_numerator);
        CHECK(wide_division.remainder < wide_divisor);

        // Divisors spanning all three limbs, including one just above 2^191 where the running
        // remainder grows largest, pin the invariant that shifting the remainder left stays in range.
        auto const all_ones = make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull);
        auto const three_limb_divisor = make(0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFFFFFFFFFFull, 0x7FFFFFFFFFFFFFFFull);
        auto const three_limb_division = divide(all_ones, three_limb_divisor);
        CHECK(three_limb_division.quotient == make(2));
        CHECK(three_limb_division.remainder == make(1));
        CHECK((all_ones % three_limb_divisor) == make(1));

        auto const above_2_pow_191_divisor = make(0x0000000000000001ull, 0, 0x8000000000000000ull);
        auto const above_2_pow_191_division = divide(all_ones, above_2_pow_191_divisor);
        CHECK(above_2_pow_191_division.quotient == make(1));
        CHECK(above_2_pow_191_division.remainder ==
              make(0xFFFFFFFFFFFFFFFEull, 0xFFFFFFFFFFFFFFFFull, 0x7FFFFFFFFFFFFFFFull));
        CHECK(((above_2_pow_191_division.quotient * above_2_pow_191_divisor) + above_2_pow_191_division.remainder) ==
              all_ones);
        CHECK(above_2_pow_191_division.remainder < above_2_pow_191_divisor);
    }

    TEST_CASE("constexpr-evaluation") {
        using ::pltxt2htm::numeric::divide;
        using ::pltxt2htm_test::numeric_details::make;

        static_assert((make(1) << 191) == make(0, 0, 0x8000000000000000ull));
        static_assert((make(0, 0, 0x8000000000000000ull) >> 191) == make(1));
        static_assert(divide(make(0xFFFFFFFFFFFFFFFFull, 0x0123456789ABCDEFull, 0xFEDCBA9876543210ull),
                             make(0x9E3779B97F4A7C15ull))
                          .quotient == make(0xC4871CA04BA57AD1ull, 0x9C60305DA68C2512ull, 0x1ull));
        static_assert(divide(make(0xFFFFFFFFFFFFFFFFull, 0x0123456789ABCDEFull, 0xFEDCBA9876543210ull),
                             make(0x9E3779B97F4A7C15ull))
                          .remainder == make(0x60A682697485B0DAull));
        static_assert((make(0xFFFFFFFFFFFFFFFFull, 0x0123456789ABCDEFull, 0xFEDCBA9876543210ull) %
                       make(0x9E3779B97F4A7C15ull)) == make(0x60A682697485B0DAull));
        static_assert((make(0, 0, 0xFFFFFFFFFFFFFFFFull) % make(0, 0, 0x1000000000000000ull)) ==
                      make(0, 0, 0x0FFFFFFFFFFFFFFFull));
    }
}
