/**
 * @file eisel_lemire.hh
 * @brief Correctly rounded decimal-to-binary conversion for binary32 and binary64.
 * @details Implements the Clinger fast path and Eisel-Lemire cached multiplication,
 *          with exact bigint comparison for long or ambiguous decimal inputs.
 *          Derived from fast_float (https://github.com/fastfloat/fast_float),
 *          Copyright (c) 2021 The fast_float authors, MIT license.
 */

#pragma once

#include <bit>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>

#include "../../container/array.hh"
#include "../../container/optional.hh"
#include "../../container/string_view.hh"
#include "../../numeric/uint128.hh"
#include "decimal_bigint.hh"
#include "eisel_lemire_cache.hh"
#include "../../details/macros/push_contracts.hh"

namespace pltxt2htm::format::details {

template<typename T>
concept supported_decimal_float = ::std::same_as<T, float> || ::std::same_as<T, double>;

template<supported_decimal_float T>
struct DecimalBinaryFormat;

template<>
struct DecimalBinaryFormat<float> {
    static_assert(::std::numeric_limits<float>::is_iec559 && ::std::numeric_limits<float>::radix == 2 &&
                      ::std::numeric_limits<float>::digits == 24 && sizeof(float) == sizeof(::std::uint32_t),
                  "decimal parsing requires IEEE-754 binary32");

    using bits_type = ::std::uint32_t;
    static constexpr int significand_bits{23};
    static constexpr int minimum_exponent{-127};
    static constexpr int infinite_power{0xff};
    static constexpr int min_fast_exponent{-10};
    static constexpr int max_fast_exponent{10};
    static constexpr int smallest_power_of_ten{-64};
    static constexpr int largest_power_of_ten{38};
    static constexpr int min_round_to_even_exponent{-17};
    static constexpr int max_round_to_even_exponent{10};
    static constexpr ::std::size_t max_digits{114};
};

template<>
struct DecimalBinaryFormat<double> {
    static_assert(::std::numeric_limits<double>::is_iec559 && ::std::numeric_limits<double>::radix == 2 &&
                      ::std::numeric_limits<double>::digits == 53 && sizeof(double) == sizeof(::std::uint64_t),
                  "decimal parsing requires IEEE-754 binary64");

    using bits_type = ::std::uint64_t;
    static constexpr int significand_bits{52};
    static constexpr int minimum_exponent{-1023};
    static constexpr int infinite_power{0x7ff};
    static constexpr int min_fast_exponent{-22};
    static constexpr int max_fast_exponent{22};
    static constexpr int smallest_power_of_ten{-342};
    static constexpr int largest_power_of_ten{308};
    static constexpr int min_round_to_even_exponent{-4};
    static constexpr int max_round_to_even_exponent{23};
    static constexpr ::std::size_t max_digits{769};
};

struct ParsedDecimal {
    ::pltxt2htm::container::U8StringView integer;
    ::pltxt2htm::container::U8StringView fraction;
    ::std::uint64_t mantissa{};
    ::std::int64_t exponent{};
    bool too_many_digits{};
};

struct AdjustedDecimalMantissa {
    ::std::uint64_t mantissa{};
    ::std::int32_t power2{};

    [[nodiscard]]
    constexpr auto operator==(this AdjustedDecimalMantissa const&, AdjustedDecimalMantissa const&) noexcept
        -> bool = default;
};

inline constexpr ::std::int32_t invalid_decimal_power_bias{-0x8000};

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto exact_power_of_ten(int const exponent) noexcept -> T {
    using Format = DecimalBinaryFormat<T>;
    pltxt2htm_assert(exponent >= 0 && exponent <= Format::max_fast_exponent, u8"inexact power of ten requested");
    if constexpr (::std::same_as<T, float>) {
        static constexpr auto powers = ::pltxt2htm::container::to_array<float>(
            {1e0f, 1e1f, 1e2f, 1e3f, 1e4f, 1e5f, 1e6f, 1e7f, 1e8f, 1e9f, 1e10f});
        return powers[static_cast<::std::size_t>(exponent)];
    }
    else {
        static constexpr auto powers = ::pltxt2htm::container::to_array<double>(
            {1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
             1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22});
        return powers[static_cast<::std::size_t>(exponent)];
    }
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto try_clinger_fast_path(::std::uint64_t const mantissa, ::std::int64_t const exponent) noexcept
    -> ::pltxt2htm::container::Optional<T> {
    using Format = DecimalBinaryFormat<T>;
    constexpr ::std::uint64_t max_mantissa{::std::uint64_t{1} << (Format::significand_bits + 1)};
    if (mantissa > max_mantissa || exponent < Format::min_fast_exponent || exponent > Format::max_fast_exponent) {
        return ::pltxt2htm::container::nullopt;
    }
    // The caller uses this path only for untruncated decimals. All operations are
    // exact up to the single intended rounding under the default nearest mode.
    auto value = static_cast<T>(mantissa);
    if (exponent < 0) {
        value /= ::pltxt2htm::format::details::exact_power_of_ten<T>(static_cast<int>(-exponent));
    }
    else {
        value *= ::pltxt2htm::format::details::exact_power_of_ten<T>(static_cast<int>(exponent));
    }
    return value;
}

[[nodiscard]]
constexpr auto decimal_binary_power(::std::int32_t const exponent) noexcept -> ::std::int32_t {
    return (((152170 + 65536) * exponent + (2048 * 65536)) >> 16) - 2048 + 63;
}

template<int precision>
[[nodiscard]]
constexpr auto compute_decimal_product(::std::int64_t const exponent, ::std::uint64_t const mantissa) noexcept
    -> ::pltxt2htm::numeric::UInt128 {
    static_assert(precision >= 0 && precision <= 64);
    static constexpr auto cache = ::pltxt2htm::format::details::eisel_lemire_cache_table();
    auto const index = static_cast<::std::size_t>(exponent + 342);
    auto const first_limb = static_cast<::std::uint64_t>(cache[index] >> 64);
    auto first = ::pltxt2htm::numeric::UInt128{mantissa} * first_limb;
    constexpr ::std::uint64_t precision_mask = precision < 64
                                                   ? (::std::numeric_limits<::std::uint64_t>::max() >> precision)
                                                   : ::std::numeric_limits<::std::uint64_t>::max();
    if ((static_cast<::std::uint64_t>(first >> 64) & precision_mask) == precision_mask) {
        auto const second_limb = static_cast<::std::uint64_t>(cache[index]);
        auto const second = ::pltxt2htm::numeric::UInt128{mantissa} * second_limb;
        auto const low = static_cast<::std::uint64_t>(first) + static_cast<::std::uint64_t>(second >> 64);
        auto high = static_cast<::std::uint64_t>(first >> 64);
        if (low < static_cast<::std::uint64_t>(first)) {
            ++high;
        }
        first = (::pltxt2htm::numeric::UInt128{high} << 64) | ::pltxt2htm::numeric::UInt128{low};
    }
    return first;
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto compute_decimal_error(::std::int64_t const exponent, ::std::uint64_t mantissa) noexcept
    -> AdjustedDecimalMantissa {
    using Format = DecimalBinaryFormat<T>;
    auto const leading_zeros = ::std::countl_zero(mantissa);
    mantissa <<= leading_zeros;
    auto const product =
        ::pltxt2htm::format::details::compute_decimal_product<Format::significand_bits + 3>(exponent, mantissa);
    auto const high = static_cast<::std::uint64_t>(product >> 64);
    auto const high_leading_zeros = static_cast<int>(high >> 63) ^ 1;
    return {.mantissa = high << high_leading_zeros,
            .power2 = ::pltxt2htm::format::details::decimal_binary_power(static_cast<::std::int32_t>(exponent)) +
                      Format::significand_bits - Format::minimum_exponent - high_leading_zeros - leading_zeros - 62 +
                      invalid_decimal_power_bias};
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto compute_decimal_float(::std::int64_t const exponent, ::std::uint64_t mantissa) noexcept
    -> AdjustedDecimalMantissa {
    using Format = DecimalBinaryFormat<T>;
    if (mantissa == 0 || exponent < Format::smallest_power_of_ten) {
        return {};
    }
    if (exponent > Format::largest_power_of_ten) {
        return {.power2 = Format::infinite_power};
    }
    auto const leading_zeros = ::std::countl_zero(mantissa);
    mantissa <<= leading_zeros;
    auto const product =
        ::pltxt2htm::format::details::compute_decimal_product<Format::significand_bits + 3>(exponent, mantissa);
    auto const high = static_cast<::std::uint64_t>(product >> 64);
    auto const low = static_cast<::std::uint64_t>(product);
    auto const upper_bit = static_cast<int>(high >> 63);
    auto const shift = upper_bit + 64 - Format::significand_bits - 3;
    AdjustedDecimalMantissa answer{
        .mantissa = high >> shift,
        .power2 = ::pltxt2htm::format::details::decimal_binary_power(static_cast<::std::int32_t>(exponent)) +
                  upper_bit - leading_zeros - Format::minimum_exponent};
    if (answer.power2 <= 0) {
        if (-answer.power2 + 1 >= 64) {
            return {};
        }
        auto const subnormal_shift = -answer.power2 + 1;
        answer.mantissa >>= subnormal_shift;
        answer.mantissa += answer.mantissa & 1;
        answer.mantissa >>= 1;
        answer.power2 = answer.mantissa < (::std::uint64_t{1} << Format::significand_bits) ? 0 : 1;
        return answer;
    }
    if (low <= 1 && exponent >= Format::min_round_to_even_exponent && exponent <= Format::max_round_to_even_exponent &&
        (answer.mantissa & 3) == 1 && (answer.mantissa << shift) == high) {
        answer.mantissa &= ~::std::uint64_t{1};
    }
    answer.mantissa += answer.mantissa & 1;
    answer.mantissa >>= 1;
    if (answer.mantissa >= (::std::uint64_t{2} << Format::significand_bits)) [[unlikely]] {
        answer.mantissa = ::std::uint64_t{1} << Format::significand_bits;
        ++answer.power2;
    }
    answer.mantissa &= ~(::std::uint64_t{1} << Format::significand_bits);
    if (answer.power2 >= Format::infinite_power) [[unlikely]] {
        return {.power2 = Format::infinite_power};
    }
    return answer;
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto adjusted_to_float(AdjustedDecimalMantissa const adjusted) noexcept -> T {
    using Format = DecimalBinaryFormat<T>;
    using Bits = typename Format::bits_type;
    auto const bits =
        static_cast<Bits>(adjusted.mantissa) | (static_cast<Bits>(adjusted.power2) << Format::significand_bits);
    return ::std::bit_cast<T>(bits);
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto to_extended_decimal(T const value) noexcept -> AdjustedDecimalMantissa {
    using Format = DecimalBinaryFormat<T>;
    using Bits = typename Format::bits_type;
    constexpr Bits exponent_mask = static_cast<Bits>(Format::infinite_power) << Format::significand_bits;
    constexpr Bits mantissa_mask = static_cast<Bits>((::std::uint64_t{1} << Format::significand_bits) - 1);
    constexpr Bits hidden_bit = Bits{1} << Format::significand_bits;
    auto const bits = ::std::bit_cast<Bits>(value);
    auto const exponent = bits & exponent_mask;
    if (exponent == 0) {
        return {.mantissa = bits & mantissa_mask, .power2 = 1 - (Format::significand_bits - Format::minimum_exponent)};
    }
    return {.mantissa = (bits & mantissa_mask) | hidden_bit,
            .power2 = static_cast<::std::int32_t>(exponent >> Format::significand_bits) -
                      (Format::significand_bits - Format::minimum_exponent)};
}

template<supported_decimal_float T, typename Callback>
constexpr void round_extended_decimal(AdjustedDecimalMantissa& adjusted, Callback&& callback) noexcept {
    using Format = DecimalBinaryFormat<T>;
    auto const mantissa_shift = 64 - Format::significand_bits - 1;
    if (-adjusted.power2 >= mantissa_shift) {
        auto const shift = -adjusted.power2 + 1;
        callback(adjusted, shift < 64 ? shift : 64);
        adjusted.power2 = adjusted.mantissa < (::std::uint64_t{1} << Format::significand_bits) ? 0 : 1;
        return;
    }
    callback(adjusted, mantissa_shift);
    if (adjusted.mantissa >= (::std::uint64_t{2} << Format::significand_bits)) {
        adjusted.mantissa = ::std::uint64_t{1} << Format::significand_bits;
        ++adjusted.power2;
    }
    adjusted.mantissa &= ~(::std::uint64_t{1} << Format::significand_bits);
    if (adjusted.power2 >= Format::infinite_power) {
        adjusted = {.power2 = Format::infinite_power};
    }
}

template<typename Callback>
constexpr void round_nearest_decimal(AdjustedDecimalMantissa& adjusted, ::std::int32_t const shift,
                                     Callback&& callback) noexcept {
    auto const mask = shift == 64 ? ::std::numeric_limits<::std::uint64_t>::max() : (::std::uint64_t{1} << shift) - 1;
    auto const halfway = shift == 0 ? 0 : ::std::uint64_t{1} << (shift - 1);
    auto const truncated = adjusted.mantissa & mask;
    bool const above = truncated > halfway;
    bool const exact_halfway = truncated == halfway;
    adjusted.mantissa = shift == 64 ? 0 : adjusted.mantissa >> shift;
    adjusted.power2 += shift;
    bool const odd = (adjusted.mantissa & 1) != 0;
    adjusted.mantissa += static_cast<::std::uint64_t>(callback(odd, exact_halfway, above));
}

constexpr void round_down_decimal(AdjustedDecimalMantissa& adjusted, ::std::int32_t const shift) noexcept {
    adjusted.mantissa = shift == 64 ? 0 : adjusted.mantissa >> shift;
    adjusted.power2 += shift;
}

[[nodiscard]]
constexpr auto decimal_scientific_exponent(::std::uint64_t mantissa, ::std::int32_t exponent) noexcept
    -> ::std::int32_t {
    while (mantissa >= 10000) {
        mantissa /= 10000;
        exponent += 4;
    }
    while (mantissa >= 100) {
        mantissa /= 100;
        exponent += 2;
    }
    while (mantissa >= 10) {
        mantissa /= 10;
        ++exponent;
    }
    return exponent;
}

constexpr void append_decimal_digits(DecimalBigint& result, ::pltxt2htm::container::U8StringView digits,
                                     ::std::size_t const max_digits, ::std::size_t& count, bool& truncated) noexcept {
    for (auto const chr : digits) {
        if (count == max_digits) {
            truncated = truncated || chr != u8'0';
            continue;
        }
        if (count == 0 && chr == u8'0') {
            continue;
        }
        bool const ok = result.multiply(10) && result.add(static_cast<::std::uint64_t>(chr - u8'0'));
        pltxt2htm_assert(ok, u8"decimal bigint capacity must suffice");
        ++count;
    }
}

[[nodiscard]]
constexpr auto make_decimal_bigint(ParsedDecimal const& parsed, ::std::size_t const max_digits,
                                   ::std::size_t& digits) noexcept -> DecimalBigint {
    DecimalBigint result{};
    digits = 0;
    bool truncated{};
    ::pltxt2htm::format::details::append_decimal_digits(result, parsed.integer, max_digits, digits, truncated);
    ::pltxt2htm::format::details::append_decimal_digits(result, parsed.fraction, max_digits, digits, truncated);
    if (truncated) {
        bool const ok = result.multiply(10) && result.add(1);
        pltxt2htm_assert(ok, u8"decimal bigint capacity must suffice for truncation");
        ++digits;
    }
    return result;
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto positive_decimal_comparison(DecimalBigint& mantissa, ::std::int32_t const exponent) noexcept
    -> AdjustedDecimalMantissa {
    using Format = DecimalBinaryFormat<T>;
    bool const ok = mantissa.multiply_pow10(static_cast<::std::uint32_t>(exponent));
    pltxt2htm_assert(ok, u8"decimal bigint capacity must suffice for positive exponent");
    bool truncated{};
    AdjustedDecimalMantissa answer{
        .mantissa = mantissa.high64(truncated),
        .power2 = mantissa.bit_width() - 64 + Format::significand_bits - Format::minimum_exponent};
    ::pltxt2htm::format::details::round_extended_decimal<T>(
        answer, [truncated](AdjustedDecimalMantissa& value, ::std::int32_t const shift) {
            ::pltxt2htm::format::details::round_nearest_decimal(
                value, shift, [truncated](bool const odd, bool const halfway, bool const above) {
                    return above || (halfway && truncated) || (odd && halfway);
                });
        });
    return answer;
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto negative_decimal_comparison(DecimalBigint& real_digits, AdjustedDecimalMantissa adjusted,
                                           ::std::int32_t const exponent) noexcept -> AdjustedDecimalMantissa {
    auto lower = adjusted;
    ::pltxt2htm::format::details::round_extended_decimal<T>(
        lower, [](AdjustedDecimalMantissa& value, ::std::int32_t const shift) {
            ::pltxt2htm::format::details::round_down_decimal(value, shift);
        });
    auto theoretical =
        ::pltxt2htm::format::details::to_extended_decimal(::pltxt2htm::format::details::adjusted_to_float<T>(lower));
    theoretical.mantissa = (theoretical.mantissa << 1) + 1;
    --theoretical.power2;
    DecimalBigint theoretical_digits{theoretical.mantissa};
    auto const binary_shift = theoretical.power2 - exponent;
    bool ok = theoretical_digits.multiply_pow5(static_cast<::std::uint32_t>(-exponent));
    pltxt2htm_assert(ok, u8"decimal bigint capacity must suffice for power of five");
    if (binary_shift > 0) {
        ok = theoretical_digits.shift_left(static_cast<::std::size_t>(binary_shift));
    }
    else if (binary_shift < 0) {
        ok = real_digits.shift_left(static_cast<::std::size_t>(-binary_shift));
    }
    pltxt2htm_assert(ok, u8"decimal bigint capacity must suffice for binary scaling");
    auto const ordering = real_digits.compare(theoretical_digits);
    ::pltxt2htm::format::details::round_extended_decimal<T>(
        adjusted, [ordering](AdjustedDecimalMantissa& value, ::std::int32_t const shift) {
            ::pltxt2htm::format::details::round_nearest_decimal(value, shift, [ordering](bool const odd, bool, bool) {
                return ordering > 0 || (ordering == 0 && odd);
            });
        });
    return adjusted;
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto exact_decimal_comparison(ParsedDecimal const& parsed, AdjustedDecimalMantissa adjusted) noexcept
    -> AdjustedDecimalMantissa {
    using Format = DecimalBinaryFormat<T>;
    adjusted.power2 -= invalid_decimal_power_bias;
    auto const scientific_exponent = ::pltxt2htm::format::details::decimal_scientific_exponent(
        parsed.mantissa, static_cast<::std::int32_t>(parsed.exponent));
    ::std::size_t digits{};
    auto mantissa = ::pltxt2htm::format::details::make_decimal_bigint(parsed, Format::max_digits, digits);
    auto const exponent = scientific_exponent + 1 - static_cast<::std::int32_t>(digits);
    if (exponent >= 0) {
        return ::pltxt2htm::format::details::positive_decimal_comparison<T>(mantissa, exponent);
    }
    return ::pltxt2htm::format::details::negative_decimal_comparison<T>(mantissa, adjusted, exponent);
}

template<supported_decimal_float T>
[[nodiscard]]
constexpr auto convert_parsed_decimal(ParsedDecimal const& parsed) noexcept -> ::pltxt2htm::container::Optional<T> {
    if (parsed.too_many_digits == false) {
        if (auto const fast = ::pltxt2htm::format::details::try_clinger_fast_path<T>(parsed.mantissa, parsed.exponent);
            fast.has_value()) {
            return fast;
        }
    }
    auto adjusted = ::pltxt2htm::format::details::compute_decimal_float<T>(parsed.exponent, parsed.mantissa);
    if (parsed.too_many_digits && adjusted.power2 >= 0) {
        if (adjusted != ::pltxt2htm::format::details::compute_decimal_float<T>(parsed.exponent, parsed.mantissa + 1)) {
            adjusted = ::pltxt2htm::format::details::compute_decimal_error<T>(parsed.exponent, parsed.mantissa);
        }
    }
    if (adjusted.power2 < 0) {
        adjusted = ::pltxt2htm::format::details::exact_decimal_comparison<T>(parsed, adjusted);
    }
    if (adjusted.power2 == DecimalBinaryFormat<T>::infinite_power ||
        (parsed.mantissa != 0 && adjusted.mantissa == 0 && adjusted.power2 == 0)) {
        return ::pltxt2htm::container::nullopt;
    }
    return ::pltxt2htm::format::details::adjusted_to_float<T>(adjusted);
}

} // namespace pltxt2htm::format::details

#include "../../details/macros/pop_contracts.hh"
