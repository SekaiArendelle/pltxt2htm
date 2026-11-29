/**
 * @file integer_operators.hh
 * @brief Common operand promotion and modifying operators for the wide unsigned integers.
 */

#pragma once

#include <compare>
#include <concepts>
#include <type_traits>

#include "../details/push_macro.hh"

namespace pltxt2htm::numeric {

class UInt128;
class UInt192;

namespace details {

#if defined(__SIZEOF_INT128__)
// Strict standard-library modes do not always classify the compiler extensions as integral.
__extension__ using NativeUInt128 = unsigned __int128;
__extension__ using NativeInt128 = __int128;

template<typename T>
concept unsigned_integer = ::std::unsigned_integral<T> || ::std::same_as<T, NativeUInt128>;

template<typename T>
concept signed_integer = ::std::signed_integral<T> || ::std::same_as<T, NativeInt128>;
#else
template<typename T>
concept unsigned_integer = ::std::unsigned_integral<T>;

template<typename T>
concept signed_integer = ::std::signed_integral<T>;
#endif

template<typename T>
concept integer = unsigned_integer<T> || signed_integer<T>;

template<typename T>
concept wide_integer = ::std::same_as<T, UInt128> || ::std::same_as<T, UInt192>;

template<typename T>
concept integer_operand = integer<T> || wide_integer<T>;

template<typename L, typename R>
concept mixed_integer_operands =
    integer_operand<L> && integer_operand<R> && (wide_integer<L> || wide_integer<R>) && (!::std::same_as<L, R>);

template<typename L, typename R>
concept modifying_integer_operands =
    integer_operand<L> && integer_operand<R> && (wide_integer<L> || wide_integer<R>) && (!::std::is_const_v<L>);

template<typename L, typename R>
using common_integer_t =
    ::std::conditional_t<::std::same_as<L, UInt192> || ::std::same_as<R, UInt192>, UInt192, UInt128>;

/// Validates before narrowing, saturating out-of-range counts to the left operand's width.
template<integer_operand T>
[[nodiscard]]
constexpr auto shift_count(T const& count, unsigned const width) noexcept -> unsigned {
    if constexpr (signed_integer<T>) {
        pltxt2htm_assert(count >= 0, u8"negative shift count");
    }
    if constexpr (wide_integer<T> || sizeof(T) > sizeof(unsigned)) {
        if (count >= T{width}) {
            return width;
        }
    }
    auto const narrowed = static_cast<unsigned>(count);
    return narrowed < width ? narrowed : width;
}

} // namespace details

// Same-width primitives live with their storage. Mixed operations promote once to the wider
// unsigned type; signed operands are sign-extended by its explicit constructor.
template<typename L, typename R>
[[nodiscard]]
constexpr auto operator+(L const& left, R const& right) noexcept -> details::common_integer_t<L, R>
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} + result_type{right};
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator-(L const& left, R const& right) noexcept -> details::common_integer_t<L, R>
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} - result_type{right};
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator/(L const& left, R const& right) noexcept -> details::common_integer_t<L, R>
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} / result_type{right};
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator%(L const& left, R const& right) noexcept -> details::common_integer_t<L, R>
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} % result_type{right};
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator&(L const& left, R const& right) noexcept -> details::common_integer_t<L, R>
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} & result_type{right};
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator|(L const& left, R const& right) noexcept -> details::common_integer_t<L, R>
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} | result_type{right};
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator^(L const& left, R const& right) noexcept -> details::common_integer_t<L, R>
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} ^ result_type { right };
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator==(L const& left, R const& right) noexcept -> bool
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} == result_type{right};
}

template<typename L, typename R>
[[nodiscard]]
constexpr auto operator<=>(L const& left, R const& right) noexcept -> ::std::strong_ordering
    requires details::mixed_integer_operands<L, R>
{
    using result_type = details::common_integer_t<L, R>;
    return result_type{left} <=> result_type{right};
}

// A wide right operand does not change the promoted type of a built-in left operand.
// Like the wide-left shifts, these define counts at or above that width to produce zero.
template<details::integer L, details::wide_integer R>
[[nodiscard]]
constexpr auto operator<<(L const left, R const& right) noexcept {
    auto const count = details::shift_count(right, static_cast<unsigned>(sizeof(decltype(+left)) * 8));
    if (count >= sizeof(decltype(+left)) * 8) {
        return decltype(+left){};
    }
    return left << count;
}

template<details::integer L, details::wide_integer R>
[[nodiscard]]
constexpr auto operator>>(L const left, R const& right) noexcept {
    auto const count = details::shift_count(right, static_cast<unsigned>(sizeof(decltype(+left)) * 8));
    if (count >= sizeof(decltype(+left)) * 8) {
        return decltype(+left){};
    }
    return left >> count;
}

// Calculate in the binary operator's type, then narrow to the destination. In particular, never
// narrow a wide divisor or shift count before evaluating the operation.
template<typename L, typename R>
constexpr auto operator+=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left + right);
    return left;
}

template<typename L, typename R>
constexpr auto operator-=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left - right);
    return left;
}

template<typename L, typename R>
constexpr auto operator*=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left * right);
    return left;
}

template<typename L, typename R>
constexpr auto operator/=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left / right);
    return left;
}

template<typename L, typename R>
constexpr auto operator%=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left % right);
    return left;
}

template<typename L, typename R>
constexpr auto operator&=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left & right);
    return left;
}

template<typename L, typename R>
constexpr auto operator|=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left | right);
    return left;
}

template<typename L, typename R>
constexpr auto operator^=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left ^ right);
    return left;
}

template<typename L, typename R>
constexpr auto operator<<=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left << right);
    return left;
}

template<typename L, typename R>
constexpr auto operator>>=(L& left, R const& right) noexcept -> L&
    requires details::modifying_integer_operands<L, R>
{
    left = static_cast<L>(left >> right);
    return left;
}

template<details::wide_integer T>
constexpr auto operator++(T& value) noexcept -> T& {
    return value += 1u;
}

template<details::wide_integer T>
constexpr auto operator++(T& value, int) noexcept -> T {
    auto const previous = value;
    ++value;
    return previous;
}

template<details::wide_integer T>
constexpr auto operator--(T& value) noexcept -> T& {
    return value -= 1u;
}

template<details::wide_integer T>
constexpr auto operator--(T& value, int) noexcept -> T {
    auto const previous = value;
    --value;
    return previous;
}

} // namespace pltxt2htm::numeric

#include "../details/pop_macro.hh"
