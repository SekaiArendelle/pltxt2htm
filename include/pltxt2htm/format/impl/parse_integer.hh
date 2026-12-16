/**
 * @file parse_integer.hh
 * @brief Decimal integer parsing interface (implementation pending).
 */

#pragma once

#include <concepts>

#include "../../container/optional.hh"
#include "../../container/string_view.hh"
#include "decimal_result.hh"

namespace pltxt2htm::format {

/**
 * @brief Parse an ASCII decimal integer into T.
 * @tparam T The target integral type; bool is excluded.
 * @details Accepts `[0-9]+`, with an optional leading `-` when T is signed; `+`,
 *          whitespace, fraction digits and exponents are not part of the grammar.
 *          Parsing stops at the first character outside the grammar, so a fraction
 *          dot is an ordinary stop character: `12.5` yields 12 with end 2. The
 *          returned `end` is the run length relative to `str`, so callers can
 *          inspect the remainder (for example a unit suffix).
 *
 *          The value is exact; returns nullopt when the grammar does not match or
 *          when the value does not fit T. The most negative value of a signed T is
 *          accepted (its magnitude is T's maximum plus one). Leading zeros are
 *          allowed, and `-0` parses as 0.
 *
 * @note Not yet implemented; see the TODO below.
 */
// TODO: implement integer decimal parsing per the contract above.
template<typename T>
[[nodiscard]]
constexpr auto try_parse_decimal(::pltxt2htm::container::U8StringView str) noexcept
    -> ::pltxt2htm::container::Optional<TryParseDecimalResult<T>>
    requires (::std::integral<T> && !::std::same_as<T, bool>);

} // namespace pltxt2htm::format
