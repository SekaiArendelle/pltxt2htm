/**
 * @file format_integer.hh
 * @brief Decimal formatting for integral types.
 * @details Writes the decimal digits of an integer into a caller-provided buffer or a
 *          container::U8String. The conversion is allocation-free at the algorithm level and
 *          constexpr-friendly; appending grows the destination only when needed.
 */

#pragma once

#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "../../container/array.hh"
#include "../../container/string.hh"
#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::format {

namespace details {

/**
 * @brief Generate the lookup table of two-digit decimal pairs ("00" through "99").
 */
[[nodiscard]]
consteval auto make_decimal_digit_pairs() noexcept -> ::pltxt2htm::container::Array<char8_t, 200> {
    auto pairs = ::pltxt2htm::container::Array<char8_t, 200>{};
    for (::std::size_t i{}; i < 100; ++i) {
        pairs[i * 2] = static_cast<char8_t>(u8'0' + i / 10);
        pairs[i * 2 + 1] = static_cast<char8_t>(u8'0' + i % 10);
    }
    return pairs;
}

/**
 * @brief Write the decimal digits of an unsigned integer backward into a buffer.
 * @details Digits are emitted into [returned pointer, buffer_end) so callers need
 *          no digit-count pre-pass and no reversal pass. Two digits are written per
 *          iteration through a 100-entry lookup table, halving the number of divisions.
 * @tparam T The unsigned integer type of value.
 * @param[in] value The value to write; any unsigned value is accepted, including 0.
 * @param[in] buffer_end One past the last writable element; the buffer must have room
 *            for all decimal digits of value.
 * @return Pointer to the first written digit.
 */
template<::std::unsigned_integral T>
[[nodiscard]]
constexpr auto write_decimal_digits_backward(T value, char8_t* const buffer_end) noexcept -> char8_t* {
    constexpr auto decimal_digit_pairs = ::pltxt2htm::format::details::make_decimal_digit_pairs();

    auto ptr = buffer_end;
    while (value >= 100) {
        auto const pair_index = static_cast<::std::size_t>(value % 100) * 2;
        value /= 100;
        // The ones digit sits at the higher address since we fill backward.
        *--ptr = decimal_digit_pairs[pair_index + 1];
        *--ptr = decimal_digit_pairs[pair_index];
    }
    if (value >= 10) {
        auto const pair_index = static_cast<::std::size_t>(value) * 2;
        // The ones digit sits at the higher address since we fill backward.
        *--ptr = decimal_digit_pairs[pair_index + 1];
        *--ptr = decimal_digit_pairs[pair_index];
    }
    else {
        *--ptr = static_cast<char8_t>(u8'0' + value);
    }
    return ptr;
}

[[nodiscard]]
constexpr auto floor_log10_pow2(int const exponent) noexcept -> int {
    return (exponent * 315653) >> 20;
}

[[nodiscard]]
consteval auto make_digit_thresholds() noexcept {
    // 10^k for k > 0. Threshold zero makes 0 a one-digit value too.
    ::pltxt2htm::container::Array<::std::uint64_t, 20> thresholds{};
    ::std::uint64_t power{1};
    for (::std::size_t i{1}; i < thresholds.size(); ++i) {
        power *= 10;
        thresholds[i] = power;
    }
    return thresholds;
}

template<::std::unsigned_integral T>
[[nodiscard]]
constexpr auto decimal_digit_count(T value) noexcept -> ::std::size_t {
    if constexpr (::std::numeric_limits<T>::digits > 64) {
        ::std::size_t digits{1};
        while (value >= 10) {
            value /= 10;
            ++digits;
        }
        return digits;
    }
    else {
        static constexpr auto thresholds = ::pltxt2htm::format::details::make_digit_thresholds();
        // A bit-width interval spans at most one power of ten.
        auto const bits = ::std::bit_width(static_cast<::std::uint64_t>(value));
        auto const k = static_cast<::std::size_t>(::pltxt2htm::format::details::floor_log10_pow2(bits));
        return k + (value >= thresholds[k]);
    }
}

[[nodiscard]]
constexpr auto decimal_output_size(::pltxt2htm::container::U8String const& out, ::std::size_t const length) noexcept
    -> ::std::size_t {
    auto const size = out.size();
    pltxt2htm_assert(length < out.max_size() - size, u8"Decimal output too large");
    return size + length;
}

template<::std::unsigned_integral T>
constexpr void append_integer(::pltxt2htm::container::U8String& out, T magnitude, bool const negative) noexcept {
    auto const length = ::pltxt2htm::format::details::decimal_digit_count(magnitude) + negative;
    out.resize_and_overwrite(::pltxt2htm::format::details::decimal_output_size(out, length),
                             [magnitude, negative](char8_t* buffer, ::std::size_t count) noexcept {
                                 auto const begin = ::pltxt2htm::format::details::write_decimal_digits_backward(
                                     magnitude, buffer + count);
                                 if (negative) {
                                     begin[-1] = u8'-';
                                 }
                                 return count;
                             });
}

} // namespace details

/**
 * @brief Append the decimal digits of an unsigned integer to a string.
 * @param[in,out] out Destination string.
 * @param[in] value The value to append.
 */
template<::std::unsigned_integral T>
constexpr void append_decimal(::pltxt2htm::container::U8String& out, T value) noexcept {
    ::pltxt2htm::format::details::append_integer(out, value, false);
}

/**
 * @brief Append the decimal digits of a signed integer to a string.
 * @param[in,out] out Destination string.
 * @param[in] value The value to append.
 */
template<::std::signed_integral T>
constexpr void append_decimal(::pltxt2htm::container::U8String& out, T value) noexcept {
    using unsigned_type = ::std::make_unsigned_t<T>;

    auto magnitude = static_cast<unsigned_type>(value);
    bool const negative = value < 0;
    if (negative) {
        magnitude = static_cast<unsigned_type>(0) - magnitude;
    }

    ::pltxt2htm::format::details::append_integer(out, magnitude, negative);
}

} // namespace pltxt2htm::format

#include "../../details/macros/pop_contracts.hh"
