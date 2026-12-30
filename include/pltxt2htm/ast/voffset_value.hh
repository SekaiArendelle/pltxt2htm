/**
 * @file voffset_value.hh
 * @brief Signed vertical offsets for Unity voffset tags and their CSS representation.
 */

#pragma once

#include <cstddef>
#include "../container/optional.hh"
#include "../container/string.hh"
#include "../container/string_view.hh"
#include "../format/format.hh"
#include "../details/macros/push_contracts.hh"

namespace pltxt2htm {

/// Units supported by Unity vertical offsets.
enum class VoffsetUnit : unsigned {
    px = 0,
    em,
};

struct VoffsetValueTryParseResult;

/// A signed integer offset in px or em. Zero is valid for manually built nodes.
class VoffsetValue {
    ::std::ptrdiff_t value;
    ::pltxt2htm::VoffsetUnit unit;

public:
    constexpr explicit VoffsetValue(::std::ptrdiff_t const value_,
                                    ::pltxt2htm::VoffsetUnit const unit_ = VoffsetUnit::px) noexcept
        : value(value_),
          unit(unit_) {
    }

    /// Parse a non-zero signed integer prefix with optional lowercase px or em.
    /// Unitless input denotes pixels; the enclosing grammar checks the delimiter.
    /// Zero stays literal text in voffset tags, unlike a manually constructed value.
    [[nodiscard]]
    static constexpr auto try_parse(container::U8StringView input) noexcept
        -> container::Optional<VoffsetValueTryParseResult>;

    [[nodiscard]]
    constexpr auto get_value(this VoffsetValue const& self) noexcept -> ::std::ptrdiff_t {
        return self.value;
    }

    [[nodiscard]]
    constexpr auto get_unit(this VoffsetValue const& self) noexcept -> ::pltxt2htm::VoffsetUnit {
        return self.unit;
    }

    /// Append the value with an explicit px or em unit for Unity and CSS.
    constexpr void append_to(this VoffsetValue const& self, container::U8String& result) noexcept {
        ::pltxt2htm::format::append_decimal(result, self.value);
        switch (self.unit) {
        case VoffsetUnit::px: {
            result.append(u8"px");
            break;
        }
        case VoffsetUnit::em: {
            result.append(u8"em");
            break;
        }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
        default:
            [[unlikely]] {
                pltxt2htm_unreachable(u8"Unexpected unit for voffset");
            }
#endif
        }
    }

    [[nodiscard]]
    constexpr auto operator==(this VoffsetValue const&, VoffsetValue const&) noexcept -> bool = default;
};

struct VoffsetValueTryParseResult {
    ::std::size_t end;
    VoffsetValue value;
};

[[nodiscard]]
constexpr auto VoffsetValue::try_parse(container::U8StringView input) noexcept
    -> container::Optional<VoffsetValueTryParseResult> {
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
    auto unit = VoffsetUnit::px;
    if (suffix.size() != 0 && suffix[0] == u8'p') {
        if (suffix.size() < 2 || suffix[1] != u8'x') {
            return container::nullopt;
        }
        end += 2;
    }
    else if (suffix.size() != 0 && suffix[0] == u8'%') {
        return container::nullopt;
    }
    else if (suffix.size() >= 2 && suffix[0] == u8'e' && suffix[1] == u8'm') {
        unit = VoffsetUnit::em;
        end += 2;
    }
    return VoffsetValueTryParseResult{.end = end, .value = VoffsetValue{number.value, unit}};
}

} // namespace pltxt2htm

#include "../details/macros/pop_contracts.hh"
