/**
 * @file html_escape.hh
 * @brief HTML escaping helpers.
 */

#pragma once

#include <cstddef>
#include "../../ast/inline_text.hh"
#include "../../container/string.hh"
#include "../../container/string_view.hh"

namespace pltxt2htm::details {

/**
 * @brief Append one character, escaping characters with HTML syntax significance.
 * Contract mode follows PLTXT2HTM_CONTRACTS.
 */
constexpr void append_html_escaped_character(::pltxt2htm::container::U8String& out, char8_t const character) noexcept {
    switch (character) {
    case u8'&': {
        out.append(u8"&amp;");
        return;
    }
    case u8'\'': {
        out.append(u8"&apos;");
        return;
    }
    case u8'"': {
        out.append(u8"&quot;");
        return;
    }
    case u8'<': {
        out.append(u8"&lt;");
        return;
    }
    case u8'>': {
        out.append(u8"&gt;");
        return;
    }
    default: {
        out.push_back(character);
        return;
    }
    }
}

/**
 * @brief Append a semantic attribute value with HTML escaping.
 * @details `value` is data, not an already HTML-escaped fragment. Every ampersand is
 *          therefore escaped, even when the following characters resemble a character reference.
 * Contract mode follows PLTXT2HTM_CONTRACTS.
 * @param[out] result Output buffer receiving the escaped attribute value.
 * @param[in] value Semantic attribute value to append.
 */
constexpr void append_html_escaped_attribute_value(::pltxt2htm::container::U8String& result,
                                                   ::pltxt2htm::container::U8StringView value) noexcept {
    ::std::size_t const value_size{value.size()};
    for (::std::size_t index{}; index < value_size; ++index) {
        ::pltxt2htm::details::append_html_escaped_character(result, value[index]);
    }
}

/**
 * @brief Append semantic inline text as a canonical HTML attribute value.
 */
constexpr void append_inline_text_as_html_attribute(::pltxt2htm::container::U8String& result,
                                                    ::pltxt2htm::InlineText const& value) noexcept {
    for (auto const& atom : value) {
        switch (atom.kind) {
        case ::pltxt2htm::InlineTextAtomKind::space: {
            result.append(u8"&nbsp;");
            break;
        }
        case ::pltxt2htm::InlineTextAtomKind::tab: {
            result.append(u8"&nbsp;&nbsp;&nbsp;&nbsp;");
            break;
        }
        case ::pltxt2htm::InlineTextAtomKind::escaped_character: {
            ::pltxt2htm::details::append_html_escaped_character(result, static_cast<char8_t>(atom.code_point));
            break;
        }
        case ::pltxt2htm::InlineTextAtomKind::text: {
            ::pltxt2htm::details::append_utf8_code_point(result, atom.code_point);
            break;
        }
        }
    }
}

} // namespace pltxt2htm::details
