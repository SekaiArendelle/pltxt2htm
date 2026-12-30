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
#include "../details/ascii.hh"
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

    [[nodiscard]]
    static constexpr auto try_parse_decimal(::pltxt2htm::container::U8StringView str) noexcept
        -> ::pltxt2htm::container::Optional<::pltxt2htm::format::TryParseDecimalResult<double>> {
        // Reject tiny non-zero values before the full parse: with a zero integer part, a
        // significant fraction digit at place 19 or later is below the 1e-18 domain floor.
        ::std::size_t const str_size{str.size()};
        auto pos = ::std::size_t{0};
        bool nonzero_integer_part{};
        while (pos < str_size && ::pltxt2htm::details::is_ascii_digit(str[pos])) {
            if (str[pos] != u8'0') {
                nonzero_integer_part = true;
            }
            ++pos;
        }
        if (nonzero_integer_part == false && pos < str_size && str[pos] == u8'.') {
            ++pos;
            ::std::size_t leading_zero_digits{};
            while (pos < str_size && str[pos] == u8'0') {
                ++leading_zero_digits;
                ++pos;
            }
            constexpr ::std::size_t max_leading_zero_digits{18};
            if (leading_zero_digits >= max_leading_zero_digits && pos < str_size &&
                ::pltxt2htm::details::is_ascii_digit(str[pos])) {
                return ::pltxt2htm::container::nullopt;
            }
        }

        return ::pltxt2htm::format::try_parse_decimal<double>(str);
    }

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
     *          The parser still rejects non-zero values below about 1e-18 because of
     *          its decimal digit-position policy, but that is a parser limit, not a FontSize
     *          invariant.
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
     *          With a zero integer part, the first significant fraction digit must occur within
     *          18 places, before rounding; exact zero is accepted regardless of fraction length.
     *          The rounded value must lie inside [min_value, max_value].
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
    auto const parsed = FontSize::try_parse_decimal(input);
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
