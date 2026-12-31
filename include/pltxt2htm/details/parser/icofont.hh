#pragma once

#include <cstddef>
#include <iterator>
#include <utility>
#include "../../ast/ast.hh"
#include "../../ast/color.hh"
#include "../../container/string_view.hh"
#include "../ascii.hh"

namespace pltxt2htm::details {

// Fixed-size keys avoid a pointer relocation per glyph. Names are case-sensitive.
struct IcofontEntry {
    char8_t name[23];
    char16_t glyph;
};

inline constexpr IcofontEntry icofont_entries[]{
#include "icofont_data.inc"
};

[[nodiscard]] constexpr auto find_icofont_glyph(::pltxt2htm::container::U8StringView name) noexcept -> char32_t {
    ::std::size_t first{};
    auto last = ::std::size(icofont_entries);
    while (first < last) {
        auto const mid = first + (last - first) / 2;
        auto const& entry = icofont_entries[mid];
        ::std::size_t i{};
        while (i < name.size() && entry.name[i] != 0 && entry.name[i] == name[i]) {
            ++i;
        }
        auto const next = i == name.size() ? u8'\0' : name[i];
        if (entry.name[i] == next) {
            return entry.glyph;
        }
        if (entry.name[i] < next) {
            first = mid + 1;
        }
        else {
            last = mid;
        }
    }
    return 0;
}

[[nodiscard]] constexpr auto icofont_colon_size(::pltxt2htm::container::U8StringView text) noexcept -> ::std::size_t {
    if (text.starts_with(u8':')) {
        return 1;
    }
    return text.starts_with(u8"\uFF1A") ? 3 : 0;
}

// Lower directly to text and optional UnityColor so all backends share the same glyph.
[[nodiscard]] constexpr auto try_append_icofont(::pltxt2htm::container::U8StringView text,
                                                ::pltxt2htm::Ast& result) noexcept -> ::std::size_t {
    auto const open = ::pltxt2htm::details::icofont_colon_size(text);
    if (open == 0) {
        return 0;
    }
    auto const body = text.subview(open);
    constexpr ::std::size_t max_length = 30;
    ::std::size_t length{};
    ::std::size_t comma = max_length;
    while (length < body.size() && length < max_length) {
        auto const c = body[length];
        if (c == u8',' && comma == max_length) {
            comma = length;
        }
        else if (!::pltxt2htm::details::is_ascii_alpha(c) && !::pltxt2htm::details::is_ascii_digit(c) && c != u8'-' &&
                 c != u8'#') {
            break;
        }
        ++length;
    }
    auto const close = ::pltxt2htm::details::icofont_colon_size(body.subview(length));
    if (close == 0 || length < 2) {
        return 0;
    }
    auto const consumed = open + length + close;
    auto const glyph = ::pltxt2htm::details::find_icofont_glyph(body.subview(0, comma < length ? comma : length));
    if (glyph == 0) {
        // Leave a URL scheme such as the one in "see:https://example.com" to the URL parser.
        if (text.subview(consumed).starts_with(u8"//")) {
            return 0;
        }
        // LinkedLabel matches do not overlap: the closing colon cannot start another icon.
        result.append_text(text.subview(0, consumed));
    }
    else if (comma < length) {
        auto const value = body.subview(comma + 1, length - comma - 1);
        auto color = ::pltxt2htm::Color::try_parse(value);
        if (!color.has_value() || color.value().advance_count != value.size()) {
            result.append_text(text.subview(0, consumed));
            return consumed;
        }
        ::pltxt2htm::Ast content{};
        content.append_code_point(glyph);
        result.push_back(::pltxt2htm::PlTxtNode::emplace<::pltxt2htm::UnityColor>(::std::move(content),
                                                                                  ::std::move(color.value().color)));
    }
    else {
        result.append_code_point(glyph);
    }
    return consumed;
}

} // namespace pltxt2htm::details
