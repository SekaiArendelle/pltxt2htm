/**
 * @file format_floating.hh
 * @brief Fixed-point decimal formatting for binary64 values.
 * @details Finite values are formatted with `std::to_chars` using
 *          `std::chars_format::fixed`, which emits the shortest fixed-point
 *          decimal representation that round-trips to the same value.
 *          Non-finite values are normalized to `nan`, `-nan`, `inf` and
 *          `-inf`. Negative zero is handled by `std::to_chars` and is written
 *          as `-0`.
 */

#pragma once

#include <charconv>
#include <cmath>
#include <cstddef>
#include <system_error>

#include "../../container/array.hh"
#include "../../container/string.hh"
#include "format_integer.hh"
#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::format {

namespace details {

/**
 * @brief Append the fixed-point representation of a finite value.
 * @param[in,out] out Destination string.
 * @param[in] value The finite value to append.
 */
inline void append_finite_fixed_point(::pltxt2htm::container::U8String& out, double const value) noexcept {
    // The smallest negative subnormal needs 327 characters in fixed notation.
    constexpr ::std::size_t buffer_size{327};
    auto buffer = ::pltxt2htm::container::Array<char, buffer_size>{};
    auto const result =
        ::std::to_chars(buffer.data(), buffer.data() + buffer.size(), value, ::std::chars_format::fixed);
    pltxt2htm_assert(result.ec == ::std::errc{}, u8"Floating-point conversion buffer is too small");
    for (auto const* cursor = buffer.data(); cursor != result.ptr; ++cursor) {
        out.push_back(static_cast<char8_t>(*cursor));
    }
}

} // namespace details

/**
 * @brief Append the fixed-point decimal representation of a value to a string.
 * @param[in,out] out Destination string.
 * @param[in] value The value to append; any double is accepted.
 */
inline void append_decimal(::pltxt2htm::container::U8String& out, double const value) noexcept {
    bool const negative = ::std::signbit(value);
    if (::std::isnan(value)) {
        if (negative) {
            out.append(u8"-nan");
        }
        else {
            out.append(u8"nan");
        }
        return;
    }
    if (::std::isinf(value)) {
        if (negative) {
            out.append(u8"-inf");
        }
        else {
            out.append(u8"inf");
        }
        return;
    }
    ::pltxt2htm::format::details::append_finite_fixed_point(out, value);
}

} // namespace pltxt2htm::format

#include "../../details/macros/pop_contracts.hh"
