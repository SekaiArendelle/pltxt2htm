#pragma once

#include <array>
#include <compare>
#include <concepts>
#include <cstdint>
#include <limits>
#include <memory>
#include <type_traits>

#include <doctest/doctest.h>
#include <pltxt2htm/numeric/uint192.hh>

namespace pltxt2htm_numeric_operator_lookup_fallback {

// Give ordinary lookup a valid name even when numeric provides only hidden friends.
struct Operand {};

auto operator+(Operand, Operand) -> Operand;
auto operator-(Operand, Operand) -> Operand;
auto operator*(Operand, Operand) -> Operand;
auto operator/(Operand, Operand) -> Operand;
auto operator%(Operand, Operand) -> Operand;
auto operator&(Operand, Operand) -> Operand;
auto operator|(Operand, Operand) -> Operand;
auto operator^(Operand, Operand) -> Operand;
auto operator==(Operand, Operand) -> bool;
auto operator<=>(Operand, Operand) -> ::std::strong_ordering;
auto operator<<(Operand, Operand) -> Operand;
auto operator>>(Operand, Operand) -> Operand;
auto operator+=(Operand&, Operand) -> Operand&;
auto operator-=(Operand&, Operand) -> Operand&;
auto operator*=(Operand&, Operand) -> Operand&;
auto operator/=(Operand&, Operand) -> Operand&;
auto operator%=(Operand&, Operand) -> Operand&;
auto operator&=(Operand&, Operand) -> Operand&;
auto operator|=(Operand&, Operand) -> Operand&;
auto operator^=(Operand&, Operand) -> Operand&;
auto operator<<=(Operand&, Operand) -> Operand&;
auto operator>>=(Operand&, Operand) -> Operand&;
auto operator++(Operand&) -> Operand&;
auto operator++(Operand&, int) -> Operand;
auto operator--(Operand&) -> Operand&;
auto operator--(Operand&, int) -> Operand;

} // namespace pltxt2htm_numeric_operator_lookup_fallback

namespace pltxt2htm_test::numeric_operator_details {

using ::pltxt2htm::numeric::UInt128;
using ::pltxt2htm::numeric::UInt192;

namespace ordinary_lookup {

// Both directives contribute at global scope. Parenthesizing an operator name suppresses
// ADL, so a successful call here would expose a namespace-scope numeric overload.
using namespace ::pltxt2htm_numeric_operator_lookup_fallback;
using namespace ::pltxt2htm::numeric;

template<typename L, typename R>
concept binary_visible = requires(L const& left, R const& right) { (operator+)(left, right); } ||
                         requires(L const& left, R const& right) { (operator-)(left, right); } ||
                         requires(L const& left, R const& right) { (operator*)(left, right); } ||
                         requires(L const& left, R const& right) { (operator/)(left, right); } ||
                         requires(L const& left, R const& right) { (operator%)(left, right); } ||
                         requires(L const& left, R const& right) { (operator&)(left, right); } ||
                         requires(L const& left, R const& right) { (operator|)(left, right); } ||
                         requires(L const& left, R const& right) { (operator^)(left, right); } ||
                         requires(L const& left, R const& right) { (operator==)(left, right); } ||
                         requires(L const& left, R const& right) { (operator<=>)(left, right); };

template<typename L, typename R>
concept modifying_visible = requires(L& left, R const& right) { (operator+=)(left, right); } ||
                            requires(L& left, R const& right) { (operator-=)(left, right); } ||
                            requires(L& left, R const& right) { (operator*=)(left, right); } ||
                            requires(L& left, R const& right) { (operator/=)(left, right); } ||
                            requires(L& left, R const& right) { (operator%=)(left, right); } ||
                            requires(L& left, R const& right) { (operator&=)(left, right); } ||
                            requires(L& left, R const& right) { (operator|=)(left, right); } ||
                            requires(L& left, R const& right) { (operator^=)(left, right); } ||
                            requires(L& left, R const& right) { (operator<<=)(left, right); } ||
                            requires(L& left, R const& right) { (operator>>=)(left, right); };

template<typename T>
concept increment_visible = requires(T& value) { (operator++)(value); } || requires(T& value) {
    (operator++)(value, 0);
} || requires(T& value) { (operator--)(value); } || requires(T& value) { (operator--)(value, 0); };

template<typename L, typename R>
concept shift_visible = requires(L const& left, R const& right) { (operator<<)(left, right); } ||
                        requires(L const& left, R const& right) { (operator>>)(left, right); };

} // namespace ordinary_lookup

template<typename L, typename R, typename Result>
concept binary_contract = requires(L const& left, R const& right) {
    { left + right } noexcept -> ::std::same_as<Result>;
    { left - right } noexcept -> ::std::same_as<Result>;
    { left * right } noexcept -> ::std::same_as<Result>;
    { left / right } noexcept -> ::std::same_as<Result>;
    { left % right } noexcept -> ::std::same_as<Result>;
    { left & right } noexcept -> ::std::same_as<Result>;
    { left | right } noexcept -> ::std::same_as<Result>;
    { left ^ right } noexcept -> ::std::same_as<Result>;
    { left == right } noexcept -> ::std::same_as<bool>;
    { left != right } noexcept -> ::std::same_as<bool>;
    { left < right } noexcept -> ::std::same_as<bool>;
    { left <= right } noexcept -> ::std::same_as<bool>;
    { left > right } noexcept -> ::std::same_as<bool>;
    { left >= right } noexcept -> ::std::same_as<bool>;
    { left <=> right } noexcept -> ::std::same_as<::std::strong_ordering>;
};

template<typename L, typename R, typename Result>
concept shift_contract = requires(L const& left, R const& right) {
    { left << right } noexcept -> ::std::same_as<Result>;
    { left >> right } noexcept -> ::std::same_as<Result>;
    { operator<<(left, right) } noexcept -> ::std::same_as<Result>;
    { operator>>(left, right) } noexcept -> ::std::same_as<Result>;
};

template<typename L, typename R>
concept compound_contract = requires(L& left, R const& right) {
    { left += right } noexcept -> ::std::same_as<L&>;
    { left -= right } noexcept -> ::std::same_as<L&>;
    { left *= right } noexcept -> ::std::same_as<L&>;
    { left /= right } noexcept -> ::std::same_as<L&>;
    { left %= right } noexcept -> ::std::same_as<L&>;
    { left &= right } noexcept -> ::std::same_as<L&>;
    { left |= right } noexcept -> ::std::same_as<L&>;
    { left ^= right } noexcept -> ::std::same_as<L&>;
    { left <<= right } noexcept -> ::std::same_as<L&>;
    { left >>= right } noexcept -> ::std::same_as<L&>;
};

template<typename L, typename R>
concept has_addition = requires(L const& left, R const& right) { left + right; };

template<typename T>
concept has_rvalue_mutation = requires(T value) { static_cast<T&&>(value) += 1; };

template<typename T>
concept has_rvalue_increment = requires(T value) { ++static_cast<T&&>(value); };

template<typename T, typename Operand>
[[nodiscard]]
consteval auto operand_contract() -> bool {
    return binary_contract<T, Operand, T> && binary_contract<Operand, T, T> && shift_contract<T, Operand, T> &&
           shift_contract<Operand, T, decltype(+Operand{})> && compound_contract<T, Operand> &&
           compound_contract<Operand, T>;
}

template<typename T>
[[nodiscard]]
consteval auto standard_operand_contract() -> bool {
    return operand_contract<T, bool>() && operand_contract<T, char>() && operand_contract<T, signed char>() &&
           operand_contract<T, unsigned char>() && operand_contract<T, wchar_t>() && operand_contract<T, char8_t>() &&
           operand_contract<T, char16_t>() && operand_contract<T, char32_t>() && operand_contract<T, short>() &&
           operand_contract<T, unsigned short>() && operand_contract<T, int>() && operand_contract<T, unsigned>() &&
           operand_contract<T, long>() && operand_contract<T, unsigned long>() && operand_contract<T, long long>() &&
           operand_contract<T, unsigned long long>();
}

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

[[nodiscard]]
constexpr auto make192(::std::uint64_t const low, ::std::uint64_t const middle, ::std::uint64_t const high) noexcept
    -> UInt192 {
    return UInt192{low} | (UInt192{middle} << 64) | (UInt192{high} << 128);
}

#if defined(__SIZEOF_INT128__) || defined(PLTXT2HTM_TEST_NATIVE128_ORACLE)
__extension__ using NativeUInt128 = unsigned __int128;

[[nodiscard]]
constexpr auto make128(NativeUInt128 const value) noexcept -> UInt128 {
    return UInt128{static_cast<::std::uint64_t>(value)} | (UInt128{static_cast<::std::uint64_t>(value >> 64)} << 64);
}

[[nodiscard]]
constexpr auto matches128(UInt128 const value, NativeUInt128 const expected) noexcept -> bool {
    return static_cast<::std::uint64_t>(value) == static_cast<::std::uint64_t>(expected) &&
           static_cast<::std::uint64_t>(value >> 64) == static_cast<::std::uint64_t>(expected >> 64);
}

[[nodiscard]]
constexpr auto next_random(::std::uint64_t& state) noexcept -> ::std::uint64_t {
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
        auto const left_low = next_random(state);
        auto const left_high = next_random(state);
        auto const right_low = next_random(state);
        auto const right_high = next_random(state);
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

} // namespace pltxt2htm_test::numeric_operator_details

TEST_SUITE("numeric_operators") {
    TEST_CASE_TEMPLATE("adl-only-operator-lookup", T, ::pltxt2htm::numeric::UInt128, ::pltxt2htm::numeric::UInt192) {
        using namespace ::pltxt2htm_test::numeric_operator_details;
        static_assert(!ordinary_lookup::binary_visible<T, int>);
        static_assert(!ordinary_lookup::binary_visible<int, T>);
        static_assert(!ordinary_lookup::modifying_visible<T, int>);
        static_assert(!ordinary_lookup::modifying_visible<int, T>);
        static_assert(!ordinary_lookup::increment_visible<T>);
        static_assert(!ordinary_lookup::shift_visible<T, int>);
        static_assert(!ordinary_lookup::shift_visible<int, T>);
        static_assert(!ordinary_lookup::shift_visible<T, T>);
        CHECK(operator+(T{7}, -2) == 5);
        CHECK(operator+(-2, T{7}) == 5);
        CHECK(operator<<(T{7}, 3) == 56);
        CHECK(operator>>(T{56}, 3) == 7);
        CHECK(operator<<(1u, T{3}) == 8u);
        CHECK(operator>>(64u, T{3}) == 8u);
    }

    TEST_CASE_TEMPLATE("integer-expression-contracts", T, ::pltxt2htm::numeric::UInt128,
                       ::pltxt2htm::numeric::UInt192) {
        using namespace ::pltxt2htm_test::numeric_operator_details;
        static_assert(standard_operand_contract<T>());
        static_assert(binary_contract<T, T, T>);
        static_assert(shift_contract<T, T, T>);
        static_assert(compound_contract<T, T>);
        static_assert(!compound_contract<T const, int>);
        static_assert(!compound_contract<int const, T>);
        static_assert(!has_addition<T, double> && !has_addition<double, T>);
        static_assert(!has_addition<T, void*> && !has_addition<void*, T>);
        static_assert(!has_rvalue_mutation<T> && !has_rvalue_increment<T>);
        static_assert(!::std::is_assignable_v<T, int>);
        static_assert(!::std::is_assignable_v<T const&, int>);
        static_assert(::std::is_trivially_copyable_v<T>);
        static_assert(::std::is_standard_layout_v<T>);
        static_assert(!::std::is_convertible_v<T, int> && !::std::is_convertible_v<T, bool>);
        static_assert(!::std::is_convertible_v<int, T>);
        static_assert(requires(T& value, T const& other) {
            { value = other } noexcept -> ::std::same_as<T&>;
            { value = -1 } noexcept -> ::std::same_as<T&>;
            { value.operator+=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator-=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator*=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator/=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator%=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator&=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator|=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator^=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator<<=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator>>=(other) } noexcept -> ::std::same_as<T&>;
            { value.operator++() } noexcept -> ::std::same_as<T&>;
            { value.operator--() } noexcept -> ::std::same_as<T&>;
            { value.operator++(0) } noexcept -> ::std::same_as<T>;
            { value.operator--(0) } noexcept -> ::std::same_as<T>;
            { ++value } noexcept -> ::std::same_as<T&>;
            { --value } noexcept -> ::std::same_as<T&>;
            { value++ } noexcept -> ::std::same_as<T>;
            { value-- } noexcept -> ::std::same_as<T>;
            { +other } noexcept -> ::std::same_as<T>;
            { -other } noexcept -> ::std::same_as<T>;
            { ~other } noexcept -> ::std::same_as<T>;
            { !other } noexcept -> ::std::same_as<bool>;
            { other << 1 } noexcept -> ::std::same_as<T>;
            { other >> other } noexcept -> ::std::same_as<T>;
            { 1u << other } noexcept -> ::std::same_as<unsigned>;
            { static_cast<unsigned char>(1) >> other } noexcept -> ::std::same_as<int>;
        });
#if defined(__SIZEOF_INT128__)
        static_assert(operand_contract<T, NativeUInt128>());
        static_assert(operand_contract<T, ::pltxt2htm::numeric::details::NativeInt128>());
#endif
        CHECK(sizeof(T) == (::std::same_as<T, UInt128> ? 16 : 24));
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
        using namespace ::pltxt2htm_test::numeric_operator_details;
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

    TEST_CASE_TEMPLATE("signed-explicit-conversions", T, ::pltxt2htm::numeric::UInt128, ::pltxt2htm::numeric::UInt192) {
        CHECK(static_cast<::std::int8_t>(T{0xff}) == -1);
        CHECK(static_cast<::std::int16_t>(T{0x8000}) == (::std::numeric_limits<::std::int16_t>::min)());
        CHECK(static_cast<::std::int32_t>(T{1} << 31) == (::std::numeric_limits<::std::int32_t>::min)());
        CHECK(static_cast<::std::int64_t>(T{1} << 63) == (::std::numeric_limits<::std::int64_t>::min)());
        CHECK(static_cast<::std::int64_t>(~T{}) == -1);
        CHECK(static_cast<::std::int64_t>((T{1} << 64) + 7) == 7);
        static_assert(static_cast<int>(~T{}) == -1);
#if defined(__SIZEOF_INT128__)
        using ::pltxt2htm::numeric::details::NativeInt128;
        constexpr auto signed_min = -(NativeInt128{1} << 126) - (NativeInt128{1} << 126);
        CHECK(static_cast<NativeInt128>(T{1} << 127) == signed_min);
        CHECK(static_cast<NativeInt128>(~T{}) == -1);
        static_assert(static_cast<NativeInt128>(T{1} << 127) == signed_min);
#endif
    }

    TEST_CASE_TEMPLATE("shift-count-width-and-promotion", T, ::pltxt2htm::numeric::UInt128,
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
        CHECK((T{1} << static_cast<unsigned char>(last)) == high_bit);
        CHECK((high_bit >> ::std::uint64_t{last}) == 1);
        CHECK((high_bit >> UInt128{last}) == 1);
        CHECK((high_bit >> UInt192{last}) == 1);
        CHECK((1u << T{3}) == 8u);
        CHECK((64u >> T{3}) == 8u);
        constexpr auto unsigned_last = ::std::numeric_limits<unsigned>::digits - 1;
        CHECK((1u << T{unsigned_last}) == (1u << unsigned_last));
        CHECK(((1u << unsigned_last) >> T{unsigned_last}) == 1u);
        CHECK((static_cast<unsigned char>(1) << T{8}) == 256);
        CHECK((-8 >> T{2}) == -2);
        auto value = T{1};
        value <<= UInt192{last};
        CHECK(value == high_bit);
        value >>= UInt128{last};
        CHECK(value == 1);
        static_assert(((T{1} << ::std::uint64_t{last}) >> T{last}) == 1);
        static_assert((1u << T{3}) == 8u);
#if defined(__SIZEOF_INT128__)
        using ::pltxt2htm::numeric::details::NativeUInt128;
        CHECK((T{1} << NativeUInt128{last}) == high_bit);
        CHECK((high_bit >> NativeUInt128{last}) == 1);
#endif
    }

    TEST_CASE("cross-width-and-built-in-destinations") {
        using namespace ::pltxt2htm_test::numeric_operator_details;
        static_assert(!ordinary_lookup::binary_visible<UInt128, UInt192>);
        static_assert(!ordinary_lookup::binary_visible<UInt192, UInt128>);
        static_assert(binary_contract<UInt128, UInt192, UInt192>);
        static_assert(binary_contract<UInt192, UInt128, UInt192>);
        static_assert(!ordinary_lookup::shift_visible<UInt128, UInt192>);
        static_assert(!ordinary_lookup::shift_visible<UInt192, UInt128>);
        static_assert(shift_contract<UInt128, UInt192, UInt128>);
        static_assert(shift_contract<UInt192, UInt128, UInt192>);
        static_assert(operator<<(UInt128{7}, UInt192{3}) == 56);
        static_assert(operator>>(UInt128{56}, UInt192{3}) == 7);
        static_assert(operator<<(UInt192{7}, UInt128{3}) == 56);
        static_assert(operator>>(UInt192{56}, UInt128{3}) == 7);
        static_assert(compound_contract<UInt128, UInt192> && compound_contract<UInt192, UInt128>);
        auto const bit128 = UInt192{1} << 128;
        auto value = UInt128{7};
        value /= bit128;
        CHECK(value == 0);
        value = 7;
        value %= bit128;
        CHECK(value == 7);
        value = 7;
        value /= bit128 + 1;
        CHECK(value == 0);
        value = 7;
        value %= bit128 + 1;
        CHECK(value == 7);
        value = bit128 + 9;
        CHECK(value == 9);
        value += bit128 + 1;
        CHECK(value == 10);
        value *= bit128 + 3;
        CHECK(value == 30);
        value |= bit128 + 1;
        CHECK(value == 31);
        value ^= bit128 + 3;
        CHECK(value == 28);
        value &= bit128 + 12;
        CHECK(value == 12);
        value -= bit128 + 13;
        CHECK(value == ~UInt128{});
        value <<= UInt192{127};
        CHECK(value == (UInt128{1} << 127));
        auto wide = UInt192{value};
        wide = UInt128{1} << 127;
        wide += UInt128{1} << 127;
        CHECK(wide == bit128);
        CHECK(~UInt128{} < ~UInt192{});
        CHECK(UInt128{-1} != UInt192{-1});

        unsigned narrow = 0xffffffffu;
        CHECK(::std::addressof(narrow += UInt128{2}) == ::std::addressof(narrow));
        CHECK(narrow == 1);
        narrow -= UInt192{3};
        CHECK(narrow == 0xfffffffeu);
        narrow *= UInt128{3};
        CHECK(narrow == 0xfffffffau);
        narrow /= UInt128{1} << 64;
        CHECK(narrow == 0);
        narrow = 7;
        narrow %= bit128;
        CHECK(narrow == 7);
        narrow |= UInt192{0x18};
        narrow &= UInt128{0x1c};
        narrow ^= UInt192{0x10};
        CHECK(narrow == 12);
        narrow <<= UInt128{2};
        narrow >>= UInt192{1};
        CHECK(narrow == 24);
        narrow >>= bit128 >> 128;
        CHECK(narrow == 12);
        int signed_value = 7;
        signed_value += UInt128{-9};
        CHECK(signed_value == -2);
        signed_value *= UInt192{-3};
        CHECK(signed_value == 6);
        bool flag = false;
        flag |= UInt128{1} << 64;
        CHECK(flag);
    }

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

    TEST_CASE("full-width-192-bitwise-and-negation") {
        using namespace ::pltxt2htm_test::numeric_operator_details;
        auto const value = make192(0x1111222233334444ull, 0x5555666677778888ull, 0x9999aaaabbbbccccull);
        auto const mask = make192(0xff00ff00ff00ff00ull, 0x00ff00ff00ff00ffull, 0xf0f0f0f0f0f0f0f0ull);
        CHECK((value ^ mask) == make192(0xee11dd22cc33bb44ull, 0x55aa669977888877ull, 0x69695a5a4b4b3c3cull));
        CHECK(~value == make192(0xeeeeddddccccbbbbull, 0xaaaa999988887777ull, 0x6666555544443333ull));
        CHECK(-(UInt192{1} << 128) == make192(0, 0, 0xffffffffffffffffull));
        CHECK(-make192(0, 0, 0x8000000000000000ull) == make192(0, 0, 0x8000000000000000ull));
        CHECK(make192(0, 0, 1) > make192(0xffffffffffffffffull, 0xffffffffffffffffull, 0));
        CHECK(make192(0, 1, 1) > make192(0xffffffffffffffffull, 0, 1));
    }

    TEST_CASE("uint192-independent-division-vectors") {
        using namespace ::pltxt2htm_test::numeric_operator_details;

        struct division_case {
            UInt192 numerator;
            UInt192 divisor;
            UInt192 quotient;
            UInt192 remainder;
        };

        // Generated independently with Python integer // and %, seed 192. The divisors span
        // one, two, and three limbs; expected values do not use the implementation under test.
        constexpr ::std::array cases{
            division_case{make192(0xffffffffffffffffull, 0xffffffffffffffffull, 0xffffffffffffffffull),
                          make192(3, 0, 1), make192(0xffffffffffffffffull, 0, 0), make192(2, 0xfffffffffffffffdull, 0)},
            division_case{make192(0xffffffffffffcfc7ull, 0xffffffffffffffffull, 0xffffffffffffffffull),
                          make192(17, 1, 0), make192(0x120, 0xffffffffffffffefull, 0),
                          make192(0xffffffffffffbca7ull, 0, 0)},
            division_case{make192(0x558622a86cb621d9ull, 0x6d1cd107e7ef14bcull, 0xae82b14346f5432dull),
                          make192(0x2f8bc0ad3beaf573ull, 0, 0),
                          make192(0xba8fc509bdda2088ull, 0xab9c98befa53f2b8ull, 3),
                          make192(0x0f0f81cd4e475cc1ull, 0, 0)},
            division_case{make192(0xc570dc402fbdcf0aull, 0xf72434292066352eull, 0x2f3366d165b13336ull),
                          make192(0x2b5ccf62b8af133full, 0, 0),
                          make192(0x763e6796f26a80f0ull, 0x16a8f04d4102480eull, 1),
                          make192(0x2ab17ac1fbe643faull, 0, 0)},
            division_case{make192(0x741ff60444793a96ull, 0xc944bb6033a02fb2ull, 0xe4babe43a564859full),
                          make192(0x5747822742e0da5bull, 1, 0),
                          make192(0x9849d4e575461caeull, 0xaa931aad7146522aull, 0),
                          make192(0x73127755ebe0dcbcull, 0, 0)},
            division_case{make192(0x7f6ce12149007859ull, 0x64450c3eb36da789ull, 0x3c583a6aa15e32d6ull),
                          make192(0xa2b11742daceaab1ull, 0x20305d063a685641ull, 0),
                          make192(0xdfec7d7427cb5a9eull, 1, 0),
                          make192(0x997041db4415e51bull, 0x1190c407d93bc3d3ull, 0)},
            division_case{make192(0xfb64f2fafdf4c815ull, 0x8397f526dfcbf7a9ull, 0xc9cbec1532d07437ull),
                          make192(0x40c22bad39766243ull, 0xa84a454728937407ull, 0),
                          make192(0x32f82c9b8fc18a52ull, 1, 0),
                          make192(0x767d1ed0438e309full, 0x9c7e1face9cf37c0ull, 0)},
            division_case{make192(0xc2441e575c35d5fdull, 0xcf34c40c396b7455ull, 0x50e3a39567c0cb3aull),
                          make192(0x864f56afb4f01e97ull, 0x1ac66dbfbc9ae21full, 1),
                          make192(0x493ae558254041b2ull, 0, 0),
                          make192(0x2de5b3df1cbc39ffull, 0x0f3840c3c9ccbd92ull, 0)},
            division_case{make192(0x0d31e98c635677e6ull, 0x98c227d732c37a77ull, 0x80437871b29fd013ull),
                          make192(0x204d180287124f87ull, 0xa610a8bbe56c9c4full, 0x380b143b4e39b6acull),
                          make192(2, 0, 0),
                          make192(0xcc97b9875531d8d8ull, 0x4ca0d65f67ea41d8ull, 0x102d4ffb162c62baull)},
            division_case{make192(0x8f1e77285e08f1e6ull, 0xa6f36e5995cb6301ull, 0x087520b6f0dfae41ull),
                          make192(0x6dd07ea132bfd9d5ull, 0x90cb5d5c2247da0dull, 0xb1e4ffad4d663441ull), UInt192{},
                          make192(0x8f1e77285e08f1e6ull, 0xa6f36e5995cb6301ull, 0x087520b6f0dfae41ull)},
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

#if defined(__SIZEOF_INT128__) || defined(PLTXT2HTM_TEST_NATIVE128_ORACLE)
    TEST_CASE("uint128-all-operators-native-differential") {
        using namespace ::pltxt2htm_test::numeric_operator_details;
        static constexpr auto cases = native_division_cases();
        for (unsigned i{}; i < cases.size(); ++i) {
            auto const& expected = cases[i];
            auto const native_left = expected.left;
            auto const native_right = expected.right;
            auto const left_low = static_cast<::std::uint64_t>(native_left);
            auto const left_high = static_cast<::std::uint64_t>(native_left >> 64);
            auto const right_low = static_cast<::std::uint64_t>(native_right);
            auto const right_high = static_cast<::std::uint64_t>(native_right >> 64);
            auto const left = make128(native_left);
            auto const right = make128(native_right);
            CAPTURE(i);
            CAPTURE(left_low);
            CAPTURE(left_high);
            CAPTURE(right_low);
            CAPTURE(right_high);
            CHECK(matches128(left + right, native_left + native_right));
            CHECK(matches128(left - right, native_left - native_right));
            CHECK(matches128(left * right, native_left * native_right));
            CHECK(matches128(left / right, expected.quotient));
            CHECK(matches128(left % right, expected.remainder));
            CHECK(matches128(left & right, native_left & native_right));
            CHECK(matches128(left | right, native_left | native_right));
            CHECK(matches128(left ^ right, native_left ^ native_right));
            CHECK(matches128(-left, -native_left));
            CHECK(matches128(~left, ~native_left));
            CHECK((left <=> right) == (native_left <=> native_right));
            CHECK((left == right) == (native_left == native_right));
            CHECK((left != right) == (native_left != native_right));
            CHECK((left < right) == (native_left < native_right));
            CHECK((left <= right) == (native_left <= native_right));
            CHECK((left > right) == (native_left > native_right));
            CHECK((left >= right) == (native_left >= native_right));
            auto value = left;
            value += right;
            CHECK(matches128(value, native_left + native_right));
            value = left;
            value -= right;
            CHECK(matches128(value, native_left - native_right));
            value = left;
            value *= right;
            CHECK(matches128(value, native_left * native_right));
            value = left;
            value /= right;
            CHECK(matches128(value, expected.quotient));
            value = left;
            value %= right;
            CHECK(matches128(value, expected.remainder));
            value = left;
            value &= right;
            CHECK(matches128(value, native_left & native_right));
            value = left;
            value |= right;
            CHECK(matches128(value, native_left | native_right));
            value = left;
            value ^= right;
            CHECK(matches128(value, native_left ^ native_right));
            auto const count = static_cast<unsigned>(right_low % 128);
            value = left;
            value <<= right_low % 128;
            CHECK(matches128(value, native_left << count));
            value = left;
            value >>= make128(count);
            CHECK(matches128(value, native_left >> count));

            // Exercise every quotient limb against a divisor that is small enough for a large quotient.
            auto const narrow_divisor = (right_low & 0x7fffffffffffffffull) | 1u;
            CHECK(matches128(left / narrow_divisor, expected.narrow_quotient));
            CHECK(matches128(left % narrow_divisor, expected.narrow_remainder));
            auto const signed_right = static_cast<::std::int64_t>(right_low | 1u);
            auto const unsigned_right = static_cast<NativeUInt128>(signed_right);
            CHECK(matches128(left + signed_right, native_left + unsigned_right));
            CHECK(matches128(signed_right - left, unsigned_right - native_left));
            CHECK(matches128(left / signed_right, expected.signed_quotient));
            CHECK(matches128(signed_right % right, expected.signed_remainder));
        }
        constexpr auto numerator = (NativeUInt128{0xfedcba9876543210ull} << 64) | 0x0123456789abcdefull;
        static_assert(matches128(make128(numerator) / 0x9e3779b97f4a7c15ull, numerator / 0x9e3779b97f4a7c15ull));
        static_assert(matches128(make128(numerator) % 0x9e3779b97f4a7c15ull, numerator % 0x9e3779b97f4a7c15ull));
    }
#endif
}
