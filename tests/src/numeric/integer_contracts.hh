#pragma once

#include <compare>
#include <concepts>
#include <cstdint>
#include <memory>
#include <type_traits>

#include <doctest/doctest.h>
#include <pltxt2htm/numeric/uint128.hh>
#include <pltxt2htm/numeric/uint192.hh>
#include <pltxt2htm/numeric/ubitint.hh>

#include "details/integer_test_support.hh"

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

namespace pltxt2htm_test::numeric_details {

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
concept bitint_has_compound =
    requires(L& left, R const& right) { left += right; } || requires(L& left, R const& right) { left -= right; } ||
    requires(L& left, R const& right) { left *= right; } || requires(L& left, R const& right) { left /= right; } ||
    requires(L& left, R const& right) { left %= right; } || requires(L& left, R const& right) { left &= right; } ||
    requires(L& left, R const& right) { left |= right; } || requires(L& left, R const& right) { left ^= right; };

template<typename L, typename R>
concept shift_assignment_contract = requires(L& left, R const& right) {
    { left <<= right } noexcept -> ::std::same_as<L&>;
    { left >>= right } noexcept -> ::std::same_as<L&>;
};

template<typename L, typename R>
concept compound_contract = shift_assignment_contract<L, R> && requires(L& left, R const& right) {
    { left += right } noexcept -> ::std::same_as<L&>;
    { left -= right } noexcept -> ::std::same_as<L&>;
    { left *= right } noexcept -> ::std::same_as<L&>;
    { left /= right } noexcept -> ::std::same_as<L&>;
    { left %= right } noexcept -> ::std::same_as<L&>;
    { left &= right } noexcept -> ::std::same_as<L&>;
    { left |= right } noexcept -> ::std::same_as<L&>;
    { left ^= right } noexcept -> ::std::same_as<L&>;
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
           !requires(Operand const& left, T right) { left <<= right; } &&
           !requires(Operand const& left, T right) { left >>= right; } &&
           (::pltxt2htm::numeric::is_ubitint<T>
                ? !bitint_has_compound<Operand, T> && shift_assignment_contract<Operand, T>
                : compound_contract<Operand, T>);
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

namespace multiply_lookup {

struct derived_uint128 : ::pltxt2htm::numeric::UInt128 {
    using ::pltxt2htm::numeric::UInt128::UInt128;
};

template<typename L, typename R>
concept multiply_expression_available = requires(L const& factor, R const& value) { factor * value; };

} // namespace multiply_lookup

} // namespace pltxt2htm_test::numeric_details

TEST_SUITE("numeric_integers") {
    TEST_CASE_TEMPLATE("adl-only-operator-lookup", T, ::pltxt2htm::numeric::UInt128, ::pltxt2htm::numeric::UInt192,
                       ::pltxt2htm::numeric::UBitInt<192>) {
        using namespace ::pltxt2htm_test::numeric_details;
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

    TEST_CASE_TEMPLATE("integer-expression-contracts", T, ::pltxt2htm::numeric::UInt128, ::pltxt2htm::numeric::UInt192,
                       ::pltxt2htm::numeric::UBitInt<192>) {
        using namespace ::pltxt2htm_test::numeric_details;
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
        if constexpr (::pltxt2htm::numeric::is_ubitint<T>) {
            static_assert(!::std::is_assignable_v<T&, int>);
        }
        else {
            static_assert(requires(T& value) {
                { value = -1 } noexcept -> ::std::same_as<T&>;
            });
        }
        static_assert(requires(T& value, T const& other) {
            { value = other } noexcept -> ::std::same_as<T&>;
            { value = T{-1} } noexcept -> ::std::same_as<T&>;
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
        static_assert(operand_contract<T, ::pltxt2htm_test::numeric_details::NativeInt128>());
#endif
        CHECK(sizeof(T) == (::std::same_as<T, UInt128> ? 16 : 24));
    }

    TEST_CASE("ubitint-compound-assignment-contracts") {
        using ::pltxt2htm::numeric::UBitInt;
        using U12 = UBitInt<12>;
        using U13 = UBitInt<13>;
        using U100 = UBitInt<100>;
        using ::pltxt2htm_test::numeric_details::bitint_has_compound;
        using ::pltxt2htm_test::numeric_details::shift_assignment_contract;
        static_assert(!bitint_has_compound<unsigned, U100>);
        static_assert(!bitint_has_compound<int, UBitInt<8>>);
        static_assert(!bitint_has_compound<bool, UBitInt<1>>);
        static_assert(!bitint_has_compound<::std::uint8_t, UBitInt<9>>);
        static_assert(shift_assignment_contract<::std::uint8_t, UBitInt<8>>);

        static_assert(!bitint_has_compound<U12, U13>);
        static_assert(!bitint_has_compound<U12, unsigned>);
        static_assert(!bitint_has_compound<U12, int>);
    }

    TEST_CASE("cross-width-and-built-in-destinations") {
        using namespace ::pltxt2htm_test::numeric_details;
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

    TEST_CASE("uint128-class-contract") {
        using ::pltxt2htm::numeric::UInt128;
        using ::pltxt2htm_test::numeric_details::high64;
        using ::pltxt2htm_test::numeric_details::low64;

        static_assert(::std::is_class_v<UInt128>);
        static_assert(sizeof(UInt128) == 16);
        static_assert(::std::is_trivially_copyable_v<UInt128>);
        static_assert(::std::is_constructible_v<UInt128, int>);
        static_assert(!::std::is_constructible_v<UInt128, double>);
        static_assert(::std::is_convertible_v<unsigned, UInt128>);
        static_assert(!::std::is_convertible_v<int, UInt128>);
        static_assert(::std::is_assignable_v<UInt128&, int>);
        static_assert(!::std::is_convertible_v<UInt128, ::std::uint64_t>);
        static_assert(!::std::is_convertible_v<UInt128, bool>);
        static_assert(!::pltxt2htm_test::numeric_details::multiply_lookup::multiply_expression_available<
                      unsigned, ::pltxt2htm_test::numeric_details::multiply_lookup::derived_uint128>);
        static_assert(
            ::pltxt2htm_test::numeric_details::multiply_lookup::multiply_expression_available<unsigned, UInt128>);

        constexpr UInt128 zero;
        static_assert(!static_cast<bool>(zero));
        UInt128 default_initialized;
        CHECK(low64(default_initialized) == 0);
        CHECK(high64(default_initialized) == 0);

        int signed_source = 1;
        UInt128 const direct{signed_source};
        UInt128 const implicit = 5u;
        CHECK(low64(direct) == 1);
        CHECK(high64(direct) == 0);
        CHECK(low64(implicit) == 5);
        CHECK(high64(implicit) == 0);

        auto const sum_with_integer = UInt128{1} + 2u;
        auto const difference_with_integer = UInt128{3} - 2u;
        static_assert(::std::same_as<decltype(sum_with_integer), UInt128 const>);
        static_assert(::std::same_as<decltype(difference_with_integer), UInt128 const>);
        CHECK(low64(sum_with_integer) == 3);
        CHECK(low64(difference_with_integer) == 1);

        auto const wide = (UInt128{0x123456789ABCDEF0ull} << 64) + UInt128{0xFEDCBA9876543210ull};
        CHECK(static_cast<::std::uint32_t>(wide) == 0x76543210u);
        CHECK(static_cast<::std::uint16_t>(wide) == 0x3210u);
        CHECK(static_cast<::std::uint8_t>(wide) == 0x10u);
    }
}
