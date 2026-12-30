/**
 * @file font_size.hh
 * @brief Font-size value paired with its unit.
 * @details Font sizes are the only non-integral values the AST carries, so they use this
 *          dedicated value type instead of the generic ::pltxt2htm::ValueWithUnit template,
 *          which stays in service for integer quantities. The class owns the numeric domain and
 *          can only be constructed with a value inside it, either through the checked factory
 *          `try_init` or through the contract-checked constructor.
 */

#pragma once

#include <cstddef>

#include "../container/optional.hh"
#include "../container/string_view.hh"
#include "../format/format.hh"
#include "value_unit.hh"
#include "../details/macros/push_contracts.hh"

namespace pltxt2htm {

struct FontSizeTryParseResult;

/**
 * @brief A font-size value together with its unit.
 * @details The value is a non-negative double; ::pltxt2htm::Unit selects whether it is an
 *          absolute px size, a percentage, or an em-relative size.
 */
class FontSize {
    double value{};
    ::pltxt2htm::Unit unit{::pltxt2htm::Unit::px};

public:
    /**
     * @brief Largest value a font size may carry; larger values are rejected.
     * @details A product bound, not a representation limit: it is far above any real font size
     *          and far below the parser's numeric range, so backend arithmetic (doubling for the
     *          plunity px mapping, halving for the plweb px mapping) stays trivial. The bound is
     *          inclusive; larger tags stay literal text.
     */
    static constexpr double max_value{1000000.0};

    /**
     * @brief Smallest value a font size may carry; zero is a valid size in CSS and TMP.
     * @details Zero is distinct from an absent declaration: removing it can reveal text.
     *          It is not display:none either; nested absolute sizes can make text visible again,
     *          so a zero size does not justify deleting its subtree. Preserve the unit and apply
     *          the usual conservative font-size optimization rules, without zero-specific removal.
     */
    static constexpr double min_value{0.0};

    /**
     * @brief Whether value lies inside the supported font-size range.
     * @details The range is [min_value, max_value]; NaN and infinities are rejected because the
     *          comparisons are false.
     */
    [[nodiscard]]
    static constexpr auto is_representable(double const value) noexcept -> bool {
        return value >= min_value && value <= max_value;
    }

    /// A zero-size px value, not an absent font-size declaration.
    constexpr FontSize() noexcept = default;

    /**
     * @brief Construct a font size whose value is already known to be valid.
     * @param[in] value_ The numeric font-size value.
     * @param[in] unit_ The unit of the value.
     * @pre `is_representable(value_)`; enforced by the contract system.
     * @details Use `try_init` when the value comes from untrusted input.
     */
    constexpr FontSize(double const value_, ::pltxt2htm::Unit const unit_) noexcept
        : value(value_),
          unit(unit_) {
        pltxt2htm_assert(FontSize::is_representable(value), u8"font size is out of range");
    }

    /**
     * @brief Validate a value and create a font size.
     * @param[in] value The numeric font-size value.
     * @param[in] unit The unit of the value.
     * @return The font size, or nullopt when value is outside [min_value, max_value].
     */
    [[nodiscard]]
    static constexpr auto try_init(double const value, ::pltxt2htm::Unit const unit) noexcept
        -> ::pltxt2htm::container::Optional<FontSize> {
        if (FontSize::is_representable(value) == false) {
            return ::pltxt2htm::container::nullopt;
        }
        return FontSize{value, unit};
    }

    /**
     * @brief Parse a non-negative decimal prefix with optional lowercase px, em, or %.
     * @details Unitless input denotes pixels. The enclosing grammar checks the delimiter.
     *          The rounded value must lie inside [min_value, max_value]. Non-zero input that
     *          rounds to zero is rejected; exact zero and positive subnormals are accepted.
     */
    [[nodiscard]]
    static constexpr auto try_parse(::pltxt2htm::container::U8StringView input) noexcept
        -> ::pltxt2htm::container::Optional<FontSizeTryParseResult>;

    [[nodiscard]]
    constexpr auto get_value(this FontSize const& self) noexcept -> double {
        return self.value;
    }

    [[nodiscard]]
    constexpr auto get_unit(this FontSize const& self) noexcept -> ::pltxt2htm::Unit {
        return self.unit;
    }

    [[nodiscard]]
    constexpr auto operator==(this FontSize const& self, FontSize const& other) noexcept -> bool = default;
};

struct FontSizeTryParseResult {
    ::std::size_t end;
    FontSize value;
};

[[nodiscard]]
constexpr auto FontSize::try_parse(::pltxt2htm::container::U8StringView input) noexcept
    -> ::pltxt2htm::container::Optional<FontSizeTryParseResult> {
    auto const parsed = ::pltxt2htm::format::try_parse_decimal<double>(input);
    if (parsed.has_value() == false) {
        return ::pltxt2htm::container::nullopt;
    }
    auto const& number = parsed.value();
    auto end = number.consumed;
    auto const suffix = input.subview(end);
    auto unit = Unit::px;
    if (suffix.size() != 0 && suffix[0] == u8'p') {
        if (suffix.size() < 2 || suffix[1] != u8'x') {
            return ::pltxt2htm::container::nullopt;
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
    auto const font_size = FontSize::try_init(number.value, unit);
    if (font_size.has_value() == false) {
        return ::pltxt2htm::container::nullopt;
    }
    return FontSizeTryParseResult{.end = end, .value = font_size.value()};
}

} // namespace pltxt2htm

#include "../details/macros/pop_contracts.hh"
