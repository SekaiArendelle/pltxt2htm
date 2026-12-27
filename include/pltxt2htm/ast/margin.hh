/**
 * @file margin.hh
 * @brief Horizontal margins shared by Unity margin tags and HTML divs.
 */

#pragma once

#include <cstddef>
#include "../container/optional.hh"
#include "../container/string_view.hh"
#include "../format/impl/parse_integer.hh"
#include "value_unit.hh"
#include "../details/macros/push_contracts.hh"

namespace pltxt2htm {

struct MarginValueTryParseResult;

/// A single non-negative integer margin. Unitless input denotes pixels.
class MarginValue {
    ::std::size_t value;
    ::pltxt2htm::Unit unit;

    [[nodiscard]]
    static constexpr auto valid_unit(::pltxt2htm::Unit const candidate) noexcept -> bool {
        return candidate == Unit::px || candidate == Unit::em || candidate == Unit::percent;
    }

public:
    /// For known units. Use try_init for unchecked unit codes.
    constexpr explicit MarginValue(::std::size_t const value_, ::pltxt2htm::Unit const unit_ = Unit::px) noexcept
        : value(value_),
          unit(unit_) {
        pltxt2htm_assert(valid_unit(unit), u8"invalid margin unit");
    }

    [[nodiscard]]
    static constexpr auto try_init(::std::size_t const value, ::pltxt2htm::Unit const unit) noexcept
        -> container::Optional<MarginValue> {
        if (valid_unit(unit) == false) {
            return container::nullopt;
        }
        return MarginValue{value, unit};
    }

    /// Parse a prefix; the enclosing tag grammar checks the following delimiter.
    [[nodiscard]]
    static constexpr auto try_parse(container::U8StringView input) noexcept
        -> container::Optional<MarginValueTryParseResult>;

    [[nodiscard]]
    constexpr auto get_value(this MarginValue const& self) noexcept -> ::std::size_t {
        return self.value;
    }

    [[nodiscard]]
    constexpr auto get_unit(this MarginValue const& self) noexcept -> ::pltxt2htm::Unit {
        return self.unit;
    }

    [[nodiscard]]
    constexpr auto operator==(this MarginValue const&, MarginValue const&) noexcept -> bool = default;
};

struct MarginValueTryParseResult {
    ::std::size_t end;
    MarginValue value;
};

[[nodiscard]]
constexpr auto MarginValue::try_parse(container::U8StringView input) noexcept
    -> container::Optional<MarginValueTryParseResult> {
    auto const parsed = ::pltxt2htm::format::try_parse_decimal<::std::size_t>(input);
    if (parsed.has_value() == false) {
        return container::nullopt;
    }
    auto const& number = parsed.value();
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
    return MarginValueTryParseResult{.end = end, .value = MarginValue{number.value, unit}};
}

/**
 * @brief Independently specified left and right margins. Missing is distinct from zero.
 * @details Tags require at least one side, but manually built nodes can omit both.
 *          Pack the side metadata together to avoid enlarging every PlTxtNode.
 */
class Margin {
    ::std::size_t left_value{};
    ::std::size_t right_value{};
    Unit left_unit : 2 {Unit::px};
    Unit right_unit : 2 {Unit::px};
    bool has_left : 1 {};
    bool has_right : 1 {};

public:
    constexpr Margin(container::Optional<MarginValue> const& left,
                     container::Optional<MarginValue> const& right) noexcept
        : has_left(left.has_value()),
          has_right(right.has_value()) {
        if (has_left) {
            left_value = left.value().get_value();
            left_unit = left.value().get_unit();
        }
        if (has_right) {
            right_value = right.value().get_value();
            right_unit = right.value().get_unit();
        }
    }

    [[nodiscard]]
    constexpr auto get_left(this Margin const& self) noexcept -> container::Optional<MarginValue> {
        if (self.has_left == false) {
            return container::nullopt;
        }
        return MarginValue{self.left_value, self.left_unit};
    }

    [[nodiscard]]
    constexpr auto get_right(this Margin const& self) noexcept -> container::Optional<MarginValue> {
        if (self.has_right == false) {
            return container::nullopt;
        }
        return MarginValue{self.right_value, self.right_unit};
    }

    [[nodiscard]]
    constexpr auto operator==(this Margin const&, Margin const&) noexcept -> bool = default;
};

namespace details {
// Keep the original node constructors and per-side accessors source-compatible.
using LegacyMarginSide = container::Optional<ValueWithUnit<::std::size_t>>;

[[nodiscard]]
constexpr auto from_legacy_margin_side(LegacyMarginSide const& side) noexcept -> container::Optional<MarginValue> {
    if (side.has_value() == false) {
        return container::nullopt;
    }
    return MarginValue{side.value().value, side.value().unit};
}

[[nodiscard]]
constexpr auto to_legacy_margin_side(container::Optional<MarginValue> const& side) noexcept -> LegacyMarginSide {
    if (side.has_value() == false) {
        return container::nullopt;
    }
    return ValueWithUnit<::std::size_t>{.value = side.value().get_value(), .unit = side.value().get_unit()};
}
} // namespace details
} // namespace pltxt2htm

#include "../details/macros/pop_contracts.hh"
