/**
 * @file plain_text.hh
 * @brief Valid UTF-8 semantic plain text used by AST nodes.
 */

#pragma once

#include <cstddef>

#include "../container/string.hh"
#include "../container/string_view.hh"
#include "../details/utf8.hh"

namespace pltxt2htm {

/**
 * @brief Parsed plain-text semantics stored as valid UTF-8.
 * @details Source syntax such as HTML character references and Markdown escapes is resolved before storage.
 *          Tab and line feed are preserved; invalid Unicode scalars and other ASCII controls become U+FFFD.
 *          Spaces are stored as U+00A0 because Physics-Lab treats U+0020 and U+00A0 as the same space token.
 */
class PlainText {
    ::pltxt2htm::container::U8String text;

public:
    constexpr PlainText() noexcept = default;
    constexpr PlainText(PlainText const&) noexcept = default;
    constexpr PlainText(PlainText&&) noexcept = default;
    constexpr ~PlainText() noexcept = default;
    constexpr auto operator=(this PlainText& self, PlainText const&) noexcept -> PlainText& = default;
    constexpr auto operator=(this PlainText& self, PlainText&&) noexcept -> PlainText& = default;

    /// Normalize the entire UTF-8 input, replacing malformed sequences without interpreting markup.
    [[nodiscard]]
    static constexpr auto from_utf8(::pltxt2htm::container::U8StringView input) noexcept -> PlainText {
        PlainText result{};
        auto const size = input.size();
        result.text.reserve(size);
        for (::std::size_t index{}; index < size;) {
            index += result.append_first_utf8_code_point(input.subview(index));
        }
        return result;
    }

    constexpr void append_code_point(this PlainText& self, char32_t const code_point) noexcept {
        if (::pltxt2htm::details::is_unicode_scalar_value(code_point) == false ||
            (code_point <= char32_t{0x1F} && code_point != U'\t' && code_point != U'\n') ||
            code_point == char32_t{0x7F}) {
            self.append_replacement_character();
            return;
        }
        // Physics-Lab spells the same space token as either U+0020 or U+00A0, so store the canonical no-break form
        // and leave the backends a single spelling to recognize.
        char32_t const canonical_code_point = code_point == U' ' ? char32_t{0xA0} : code_point;
        ::pltxt2htm::details::append_utf8_code_point(self.text, canonical_code_point);
    }

    /**
     * @brief Decode and append the first UTF-8 code point, replacing invalid input with U+FFFD.
     * @return Number of consumed input code units. Empty input consumes zero and appends nothing.
     */
    [[nodiscard]]
    constexpr auto append_first_utf8_code_point(this PlainText& self,
                                                ::pltxt2htm::container::U8StringView input) noexcept -> ::std::size_t {
        if (input.is_empty()) {
            return 0;
        }
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(input);
        if (decoded.valid == false) {
            self.append_replacement_character();
            return decoded.consumed_size;
        }
        self.append_code_point(decoded.code_point);
        return decoded.consumed_size;
    }

    constexpr void append_replacement_character(this PlainText& self) noexcept {
        self.text.append(u8"\uFFFD");
    }

    [[nodiscard]]
    constexpr auto operator==(this PlainText const&, PlainText const&) noexcept -> bool = default;

    [[nodiscard]]
    constexpr auto as_string(this PlainText const& self) noexcept -> ::pltxt2htm::container::U8String const& {
        return self.text;
    }
};

} // namespace pltxt2htm
