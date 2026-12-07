/**
 * @file uint128.hh
 * @brief 128-bit unsigned integer used by the exact decimal helpers.
 * @details `UInt128` has the same class interface on every target. It uses the compiler's native
 *          128-bit unsigned type internally when available and two 64-bit limbs otherwise.
 *          Integer operators use modulo 2^128 arithmetic and accept signed and unsigned integer
 *          operands. Integer conversions are explicit.
 */

#pragma once

#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>

#include "../details/concepts.hh"
#include "details/integer_operator_support.hh"
#include "../details/macros/push_contracts.hh"
#include "../details/macros/push_features.hh"

namespace pltxt2htm::numeric {

/**
 * @brief A 128-bit unsigned integer with unsigned (modulo 2^128) arithmetic.
 * @details Unsigned construction is implicit, signed construction is explicit and sign-extending,
 *          and integer conversions are explicit. Default construction produces zero; non-negative
 *          shifts by 128 bits or more also produce zero, independently of the storage backend.
 */
class UInt128 {
#if defined(__SIZEOF_INT128__)
    details::NativeUInt128 native_value{};
#else
    ::std::uint64_t low_limb{};
    ::std::uint64_t high_limb{};

    constexpr UInt128(::std::uint64_t const low, ::std::uint64_t const high) noexcept
        : low_limb{low},
          high_limb{high} {
    }
#endif

public:
    constexpr UInt128() noexcept = default;

    constexpr UInt128(UInt128 const&) noexcept = default;

    /// Constructs a value from an unsigned integer; the conversion is lossless and implicit.
    template<details::unsigned_integer T>
    constexpr UInt128(T const input) noexcept {
#if defined(__SIZEOF_INT128__)
        native_value = static_cast<details::NativeUInt128>(input);
#else
        low_limb = static_cast<::std::uint64_t>(input);
        if constexpr (sizeof(T) == 16) {
            high_limb = static_cast<::std::uint64_t>(input >> 64);
        }
#endif
    }

    /// Constructs a value from a signed integer, sign-extending it to 128 bits.
    template<details::signed_integer T>
    explicit constexpr UInt128(T const input) noexcept {
#if defined(__SIZEOF_INT128__)
        native_value = static_cast<details::NativeUInt128>(input);
#else
        low_limb = static_cast<::std::uint64_t>(input);
        if constexpr (sizeof(T) == 16) {
            high_limb = static_cast<::std::uint64_t>(input >> 64);
        }
        else if (input < 0) {
            high_limb = 0xFFFFFFFFFFFFFFFFull;
        }
#endif
    }

    constexpr ~UInt128() noexcept = default;

    constexpr auto operator=(UInt128 const&) & noexcept -> UInt128& = default;

    template<details::integer_operand T>
    constexpr auto operator=(this UInt128& self, T const& value) noexcept -> UInt128&
        requires (!::std::same_as<T, UInt128>)
    {
        self = static_cast<UInt128>(value);
        return self;
    }

    /// Explicit conversion to an integer target.
    /// @details `bool` reports whether the value is non-zero; other targets keep the low bits and
    /// truncate. Conversion to the native unsigned 128-bit type is lossless when it is available.
    template<details::integer T>
    [[nodiscard]]
    constexpr explicit operator T(this UInt128 const& self) noexcept {
#if defined(__SIZEOF_INT128__)
        return static_cast<T>(self.native_value);
#else
        if constexpr (::std::same_as<T, bool>) {
            return self.low_limb != 0 || self.high_limb != 0;
        }
        else {
            static_assert(sizeof(T) <= 8, "the portable UInt128 converts to at most 64 bits");
            return static_cast<T>(self.low_limb);
        }
#endif
    }

    [[nodiscard]]
    constexpr auto operator==(this UInt128 const&, UInt128 const&) noexcept -> bool = default;

    [[nodiscard]]
    constexpr auto operator<=>(this UInt128 const& self, UInt128 const& other) noexcept -> ::std::strong_ordering {
#if defined(__SIZEOF_INT128__)
        return self.native_value <=> other.native_value;
#else
        if (self.high_limb != other.high_limb) {
            return self.high_limb <=> other.high_limb;
        }
        return self.low_limb <=> other.low_limb;
#endif
    }

    // UInt128 owns only mixed operations whose common type is UInt128. UInt192 owns
    // cross-width operations, so ADL never finds two competing promotion wrappers.
    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator==(L const& left, R const& right) noexcept -> bool
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} == UInt128{right};
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator<=>(L const& left, R const& right) noexcept -> ::std::strong_ordering
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} <=> UInt128{right};
    }

private:
    [[nodiscard]]
    static constexpr auto bit_width_from_limbs(::std::uint64_t const low, ::std::uint64_t const high) noexcept -> int {
        if (high != 0) {
            return 64 + ::std::bit_width(high);
        }
        return ::std::bit_width(low);
    }

    /// Returns the number of significant bits, or 0 for zero.
    [[nodiscard]]
    friend constexpr auto bit_width_impl(UInt128 const& self) noexcept -> int {
#if defined(__SIZEOF_INT128__)
    #if PLTXT2HTM_HAS_BUILTIN(__builtin_clzg)
        return 128 - __builtin_clzg(self.native_value, 128);
    #else
        return UInt128::bit_width_from_limbs(static_cast<::std::uint64_t>(self.native_value),
                                             static_cast<::std::uint64_t>(self.native_value >> 64));
    #endif
#else
        return UInt128::bit_width_from_limbs(self.low_limb, self.high_limb);
#endif
    }

    /// Tests one bit without materializing a shifted UInt128 value.
    [[nodiscard]]
    friend constexpr auto bittest_impl(UInt128 const& self, ::std::size_t const index) noexcept -> bool {
        pltxt2htm_assert(index < 128, u8"bittest index is out of range");
#if defined(__SIZEOF_INT128__)
        return ((self.native_value >> index) & details::NativeUInt128{1}) != 0;
#else
        if (index < 64) {
            return ((self.low_limb >> index) & ::std::uint64_t{1}) != 0;
        }
        return ((self.high_limb >> (index - 64)) & ::std::uint64_t{1}) != 0;
#endif
    }

    [[nodiscard]]
    friend constexpr auto operator+(UInt128 const& self) noexcept -> UInt128 {
        return self;
    }

    [[nodiscard]]
    friend constexpr auto operator-(UInt128 const& self) noexcept -> UInt128 {
        return UInt128{} - self;
    }

    [[nodiscard]]
    friend constexpr auto operator~(UInt128 const& self) noexcept -> UInt128 {
#if defined(__SIZEOF_INT128__)
        return UInt128{~self.native_value};
#else
        return UInt128{~self.low_limb, ~self.high_limb};
#endif
    }

    /// Adds two values modulo 2^128.
    [[nodiscard]]
    friend constexpr auto operator+(UInt128 const& self, UInt128 const& other) noexcept -> UInt128 {
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value + other.native_value};
#else
        auto const low = self.low_limb + other.low_limb;
        ::std::uint64_t const carry = low < self.low_limb ? 1 : 0;
        auto const high = self.high_limb + other.high_limb + carry;
        return UInt128{low, high};
#endif
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator+(L const& left, R const& right) noexcept -> UInt128
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} + UInt128{right};
    }

    /// Subtracts two values modulo 2^128.
    [[nodiscard]]
    friend constexpr auto operator-(UInt128 const& self, UInt128 const& other) noexcept -> UInt128 {
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value - other.native_value};
#else
        auto const low = self.low_limb - other.low_limb;
        ::std::uint64_t const borrow = self.low_limb < other.low_limb ? 1 : 0;
        auto const high = self.high_limb - other.high_limb - borrow;
        return UInt128{low, high};
#endif
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator-(L const& left, R const& right) noexcept -> UInt128
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} - UInt128{right};
    }

    [[nodiscard]]
    friend constexpr auto operator&(UInt128 const& self, UInt128 const& other) noexcept -> UInt128 {
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value & other.native_value};
#else
        return UInt128{self.low_limb & other.low_limb, self.high_limb & other.high_limb};
#endif
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator&(L const& left, R const& right) noexcept -> UInt128
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} & UInt128{right};
    }

    [[nodiscard]]
    friend constexpr auto operator|(UInt128 const& self, UInt128 const& other) noexcept -> UInt128 {
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value | other.native_value};
#else
        return UInt128{self.low_limb | other.low_limb, self.high_limb | other.high_limb};
#endif
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator|(L const& left, R const& right) noexcept -> UInt128
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} | UInt128{right};
    }

    [[nodiscard]]
    friend constexpr auto operator^(UInt128 const& self, UInt128 const& other) noexcept -> UInt128 {
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value ^ other.native_value};
#else
        return UInt128{self.low_limb ^ other.low_limb, self.high_limb ^ other.high_limb};
#endif
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator^(L const& left, R const& right) noexcept -> UInt128
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} ^ UInt128{right};
    }

#if !defined(__SIZEOF_INT128__)
    /**
     * @brief Portable 64x64->128 multiplication on 32-bit halves.
     */
    [[nodiscard]]
    static constexpr auto multiply_64x64(::std::uint64_t const left, ::std::uint64_t const right) noexcept -> UInt128 {
        auto const left_low = static_cast<::std::uint64_t>(static_cast<::std::uint32_t>(left));
        auto const left_high = static_cast<::std::uint64_t>(left >> 32);
        auto const right_low = static_cast<::std::uint64_t>(static_cast<::std::uint32_t>(right));
        auto const right_high = static_cast<::std::uint64_t>(right >> 32);

        auto const low_product = left_low * right_low;
        auto const cross_left = left_low * right_high;
        auto const cross_right = left_high * right_low;
        auto const high_product = left_high * right_high;

        auto const middle = cross_left + cross_right;
        ::std::uint64_t const middle_carry = middle < cross_left ? 1 : 0;
        auto const low = low_product + (middle << 32);
        ::std::uint64_t const low_carry = low < low_product ? 1 : 0;
        auto const high = high_product + (middle >> 32) + (middle_carry << 32) + low_carry;
        return UInt128{low, high};
    }

    /// Multiplies by a 64-bit factor, keeping the low 128 bits.
    [[nodiscard]]
    constexpr auto multiply_64(this UInt128 const& self, ::std::uint64_t const factor) noexcept -> UInt128 {
        auto const low_product = UInt128::multiply_64x64(self.low_limb, factor);
        auto const high = self.high_limb * factor + low_product.high_limb;
        return UInt128{low_product.low_limb, high};
    }

    /// Multiplies by a full 128-bit factor, keeping the low 128 bits.
    [[nodiscard]]
    constexpr auto multiply_128(this UInt128 const& self, UInt128 const& other) noexcept -> UInt128 {
        auto const low_product = UInt128::multiply_64x64(self.low_limb, other.low_limb);
        auto const high = low_product.high_limb + self.low_limb * other.high_limb + self.high_limb * other.low_limb;
        return UInt128{low_product.low_limb, high};
    }
#endif

    /// Multiplies by an integer operand modulo 2^128, sign-extending signed operands.
    template<typename T>
    [[nodiscard]]
    friend constexpr auto operator*(UInt128 const& self, T const& other) noexcept -> UInt128
        requires (details::integer<T> || ::std::same_as<T, UInt128>)
    {
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value * UInt128{other}.native_value};
#else
        if constexpr (::std::same_as<T, UInt128>) {
            if (other.high_limb == 0) {
                return self.multiply_64(other.low_limb);
            }
            return self.multiply_128(other);
        }
        else if constexpr (details::unsigned_integer<T> && sizeof(T) <= 8) {
            return self.multiply_64(static_cast<::std::uint64_t>(other));
        }
        else if constexpr (details::signed_integer<T> && sizeof(T) <= 8) {
            if (other < 0) {
                return UInt128{} - self.multiply_64(0 - static_cast<::std::uint64_t>(other));
            }
            return self.multiply_64(static_cast<::std::uint64_t>(other));
        }
        else {
            return self.multiply_128(UInt128{other});
        }
#endif
    }

    template<details::integer T, typename R>
    [[nodiscard]]
    friend constexpr auto operator*(T const& factor, R const& value) noexcept -> UInt128
        requires (::std::same_as<R, UInt128>)
    {
        return value * factor;
    }

    /// Shifts left by a non-negative count; counts of 128 or more produce zero.
    template<typename L, details::integer_operand R>
    [[nodiscard]]
    friend constexpr auto operator<<(L const& self, R const& right) noexcept -> UInt128
        requires (::std::same_as<L, UInt128>)
    {
        auto const count = details::shift_count(right, 128);
        pltxt2htm_assert(count <= 128, u8"shift_count result exceeds the operand width");
        if (count == 0) {
            return self;
        }
        if (count == 128) {
            return UInt128{};
        }
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value << count};
#else
        if (count < 64) {
            return UInt128{self.low_limb << count, (self.high_limb << count) | (self.low_limb >> (64 - count))};
        }
        return UInt128{0, self.low_limb << (count - 64)};
#endif
    }

    template<details::integer L, typename R>
    [[nodiscard]]
    friend constexpr auto operator<<(L const left, R const& right) noexcept
        requires (::std::same_as<R, UInt128>)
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

    /// Logical right shift by a non-negative count; counts of 128 or more produce zero.
    template<typename L, details::integer_operand R>
    [[nodiscard]]
    friend constexpr auto operator>>(L const& self, R const& right) noexcept -> UInt128
        requires (::std::same_as<L, UInt128>)
    {
        auto const count = details::shift_count(right, 128);
        pltxt2htm_assert(count <= 128, u8"shift_count result exceeds the operand width");
        if (count == 0) {
            return self;
        }
        if (count == 128) {
            return UInt128{};
        }
#if defined(__SIZEOF_INT128__)
        return UInt128{self.native_value >> count};
#else
        auto const limb_shift = count / 64;
        auto const bit_shift = count % 64;
        if (limb_shift == 0) {
            return UInt128{(self.low_limb >> bit_shift) | (self.high_limb << (64 - bit_shift)),
                           self.high_limb >> bit_shift};
        }
        return UInt128{self.high_limb >> bit_shift, 0};
#endif
    }

    template<details::integer L, typename R>
    [[nodiscard]]
    friend constexpr auto operator>>(L const left, R const& right) noexcept
        requires (::std::same_as<R, UInt128>)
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

    /// Aligned division also supports native storage without compiler-runtime division helpers.
    [[nodiscard]]
    static constexpr auto divide_impl(UInt128 numerator, UInt128 const divisor, UInt128& remainder) noexcept
        -> UInt128 {
        pltxt2htm_assert(static_cast<bool>(divisor), u8"division by zero");
#if defined(__SIZEOF_INT128__) && !defined(_MSC_VER)
        remainder = UInt128{numerator.native_value % divisor.native_value};
        return UInt128{numerator.native_value / divisor.native_value};
#else
        auto quotient = UInt128{};
        if (numerator < divisor) {
            remainder = numerator;
            return quotient;
        }
        auto shift = static_cast<unsigned>(bit_width_impl(numerator) - bit_width_impl(divisor));
        auto shifted_divisor = divisor << shift;
        while (true) {
            if (numerator >= shifted_divisor) {
                numerator = numerator - shifted_divisor;
                quotient = quotient | (UInt128{1u} << shift);
            }
            if (shift == 0) {
                break;
            }
            shifted_divisor = shifted_divisor >> 1;
            --shift;
        }
        remainder = numerator;
        return quotient;
#endif
    }

    [[nodiscard]]
    friend constexpr auto operator/(UInt128 const& numerator, UInt128 const& divisor) noexcept -> UInt128 {
        auto remainder = UInt128{};
        return UInt128::divide_impl(numerator, divisor, remainder);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator/(L const& left, R const& right) noexcept -> UInt128
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} / UInt128{right};
    }

    [[nodiscard]]
    friend constexpr auto operator%(UInt128 const& numerator, UInt128 const& divisor) noexcept -> UInt128 {
        auto remainder = UInt128{};
        [[maybe_unused]] auto const quotient = UInt128::divide_impl(numerator, divisor, remainder);
        return remainder;
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator%(L const& left, R const& right) noexcept -> UInt128
        requires (details::mixed_integer_operands<L, R> && ::std::same_as<details::common_integer_t<L, R>, UInt128>)
    {
        return UInt128{left} % UInt128{right};
    }

public:
    // Evaluate in the binary operator's type before narrowing, including wide divisors.
    template<details::integer_operand T>
    constexpr auto operator+=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self + other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator+=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left + right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator-=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self - other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator-=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left - right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator*=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self * other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator*=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left * right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator/=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self / other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator/=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left / right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator%=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self % other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator%=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left % right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator&=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self & other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator&=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left & right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator|=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self | other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator|=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left | right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator^=(this UInt128& self, T const& other) noexcept -> UInt128& {
        self = static_cast<UInt128>(self ^ other);
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator^=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left ^ right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator<<=(this UInt128& self, T const& count) noexcept -> UInt128& {
        self = self << count;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator<<=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left << right);
        return left;
    }

    template<details::integer_operand T>
    constexpr auto operator>>=(this UInt128& self, T const& count) noexcept -> UInt128& {
        self = self >> count;
        return self;
    }

    template<details::integer L, typename R>
    friend constexpr auto operator>>=(L& left, R const& right) noexcept -> L&
        requires (::std::same_as<R, UInt128> && !::std::is_const_v<L>)
    {
        left = static_cast<L>(left >> right);
        return left;
    }

    constexpr auto operator++(this UInt128& self) noexcept -> UInt128& {
        return self += 1u;
    }

    constexpr auto operator++(this UInt128& self, int) noexcept -> UInt128 {
        auto const previous = self;
        ++self;
        return previous;
    }

    constexpr auto operator--(this UInt128& self) noexcept -> UInt128& {
        return self -= 1u;
    }

    constexpr auto operator--(this UInt128& self, int) noexcept -> UInt128 {
        auto const previous = self;
        --self;
        return previous;
    }
};

} // namespace pltxt2htm::numeric

#include "../details/macros/pop_features.hh"
#include "../details/macros/pop_contracts.hh"
