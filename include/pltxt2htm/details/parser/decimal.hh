/**
 * @file decimal.hh
 * @brief Font-size decimal parsing layered on format::try_parse_decimal.
 */

#pragma once

#include <cstddef>

#include "../../container/optional.hh"
#include "../../container/string_view.hh"
#include "../../format/format.hh"
#include "../ascii.hh"

namespace pltxt2htm::details {

/**
 * @brief Parse a non-negative ASCII decimal for the font-size domain.
 * @details With a zero integer part, the first significant fraction digit must appear within
 *          the first 18 fraction places. This rule applies before rounding; the caller checks
 *          the numeric range when constructing the font size.
 */
[[nodiscard]]
constexpr auto try_parse_font_size_decimal(::pltxt2htm::container::U8StringView str) noexcept
    -> ::pltxt2htm::container::Optional<::pltxt2htm::format::TryParseDecimalResult<double>> {
    // Reject tiny non-zero values before the full parse: with a zero integer part, a
    // significant fraction digit at place 19 or later is below the 1e-18 domain floor.
    ::std::size_t const str_size{str.size()};
    auto pos = ::std::size_t{0};
    bool nonzero_integer_part{};
    while (pos < str_size && ::pltxt2htm::details::is_ascii_digit(str[pos])) {
        if (str[pos] != u8'0') {
            nonzero_integer_part = true;
        }
        ++pos;
    }
    if (nonzero_integer_part == false && pos < str_size && str[pos] == u8'.') {
        ++pos;
        ::std::size_t leading_zero_digits{};
        while (pos < str_size && str[pos] == u8'0') {
            ++leading_zero_digits;
            ++pos;
        }
        constexpr ::std::size_t max_leading_zero_digits{18};
        if (leading_zero_digits >= max_leading_zero_digits && pos < str_size &&
            ::pltxt2htm::details::is_ascii_digit(str[pos])) {
            return ::pltxt2htm::container::nullopt;
        }
    }

    return ::pltxt2htm::format::try_parse_decimal<double>(str);
}

} // namespace pltxt2htm::details
