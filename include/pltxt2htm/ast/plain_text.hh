/**
 * @file plain_text.hh
 * @brief Restricted plain text represented as a leaf-only AST fragment.
 */

#pragma once

#include <cstddef>

#include "../container/optional.hh"
#include "../container/string.hh"
#include "../container/string_view.hh"
#include "../details/parser/character_reference.hh"
#include "../details/utf8.hh"

namespace pltxt2htm {

/**
 * @brief Parsed semantic plain text stored as normalized UTF-8.
 * @details Character references are decoded when appended. Invalid UTF-8, invalid scalar values,
 *          line feeds, and ASCII controls other than tab become U+FFFD. U+0020 and U+00A0 share
 *          canonical U+00A0 form. Tabs and HTML-special characters are retained as their semantic
 *          UTF-8 characters; HTML attribute escaping is applied only when serialized. Source escape
 *          spelling is not retained.
 */
class PlainText {
    ::pltxt2htm::container::U8String storage;

public:
    using size_type = ::std::size_t;
    using difference_type = ::std::ptrdiff_t;
    using const_iterator = ::pltxt2htm::container::U8String::const_iterator;

    constexpr PlainText() noexcept = default;
    constexpr PlainText(PlainText const&) noexcept = default;
    constexpr PlainText(PlainText&&) noexcept = default;
    constexpr ~PlainText() noexcept = default;
    constexpr auto operator=(this PlainText& self, PlainText const&) noexcept -> PlainText& = default;
    constexpr auto operator=(this PlainText& self, PlainText&&) noexcept -> PlainText& = default;

    [[nodiscard]]
    constexpr auto operator==(this PlainText const&, PlainText const&) noexcept -> bool = default;

    [[nodiscard]]
    constexpr auto begin(this PlainText const& self) noexcept -> const_iterator {
        return self.storage.begin();
    }

    [[nodiscard]]
    constexpr auto end(this PlainText const& self) noexcept -> const_iterator {
        return self.storage.end();
    }

    [[nodiscard]]
    constexpr auto size(this PlainText const& self) noexcept -> size_type {
        return self.storage.size();
    }

    [[nodiscard]]
    constexpr auto is_empty(this PlainText const& self) noexcept -> bool {
        return self.storage.is_empty();
    }

    /** Append a semantic code point while maintaining the plain-text invariants. */
    constexpr void append_code_point(this PlainText& self, char32_t code_point) noexcept {
        if (::pltxt2htm::details::is_unicode_scalar_value(code_point) == false ||
            (::pltxt2htm::details::is_ascii_control_code_point(code_point) && code_point != U'\t')) {
            code_point = char32_t{0xFFFD};
        }
        if (code_point == U' ') {
            code_point = char32_t{0xA0};
        }
        ::pltxt2htm::details::append_utf8_code_point(self.storage, code_point);
    }

    /**
     * @brief Decode and append the first UTF-8 code point, replacing malformed input with U+FFFD.
     * @return Number of consumed input code units. Empty input consumes zero and appends nothing.
     */
    [[nodiscard]]
    constexpr auto append_first_utf8_code_point(this PlainText& self,
                                                ::pltxt2htm::container::U8StringView input) noexcept -> size_type {
        if (input.is_empty()) {
            return 0;
        }
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(input);
        if (decoded.valid == false) {
            self.append_code_point(char32_t{0xFFFD});
            return decoded.consumed_size;
        }
        self.append_code_point(decoded.code_point);
        return decoded.consumed_size;
    }

    /**
     * @brief Decode and append an HTML character reference at the start of a view.
     * @return Consumed input size, or nullopt when no supported reference begins at the view.
     */
    [[nodiscard]]
    constexpr auto append_html_character_reference(this PlainText& self,
                                                   ::pltxt2htm::container::U8StringView input) noexcept
        -> ::pltxt2htm::container::Optional<size_type> {
        auto const decoded = ::pltxt2htm::details::try_decode_character_reference(input);
        if (decoded.has_value() == false) {
            return ::pltxt2htm::container::nullopt;
        }
        auto const& reference = decoded.value();
        self.append_code_point(reference.first_code_point);
        if (reference.has_second_code_point()) {
            self.append_code_point(reference.second_code_point);
        }
        return reference.consumed_size;
    }

    /**
     * @brief Decode and append UTF-8 text containing HTML character references, without parsing markup.
     * @details References are decoded exactly once. Unknown, malformed, and unterminated references
     *          remain literal text. Every resulting code point follows the same plain-text normalization.
     */
    constexpr void append_html_text(this PlainText& self, ::pltxt2htm::container::U8StringView input) noexcept {
        size_type const input_size{input.size()};
        for (size_type index{}; index < input_size;) {
            if (input[index] == u8'&') {
                auto const consumed = self.append_html_character_reference(input.subview(index));
                if (consumed.has_value()) {
                    index += consumed.value();
                    continue;
                }
            }
            index += self.append_first_utf8_code_point(input.subview(index));
        }
    }

    /** Append this sequence as its canonical UTF-8 semantic text, without output-context escaping. */
    constexpr void append_utf8_to(this PlainText const& self, ::pltxt2htm::container::U8String& output) noexcept {
        output.append(self.storage.begin(), self.storage.end());
    }

    /** Append this sequence as a canonical HTML attribute value. */
    constexpr void append_as_html_attribute(this PlainText const& self,
                                            ::pltxt2htm::container::U8String& output) noexcept {
        for (auto current = self.storage.begin(); current != self.storage.end();) {
            switch (*current) {
            case u8' ': {
                output.append(u8"&nbsp;");
                ++current;
                break;
            }
            case u8'\t': {
                output.append(u8"&nbsp;&nbsp;&nbsp;&nbsp;");
                ++current;
                break;
            }
            case u8'&': {
                output.append(u8"&amp;");
                ++current;
                break;
            }
            case u8'\'': {
                output.append(u8"&apos;");
                ++current;
                break;
            }
            case u8'"': {
                output.append(u8"&quot;");
                ++current;
                break;
            }
            case u8'<': {
                output.append(u8"&lt;");
                ++current;
                break;
            }
            case u8'>': {
                output.append(u8"&gt;");
                ++current;
                break;
            }
            case char8_t{0xC2}: {
                if (current + 1 != self.storage.end() && current[1] == char8_t{0xA0}) {
                    output.append(u8"&nbsp;");
                    current += 2;
                    break;
                }
                [[fallthrough]];
            }
            default: {
                output.push_back(*current);
                ++current;
                break;
            }
            }
        }
    }
};

} // namespace pltxt2htm
