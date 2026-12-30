/**
 * @file vertical_align_value.hh
 * @brief Vertical-align value type definitions for pltxt2htm
 * @details Defines the vertical-align value used by &lt;span style="vertical-align:..."&gt;
 *          so the keyword (e.g. super/sub) or numeric length and its unit never
 *          travel independently. px, percent, and em lengths reuse ::pltxt2htm::ValueWithUnit
 *          with a signed value type (::std::ptrdiff_t) so negatives are representable.
 */

#pragma once

#include <cstddef>
#include "../container/array.hh"
#include "../container/optional.hh"
#include "../container/string.hh"
#include "../container/string_view.hh"
#include "../details/ascii.hh"
#include "../format/format.hh"
#include "value_unit.hh"
#include "../details/macros/push_contracts.hh"

namespace pltxt2htm {

/**
 * @brief CSS keyword of a vertical-align value
 * @details The keywords accepted by &lt;span style="vertical-align:..."&gt;. Only
 *          lowercase spellings are accepted during parsing.
 */
enum class VerticalAlignKeyword : unsigned {
    baseline = 0,
    sub,
    super,
    text_top,
    text_bottom,
    middle,
    top,
    bottom,
};

/**
 * @brief Kind of a vertical-align value.
 */
enum class VerticalAlignKind : unsigned {
    keyword = 0, ///< One of the CSS keywords (see ::pltxt2htm::VerticalAlignKeyword).
    length, ///< A px, percent, or em length (stored in `length`).
};

struct VerticalAlignValueTryParseResult;

/**
 * @brief A vertical-align value.
 * @details A tagged union discriminated by `kind`: when `kind == keyword`, the
 *          active member is `keyword`; when `kind == length`, the active member
 *          is `length` (a ::pltxt2htm::ValueWithUnit&lt;::std::ptrdiff_t&gt;). Exactly one member is
 *          active at any time. The `kind` is derived from the constructor used
 *          and needs no explicit argument. Accessor contract checks follow the
 *          build-wide setting in PLTXT2HTM_CONTRACTS.
 */
class VerticalAlignValue {
    struct KeywordEntry {
        VerticalAlignKeyword keyword;
        container::U8StringView spelling;
    };

    static constexpr auto keywords = container::to_array<KeywordEntry>({
        {.keyword = VerticalAlignKeyword::baseline, .spelling = u8"baseline"},
        {.keyword = VerticalAlignKeyword::text_bottom, .spelling = u8"text-bottom"},
        {.keyword = VerticalAlignKeyword::text_top, .spelling = u8"text-top"},
        {.keyword = VerticalAlignKeyword::super, .spelling = u8"super"},
        {.keyword = VerticalAlignKeyword::sub, .spelling = u8"sub"},
        {.keyword = VerticalAlignKeyword::middle, .spelling = u8"middle"},
        {.keyword = VerticalAlignKeyword::bottom, .spelling = u8"bottom"},
        {.keyword = VerticalAlignKeyword::top, .spelling = u8"top"},
    });

    ::pltxt2htm::VerticalAlignKind kind; ///< Discriminator of the value.

    union {
        ::pltxt2htm::VerticalAlignKeyword keyword; ///< Keyword value (kind == keyword).
        ::pltxt2htm::ValueWithUnit<::std::ptrdiff_t> length; ///< Signed length value+unit (kind == length).
    };

public:
    constexpr VerticalAlignValue(::pltxt2htm::VerticalAlignKeyword keyword_) noexcept
        : kind(::pltxt2htm::VerticalAlignKind::keyword),
          keyword(keyword_) {
    }

    constexpr VerticalAlignValue(::pltxt2htm::ValueWithUnit<::std::ptrdiff_t> length_) noexcept
        : kind(::pltxt2htm::VerticalAlignKind::length),
          length(length_) {
    }

    /// Parse a lowercase keyword or a non-zero signed integer with optional px/em/%.
    /// Unitless input denotes pixels. Keyword prefixes followed by ASCII letters or digits
    /// are rejected; the enclosing grammar checks other trailing characters.
    /// Zero lengths are accepted by construction, but not by the text grammar.
    [[nodiscard]]
    static constexpr auto try_parse(container::U8StringView input) noexcept
        -> container::Optional<VerticalAlignValueTryParseResult>;

    /// Append only the CSS value, without a property name or delimiter.
    constexpr void append_css_to(this VerticalAlignValue const& self, container::U8String& result) noexcept {
        switch (self.kind) {
        case VerticalAlignKind::keyword: {
            auto const keyword = self.keyword;
            for (auto const& entry : keywords) {
                if (entry.keyword == keyword) {
                    result.append(entry.spelling);
                    return;
                }
            }
            [[unlikely]] { pltxt2htm_unreachable(u8"Unexpected vertical-align keyword"); }
        }
        case VerticalAlignKind::length: {
            auto const& length = self.length;
            ::pltxt2htm::format::append_decimal(result, length.value);
            switch (length.unit) {
            case Unit::px: {
                result.append(u8"px");
                break;
            }
            case Unit::percent: {
                result.push_back(u8'%');
                break;
            }
            case Unit::em: {
                result.append(u8"em");
                break;
            }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected unit for vertical-align");
                }
#endif
            }
            return;
        }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
        default:
            [[unlikely]] {
                pltxt2htm_unreachable(u8"Unexpected vertical-align kind");
            }
#endif
        }
    }

    [[nodiscard]]
    constexpr auto operator==(this VerticalAlignValue const& self, VerticalAlignValue const& other) noexcept -> bool {
        if (self.kind != other.kind) {
            return false;
        }
        if (self.kind == ::pltxt2htm::VerticalAlignKind::keyword) {
            return self.keyword == other.keyword;
        }
        return self.length == other.length;
    }

    [[nodiscard]]
    constexpr auto get_kind(this auto const& self) noexcept -> VerticalAlignKind {
        return self.kind;
    }

    [[nodiscard]]
    constexpr auto get_keyword(this auto const& self) noexcept -> VerticalAlignKeyword {
        pltxt2htm_assert(self.kind == ::pltxt2htm::VerticalAlignKind::keyword, u8"vertical-align kind mismatch");
        return self.keyword;
    }

    [[nodiscard]]
    constexpr auto get_length(this VerticalAlignValue const& self) noexcept
        -> ::pltxt2htm::ValueWithUnit<::std::ptrdiff_t> {
        pltxt2htm_assert(self.kind == ::pltxt2htm::VerticalAlignKind::length, u8"vertical-align kind mismatch");
        return self.length;
    }
};

struct VerticalAlignValueTryParseResult {
    ::std::size_t end;
    VerticalAlignValue value;
};

[[nodiscard]]
constexpr auto VerticalAlignValue::try_parse(container::U8StringView input) noexcept
    -> container::Optional<VerticalAlignValueTryParseResult> {
    for (auto const& entry : keywords) {
        auto const spelling = entry.spelling;
        if (input.starts_with(spelling) == false) {
            continue;
        }
        auto const end = spelling.size();
        if (input.size() > end) {
            auto const next = input[end];
            if (::pltxt2htm::details::is_ascii_alpha(next) || ::pltxt2htm::details::is_ascii_digit(next)) {
                continue;
            }
        }
        return VerticalAlignValueTryParseResult{.end = end, .value = VerticalAlignValue{entry.keyword}};
    }
    auto const parsed = ::pltxt2htm::format::try_parse_decimal<::std::ptrdiff_t>(input);
    if (parsed.has_value() == false) {
        return container::nullopt;
    }
    auto const& number = parsed.value();
    if (number.value == 0) {
        return container::nullopt;
    }
    auto end = number.consumed;
    auto const suffix = input.subview(end);
    auto unit = Unit::px;
    if (suffix.size() != 0 && suffix[0] == u8'p') {
        if (suffix.size() < 2 || suffix[1] != u8'x') {
            return container::nullopt;
        }
        end += 2;
    }
    else if (suffix.size() != 0 && suffix[0] == u8'%') {
        unit = Unit::percent;
        ++end;
    }
    else if (suffix.size() >= 2 && suffix[0] == u8'e' && suffix[1] == u8'm') {
        unit = Unit::em;
        end += 2;
    }
    return VerticalAlignValueTryParseResult{
        .end = end, .value = VerticalAlignValue{ValueWithUnit<::std::ptrdiff_t>{.value = number.value, .unit = unit}}};
}

} // namespace pltxt2htm

#include "../details/macros/pop_contracts.hh"
