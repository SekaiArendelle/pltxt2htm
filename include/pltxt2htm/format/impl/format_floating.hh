/**
 * @file format_floating.hh
 * @brief Fixed-point decimal formatting for binary64 values.
 * @details Finite values use a constexpr Dragonbox conversion to obtain the
 *          shortest round-tripping decimal, followed by fixed-point layout.
 *          Integral values whose binary exponent is non-negative are expanded
 *          exactly, matching std::to_chars(chars_format::fixed). Non-finite
 *          values are normalized to nan, -nan, inf and -inf.
 */

#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "../../container/array.hh"
#include "../../container/string.hh"
#include "dragonbox_cache.hh"
#include "format_integer.hh"
#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::format {

namespace details {

static_assert(::std::numeric_limits<double>::is_iec559 && ::std::numeric_limits<double>::radix == 2 &&
                  ::std::numeric_limits<double>::digits == 53 && ::std::numeric_limits<double>::max_exponent == 1024 &&
                  sizeof(double) == sizeof(::std::uint64_t),
              "Dragonbox formatting requires IEEE-754 binary64");

[[nodiscard]]
constexpr auto floor_log2(::std::uint64_t value) noexcept -> int {
    int result{-1};
    while (value != 0) {
        value >>= 1;
        ++result;
    }
    return result;
}

[[nodiscard]]
constexpr auto floor_log10_pow2(int const exponent) noexcept -> int {
    return (exponent * 315653) >> 20;
}

[[nodiscard]]
constexpr auto floor_log2_pow10(int const exponent) noexcept -> int {
    return (exponent * 1741647) >> 19;
}

[[nodiscard]]
constexpr auto floor_log10_pow2_minus_log10_4_over_3(int const exponent) noexcept -> int {
    return (exponent * 631305 - 261663) >> 21;
}

[[nodiscard]]
constexpr auto floor_log5_pow2(int const exponent) noexcept -> int {
    return (exponent * 225799) >> 19;
}

[[nodiscard]]
constexpr auto floor_log5_pow2_minus_log5_3(int const exponent) noexcept -> int {
    return (exponent * 451597 - 715764) >> 20;
}

[[nodiscard]]
constexpr auto pow10(int exponent) noexcept -> ::std::uint64_t {
    ::std::uint64_t result{1};
    while (exponent-- > 0) {
        result *= 10;
    }
    return result;
}

[[nodiscard]]
constexpr auto count_factors5(::std::uint64_t value) noexcept -> int {
    int result{};
    while (value % 5 == 0) {
        value /= 5;
        ++result;
    }
    return result;
}

[[nodiscard]]
constexpr auto multiply64(::std::uint32_t const left, ::std::uint32_t const right) noexcept -> ::std::uint64_t {
    return static_cast<::std::uint64_t>(left) * right;
}

/// Return all 128 bits of a product of two 64-bit unsigned integers.
[[nodiscard]]
constexpr auto multiply128(::std::uint64_t const left, ::std::uint64_t const right) noexcept -> DragonboxUInt128 {
    auto const a = static_cast<::std::uint32_t>(left >> 32);
    auto const b = static_cast<::std::uint32_t>(left);
    auto const c = static_cast<::std::uint32_t>(right >> 32);
    auto const d = static_cast<::std::uint32_t>(right);

    auto const ac = ::pltxt2htm::format::details::multiply64(a, c);
    auto const bc = ::pltxt2htm::format::details::multiply64(b, c);
    auto const ad = ::pltxt2htm::format::details::multiply64(a, d);
    auto const bd = ::pltxt2htm::format::details::multiply64(b, d);
    auto const intermediate = (bd >> 32) + static_cast<::std::uint32_t>(ad) + static_cast<::std::uint32_t>(bc);

    return {ac + (intermediate >> 32) + (ad >> 32) + (bc >> 32),
            (intermediate << 32) + static_cast<::std::uint32_t>(bd)};
}

[[nodiscard]]
constexpr auto multiply128_upper64(::std::uint64_t const left, ::std::uint64_t const right) noexcept
    -> ::std::uint64_t {
    auto const a = static_cast<::std::uint32_t>(left >> 32);
    auto const b = static_cast<::std::uint32_t>(left);
    auto const c = static_cast<::std::uint32_t>(right >> 32);
    auto const d = static_cast<::std::uint32_t>(right);

    auto const ac = ::pltxt2htm::format::details::multiply64(a, c);
    auto const bc = ::pltxt2htm::format::details::multiply64(b, c);
    auto const ad = ::pltxt2htm::format::details::multiply64(a, d);
    auto const bd = ::pltxt2htm::format::details::multiply64(b, d);
    auto const intermediate = (bd >> 32) + static_cast<::std::uint32_t>(ad) + static_cast<::std::uint32_t>(bc);

    return ac + (intermediate >> 32) + (ad >> 32) + (bc >> 32);
}

/// Return the upper 128 bits of a 64-by-128-bit unsigned product.
[[nodiscard]]
constexpr auto multiply192_upper128(::std::uint64_t const left, DragonboxUInt128 const right) noexcept
    -> DragonboxUInt128 {
    auto result = ::pltxt2htm::format::details::multiply128(left, right.high);
    auto const upper_low = ::pltxt2htm::format::details::multiply128_upper64(left, right.low);
    auto const sum = result.low + upper_low;
    result.high += sum < result.low ? 1 : 0;
    result.low = sum;
    return result;
}

/// Return the lower 128 bits of a 64-by-128-bit unsigned product.
[[nodiscard]]
constexpr auto multiply192_lower128(::std::uint64_t const left, DragonboxUInt128 const right) noexcept
    -> DragonboxUInt128 {
    auto const high = left * right.high;
    auto const high_low = ::pltxt2htm::format::details::multiply128(left, right.low);
    return {high + high_low.high, high_low.low};
}

struct DragonboxDecimal {
    ::std::uint64_t significand;
    int exponent;
};

struct DragonboxMultiplicationResult {
    ::std::uint64_t integer_part;
    bool is_integer;
};

struct DragonboxParityResult {
    bool parity;
    bool is_integer;
};

[[nodiscard]]
constexpr auto dragonbox_multiply(::std::uint64_t const value, DragonboxUInt128 const cache) noexcept
    -> DragonboxMultiplicationResult {
    auto const product = ::pltxt2htm::format::details::multiply192_upper128(value, cache);
    return {product.high, product.low == 0};
}

[[nodiscard]]
constexpr auto dragonbox_multiply_parity(::std::uint64_t const two_significand, DragonboxUInt128 const cache,
                                         int const beta) noexcept -> DragonboxParityResult {
    auto const product = ::pltxt2htm::format::details::multiply192_lower128(two_significand, cache);
    return {((product.high >> (64 - beta)) & 1) != 0, ((product.high << beta) | (product.low >> (64 - beta))) == 0};
}

constexpr void remove_decimal_trailing_zeros(::std::uint64_t& significand, int& exponent) noexcept {
    while (significand % 10 == 0) {
        significand /= 10;
        ++exponent;
    }
}

[[nodiscard]]
constexpr auto divide_and_check_100(::std::uint64_t& value) noexcept -> bool {
    // Dragonbox's magic division for n / 100, valid for n <= 1000.
    auto const product = static_cast<::std::uint32_t>(value * 656);
    bool const divisible = (product & 0xffffU) < 656;
    value = product >> 16;
    return divisible;
}

/**
 * @brief Convert a non-zero finite binary64 magnitude to shortest decimal form.
 * @details This is the binary64 specialization of Dragonbox's nearest/even
 *          interval algorithm. The returned value is significand * 10^exponent.
 */
[[nodiscard]]
constexpr auto to_shortest_decimal(::std::uint64_t binary_significand, int binary_exponent) noexcept
    -> DragonboxDecimal {
    constexpr int significand_bits{52};
    constexpr int kappa{2};
    constexpr ::std::uint64_t big_divisor{1000};
    constexpr ::std::uint64_t small_divisor{100};
    constexpr int shorter_left_upper =
        2 + ::pltxt2htm::format::details::floor_log2(
                ::pltxt2htm::format::details::pow10(
                    ::pltxt2htm::format::details::count_factors5((::std::uint64_t{1} << 54) - 1) + 1) /
                3);
    constexpr int shorter_tie_lower =
        -::pltxt2htm::format::details::floor_log5_pow2_minus_log5_3(significand_bits + 4) - 2 - significand_bits;
    constexpr int shorter_tie_upper =
        -::pltxt2htm::format::details::floor_log5_pow2(significand_bits + 2) - 2 - significand_bits;

    bool const is_even = binary_significand % 2 == 0;
    auto two_significand = binary_significand * 2;

    if (binary_exponent != 0) {
        binary_exponent += -1023 - significand_bits;

        // Powers of two have a shorter left rounding interval. Handle them
        // separately, as in Schubfach and Dragonbox.
        if (two_significand == 0) {
            int const minus_k = ::pltxt2htm::format::details::floor_log10_pow2_minus_log10_4_over_3(binary_exponent);
            int const beta = binary_exponent + ::pltxt2htm::format::details::floor_log2_pow10(-minus_k);
            auto const cache = dragonbox_cache[static_cast<::std::size_t>(292 - minus_k)];

            auto left = (cache.high - (cache.high >> (significand_bits + 2))) >> (64 - significand_bits - 1 - beta);
            auto const right =
                (cache.high + (cache.high >> (significand_bits + 1))) >> (64 - significand_bits - 1 - beta);
            if (binary_exponent < 2 || binary_exponent > shorter_left_upper) {
                ++left;
            }

            auto decimal_significand = right / 10;
            if (decimal_significand * 10 >= left) {
                int decimal_exponent = minus_k + 1;
                ::pltxt2htm::format::details::remove_decimal_trailing_zeros(decimal_significand, decimal_exponent);
                return {decimal_significand, decimal_exponent};
            }

            decimal_significand = ((cache.high >> (64 - significand_bits - 2 - beta)) + 1) / 2;
            if (decimal_significand % 2 != 0 && binary_exponent >= shorter_tie_lower &&
                binary_exponent <= shorter_tie_upper) {
                --decimal_significand;
            }
            else if (decimal_significand < left) {
                ++decimal_significand;
            }
            return {decimal_significand, minus_k};
        }

        two_significand |= ::std::uint64_t{1} << (significand_bits + 1);
    }
    else {
        binary_exponent = -1022 - significand_bits;
    }

    int const minus_k = ::pltxt2htm::format::details::floor_log10_pow2(binary_exponent) - kappa;
    auto const cache = dragonbox_cache[static_cast<::std::size_t>(292 - minus_k)];
    int const beta = binary_exponent + ::pltxt2htm::format::details::floor_log2_pow10(-minus_k);
    auto const delta = cache.high >> (64 - 1 - beta);
    auto const z_result = ::pltxt2htm::format::details::dragonbox_multiply((two_significand | 1) << beta, cache);

    // First try one extra decimal digit of truncation. This often finds the
    // shortest representation without the more precise center calculation.
    auto decimal_significand = z_result.integer_part / big_divisor;
    auto remainder = z_result.integer_part - big_divisor * decimal_significand;
    bool use_larger_divisor{};
    if (remainder < delta) {
        if ((remainder | static_cast<::std::uint64_t>(!z_result.is_integer) | static_cast<::std::uint64_t>(is_even)) ==
            0) {
            --decimal_significand;
        }
        use_larger_divisor = true;
    }
    else if (remainder == delta) {
        auto const x_result = ::pltxt2htm::format::details::dragonbox_multiply_parity(two_significand - 1, cache, beta);
        use_larger_divisor = x_result.parity || (x_result.is_integer && is_even);
    }

    if (use_larger_divisor) {
        int decimal_exponent = minus_k + kappa + 1;
        ::pltxt2htm::format::details::remove_decimal_trailing_zeros(decimal_significand, decimal_exponent);
        return {decimal_significand, decimal_exponent};
    }

    decimal_significand *= 10;
    auto distance = remainder - delta / 2 + small_divisor / 2;
    bool const approximate_parity = ((distance ^ (small_divisor / 2)) & 1) != 0;
    bool const divisible = ::pltxt2htm::format::details::divide_and_check_100(distance);
    decimal_significand += distance;

    if (divisible) {
        auto const y_result = ::pltxt2htm::format::details::dragonbox_multiply_parity(two_significand, cache, beta);
        if (y_result.parity != approximate_parity) {
            --decimal_significand;
        }
        else if (decimal_significand % 2 != 0 && y_result.is_integer) {
            // Prefer the even decimal significand at an exact rounding tie.
            --decimal_significand;
        }
    }

    return {.significand = decimal_significand, .exponent = minus_k + kappa};
}

constexpr void append_zeroes(::pltxt2htm::container::U8String& out, int count) noexcept {
    while (count-- > 0) {
        out.push_back(u8'0');
    }
}

/// Append significand * 10^exponent without using scientific notation.
constexpr void append_shortest_fixed_point(::pltxt2htm::container::U8String& out,
                                           DragonboxDecimal const decimal) noexcept {
    auto digits = ::pltxt2htm::container::Array<char8_t, 20>{};
    char8_t* const end = digits.data() + digits.size();
    char8_t const* const begin = ::pltxt2htm::format::details::write_decimal_digits_backward(decimal.significand, end);
    auto const digit_count = static_cast<int>(end - begin);

    if (decimal.exponent >= 0) {
        out.append(begin, end);
        ::pltxt2htm::format::details::append_zeroes(out, decimal.exponent);
        return;
    }

    int const point_position = digit_count + decimal.exponent;
    if (point_position > 0) {
        out.append(begin, begin + point_position);
        out.push_back(u8'.');
        out.append(begin + point_position, end);
        return;
    }

    out.append(u8"0.");
    ::pltxt2htm::format::details::append_zeroes(out, -point_position);
    out.append(begin, end);
}

/**
 * @brief Append the exact decimal expansion of significand * 2^exponent.
 * @details A 1024-bit little-endian magnitude suffices for every binary64
 *          integer. Repeated long division emits digits directly, so no
 *          compiler-specific 128-bit integer type is needed.
 */
constexpr void append_exact_binary_integer(::pltxt2htm::container::U8String& out, ::std::uint64_t const significand,
                                           int const exponent) noexcept {
    auto limbs = ::pltxt2htm::container::Array<::std::uint32_t, 32>{};
    limbs[0] = static_cast<::std::uint32_t>(significand);
    limbs[1] = static_cast<::std::uint32_t>(significand >> 32);
    ::std::size_t limb_count{2};

    for (int shift{}; shift < exponent; ++shift) {
        ::std::uint64_t carry{};
        for (::std::size_t index{}; index < limb_count; ++index) {
            auto const shifted = (static_cast<::std::uint64_t>(limbs[index]) << 1) | carry;
            limbs[index] = static_cast<::std::uint32_t>(shifted);
            carry = shifted >> 32;
        }
        if (carry != 0) {
            limbs[limb_count] = static_cast<::std::uint32_t>(carry);
            ++limb_count;
        }
    }

    auto buffer = ::pltxt2htm::container::Array<char8_t, 309>{};
    char8_t* const end = buffer.data() + buffer.size();
    auto cursor = end;
    while (limb_count != 0) {
        ::std::uint64_t remainder{};
        for (::std::size_t index = limb_count; index-- > 0;) {
            auto const current = (remainder << 32) | limbs[index];
            limbs[index] = static_cast<::std::uint32_t>(current / 10);
            remainder = current % 10;
        }
        *--cursor = static_cast<char8_t>(u8'0' + remainder);
        while (limb_count != 0 && limbs[limb_count - 1] == 0) {
            --limb_count;
        }
    }
    out.append(cursor, end);
}

/// Append a finite value whose IEEE-754 bit representation is supplied.
constexpr void append_finite_fixed_point(::pltxt2htm::container::U8String& out, ::std::uint64_t const bits) noexcept {
    if ((bits >> 63) != 0) {
        out.push_back(u8'-');
    }

    auto binary_significand = bits & ((::std::uint64_t{1} << 52) - 1);
    int const exponent_bits = static_cast<int>((bits >> 52) & 0x7ff);
    if (binary_significand == 0 && exponent_bits == 0) {
        out.push_back(u8'0');
        return;
    }

    int binary_exponent{-1074};
    if (exponent_bits != 0) {
        binary_significand |= ::std::uint64_t{1} << 52;
        binary_exponent = exponent_bits - 1023 - 52;
    }

    // std::to_chars(fixed) chooses the exact integer expansion here: the
    // shortest scientific decimal padded with zeroes has the same fixed width
    // but is farther from the binary64 value.
    if (binary_exponent >= 0) {
        ::pltxt2htm::format::details::append_exact_binary_integer(out, binary_significand, binary_exponent);
        return;
    }

    auto const decimal = ::pltxt2htm::format::details::to_shortest_decimal(
        binary_significand & ((::std::uint64_t{1} << 52) - 1), exponent_bits);
    ::pltxt2htm::format::details::append_shortest_fixed_point(out, decimal);
}

} // namespace details

/**
 * @brief Append the fixed-point decimal representation of a value to a string.
 * @param[in,out] out Destination string.
 * @param[in] value The value to append; any double is accepted.
 */
constexpr void append_decimal(::pltxt2htm::container::U8String& out, double const value) noexcept {
    auto const bits = ::std::bit_cast<::std::uint64_t>(value);
    int const exponent_bits = static_cast<int>((bits >> 52) & 0x7ff);
    bool const negative = (bits >> 63) != 0;
    if (exponent_bits == 0x7ff) {
        if ((bits & ((::std::uint64_t{1} << 52) - 1)) != 0) {
            if (negative) {
                out.append(u8"-nan");
            }
            else {
                out.append(u8"nan");
            }
        }
        else {
            if (negative) {
                out.append(u8"-inf");
            }
            else {
                out.append(u8"inf");
            }
        }
        return;
    }
    ::pltxt2htm::format::details::append_finite_fixed_point(out, bits);
}

} // namespace pltxt2htm::format

#include "../../details/macros/pop_contracts.hh"
