/**
 * @file ubitint.hh
 * @brief Fixed-width unsigned integer with a compile-time bit count.
 * @details UBitInt<N> models unsigned arithmetic modulo 2^N. Its limbs are stored in a
 *          container::Array of std::size_t values: std::size_t follows the platform word
 *          width, so 32-bit targets keep their narrow arithmetic in native 32-bit operations
 *          instead of using a uniformly 64-bit representation. Bits above N in the most
 *          significant limb are always zero.
 *
 *          Operators are hidden friends found through argument-dependent lookup. They accept
 *          built-in integer operands in either order; different UBitInt widths do not
 *          interoperate. Conversion from an unsigned integer is implicit, conversion from a
 *          signed integer is explicit and sign-extending, and conversion to an integer is
 *          explicit and truncating.
 */

#pragma once

#include <bit>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include "../container/array.hh"
#include "../details/concepts.hh"
#include "details/integer_operator_support.hh"
#include "../details/macros/push_contracts.hh"

namespace pltxt2htm::numeric {

/**
 * @brief An N-bit unsigned integer with unsigned (modulo 2^N) arithmetic.
 * @tparam N Number of value bits. N must be non-zero.
 * @details Shift counts must be non-negative and less than the promoted left operand's width.
 *          Default construction produces zero.
 */
template<::std::size_t N>
    requires (N > 0)
class UBitInt {
    using limb_type = ::std::size_t;

    static constexpr auto byte_bits = static_cast<::std::size_t>(::std::numeric_limits<unsigned char>::digits);
    static constexpr auto limb_bits = static_cast<::std::size_t>(::std::numeric_limits<limb_type>::digits);

    static_assert(::std::has_single_bit(limb_bits), "UBitInt requires a power-of-two limb width");
    static_assert(limb_bits >= 2, "UBitInt requires at least two bits per limb");

    static constexpr auto limb_count = N / limb_bits + (N % limb_bits != 0 ? 1 : 0);
    static constexpr auto unused_bits = limb_count * limb_bits - N;

    struct LimbProduct {
        limb_type low;
        limb_type high;
    };

    container::Array<limb_type, limb_count> limbs{};

    template<typename T>
    static constexpr bool operand_v = details::integer<T> || ::std::same_as<T, UBitInt>;

    template<typename L, typename R>
    static constexpr bool mixed_operand_v =
        operand_v<L> && operand_v<R> && (::std::same_as<L, UBitInt> != ::std::same_as<R, UBitInt>);

    [[nodiscard]]
    static constexpr auto top_mask() noexcept -> limb_type {
        if constexpr (unused_bits == 0) {
            return ~limb_type{};
        }
        else {
            return (limb_type{1} << (N % limb_bits)) - limb_type{1};
        }
    }

    constexpr void normalize(this UBitInt& self) noexcept {
        if constexpr (unused_bits != 0) {
            self.limbs[limb_count - 1] &= UBitInt::top_mask();
        }
    }

    template<details::integer T>
    static constexpr void assign_integer(UBitInt& result, T const value) noexcept {
        constexpr auto source_bits = sizeof(T) * byte_bits;
        constexpr auto source_limbs = source_bits / limb_bits + (source_bits % limb_bits != 0 ? 1 : 0);
        constexpr auto copied_limbs = limb_count < source_limbs ? limb_count : source_limbs;

        auto fill = limb_type{};
        if constexpr (details::signed_integer<T>) {
            if (value < 0) {
                fill = ~limb_type{};
            }
        }
        result.limbs.fill(fill);
        for (::std::size_t i{}; i < copied_limbs; ++i) {
            result.limbs[i] = static_cast<limb_type>(value >> (i * limb_bits));
        }
        result.normalize();
    }

    /// Multiplies two limbs into their low and high limbs.
    /// @details A native 128-bit type handles 64-bit limbs when available. Other limb widths
    ///          multiply half-limbs, so 32-bit targets never need a wider arithmetic type.
    [[nodiscard]]
    static constexpr auto multiply_limbs(limb_type const left, limb_type const right) noexcept -> LimbProduct {
#if defined(__SIZEOF_INT128__)
        if constexpr (limb_bits == 64) {
            auto const product = static_cast<details::NativeUInt128>(left) * static_cast<details::NativeUInt128>(right);
            return LimbProduct{static_cast<limb_type>(product), static_cast<limb_type>(product >> 64)};
        }
        else
#endif
        {
            constexpr auto half_bits = limb_bits / 2;
            constexpr auto half_mask = (limb_type{1} << half_bits) - limb_type{1};
            auto const left_low = left & half_mask;
            auto const left_high = left >> half_bits;
            auto const right_low = right & half_mask;
            auto const right_high = right >> half_bits;

            auto const low_product = left_low * right_low;
            auto const cross_left = left_low * right_high;
            auto const cross_right = left_high * right_low;
            auto const high_product = left_high * right_high;

            auto const middle = cross_left + cross_right;
            limb_type const middle_carry = middle < cross_left ? limb_type{1} : limb_type{0};
            auto const low = low_product + (middle << half_bits);
            limb_type const low_carry = low < low_product ? limb_type{1} : limb_type{0};
            auto const high = high_product + (middle >> half_bits) + (middle_carry << half_bits) + low_carry;
            return LimbProduct{low, high};
        }
    }

    [[nodiscard]]
    static constexpr auto add_impl(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        auto result = UBitInt{};
        auto carry = limb_type{};
        for (::std::size_t i{}; i < limb_count; ++i) {
            auto const sum = left.limbs[i] + right.limbs[i];
            auto const carry_from_sum = sum < left.limbs[i] ? limb_type{1} : limb_type{0};
            auto const sum_with_carry = sum + carry;
            auto const carry_from_carry = sum_with_carry < sum ? limb_type{1} : limb_type{0};
            result.limbs[i] = sum_with_carry;
            carry = carry_from_sum + carry_from_carry;
        }
        result.normalize();
        return result;
    }

    [[nodiscard]]
    static constexpr auto sub_impl(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        auto result = UBitInt{};
        auto borrow = limb_type{};
        for (::std::size_t i{}; i < limb_count; ++i) {
            auto const difference = left.limbs[i] - right.limbs[i];
            auto const borrow_from_difference = left.limbs[i] < right.limbs[i] ? limb_type{1} : limb_type{0};
            auto const difference_with_borrow = difference - borrow;
            auto const borrow_from_borrow = difference < borrow ? limb_type{1} : limb_type{0};
            result.limbs[i] = difference_with_borrow;
            borrow = borrow_from_difference + borrow_from_borrow;
        }
        result.normalize();
        return result;
    }

    [[nodiscard]]
    static constexpr auto multiply_impl(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        auto result = UBitInt{};
        for (::std::size_t i{}; i < limb_count; ++i) {
            if (left.limbs[i] == 0) {
                continue;
            }
            auto carry = limb_type{};
            for (::std::size_t j{}; i + j < limb_count; ++j) {
                auto const product = multiply_limbs(left.limbs[i], right.limbs[j]);
                auto const sum_low = result.limbs[i + j] + product.low;
                auto const carry_low = sum_low < result.limbs[i + j] ? limb_type{1} : limb_type{0};
                auto const sum = sum_low + carry;
                auto const carry_sum = sum < sum_low ? limb_type{1} : limb_type{0};
                result.limbs[i + j] = sum;
                carry = product.high + carry_low + carry_sum;
            }
        }
        result.normalize();
        return result;
    }

    [[nodiscard]]
    static constexpr auto bit_and_impl(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        auto result = UBitInt{};
        for (::std::size_t i{}; i < limb_count; ++i) {
            result.limbs[i] = left.limbs[i] & right.limbs[i];
        }
        return result;
    }

    [[nodiscard]]
    static constexpr auto bit_or_impl(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        auto result = UBitInt{};
        for (::std::size_t i{}; i < limb_count; ++i) {
            result.limbs[i] = left.limbs[i] | right.limbs[i];
        }
        return result;
    }

    [[nodiscard]]
    static constexpr auto bit_xor_impl(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        auto result = UBitInt{};
        for (::std::size_t i{}; i < limb_count; ++i) {
            result.limbs[i] = left.limbs[i] ^ right.limbs[i];
        }
        return result;
    }

    [[nodiscard]]
    static constexpr auto bit_width_value(UBitInt const& self) noexcept -> int {
        for (::std::size_t i = limb_count; i-- > 0;) {
            if (self.limbs[i] != 0) {
                auto const bits = i * limb_bits + static_cast<::std::size_t>(::std::bit_width(self.limbs[i]));
                return static_cast<int>(bits);
            }
        }
        return 0;
    }

    [[nodiscard]]
    static constexpr auto equal_impl(UBitInt const& left, UBitInt const& right) noexcept -> bool {
        for (::std::size_t i{}; i < limb_count; ++i) {
            if (left.limbs[i] != right.limbs[i]) {
                return false;
            }
        }
        return true;
    }

    [[nodiscard]]
    static constexpr auto compare_impl(UBitInt const& left, UBitInt const& right) noexcept -> ::std::strong_ordering {
        for (::std::size_t i = limb_count; i-- > 0;) {
            if (left.limbs[i] != right.limbs[i]) {
                return left.limbs[i] <=> right.limbs[i];
            }
        }
        return ::std::strong_ordering::equal;
    }

    [[nodiscard]]
    static constexpr auto shift_left_impl(UBitInt const& self, ::std::size_t const count) noexcept -> UBitInt {
        if (count == 0) {
            return self;
        }
        auto result = UBitInt{};
        auto const limb_shift = count / limb_bits;
        auto const bit_shift = static_cast<unsigned>(count % limb_bits);
        for (::std::size_t i{}; i < limb_count; ++i) {
            auto const destination = i + limb_shift;
            if (destination >= limb_count) {
                break;
            }
            result.limbs[destination] |= self.limbs[i] << bit_shift;
            if (bit_shift != 0 && destination + 1 < limb_count) {
                result.limbs[destination + 1] |= self.limbs[i] >> (limb_bits - bit_shift);
            }
        }
        result.normalize();
        return result;
    }

    [[nodiscard]]
    static constexpr auto shift_right_impl(UBitInt const& self, ::std::size_t const count) noexcept -> UBitInt {
        if (count == 0) {
            return self;
        }
        auto result = UBitInt{};
        auto const limb_shift = count / limb_bits;
        auto const bit_shift = static_cast<unsigned>(count % limb_bits);
        for (::std::size_t i = limb_shift; i < limb_count; ++i) {
            auto const destination = i - limb_shift;
            result.limbs[destination] |= self.limbs[i] >> bit_shift;
            if (bit_shift != 0 && i > limb_shift) {
                result.limbs[destination - 1] |= self.limbs[i] << (limb_bits - bit_shift);
            }
        }
        return result;
    }

    template<typename T>
    [[nodiscard]]
    static constexpr auto shift_count_value(T const& count, ::std::size_t const width) noexcept -> ::std::size_t
        requires (details::integer<T> || ::std::same_as<T, UBitInt>)
    {
        if constexpr (::std::same_as<T, UBitInt>) {
            if constexpr (N <= limb_bits) {
                auto const value = static_cast<::std::size_t>(count.limbs[0]);
                pltxt2htm_assert(value < width, u8"shift count must be less than the operand width");
                return value;
            }
            else {
                auto fits = true;
                for (::std::size_t i{1}; i < limb_count; ++i) {
                    if (count.limbs[i] != 0) {
                        fits = false;
                        break;
                    }
                }
                auto const value = static_cast<::std::size_t>(count.limbs[0]);
                pltxt2htm_assert(fits && value < width, u8"shift count must be less than the operand width");
                return value;
            }
        }
        else {
            if constexpr (details::signed_integer<T>) {
                pltxt2htm_assert(count >= 0, u8"negative shift count");
            }
            if constexpr (sizeof(T) > sizeof(::std::size_t)) {
                pltxt2htm_assert(count < static_cast<T>(width), u8"shift count must be less than the operand width");
                return static_cast<::std::size_t>(count);
            }
            else {
                auto const value = static_cast<::std::size_t>(count);
                pltxt2htm_assert(value < width, u8"shift count must be less than the operand width");
                return value;
            }
        }
    }

    [[nodiscard]]
    static constexpr auto divide_impl(UBitInt numerator, UBitInt const divisor, UBitInt& remainder) noexcept
        -> UBitInt {
        pltxt2htm_assert(bit_width_value(divisor) != 0, u8"division by zero");
        auto quotient = UBitInt{};
        if (compare_impl(numerator, divisor) == ::std::strong_ordering::less) {
            remainder = numerator;
            return quotient;
        }

        auto shift = static_cast<::std::size_t>(bit_width_value(numerator) - bit_width_value(divisor));
        auto shifted_divisor = shift_left_impl(divisor, shift);
        while (true) {
            if (compare_impl(numerator, shifted_divisor) != ::std::strong_ordering::less) {
                numerator = sub_impl(numerator, shifted_divisor);
                quotient.limbs[shift / limb_bits] |= limb_type{1} << (shift % limb_bits);
            }
            if (shift == 0) {
                break;
            }
            shifted_divisor = shift_right_impl(shifted_divisor, 1);
            --shift;
        }
        remainder = numerator;
        return quotient;
    }

    [[nodiscard]]
    static constexpr auto modulo_impl(UBitInt numerator, UBitInt const divisor) noexcept -> UBitInt {
        pltxt2htm_assert(bit_width_value(divisor) != 0, u8"division by zero");
        if (compare_impl(numerator, divisor) == ::std::strong_ordering::less) {
            return numerator;
        }

        auto const divisor_minus_one = sub_impl(divisor, UBitInt{limb_type{1}});
        if (equal_impl(bit_and_impl(divisor, divisor_minus_one), UBitInt{})) {
            return bit_and_impl(numerator, divisor_minus_one);
        }

        auto shift = static_cast<::std::size_t>(bit_width_value(numerator) - bit_width_value(divisor));
        auto shifted_divisor = shift_left_impl(divisor, shift);
        while (true) {
            if (compare_impl(numerator, shifted_divisor) != ::std::strong_ordering::less) {
                numerator = sub_impl(numerator, shifted_divisor);
            }
            if (shift == 0) {
                break;
            }
            shifted_divisor = shift_right_impl(shifted_divisor, 1);
            --shift;
        }
        return numerator;
    }

public:
    constexpr UBitInt() noexcept = default;

    constexpr UBitInt(UBitInt const&) noexcept = default;

    constexpr ~UBitInt() noexcept = default;

    constexpr auto operator=(UBitInt const&) & noexcept -> UBitInt& = default;

    /// Constructs a value from an unsigned integer, truncating modulo 2^N; the conversion is implicit.
    template<details::unsigned_integer T>
    constexpr UBitInt(T const value) noexcept {
        UBitInt::assign_integer(*this, value);
    }

    /// Constructs a value from a signed integer, sign-extending it modulo 2^N.
    template<details::signed_integer T>
    explicit constexpr UBitInt(T const value) noexcept {
        UBitInt::assign_integer(*this, value);
    }

    template<details::integer T>
    constexpr auto operator=(this UBitInt& self, T const& value) noexcept -> UBitInt& {
        self = UBitInt{value};
        return self;
    }

    /// Explicit conversion to an integer target, keeping the low bits of the target's width.
    /// @details `bool` reports whether the value is non-zero.
    template<details::integer T>
    [[nodiscard]]
    constexpr explicit operator T(this UBitInt const& self) noexcept {
        if constexpr (::std::same_as<T, bool>) {
            for (::std::size_t i{}; i < limb_count; ++i) {
                if (self.limbs[i] != 0) {
                    return true;
                }
            }
            return false;
        }
        else if constexpr (sizeof(T) * byte_bits <= limb_bits) {
            return static_cast<T>(self.limbs[0]);
        }
        else if constexpr (sizeof(T) <= sizeof(::std::uint64_t)) {
            constexpr auto target_bits = sizeof(T) * byte_bits;
            constexpr auto target_limbs = target_bits / limb_bits + (target_bits % limb_bits != 0 ? 1 : 0);
            constexpr auto copied_limbs = limb_count < target_limbs ? limb_count : target_limbs;
            auto result = ::std::uint64_t{};
            for (::std::size_t i{}; i < copied_limbs; ++i) {
                result |= static_cast<::std::uint64_t>(self.limbs[i]) << (i * limb_bits);
            }
            return static_cast<T>(result);
        }
        else {
#if defined(__SIZEOF_INT128__)
            constexpr auto target_bits = sizeof(T) * byte_bits;
            constexpr auto target_limbs = target_bits / limb_bits + (target_bits % limb_bits != 0 ? 1 : 0);
            constexpr auto copied_limbs = limb_count < target_limbs ? limb_count : target_limbs;
            auto result = details::NativeUInt128{};
            for (::std::size_t i{}; i < copied_limbs; ++i) {
                result |= static_cast<details::NativeUInt128>(self.limbs[i]) << (i * limb_bits);
            }
            return static_cast<T>(result);
#else
            static_assert(sizeof(T) <= sizeof(::std::uint64_t), "integer conversion target is too wide");
            return T{};
#endif
        }
    }

    [[nodiscard]]
    constexpr auto operator==(this UBitInt const& self, UBitInt const& other) noexcept -> bool {
        return UBitInt::equal_impl(self, other);
    }

    [[nodiscard]]
    constexpr auto operator<=>(this UBitInt const& self, UBitInt const& other) noexcept -> ::std::strong_ordering {
        return UBitInt::compare_impl(self, other);
    }

    template<typename T>
    constexpr auto operator+=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::add_impl(self, UBitInt{other});
        return self;
    }

    template<typename T>
    constexpr auto operator-=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::sub_impl(self, UBitInt{other});
        return self;
    }

    template<typename T>
    constexpr auto operator*=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::multiply_impl(self, UBitInt{other});
        return self;
    }

    template<typename T>
    constexpr auto operator/=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        auto remainder = UBitInt{};
        self = UBitInt::divide_impl(self, UBitInt{other}, remainder);
        return self;
    }

    template<typename T>
    constexpr auto operator%=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::modulo_impl(self, UBitInt{other});
        return self;
    }

    template<typename T>
    constexpr auto operator&=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::bit_and_impl(self, UBitInt{other});
        return self;
    }

    template<typename T>
    constexpr auto operator|=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::bit_or_impl(self, UBitInt{other});
        return self;
    }

    template<typename T>
    constexpr auto operator^=(this UBitInt& self, T const& other) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::bit_xor_impl(self, UBitInt{other});
        return self;
    }

    template<typename T>
    constexpr auto operator<<=(this UBitInt& self, T const& count) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::shift_left_impl(self, UBitInt::shift_count_value(count, N));
        return self;
    }

    template<typename T>
    constexpr auto operator>>=(this UBitInt& self, T const& count) noexcept -> UBitInt&
        requires (UBitInt::operand_v<T>)
    {
        self = UBitInt::shift_right_impl(self, UBitInt::shift_count_value(count, N));
        return self;
    }

    constexpr auto operator++(this UBitInt& self) noexcept -> UBitInt& {
        return self += 1u;
    }

    constexpr auto operator++(this UBitInt& self, int) noexcept -> UBitInt {
        auto const previous = self;
        ++self;
        return previous;
    }

    constexpr auto operator--(this UBitInt& self) noexcept -> UBitInt& {
        return self -= 1u;
    }

    constexpr auto operator--(this UBitInt& self, int) noexcept -> UBitInt {
        auto const previous = self;
        --self;
        return previous;
    }

private:
    [[nodiscard]]
    friend constexpr auto operator+(UBitInt const& self) noexcept -> UBitInt {
        return self;
    }

    [[nodiscard]]
    friend constexpr auto operator-(UBitInt const& self) noexcept -> UBitInt {
        return UBitInt::sub_impl(UBitInt{}, self);
    }

    [[nodiscard]]
    friend constexpr auto operator~(UBitInt const& self) noexcept -> UBitInt {
        auto result = UBitInt{};
        for (::std::size_t i{}; i < limb_count; ++i) {
            result.limbs[i] = ~self.limbs[i];
        }
        result.normalize();
        return result;
    }

    [[nodiscard]]
    friend constexpr auto operator+(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        return UBitInt::add_impl(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator+(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::add_impl(UBitInt{left}, UBitInt{right});
    }

    [[nodiscard]]
    friend constexpr auto operator-(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        return UBitInt::sub_impl(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator-(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::sub_impl(UBitInt{left}, UBitInt{right});
    }

    [[nodiscard]]
    friend constexpr auto operator*(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        return UBitInt::multiply_impl(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator*(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::multiply_impl(UBitInt{left}, UBitInt{right});
    }

    [[nodiscard]]
    friend constexpr auto operator/(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        auto remainder = UBitInt{};
        return UBitInt::divide_impl(left, right, remainder);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator/(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        auto remainder = UBitInt{};
        return UBitInt::divide_impl(UBitInt{left}, UBitInt{right}, remainder);
    }

    [[nodiscard]]
    friend constexpr auto operator%(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        return UBitInt::modulo_impl(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator%(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::modulo_impl(UBitInt{left}, UBitInt{right});
    }

    [[nodiscard]]
    friend constexpr auto operator&(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        return UBitInt::bit_and_impl(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator&(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::bit_and_impl(UBitInt{left}, UBitInt{right});
    }

    [[nodiscard]]
    friend constexpr auto operator|(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        return UBitInt::bit_or_impl(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator|(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::bit_or_impl(UBitInt{left}, UBitInt{right});
    }

    [[nodiscard]]
    friend constexpr auto operator^(UBitInt const& left, UBitInt const& right) noexcept -> UBitInt {
        return UBitInt::bit_xor_impl(left, right);
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator^(L const& left, R const& right) noexcept -> UBitInt
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::bit_xor_impl(UBitInt{left}, UBitInt{right});
    }

    template<typename R>
    [[nodiscard]]
    friend constexpr auto operator<<(UBitInt const& self, R const& right) noexcept -> UBitInt
        requires (details::integer<R> || ::std::same_as<R, UBitInt>)
    {
        return UBitInt::shift_left_impl(self, UBitInt::shift_count_value(right, N));
    }

    template<details::integer L>
    [[nodiscard]]
    friend constexpr auto operator<<(L const left, UBitInt const& right) noexcept {
        using promoted = ::pltxt2htm::details::integral_promotion_t<L>;
        constexpr auto width = static_cast<::std::size_t>(sizeof(promoted) * byte_bits);
        auto const count = UBitInt::shift_count_value(right, width);
        return left << count;
    }

    template<typename R>
    [[nodiscard]]
    friend constexpr auto operator>>(UBitInt const& self, R const& right) noexcept -> UBitInt
        requires (details::integer<R> || ::std::same_as<R, UBitInt>)
    {
        return UBitInt::shift_right_impl(self, UBitInt::shift_count_value(right, N));
    }

    template<details::integer L>
    [[nodiscard]]
    friend constexpr auto operator>>(L const left, UBitInt const& right) noexcept {
        using promoted = ::pltxt2htm::details::integral_promotion_t<L>;
        constexpr auto width = static_cast<::std::size_t>(sizeof(promoted) * byte_bits);
        auto const count = UBitInt::shift_count_value(right, width);
        return left >> count;
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator==(L const& left, R const& right) noexcept -> bool
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::equal_impl(UBitInt{left}, UBitInt{right});
    }

    template<typename L, typename R>
    [[nodiscard]]
    friend constexpr auto operator<=>(L const& left, R const& right) noexcept -> ::std::strong_ordering
        requires (UBitInt::mixed_operand_v<L, R>)
    {
        return UBitInt::compare_impl(UBitInt{left}, UBitInt{right});
    }

    template<details::integer L>
    friend constexpr auto operator+=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left + right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator-=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left - right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator*=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left * right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator/=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left / right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator%=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left % right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator&=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left & right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator|=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left | right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator^=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left ^ right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator<<=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left << right);
        return left;
    }

    template<details::integer L>
    friend constexpr auto operator>>=(L& left, UBitInt const& right) noexcept -> L&
        requires (!::std::is_const_v<L>)
    {
        left = static_cast<L>(left >> right);
        return left;
    }

    [[nodiscard]]
    friend constexpr auto bit_width_impl(UBitInt const& self) noexcept -> int {
        return UBitInt::bit_width_value(self);
    }

    [[nodiscard]]
    friend constexpr auto bittest_impl(UBitInt const& self, ::std::size_t const index) noexcept -> bool {
        pltxt2htm_assert(index < N, u8"bittest index is out of range");
        return ((self.limbs[index / limb_bits] >> static_cast<unsigned>(index % limb_bits)) & limb_type{1}) != 0;
    }
};

} // namespace pltxt2htm::numeric

#include "../details/macros/pop_contracts.hh"
