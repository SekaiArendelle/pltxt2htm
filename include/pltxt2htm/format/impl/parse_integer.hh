/**
 * @file parse_integer.hh
 * @brief Decimal integer parsing for integral types.
 */

#pragma once

#include <concepts>
#include <cstddef>
#include <limits>
#include <type_traits>

#include "../../container/optional.hh"
#include "../../container/string_view.hh"
#include "decimal_result.hh"
#include "../../details/ascii.hh"
#include "../../details/macros/push_macro_hygiene.hh"

namespace pltxt2htm::format {

/**
 * @brief Parse an ASCII decimal integer into T.
 * @tparam T The target integral type; bool is excluded.
 * @details Accepts `[0-9]+`, with an optional leading `-` when T is signed; `+`,
 *          whitespace, fraction digits and exponents are not part of the grammar.
 *          Parsing stops at the first character outside the grammar, so a fraction
 *          dot is an ordinary stop character: `12.5` yields 12 with consumed 2. The
 *          returned `consumed` is the run length relative to `str`, so callers can
 *          inspect the remainder (for example a unit suffix).
 *
 *          The value is exact; returns nullopt when the grammar does not match or
 *          when the value does not fit T. The most negative value of a signed T is
 *          accepted (its magnitude is T's maximum plus one). Leading zeros are
 *          allowed, and `-0` parses as 0.
 */
template<typename T>
[[nodiscard]]
constexpr auto try_parse_decimal(::pltxt2htm::container::U8StringView str) noexcept
    -> ::pltxt2htm::container::Optional<TryParseDecimalResult<T>>
    requires (::std::integral<T> && !::std::same_as<::std::remove_cvref_t<T>, bool>)
{
    using unsigned_type = ::std::make_unsigned_t<T>;

    auto const str_size = str.size();
    auto pos = ::std::size_t{0};
    // Only a signed T accepts a leading '-'. Both statements stay outside `if constexpr`
    // so that const-correctness tools such as clang-tidy's misc-const-correctness see the
    // writes in every instantiation (llvm/llvm-project#58778); `negative` remains false
    // for an unsigned T, which is what the digit-start check below needs.
    auto negative = bool{false};
    auto digits_begin = pos;
    if (pos < str_size && str[pos] == u8'-') {
        negative = true;
        digits_begin = ++pos;
    }
    // The magnitude of a signed T's minimum is T's maximum plus one; unsigned T ignores
    // `negative`, which only the signed-instantiation branch below can observe.
    auto const limit = static_cast<unsigned_type>(::std::numeric_limits<T>::max()) +
                       static_cast<unsigned_type>(::std::signed_integral<T> && negative ? 1 : 0);
    auto const cutoff = static_cast<unsigned_type>(limit / 10);
    auto const last_digit_limit = static_cast<unsigned_type>(limit % 10);
    auto magnitude = unsigned_type{0};
    for (; pos < str_size; ++pos) {
        auto const chr = str[pos];
        if (!::pltxt2htm::details::is_ascii_digit(chr)) {
            break;
        }
        auto const digit = static_cast<unsigned_type>(chr - u8'0');
        if (magnitude > cutoff || (magnitude == cutoff && digit > last_digit_limit)) {
            return ::pltxt2htm::container::nullopt;
        }
        magnitude = static_cast<unsigned_type>(magnitude * 10 + digit);
    }
    if (pos == digits_begin || (negative && !::std::signed_integral<T>)) {
        // `-0` and `-1` are rejected for an unsigned T; `-` alone is rejected for every T.
        return ::pltxt2htm::container::nullopt;
    }
    if constexpr (::std::signed_integral<T>) {
        if (negative) {
            // The minimum's magnitude cannot be represented by T; never negate it in T.
            if (magnitude == limit) {
                return TryParseDecimalResult<T>{pos, ::std::numeric_limits<T>::min()};
            }
            return TryParseDecimalResult<T>{pos, static_cast<T>(-static_cast<T>(magnitude))};
        }
    }
    return TryParseDecimalResult<T>{pos, static_cast<T>(magnitude)};
}

} // namespace pltxt2htm::format

#include "../../details/macros/pop_macro_hygiene.hh"
