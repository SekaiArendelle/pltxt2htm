/**
 * @file utils.hh
 * @brief Utility functions and helpers for pltxt2htm
 * @details Provides various utility functions for string manipulation,
 *          type conversions, and parsing operations
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <ranges>
#include <type_traits>
#include "../container/literal_string.hh"
#include "../container/string.hh"
#include "../container/string_view.hh"
#include "ascii.hh"

#include "macros/push_contracts.hh"
#include "macros/push_macro_hygiene.hh"

namespace pltxt2htm::details {

/**
 * @brief Check if a string is a case-insensitive prefix match
 * @details This function performs compile-time prefix matching that is case-insensitive.
 *          It generates efficient if-expressions at compile time for optimal runtime performance.
 * Contract mode follows PLTXT2HTM_CONTRACTS.
 * @tparam prefix_str The prefix to match (must be lowercase compile-time string)
 * @param[in] str The string to check against
 * @return true if str starts with prefix_str (case-insensitive), false otherwise
 * @retval bool Boolean indicating whether the prefix match succeeded
 * @note prefix_str must contain only lowercase characters due to compile-time constraints
 * @warning This is a compile-time function that generates optimized matching code
 */
template<U8LiteralString prefix_str>
[[nodiscard]]
#if __has_cpp_attribute(__gnu__::__pure__)
[[__gnu__::__pure__]]
#endif
constexpr bool is_prefix_match(::pltxt2htm::container::U8StringView str) noexcept {
    // Ensure prefix_str does not contain uppercase characters.
    constexpr bool has_uppercase = []<::std::size_t... Is>(::std::index_sequence<Is...>) static constexpr noexcept {
        return (((prefix_str[Is] >= 'A') && (prefix_str[Is] <= 'Z')) || ...);
    }(::std::make_index_sequence<prefix_str.size()>{});
    static_assert(!has_uppercase, "prefix_str must not contain uppercase letters");

    // Check whether the index is out of bound.
    if (prefix_str.size() > str.size()) {
        return false;
    }

#if __cpp_expansion_statements >= 202506L
    // TODO use `template for (constexpr auto [I, expect] : prefix_str | ::std::views::enumerate)` instead
    template for (constexpr ::std::size_t I : ::std::ranges::views::iota(::std::size_t{}, prefix_str.size())) {
        constexpr auto expect = prefix_str[I];
        if constexpr ('a' <= expect && expect <= 'z') {
            // ASCII between lowercase and uppercase is 32 (e.g. 'a' - 'A' == 32)
            constexpr ::std::uint8_t diff{32};
            // (expect != str[I] && expect != str[I] + diff) <=> (expect != (str[I] | diff))
            if (expect != (str[I] | diff)) {
                return false;
            }
        }
        else {
            if (expect != str[I]) {
                return false;
            }
        }
    }
    return true;
#else
    return [str]<::std::size_t... Is>(::std::index_sequence<Is...>) {
        return ([str]<::std::size_t I>() {
            constexpr auto expect = prefix_str[I];
            if constexpr ('a' <= expect && expect <= 'z') {
                // ASCII between lowercase and uppercase is 32 (e.g. 'a' - 'A' == 32)
                constexpr ::std::uint8_t diff{32};
                // (expect != str[I] && expect != str[I] + diff) <=> (expect != (str[I] | diff))
                return expect == (str[I] | diff);
            }
            else {
                return expect == str[I];
            }
        }.template operator()<Is>() &&
                ...);
    }(::std::make_index_sequence<prefix_str.size()>{});
#endif
}

} // namespace pltxt2htm::details

#include "macros/pop_macro_hygiene.hh"
#include "macros/pop_contracts.hh"
