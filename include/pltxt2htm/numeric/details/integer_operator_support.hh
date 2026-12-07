/**
 * @file integer_operator_support.hh
 * @brief Shared operand constraints and shift-count validation for the wide unsigned integers.
 */

#pragma once

#include <compare>
#include <concepts>
#include <type_traits>

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::numeric {

class UInt128;
class UInt192;

namespace details {

#if defined(__SIZEOF_INT128__)
// Strict standard-library modes do not always classify the compiler extensions as integral.
__extension__ using NativeInt128 = __int128;
__extension__ using NativeUInt128 = unsigned __int128;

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
using common_integer_t =
    ::std::conditional_t<::std::same_as<L, UInt192> || ::std::same_as<R, UInt192>, UInt192, UInt128>;

/// Requires 0 <= count < width and validates before narrowing to unsigned.
template<integer_operand T>
[[nodiscard]]
constexpr auto shift_count(T const& count, unsigned const width) noexcept -> unsigned {
    if constexpr (signed_integer<T>) {
        pltxt2htm_assert(count >= 0, u8"negative shift count");
    }
    if constexpr (wide_integer<T> || sizeof(T) > sizeof(unsigned)) {
        pltxt2htm_assert(count < T{width}, u8"shift count must be less than the operand width");
    }
    else {
        pltxt2htm_assert(static_cast<unsigned>(count) < width, u8"shift count must be less than the operand width");
    }
    return static_cast<unsigned>(count);
}

} // namespace details

} // namespace pltxt2htm::numeric

#include "../../details/macros/pop_contracts.hh"
