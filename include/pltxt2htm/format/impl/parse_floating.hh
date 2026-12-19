/**
 * @file parse_floating.hh
 * @brief Correctly rounded fixed-point decimal parsing for binary32 and binary64.
 * @details Uses a Clinger fast path and Eisel-Lemire conversion, with exact bigint
 *          comparison for long or ambiguous inputs. No allocation or locale is used.
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include "../../container/optional.hh"
#include "../../container/string_view.hh"
#include "decimal_result.hh"
#include "eisel_lemire.hh"
#include "../../details/ascii.hh"
#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::format {

namespace details {

/// Read the leading significant digits into a 64-bit mantissa and record the
/// decimal exponent. Keeping only 19 digits leaves enough information for
/// Eisel-Lemire; the full spans remain available to the exact fallback.
constexpr void scan_decimal_digits(::pltxt2htm::container::U8StringView const digits,
                                   ::pltxt2htm::format::details::ParsedDecimal& parsed,
                                   ::std::size_t& significant_digits) noexcept {
    for (auto const chr : digits) {
        if (significant_digits == 0 && chr == u8'0') {
            continue;
        }
        ++significant_digits;
        if (significant_digits <= 19) {
            parsed.mantissa = parsed.mantissa * 10 + static_cast<::std::uint64_t>(chr - u8'0');
        }
    }
}

} // namespace details

/**
 * @brief Parse a non-negative ASCII fixed-point decimal into float or double.
 * @tparam T The target type, either float or double.
 * @details Accepts `[0-9]+` with an optional `.` followed by one or more digits.
 *          Parsing stops at the first character outside that grammar; exponents,
 *          signs, whitespace, infinity and NaN are not accepted. `1e3` therefore
 *          consumes only `1`, while `.5` and `1.` are rejected.
 *
 *          Every finite result, including subnormals, is correctly rounded to
 *          nearest with ties to even. Long inputs have no artificial significand
 *          or decimal-scale limit. Returns nullopt for invalid grammar, overflow,
 *          or a non-zero input that rounds to zero. Exact zero is accepted. The
 *          Clinger fast path assumes the default round-to-nearest environment.
 */
template<typename T = double>
[[nodiscard]]
constexpr auto try_parse_decimal(::pltxt2htm::container::U8StringView str) noexcept
    -> ::pltxt2htm::container::Optional<TryParseDecimalResult<T>>
    requires (::pltxt2htm::format::details::supported_decimal_float<T>)
{
    auto const str_size = str.size();
    auto integer_end = ::std::size_t{0};
    while (integer_end < str_size && ::pltxt2htm::details::is_ascii_digit(str[integer_end])) {
        ++integer_end;
    }
    if (integer_end == 0) {
        return ::pltxt2htm::container::nullopt;
    }

    auto consumed = integer_end;
    auto fraction_begin = integer_end;
    if (integer_end < str_size && str[integer_end] == u8'.') {
        fraction_begin = integer_end + 1;
        consumed = fraction_begin;
        while (consumed < str_size && ::pltxt2htm::details::is_ascii_digit(str[consumed])) {
            ++consumed;
        }
        if (consumed == fraction_begin) {
            return ::pltxt2htm::container::nullopt;
        }
    }

    ::pltxt2htm::format::details::ParsedDecimal parsed{
        .integer = ::pltxt2htm::container::U8StringView{str.data(), integer_end},
        .fraction = ::pltxt2htm::container::U8StringView{str.data() + fraction_begin, consumed - fraction_begin},
    };
    ::std::size_t significant_digits{};
    ::pltxt2htm::format::details::scan_decimal_digits(parsed.integer, parsed, significant_digits);
    ::pltxt2htm::format::details::scan_decimal_digits(parsed.fraction, parsed, significant_digits);
    parsed.exponent = -static_cast<::std::int64_t>(parsed.fraction.size()) +
                      (significant_digits > 19 ? static_cast<::std::int64_t>(significant_digits - 19) : 0);
    parsed.too_many_digits = significant_digits > 19;

    auto value = ::pltxt2htm::format::details::convert_parsed_decimal<T>(parsed);
    if (value.has_value() == false) {
        return ::pltxt2htm::container::nullopt;
    }
    return TryParseDecimalResult<T>{.consumed = consumed, .value = value.value()};
}

} // namespace pltxt2htm::format

#include "../../details/macros/pop_macro_hygiene.hh"
