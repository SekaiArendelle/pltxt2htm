/**
 * @file non_zero_def.inc
 * @brief Out-of-line contract-checked definitions for container::NonZero.
 */

#pragma once

#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::container {

namespace details {

template<::std::integral T>
constexpr auto non_zero_divisor(T value) noexcept -> T {
    pltxt2htm_assert(value != 0, u8"division by zero");
    return value;
}

template<::std::integral L, ::std::integral R>
constexpr auto non_zero_shift_count(R count) noexcept -> R {
    using Promoted = decltype(+L{});
    constexpr auto width = ::std::numeric_limits<::std::make_unsigned_t<Promoted>>::digits;
    if constexpr (::std::signed_integral<R>) {
        pltxt2htm_assert(count >= 0, u8"negative shift count");
    }
    pltxt2htm_assert(count < width, u8"shift count must be less than the operand width");
    return count;
}

} // namespace details

template<::pltxt2htm::container::details::is_non_zero_unsigned_integer T>
constexpr auto NonZero<T>::from(T value) noexcept -> NonZero {
    pltxt2htm_assert(value != 0, u8"NonZero value must not be zero");
    return NonZero{value};
}

template<::pltxt2htm::container::details::is_non_zero_unsigned_integer T>
constexpr auto NonZero<T>::get(this NonZero const& self) noexcept -> T {
    auto const value = self.value_storage;
    pltxt2htm_assert(value != 0, u8"NonZero value must not be zero");
    return value;
}

template<::pltxt2htm::container::details::is_non_zero_unsigned_integer T>
template<::std::integral U>
constexpr NonZero<T>::operator U(this NonZero const& self) noexcept {
    auto const value = self.value_storage;
    pltxt2htm_assert(value != 0, u8"NonZero value must not be zero");
    return static_cast<U>(value);
}

} // namespace pltxt2htm::container

#include "../../details/macros/pop_contracts.hh"
