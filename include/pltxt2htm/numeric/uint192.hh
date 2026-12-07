/**
 * @file uint192.hh
 * @brief 192-bit unsigned integer and related integer arithmetic.
 * @details A 192-bit unsigned integer is wide enough for every intermediate used by the
 *          supported font-size domain: `significand * 10^38` plus a fraction needs up to 191
 *          bits, and the scaling used for digit generation stays below 192 bits as well. All
 *          operations are integer only, so they are constexpr-friendly and independent of the
 *          floating-point rounding mode.
 *
 *          UInt192 models unsigned arithmetic modulo 2^192: the operators wrap on overflow and
 *          shifts discard the bits that leave the type. It is a building block for
 *          exact decimal conversion, not a general-purpose bignum.
 */

#pragma once

#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>

#include "../container/array.hh"
#include "../details/concepts.hh"
#include "uint128.hh"
#include "../details/macros/push_contracts.hh"

namespace pltxt2htm::numeric {

class UInt192;
struct DivisionResult;

namespace details {

/**
 * @brief Targets the explicit UInt192 conversion accepts.
 * @details Integer types (including the native 128-bit types when available), plus
 *          UInt128 on every target.
 */
template<typename T>
concept integer_conversion_target = integer<T> || ::std::same_as<T, UInt128>;

} // namespace details

/**
 * @brief A 192-bit unsigned integer with unsigned (modulo 2^192) arithmetic.
 */
class UInt192 {
    ::std::uint64_t low_limb{}; ///< Least significant 64-bit limb.
    ::std::uint64_t middle_limb{}; ///< Middle 64-bit limb.
    ::std::uint64_t high_limb{}; ///< Most significant 64-bit limb.

    /// Constructs a value from little-endian limbs. External callers assemble multi-limb values
    /// with shifts and `operator|`.
    constexpr UInt192(::std::uint64_t const low, ::std::uint64_t const middle, ::std::uint64_t const high) noexcept
        : low_limb{low},
          middle_limb{middle},
          high_limb{high} {
    }

public:
    constexpr UInt192() noexcept = default;

    // Keep copy/move implicit and trivial, as in UInt128.
    template<details::integer_operand T>
    constexpr auto operator=(this UInt192& self, T const& value) noexcept -> UInt192&
        requires (!::std::same_as<T, UInt192>)
    {
        self = UInt192{value};
        return self;
    }

    /// Constructs a value from an unsigned integer; the conversion is lossless and implicit.
    template<typename T>
    constexpr UInt192(T const value) noexcept
        requires (details::unsigned_integer<T> || ::std::same_as<T, UInt128>)
        : low_limb{static_cast<::std::uint64_t>(value)} {
        if constexpr (::std::same_as<T, UInt128> || sizeof(T) == 16) {
            middle_limb = static_cast<::std::uint64_t>(value >> 64);
        }
    }

    /// Constructs a value from a signed integer, sign-extending it to 192 bits.
    template<details::signed_integer T>
    explicit constexpr UInt192(T const value) noexcept
        : low_limb{static_cast<::std::uint64_t>(value)} {
        if constexpr (sizeof(T) == 16) {
            middle_limb = static_cast<::std::uint64_t>(value >> 64);
            if (value < 0) {
                high_limb = 0xFFFFFFFFFFFFFFFFull;
            }
        }
        else if (value < 0) {
            middle_limb = 0xFFFFFFFFFFFFFFFFull;
            high_limb = 0xFFFFFFFFFFFFFFFFull;
        }
    }

    /// Explicit conversion to an integer-like target.
    /// @details `bool` reports whether the value is non-zero. Targets up to 64 bits keep the low
    /// bits and truncate; a 128-bit target keeps the low 128 bits. Conversions are explicit, so
    /// narrowing never happens implicitly.
    template<details::integer_conversion_target T>
    [[nodiscard]]
    constexpr explicit operator T(this UInt192 const& self) noexcept {
        if constexpr (::std::same_as<T, bool>) {
            return self != UInt192{};
        }
        else if constexpr (::std::same_as<T, UInt128>) {
            return (UInt128{self.middle_limb} << 64) + UInt128{self.low_limb};
        }
        else if constexpr (sizeof(T) <= 8) {
            return static_cast<T>(self.low_limb);
        }
        else {
            static_assert(sizeof(T) == 16, "UInt192 converts to at most 128 bits");
            return static_cast<T>((UInt128{self.middle_limb} << 64) | UInt128{self.low_limb});
        }
    }

private:
    /// Returns the number of significant bits, or 0 for zero.
    [[nodiscard]]
    friend constexpr auto bit_width_impl(UInt192 const& self) noexcept -> int {
        if (self.high_limb != 0) {
            return 128 + ::std::bit_width(self.high_limb);
        }
        if (self.middle_limb != 0) {
            return 64 + ::std::bit_width(self.middle_limb);
        }
        return ::std::bit_width(self.low_limb);
    }

    /// Tests one bit directly in its 64-bit limb.
    [[nodiscard]]
    friend constexpr auto bittest_impl(UInt192 const& self, ::std::size_t const index) noexcept -> bool {
        pltxt2htm_assert(index < 192, u8"bittest index is out of range");
        auto const limb_index = index / 64;
        auto const bit_index = static_cast<unsigned>(index % 64);
        if (limb_index == 0) {
            return ((self.low_limb >> bit_index) & ::std::uint64_t{1}) != 0;
        }
        if (limb_index == 1) {
            return ((self.middle_limb >> bit_index) & ::std::uint64_t{1}) != 0;
        }
        return ((self.high_limb >> bit_index) & ::std::uint64_t{1}) != 0;
    }

    [[nodiscard]]
    friend constexpr auto operator+(UInt192 const& self) noexcept -> UInt192 {
        return self;
    }

    [[nodiscard]]
    friend constexpr auto operator-(UInt192 const& self) noexcept -> UInt192 {
        return UInt192{} - self;
    }

    [[nodiscard]]
    friend constexpr auto operator~(UInt192 const& self) noexcept -> UInt192 {
        return UInt192{~self.low_limb, ~self.middle_limb, ~self.high_limb};
    }

    /// Adds two values modulo 2^192.
    [[nodiscard]]
    friend constexpr auto operator+(UInt192 const& self, UInt192 const& other) noexcept -> UInt192 {
        auto const low = self.low_limb + other.low_limb;
        ::std::uint64_t const carry_low = low < self.low_limb ? 1 : 0;
        auto const middle = self.middle_limb + other.middle_limb;
        ::std::uint64_t const carry_middle = middle < self.middle_limb ? 1 : 0;
        auto const middle_adjusted = middle + carry_low;
        ::std::uint64_t const carry_adjusted = middle_adjusted < carry_low ? 1 : 0;
        auto const high = self.high_limb + other.high_limb + carry_middle + carry_adjusted;
        return UInt192{low, middle_adjusted, high};
    }

    // The wider class owns both operand orders, including UInt128/UInt192 expressions.
    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator+(L const& left, R const& right) noexcept -> UInt192
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} + UInt192{right};
    }

    /// Subtracts two values modulo 2^192.
    [[nodiscard]]
    friend constexpr auto operator-(UInt192 const& self, UInt192 const& other) noexcept -> UInt192 {
        auto const low = self.low_limb - other.low_limb;
        ::std::uint64_t const borrow_low = self.low_limb < other.low_limb ? 1 : 0;
        auto const middle = self.middle_limb - other.middle_limb;
        ::std::uint64_t const borrow_middle = self.middle_limb < other.middle_limb ? 1 : 0;
        auto const middle_adjusted = middle - borrow_low;
        ::std::uint64_t const borrow_adjusted = middle < borrow_low ? 1 : 0;
        auto const high = self.high_limb - other.high_limb - borrow_middle - borrow_adjusted;
        return UInt192{low, middle_adjusted, high};
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator-(L const& left, R const& right) noexcept -> UInt192
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} - UInt192{right};
    }

    /// Bitwise OR, used to assemble multi-limb values from shifted 64-bit parts.
    [[nodiscard]]
    friend constexpr auto operator|(UInt192 const& self, UInt192 const& other) noexcept -> UInt192 {
        return UInt192{self.low_limb | other.low_limb, self.middle_limb | other.middle_limb,
                       self.high_limb | other.high_limb};
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator|(L const& left, R const& right) noexcept -> UInt192
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} | UInt192{right};
    }

    /// Bitwise AND.
    [[nodiscard]]
    friend constexpr auto operator&(UInt192 const& self, UInt192 const& other) noexcept -> UInt192 {
        return UInt192{self.low_limb & other.low_limb, self.middle_limb & other.middle_limb,
                       self.high_limb & other.high_limb};
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator&(L const& left, R const& right) noexcept -> UInt192
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} & UInt192{right};
    }

    [[nodiscard]]
    friend constexpr auto operator^(UInt192 const& self, UInt192 const& other) noexcept -> UInt192 {
        return UInt192{self.low_limb ^ other.low_limb, self.middle_limb ^ other.middle_limb,
                       self.high_limb ^ other.high_limb};
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator^(L const& left, R const& right) noexcept -> UInt192
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} ^ UInt192 { right };
    }

    /// Multiplies by a 64-bit factor, keeping the low 192 bits.
    [[nodiscard]]
    constexpr auto multiply_64(this UInt192 const& self, ::std::uint64_t const other) noexcept -> UInt192 {
        auto const low_product = UInt128{self.low_limb} * other;
        auto const middle_product = UInt128{self.middle_limb} * other;
        auto const high_product = UInt128{self.high_limb} * other;

        auto const low_high = static_cast<::std::uint64_t>(low_product >> 64);
        auto const middle = static_cast<::std::uint64_t>(middle_product) + low_high;
        ::std::uint64_t const middle_carry = middle < low_high ? 1 : 0;
        auto const high = static_cast<::std::uint64_t>(high_product) +
                          static_cast<::std::uint64_t>(middle_product >> 64) + middle_carry;
        return UInt192{static_cast<::std::uint64_t>(low_product), middle, high};
    }

    /// Multiplies by a 128-bit factor, keeping the low 192 bits.
    [[nodiscard]]
    constexpr auto multiply_128(this UInt192 const& self, UInt128 const other) noexcept -> UInt192 {
        auto const factor_low = static_cast<::std::uint64_t>(other);
        auto const factor_high = static_cast<::std::uint64_t>(other >> 64);

        auto const p00 = UInt128{self.low_limb} * factor_low;
        auto const p01 = UInt128{self.low_limb} * factor_high;
        auto const p10 = UInt128{self.middle_limb} * factor_low;
        auto const p11 = UInt128{self.middle_limb} * factor_high;
        auto const p20 = UInt128{self.high_limb} * factor_low;

        auto const low = static_cast<::std::uint64_t>(p00);
        auto const carry_low = static_cast<::std::uint64_t>(p00 >> 64);

        auto const sum_low = static_cast<::std::uint64_t>(p01) + static_cast<::std::uint64_t>(p10);
        auto const carry_sum_low = sum_low < static_cast<::std::uint64_t>(p01) ? 1 : 0;
        auto const middle = sum_low + carry_low;
        auto const carry_middle = middle < sum_low ? 1 : 0;
        auto const carry_products = static_cast<::std::uint64_t>(p01 >> 64) + static_cast<::std::uint64_t>(p10 >> 64) +
                                    carry_sum_low + carry_middle;

        auto const high = static_cast<::std::uint64_t>(p11) + static_cast<::std::uint64_t>(p20) + carry_products;
        return UInt192{low, middle, high};
    }

    /// Multiplies by a full 192-bit factor, keeping the low 192 bits.
    [[nodiscard]]
    constexpr auto multiply_192(this UInt192 const& self, UInt192 const& other) noexcept -> UInt192 {
        auto const p00 = UInt128{self.low_limb} * other.low_limb;
        auto const p01 = UInt128{self.low_limb} * other.middle_limb;
        auto const p10 = UInt128{self.middle_limb} * other.low_limb;
        auto const p02 = UInt128{self.low_limb} * other.high_limb;
        auto const p11 = UInt128{self.middle_limb} * other.middle_limb;
        auto const p20 = UInt128{self.high_limb} * other.low_limb;

        auto const low = static_cast<::std::uint64_t>(p00);
        auto const carry_low = static_cast<::std::uint64_t>(p00 >> 64);

        auto const sum_low = static_cast<::std::uint64_t>(p01) + static_cast<::std::uint64_t>(p10);
        auto const carry_sum_low = sum_low < static_cast<::std::uint64_t>(p01) ? 1 : 0;
        auto const middle = sum_low + carry_low;
        auto const carry_middle = middle < sum_low ? 1 : 0;
        auto const carry_products = static_cast<::std::uint64_t>(p01 >> 64) + static_cast<::std::uint64_t>(p10 >> 64) +
                                    carry_sum_low + carry_middle;

        auto const sum_high = static_cast<::std::uint64_t>(p02) + static_cast<::std::uint64_t>(p11);
        auto const high = sum_high + static_cast<::std::uint64_t>(p20) + carry_products;
        return UInt192{low, middle, high};
    }

    /// Multiplies by an integer operand, keeping the low 192 bits.
    template<details::integer_operand T>
    [[nodiscard]]
    friend constexpr auto operator*(UInt192 const& self, T const& other) noexcept -> UInt192 {
        if constexpr (::std::same_as<T, UInt192>) {
            if (other.middle_limb == 0 && other.high_limb == 0) {
                return self.multiply_64(other.low_limb);
            }
            return self.multiply_192(other);
        }
        else if constexpr (::std::same_as<T, UInt128>) {
            return self.multiply_128(other);
        }
        else if constexpr (details::unsigned_integer<T> && sizeof(T) <= 8) {
            return self.multiply_64(static_cast<::std::uint64_t>(other));
        }
        else if constexpr (details::signed_integer<T> && sizeof(T) <= 8) {
            if (other < 0) {
                return UInt192{} - self.multiply_64(0 - static_cast<::std::uint64_t>(other));
            }
            return self.multiply_64(static_cast<::std::uint64_t>(other));
        }
        else {
            return self.multiply_192(UInt192{other});
        }
    }

    template<details::integer_operand T, typename R>
    [[nodiscard]]
    friend constexpr auto operator*(T const& factor, R const& value) noexcept -> UInt192
        requires (!::std::same_as<T, UInt192> && ::std::same_as<R, UInt192>)
    {
        return value * factor;
    }

    /// Shifts left by a non-negative count; counts of 192 or more produce zero.
    template<typename L, details::integer_operand R>
    [[nodiscard]]
    friend constexpr auto operator<<(L const& self, R const& right) noexcept -> UInt192
        requires (::std::same_as<L, UInt192>)
    {
        auto const count = details::shift_count(right, 192);
        pltxt2htm_assert(count <= 192, u8"shift_count result exceeds the operand width");
        if (count == 192) {
            return UInt192{};
        }
        if (count == 0) {
            return self;
        }
        auto const limb_shift = count / 64;
        auto const bit_shift = count % 64;
        auto const source =
            ::pltxt2htm::container::to_array<::std::uint64_t>({self.low_limb, self.middle_limb, self.high_limb});
        auto result = ::pltxt2htm::container::Array<::std::uint64_t, 3>{};
        for (unsigned i{}; i < 3; ++i) {
            auto const destination = i + limb_shift;
            if (destination >= 3) {
                break;
            }
            result[destination] |= source[i] << bit_shift;
            if (bit_shift != 0 && destination + 1 < 3) {
                result[destination + 1] |= source[i] >> (64 - bit_shift);
            }
        }
        return UInt192{result[0], result[1], result[2]};
    }

    template<details::integer L, typename R>
    [[nodiscard]]
    friend constexpr auto operator<<(L const left, R const& right) noexcept
        requires (::std::same_as<R, UInt192>)
    {
        using promoted = ::pltxt2htm::details::integral_promotion_t<L>;
        constexpr auto width = static_cast<unsigned>(sizeof(promoted) * 8);
        auto const count = details::shift_count(right, width);
        pltxt2htm_assert(count <= width, u8"shift_count result exceeds the operand width");
        if (count == width) {
            return promoted{};
        }
        return left << count;
    }

    /// Logical right shift by a non-negative count; counts of 192 or more produce zero.
    template<typename L, details::integer_operand R>
    [[nodiscard]]
    friend constexpr auto operator>>(L const& self, R const& right) noexcept -> UInt192
        requires (::std::same_as<L, UInt192>)
    {
        auto const count = details::shift_count(right, 192);
        pltxt2htm_assert(count <= 192, u8"shift_count result exceeds the operand width");
        if (count == 192) {
            return UInt192{};
        }
        if (count == 0) {
            return self;
        }
        auto const limb_shift = count / 64;
        auto const bit_shift = count % 64;
        auto const source =
            ::pltxt2htm::container::to_array<::std::uint64_t>({self.low_limb, self.middle_limb, self.high_limb});
        auto result = ::pltxt2htm::container::Array<::std::uint64_t, 3>{};
        for (unsigned i{}; i < 3; ++i) {
            if (i < limb_shift) {
                continue;
            }
            result[i - limb_shift] |= source[i] >> bit_shift;
            if (bit_shift != 0 && i > limb_shift) {
                result[i - limb_shift - 1] |= source[i] << (64 - bit_shift);
            }
        }
        return UInt192{result[0], result[1], result[2]};
    }

    template<details::integer L, typename R>
    [[nodiscard]]
    friend constexpr auto operator>>(L const left, R const& right) noexcept
        requires (::std::same_as<R, UInt192>)
    {
        using promoted = ::pltxt2htm::details::integral_promotion_t<L>;
        constexpr auto width = static_cast<unsigned>(sizeof(promoted) * 8);
        auto const count = details::shift_count(right, width);
        pltxt2htm_assert(count <= width, u8"shift_count result exceeds the operand width");
        if (count == width) {
            return promoted{};
        }
        return left >> count;
    }

    /// Returns the quotient and stores the remainder for divide() and operator/.
    [[nodiscard]]
    static constexpr auto divide_impl(UInt192 const numerator, UInt192 const divisor, UInt192& remainder) noexcept
        -> UInt192 {
        pltxt2htm_assert(static_cast<bool>(divisor), u8"division by zero");
        auto const bits = static_cast<unsigned>(bit_width_impl(numerator));
        auto quotient = UInt192{};
        remainder = UInt192{};
        auto const limbs = (bits + 63) / 64;
        for (unsigned limb_offset{}; limb_offset < limbs; ++limb_offset) {
            auto const limb_index = limbs - 1 - limb_offset;
            auto const limb = static_cast<::std::uint64_t>(numerator >> (limb_index * 64));
            auto const limb_bits = (limb_offset == 0) ? (bits - limb_index * 64) : 64;
            for (unsigned bit = limb_bits; bit-- > 0;) {
                bool const set = ((limb >> bit) & 1) != 0;
                remainder = (remainder << 1) + UInt192{static_cast<::std::uint64_t>(set ? 1u : 0u)};
                if (remainder >= divisor) {
                    remainder = remainder - divisor;
                    quotient = quotient + (UInt192{1} << (limb_index * 64 + bit));
                }
            }
        }
        return quotient;
    }

    /// Unsigned remainder without computing the quotient.
    /// @pre the divisor is non-zero.
    [[nodiscard]]
    friend constexpr auto operator%(UInt192 const& self, UInt192 const& divisor) noexcept -> UInt192 {
        pltxt2htm_assert(static_cast<bool>(divisor), u8"division by zero");
        if (self < divisor) {
            return self;
        }

        auto const divisor_minus_one = divisor - UInt192{1};
        if ((divisor & divisor_minus_one) == UInt192{}) {
            return self & divisor_minus_one;
        }

        auto remainder = self;
        auto shift = static_cast<unsigned>(bit_width_impl(self) - bit_width_impl(divisor));
        auto shifted_divisor = divisor << shift;
        while (true) {
            if (remainder >= shifted_divisor) {
                remainder = remainder - shifted_divisor;
            }
            if (shift == 0) {
                break;
            }
            shifted_divisor = shifted_divisor >> 1;
            --shift;
        }
        return remainder;
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator%(L const& left, R const& right) noexcept -> UInt192
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} % UInt192{right};
    }

    /// Unsigned division; the divisor is non-zero.
    [[nodiscard]]
    friend constexpr auto operator/(UInt192 const& self, UInt192 const& divisor) noexcept -> UInt192 {
        auto remainder = UInt192{};
        return UInt192::divide_impl(self, divisor, remainder);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator/(L const& left, R const& right) noexcept -> UInt192
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} / UInt192{right};
    }

    friend constexpr auto divide(UInt192 const numerator, UInt192 const divisor) noexcept -> DivisionResult;

public:
    [[nodiscard]]
    constexpr auto operator==(this UInt192 const&, UInt192 const&) noexcept -> bool = default;

    /// Three-way comparison, most significant limb first.
    [[nodiscard]]
    constexpr auto operator<=>(this UInt192 const& self, UInt192 const& other) noexcept -> ::std::strong_ordering {
        if (self.high_limb != other.high_limb) {
            return self.high_limb < other.high_limb ? ::std::strong_ordering::less : ::std::strong_ordering::greater;
        }
        if (self.middle_limb != other.middle_limb) {
            return self.middle_limb < other.middle_limb ? ::std::strong_ordering::less
                                                        : ::std::strong_ordering::greater;
        }
        if (self.low_limb != other.low_limb) {
            return self.low_limb < other.low_limb ? ::std::strong_ordering::less : ::std::strong_ordering::greater;
        }
        return ::std::strong_ordering::equal;
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator==(L const& left, R const& right) noexcept -> bool
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} == UInt192{right};
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator<=>(L const& left, R const& right) noexcept -> ::std::strong_ordering
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt192>)
    {
        return UInt192{left} <=> UInt192{right};
    }

    // Keep mutation on the destination type; built-in destinations use the friends below.
    template<details::integer_operand T>
    constexpr auto operator+=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self + other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator+=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left + right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator-=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self - other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator-=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left - right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator*=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self * other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator*=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left * right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator/=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self / other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator/=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left / right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator%=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self % other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator%=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left % right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator&=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self & other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator&=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left & right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator|=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self | other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator|=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left | right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator^=(this UInt192& self, T const& other) noexcept -> UInt192& {
        self = self ^ other;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator^=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left ^ right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator<<=(this UInt192& self, T const& count) noexcept -> UInt192& {
        self = self << count;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator<<=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left << right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator>>=(this UInt192& self, T const& count) noexcept -> UInt192& {
        self = self >> count;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator>>=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt192> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left >> right);
        return left;
    }

    constexpr auto operator++(this UInt192& self) noexcept -> UInt192& {
        return self += 1u;
    }

    constexpr auto operator++(this UInt192& self, int) noexcept -> UInt192 {
        auto const previous = self;
        ++self;
        return previous;
    }

    constexpr auto operator--(this UInt192& self) noexcept -> UInt192& {
        return self -= 1u;
    }

    constexpr auto operator--(this UInt192& self, int) noexcept -> UInt192 {
        auto const previous = self;
        --self;
        return previous;
    }
};

namespace details {

/// Repeated multiplication by a 64-bit factor; the cheapest path for narrow bases.
[[nodiscard]]
constexpr auto pow_narrow(::std::uint64_t const factor, ::std::size_t exponent) noexcept -> UInt192 {
    UInt192 result{1};
    for (::std::size_t i{}; i < exponent; ++i) {
        result = result * factor;
    }
    return result;
}

/// Exponentiation by squaring, used for wide bases or large exponents.
[[nodiscard]]
constexpr auto pow_wide(UInt192 base, ::std::size_t exponent) noexcept -> UInt192 {
    UInt192 result{1};
    while (exponent != 0) {
        if ((exponent & 1) != 0) {
            result = result * base;
        }
        exponent >>= 1;
        if (exponent != 0) {
            base = base * base;
        }
    }
    return result;
}

} // namespace details

/**
 * @brief Raise a 192-bit integer to an unsigned power, modulo 2^192.
 * @details A narrow base with a small exponent uses repeated multiplication by a 64-bit factor,
 *          which is cheaper than squaring full-width intermediate values; other cases use
 *          exponentiation by squaring. `pow(base, 0)` is one.
 */
[[nodiscard]]
constexpr auto pow(UInt192 base, ::std::size_t exponent) noexcept -> UInt192 {
    if ((base >> 64) == UInt192{} && exponent <= 64) {
        return details::pow_narrow(static_cast<::std::uint64_t>(base), exponent);
    }
    return details::pow_wide(base, exponent);
}

/**
 * @brief The quotient and remainder of a 192-bit division.
 */
struct DivisionResult {
    UInt192 quotient;
    UInt192 remainder;
};

/**
 * @brief Divide a 192-bit integer by a non-zero 192-bit divisor.
 * @details This namespace-scope quotient-and-remainder facility is available through ordinary
 *          lookup, argument-dependent lookup, and qualified calls such as `numeric::divide`.
 */
[[nodiscard]]
constexpr auto divide(UInt192 const numerator, UInt192 const divisor) noexcept -> DivisionResult {
    auto remainder = UInt192{};
    auto const quotient = UInt192::divide_impl(numerator, divisor, remainder);
    return DivisionResult{.quotient = quotient, .remainder = remainder};
}

} // namespace pltxt2htm::numeric

#include "../details/macros/pop_contracts.hh"
