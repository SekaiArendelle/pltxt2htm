#pragma once

#include <bit>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <string>

#include <pltxt2htm/format/format.hh>

#include <doctest_config.hh>
#include <precompile.hh>
#include <format/details/support.hh>

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

namespace pltxt2htm_test::format_floating_details {

/**
 * @brief Format through std::to_chars(chars_format::fixed), the semantic oracle.
 * @details The library promises the same text as std::to_chars for finite
 *          values, so this is an independent implementation to compare against.
 */
template<typename T>
[[nodiscard]] inline auto std_fixed(T const value) -> ::std::string {
    char buffer[512];
    auto const result = ::std::to_chars(buffer, buffer + sizeof(buffer), value, ::std::chars_format::fixed);
    CHECK(result.ec == ::std::errc{});
    return ::std::string{buffer, result.ptr};
}

template<typename T>
[[nodiscard]] inline auto std_fixed_precision(T const value, int const precision) -> ::std::string {
    char buffer[2048];
    auto const result = ::std::to_chars(buffer, buffer + sizeof(buffer), value, ::std::chars_format::fixed, precision);
    REQUIRE(result.ec == ::std::errc{});
    return ::std::string{buffer, result.ptr};
}

[[nodiscard]] inline auto halve_fractional_decimal(::std::string const& text) -> ::std::string {
    REQUIRE(text.starts_with("0."));
    ::std::string result{"0."};
    int carry{};
    for (auto it = text.begin() + 2; it != text.end(); ++it) {
        auto const value = (*it - '0') + carry * 10;
        result.push_back(static_cast<char>('0' + value / 2));
        carry = value % 2;
    }
    while (result.size() > 2 && result.back() == '0') {
        result.pop_back();
    }
    REQUIRE(carry == 0);
    return result;
}

[[nodiscard]] inline auto decimal_pow2(::std::uint32_t const exponent) -> ::std::string {
    ::std::string result{"1"};
    for (::std::uint32_t i{}; i < exponent; ++i) {
        int carry{};
        for (auto it = result.rbegin(); it != result.rend(); ++it) {
            auto const value = (*it - '0') * 2 + carry;
            *it = static_cast<char>('0' + value % 10);
            carry = value / 10;
        }
        if (carry != 0) {
            result.insert(result.begin(), static_cast<char>('0' + carry));
        }
    }
    return result;
}

[[nodiscard]] inline auto add_decimal_integers(::std::string const& left, ::std::string const& right) -> ::std::string {
    auto const size = left.size() > right.size() ? left.size() : right.size();
    ::std::string result(size + 1, '0');
    int carry{};
    for (::std::size_t i{}; i < size; ++i) {
        int sum = carry;
        if (i < left.size()) {
            sum += left[left.size() - 1 - i] - '0';
        }
        if (i < right.size()) {
            sum += right[right.size() - 1 - i] - '0';
        }
        result[size - i] = static_cast<char>('0' + sum % 10);
        carry = sum / 10;
    }
    result[0] = static_cast<char>('0' + carry);
    if (result[0] == '0') {
        result.erase(result.begin());
    }
    return result;
}

[[nodiscard]] inline auto decrement_decimal_integer(::std::string text) -> ::std::string {
    REQUIRE(!text.empty());
    for (auto it = text.rbegin(); it != text.rend(); ++it) {
        if (*it == '0') {
            *it = '9';
            continue;
        }
        --(*it);
        break;
    }
    if (text.size() > 1 && text.front() == '0') {
        text.erase(text.begin());
    }
    return text;
}

[[nodiscard]]
constexpr auto format_to_string(double const value) -> ::pltxt2htm::container::U8String {
    ::pltxt2htm::container::U8String result{};
    ::pltxt2htm::format::append_decimal(result, value);
    return result;
}

static_assert(format_to_string(0.0) == u8"0");
static_assert(format_to_string(-0.0) == u8"-0");
static_assert(format_to_string(0.1) == u8"0.1");
static_assert(format_to_string(1.0 / 3.0) == u8"0.3333333333333333");
static_assert(format_to_string(1e-19) == u8"0.0000000000000000001");
static_assert(format_to_string(1e23) == u8"99999999999999991611392");
static_assert(format_to_string(7173733806442602179.0) == u8"7173733806442602496");
static_assert(format_to_string(::std::numeric_limits<double>::denorm_min()).size() == 326);
static_assert(format_to_string(::std::numeric_limits<double>::max()).size() == 309);
static_assert(format_to_string(::std::numeric_limits<double>::infinity()) == u8"inf");
static_assert(format_to_string(-::std::numeric_limits<double>::quiet_NaN()) == u8"-nan");

/// Whether the library produces exactly the std::to_chars(fixed) text.
inline void check_matches_std(double const value) {
    auto const text = format_to_string(value);
    CHECK(::pltxt2htm_test::format_details::to_std_string(text) == std_fixed(value));
}

inline void check_font_size_syntax_round_trip(::pltxt2htm::container::U8StringView const decimal,
                                              ::pltxt2htm::container::U8StringView const expected_decimal) {
    auto pltext = ::pltxt2htm::container::U8String{u8"<span style=\"font-size:"};
    pltext.append(decimal);
    pltext.append(u8"px\">text</span>");

    auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
    auto expected = ::pltxt2htm::container::U8String{u8"<span style=\"font-size:"};
    expected.append(expected_decimal);
    expected.append(u8"px;\">text</span>");
    CHECK(html == expected);
}

inline void check_parse(::pltxt2htm::container::U8StringView const text, ::std::size_t const end, double const value) {
    auto const result = ::pltxt2htm::format::try_parse_decimal<double>(text);
    REQUIRE(result.has_value());
    CHECK(result.value().consumed == end);
    CHECK(result.value().value == value);
}

inline void check_parse_rejected(::pltxt2htm::container::U8StringView const text) {
    CHECK(::pltxt2htm::format::try_parse_decimal<double>(text).has_value() == false);
}

static_assert(::pltxt2htm::format::try_parse_decimal<double>(u8"12.5").value().consumed == 4);
static_assert(::pltxt2htm::format::try_parse_decimal<double>(u8"12.5").value().value == 12.5);
static_assert(::pltxt2htm::format::try_parse_decimal<double>(u8"0").value().value == 0.0);
static_assert(::pltxt2htm::format::try_parse_decimal<double>(u8"1.").has_value() == false);
static_assert(::pltxt2htm::format::try_parse_decimal<double>(u8".5").has_value() == false);
static_assert(::pltxt2htm::format::try_parse_decimal<double>(u8"18446744073709551616").value().value ==
              18446744073709551616.0);
static_assert(::pltxt2htm::format::try_parse_decimal<float>(u8"12.5").value().value == 12.5f);
static_assert(::pltxt2htm::format::try_parse_decimal<float>(u8"0.1").value().value == 0.1f);
static_assert(
    ::pltxt2htm::format::try_parse_decimal<double>(u8"9007199254740993.0000000000000000000000000000000000000001")
        .value()
        .value == 9007199254740994.0);

template<typename T>
inline void check_parse_matches_std_from_chars(::std::string const& text) {
    using ::pltxt2htm_test::format_details::as_view;

    T oracle{};
    auto const oracle_result = ::std::from_chars(text.data(), text.data() + text.size(), oracle);
    auto const result = ::pltxt2htm::format::try_parse_decimal<T>(as_view(text));
    INFO("input: ", text.c_str());
    if (oracle_result.ec != ::std::errc{}) {
        CHECK(!result.has_value());
        return;
    }
    REQUIRE(result.has_value());
    CHECK(result.value().consumed == text.size());
    if constexpr (sizeof(T) == sizeof(::std::uint32_t)) {
        CHECK(::std::bit_cast<::std::uint32_t>(result.value().value) == ::std::bit_cast<::std::uint32_t>(oracle));
    }
    else {
        CHECK(::std::bit_cast<::std::uint64_t>(result.value().value) == ::std::bit_cast<::std::uint64_t>(oracle));
    }
}

} // namespace pltxt2htm_test::format_floating_details

TEST_SUITE("format_floating") {
    TEST_CASE("fixed-point-values") {
        using ::pltxt2htm_test::format_floating_details::format_to_string;

        CHECK(format_to_string(0.0) == u8"0");
        CHECK(format_to_string(-0.0) == u8"-0");
        CHECK(format_to_string(12.0) == u8"12");
        CHECK(format_to_string(12.5) == u8"12.5");
        CHECK(format_to_string(-1.5) == u8"-1.5");
        CHECK(format_to_string(0.1) == u8"0.1");
        CHECK(format_to_string(1.0 / 3.0) == u8"0.3333333333333333");
        CHECK(format_to_string(1e-19) == u8"0.0000000000000000001");
        CHECK(format_to_string(175.002439047) == u8"175.002439047");
        CHECK(format_to_string(214748364.75) == u8"214748364.75");
        CHECK(format_to_string(123456789.25) == u8"123456789.25");
        // Integral values keep their exact integer digits.
        CHECK(format_to_string(7173733806442602179.0) == u8"7173733806442602496");
        CHECK(format_to_string(9223372036854775808.0) == u8"9223372036854775808");
        CHECK(format_to_string(18446744073709549568.0) == u8"18446744073709549568");
    }

    TEST_CASE("full-domain") {
        using ::pltxt2htm_test::format_floating_details::format_to_string;
        using ::std::numeric_limits;

        // Both ends of the domain are supported now; the limits only constrain
        // the parser, not the formatter.
        auto const smallest_normal = numeric_limits<double>::min();
        auto const largest = numeric_limits<double>::max();
        CHECK(format_to_string(smallest_normal).size() == 326);
        CHECK(format_to_string(-smallest_normal).size() == 327);
        CHECK(format_to_string(largest).size() == 309);
        CHECK(format_to_string(numeric_limits<double>::denorm_min()).size() == 326);
        CHECK(format_to_string(1e-320).size() == 322);
        CHECK(format_to_string(1e308).size() == 309);
    }

    TEST_CASE("dragonbox-exact-right-endpoint") {
        // Fixed formatting bypasses Dragonbox for these integers.
        using ::pltxt2htm::format::details::to_shortest_decimal;
        auto const excluded = to_shortest_decimal(1, 1077);
        CHECK(excluded.significand == 18014398509481988ull);
        CHECK(excluded.exponent == 0);

        auto const included = to_shortest_decimal(6, 1077);
        CHECK(included.significand == 1801439850948201ull);
        CHECK(included.exponent == 1);
    }

    TEST_CASE("large-integral-values") {
        // Integral values are emitted as their exact expansion, matching
        // std::to_chars, even when that needs more than 64 bits.
        using ::pltxt2htm_test::format_floating_details::check_matches_std;

        for (double const value :
             {0.0, -0.0, 1.0, 100.0, 18446744073709551616.0, ::std::ldexp(1.0, 100), ::std::ldexp(1.0, 200), 1e300,
              12345678901234567890.0, ::std::numeric_limits<double>::max()}) {
            check_matches_std(value);
        }
    }

    TEST_CASE("non-finite-and-negative-zero") {
        using ::pltxt2htm_test::format_floating_details::format_to_string;
        using ::std::numeric_limits;

        CHECK(format_to_string(numeric_limits<double>::quiet_NaN()) == u8"nan");
        CHECK(format_to_string(-numeric_limits<double>::quiet_NaN()) == u8"-nan");
        CHECK(format_to_string(numeric_limits<double>::infinity()) == u8"inf");
        CHECK(format_to_string(-numeric_limits<double>::infinity()) == u8"-inf");
        CHECK(format_to_string(-0.0) == u8"-0");
    }

    TEST_CASE("append-decimal") {
        ::pltxt2htm::container::U8String out{};
        ::pltxt2htm::format::append_decimal(out, 12.5);
        ::pltxt2htm::format::append_decimal(out, 7);
        ::pltxt2htm::format::append_decimal(out, -3);
        ::pltxt2htm::format::append_decimal(out, 0.0);
        ::pltxt2htm::format::append_decimal(out, -0.0);
        CHECK(out == u8"12.57-30-0");
    }

    TEST_CASE("fixed point preserves a prefix in reserved storage") {
        using ::pltxt2htm_test::format_floating_details::std_fixed;
        ::pltxt2htm::container::U8String out{u8"x:"};
        out.reserve(512);
        auto const data = out.data();
        ::std::string expected{"x:"};
        for (auto const value : {-123456789.25, -0.125, 1200.0, -0.0, -::std::numeric_limits<double>::denorm_min()}) {
            ::pltxt2htm::format::append_decimal(out, value);
            expected += std_fixed(value);
            CHECK(::pltxt2htm_test::format_details::to_std_string(out) == expected);
            CHECK(out.data() == data);
            CHECK(out[out.size()] == u8'\0');
        }
    }

    TEST_CASE("append-decimal-out-of-font-size-domain") {
        // The formatter is no longer clamped: every double is safe to append.
        using ::pltxt2htm_test::format_floating_details::std_fixed;
        using ::std::numeric_limits;

        ::pltxt2htm::container::U8String out{};
        ::pltxt2htm::format::append_decimal(out, 1e-47);
        ::pltxt2htm::format::append_decimal(out, 1e20);
        ::pltxt2htm::format::append_decimal(out, numeric_limits<double>::infinity());
        ::pltxt2htm::format::append_decimal(out, -numeric_limits<double>::infinity());
        ::pltxt2htm::format::append_decimal(out, numeric_limits<double>::quiet_NaN());

        ::pltxt2htm::container::U8String expected{};
        for (::std::string const& part :
             {std_fixed(1e-47), std_fixed(1e20), ::std::string{"inf"}, ::std::string{"-inf"}, ::std::string{"nan"}}) {
            expected.append(reinterpret_cast<char8_t const*>(part.data()),
                            reinterpret_cast<char8_t const*>(part.data()) + part.size());
        }
        CHECK(out == expected);
    }

    TEST_CASE("matches-std-to-chars-fixed") {
        using ::pltxt2htm_test::format_floating_details::check_matches_std;
        using ::std::isfinite;
        using ::std::ldexp;
        using ::std::nextafter;
        using ::std::pow;

        ::std::uint64_t state{0x9e3779b97f4a7c15ull};
        for (::std::size_t i{}; i < 4000; ++i) {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            double const value = ::std::bit_cast<double>(state);
            if (isfinite(value) == false) {
                continue;
            }
            check_matches_std(value);
        }

        // Every power of two and its neighbours, including subnormals.
        for (int exponent = -1074; exponent <= 1023; ++exponent) {
            auto const value = ldexp(1.0, exponent);
            check_matches_std(value);
            check_matches_std(nextafter(value, 0.0));
            if (isfinite(nextafter(value, ::std::numeric_limits<double>::infinity()))) {
                check_matches_std(nextafter(value, ::std::numeric_limits<double>::infinity()));
            }
        }

        // Every decimal power across the finite range and its neighbours.
        for (int exponent = -323; exponent <= 308; ++exponent) {
            auto const value = pow(10.0, exponent);
            check_matches_std(value);
            check_matches_std(nextafter(value, 0.0));
            if (isfinite(nextafter(value, ::std::numeric_limits<double>::infinity()))) {
                check_matches_std(nextafter(value, ::std::numeric_limits<double>::infinity()));
            }
        }
    }

    TEST_CASE("formatted-values-round-trip-through-font-size-syntax") {
        using ::pltxt2htm_test::format_floating_details::check_font_size_syntax_round_trip;
        using ::pltxt2htm_test::format_floating_details::format_to_string;

        ::std::uint64_t state{0x243f6a8885a308d3ull};
        ::std::size_t checked{};
        for (::std::size_t i{}; i < 2000; ++i) {
            state ^= state << 13;
            state ^= state >> 7;
            state ^= state << 17;
            double value{};
            if (i % 2 == 0) {
                value = static_cast<double>(state % 1000000000ull) / static_cast<double>(1 + state % 1000000ull);
            }
            else {
                value = ::std::ldexp(static_cast<double>(1 + state % 9000000ull), -static_cast<int>(state % 60));
            }
            if (value == 0 || value > 1000000.0) {
                continue;
            }
            auto const text = format_to_string(value);
            check_font_size_syntax_round_trip(text, text);
            ++checked;
        }
        CHECK(checked > 0);
    }

    TEST_CASE("generated-decimals-round-trip-through-font-size-syntax") {
        using ::pltxt2htm_test::format_details::as_view;
        using ::pltxt2htm_test::format_floating_details::check_font_size_syntax_round_trip;
        using ::pltxt2htm_test::format_floating_details::std_fixed;

        ::std::uint64_t state{0x243f6a8885a308d3ull};
        ::std::size_t checked{};
        for (::std::size_t i{}; i < 2000; ++i) {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            ::std::uint64_t const integer_part = state % 1000000;
            char integer_buffer[32];
            auto const integer_result =
                ::std::to_chars(integer_buffer, integer_buffer + sizeof(integer_buffer), integer_part);
            ::std::string text{integer_buffer, integer_result.ptr};
            if (i % 5 != 0) {
                text.push_back('.');
                // Long fractions exercise both the retained significand and the discarded-tail rounding path.
                auto const digits = 1 + static_cast<::std::size_t>(state % 40);
                for (::std::size_t d{}; d < digits; ++d) {
                    text.push_back(static_cast<char>('0' + static_cast<int>((state >> (d + 1)) % 10)));
                }
            }

            double oracle{};
            auto const oracle_result = ::std::from_chars(text.data(), text.data() + text.size(), oracle);
            REQUIRE(oracle_result.ec == ::std::errc{});
            REQUIRE(oracle_result.ptr == text.data() + text.size());
            if (oracle == 0 || oracle < 0.000000000000000001 || oracle > 1000000.0) {
                continue;
            }

            INFO("input: ", text.c_str());
            auto const expected = std_fixed(oracle);
            check_font_size_syntax_round_trip(as_view(text), as_view(expected));
            ++checked;
        }
        CHECK(checked > 0);
    }

    TEST_CASE("try-parse-decimal-grammar") {
        using ::pltxt2htm_test::format_floating_details::check_parse;
        using ::pltxt2htm_test::format_floating_details::check_parse_rejected;

        check_parse(u8"0", 1, 0.0);
        check_parse(u8"007", 3, 7.0);
        check_parse(u8"123", 3, 123.0);
        check_parse(u8"12.5", 4, 12.5);
        check_parse(u8"0.0", 3, 0.0);
        check_parse(u8"000.000", 7, 0.0);
        // Prefix semantics: the run stops at the first character outside the grammar.
        check_parse(u8"12.5em", 4, 12.5);
        check_parse(u8"12.5%", 4, 12.5);
        check_parse(u8"12.5px>", 4, 12.5);
        check_parse(u8"12x", 2, 12.0);
        check_parse(u8"1e3", 1, 1.0);
        check_parse(u8"0x10", 1, 0.0);
        check_parse(u8"12.5.6", 4, 12.5);

        check_parse_rejected(u8"");
        check_parse_rejected(u8".5");
        check_parse_rejected(u8"1.");
        check_parse_rejected(u8"1.x");
        check_parse_rejected(u8"1..2");
        check_parse_rejected(u8"-1");
        check_parse_rejected(u8"+1");
        check_parse_rejected(u8" 1");
        check_parse_rejected(u8"abc");
    }

    TEST_CASE("try-parse-decimal-rounding") {
        using ::pltxt2htm_test::format_floating_details::check_parse;

        // Exactly representable significands take the single-division path.
        check_parse(u8"0.1", 3, 0.1);
        check_parse(u8"175.002439047", 13, 175.002439047);
        check_parse(u8"0.010924504404784173", 20, 0.010924504404784173);
        // Long fractions round once, without per-digit drift.
        check_parse(u8"0.33333333333333331483", 22, 1.0 / 3.0);
        // Large integers beyond 2^53 round to nearest instead of truncating;
        // 2^53+1 is an exact midpoint and ties to even.
        check_parse(u8"9007199254740993", 16, 9007199254740992.0);
        check_parse(u8"9007199254740993.0", 18, 9007199254740992.0);
        check_parse(u8"18446744073709551615", 20, 18446744073709551616.0);
        // A dropped non-zero tail breaks the tie upward at an exact midpoint.
        check_parse(u8"9007199254740993.0000000000000000000000000000000000000001", 57, 9007199254740994.0);
    }

    TEST_CASE("try-parse-decimal-range-limits") {
        using ::pltxt2htm_test::format_details::as_view;
        using ::pltxt2htm_test::format_floating_details::check_parse;
        using ::pltxt2htm_test::format_floating_details::check_parse_rejected;

        // The integer part is not limited to uint64_t.
        check_parse(u8"18446744073709551616", 20, 18446744073709551616.0);
        check_parse(u8"999999999999999999999999999999", 30, 1e30);
        // Values above the font-size domain are fine for the generic parser.
        check_parse(u8"9999999999", 10, 9999999999.0);

        // No font-size floor: tiny values are accepted down to the supported scale.
        check_parse(u8"0.000000000000000001", 20, 1e-18);
        check_parse(u8"0.0000000000000000001", 21, 1e-19);
        // This value rounds to 1e-18; the generic parser keeps it.
        check_parse(u8"0.00000000000000000099999999999999999999", 40, 1e-18);

        // The exact-decimal scale reaches 38 digits with a zero integer part.
        auto text = ::std::string{"0."};
        text.append(37, '0');
        text.push_back('1');
        check_parse(as_view(text), text.size(), 1e-38);

        // Decimal scale is no longer artificially limited.
        text.insert(text.size() - 1, 1, '0');
        check_parse(as_view(text), text.size(), 1e-39);

        // A deep decimal may round up to a much larger nearby value.
        text = "0.";
        text.append(20, '0');
        text.append(19, '9');
        check_parse(as_view(text), text.size(), 1e-20);
        double rejected_oracle{};
        auto const rejected_conv = ::std::from_chars(text.data(), text.data() + text.size(), rejected_oracle);
        REQUIRE(rejected_conv.ec == ::std::errc{});
        CHECK(rejected_oracle == 1e-20);

        // All-zero fractions stay zero at any length.
        text = "0.";
        text.append(50, '0');
        check_parse(as_view(text), text.size(), 0.0);
        text.push_back('1');
        check_parse(as_view(text), text.size(), 1e-51);
    }

    TEST_CASE("try-parse-decimal-matches-std-from-chars") {
        using ::pltxt2htm_test::format_details::as_view;

        ::std::uint64_t state{0x9e3779b97f4a7c15ull};
        ::std::size_t matched{};
        for (::std::size_t i{}; i < 4000; ++i) {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            ::std::string text{};
            if (i % 3 == 0) {
                // A zero integer part with deep leading zeros exercises the scale limit.
                text = "0.";
                text.append(15 + static_cast<::std::size_t>(state % 30), '0');
                auto const digits = 1 + static_cast<::std::size_t>((state >> 8) % 25);
                for (::std::size_t d{}; d < digits; ++d) {
                    text.push_back(static_cast<char>('0' + static_cast<int>((state >> (d + 1)) % 10)));
                }
            }
            else {
                ::std::uint64_t const integer_part = state % 1000000000000000000ull;
                char integer_buffer[32];
                auto const integer_result =
                    ::std::to_chars(integer_buffer, integer_buffer + sizeof(integer_buffer), integer_part);
                text.assign(integer_buffer, integer_result.ptr);
                if (i % 4 != 0) {
                    text.push_back('.');
                    auto const digits = 1 + static_cast<::std::size_t>(state % 45);
                    for (::std::size_t d{}; d < digits; ++d) {
                        text.push_back(static_cast<char>('0' + static_cast<int>((state >> (d + 1)) % 10)));
                    }
                }
            }

            double oracle{};
            auto const oracle_result = ::std::from_chars(text.data(), text.data() + text.size(), oracle);
            REQUIRE(oracle_result.ec == ::std::errc{});
            REQUIRE(oracle_result.ptr == text.data() + text.size());

            INFO("input: ", text.c_str());
            auto const result = ::pltxt2htm::format::try_parse_decimal<double>(as_view(text));
            if (result.has_value()) {
                CHECK(result.value().consumed == text.size());
                CHECK(result.value().value == oracle);
                ++matched;
            }
            else {
                CHECK(oracle == 0);
                CHECK(text.find_first_not_of("0.") != ::std::string::npos);
            }
        }
        CHECK(matched > 0);
    }

    TEST_CASE("try-parse-decimal-float-matches-std-from-chars") {
        using ::pltxt2htm_test::format_details::as_view;

        ::std::uint64_t state{0x9e3779b97f4a7c15ull};
        for (::std::size_t i{}; i < 4000; ++i) {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            ::std::string text = ::std::to_string(state % 1000000000ull);
            text.push_back('.');
            auto const digits = 1 + static_cast<::std::size_t>(state % 45);
            for (::std::size_t d{}; d < digits; ++d) {
                text.push_back(static_cast<char>('0' + static_cast<int>((state >> (d + 1)) % 10)));
            }
            float oracle{};
            auto const oracle_result = ::std::from_chars(text.data(), text.data() + text.size(), oracle);
            REQUIRE(oracle_result.ec == ::std::errc{});
            INFO("input: ", text.c_str());
            auto const result = ::pltxt2htm::format::try_parse_decimal<float>(as_view(text));
            REQUIRE(result.has_value());
            CHECK(::std::bit_cast<::std::uint32_t>(result.value().value) == ::std::bit_cast<::std::uint32_t>(oracle));
        }
    }

    TEST_CASE("try-parse-decimal-boundary-round-trip") {
        using ::pltxt2htm_test::format_floating_details::check_parse_matches_std_from_chars;
        using ::pltxt2htm_test::format_floating_details::std_fixed;
        using ::std::ldexp;
        using ::std::numeric_limits;

        for (double const value : {numeric_limits<double>::denorm_min(), numeric_limits<double>::min(),
                                   numeric_limits<double>::max(), numeric_limits<double>::max() / 2}) {
            check_parse_matches_std_from_chars<double>(std_fixed(value));
        }
        for (int exponent = -1074; exponent <= 1023; ++exponent) {
            check_parse_matches_std_from_chars<double>(std_fixed(ldexp(1.0, exponent)));
        }
        for (float const value : {numeric_limits<float>::denorm_min(), numeric_limits<float>::min(),
                                  numeric_limits<float>::max(), numeric_limits<float>::max() / 2}) {
            check_parse_matches_std_from_chars<float>(std_fixed(value));
        }
        for (int exponent = -149; exponent <= 127; ++exponent) {
            check_parse_matches_std_from_chars<float>(std_fixed(ldexp(1.0f, exponent)));
        }
    }

    TEST_CASE("try-parse-decimal-rounding-boundaries") {
        using ::pltxt2htm_test::format_floating_details::add_decimal_integers;
        using ::pltxt2htm_test::format_floating_details::check_parse_matches_std_from_chars;
        using ::pltxt2htm_test::format_floating_details::decimal_pow2;
        using ::pltxt2htm_test::format_floating_details::decrement_decimal_integer;
        using ::pltxt2htm_test::format_floating_details::halve_fractional_decimal;
        using ::pltxt2htm_test::format_floating_details::std_fixed_precision;
        using ::std::numeric_limits;

        // Binary64 exact midpoints: 2^53+1 ties to even, and the long trailing
        // digits break the tie upward.
        check_parse_matches_std_from_chars<double>("9007199254740993");
        check_parse_matches_std_from_chars<double>("9007199254740993.0");
        check_parse_matches_std_from_chars<double>("9007199254740995");
        check_parse_matches_std_from_chars<double>("9007199254740993.0000000000000000000000000000000000000001");
        check_parse_matches_std_from_chars<double>(
            "0.000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000001");
        // Binary32 exact midpoints.
        check_parse_matches_std_from_chars<float>("16777217");
        check_parse_matches_std_from_chars<float>("16777219");
        check_parse_matches_std_from_chars<float>("16777217.00000000000000000000000000000001");
        // Overflow and non-zero underflow are rejected; exact zero is accepted.
        check_parse_matches_std_from_chars<double>(::std::string{"1"} + ::std::string(309, '0'));
        check_parse_matches_std_from_chars<float>(::std::string{"1"} + ::std::string(39, '0'));
        check_parse_matches_std_from_chars<double>(::std::string{"0."} + ::std::string(400, '0') + "1");
        check_parse_matches_std_from_chars<float>(::std::string{"0."} + ::std::string(50, '0') + "1");
        check_parse_matches_std_from_chars<double>(::std::string{"0."} + ::std::string(400, '0'));
        check_parse_matches_std_from_chars<float>(::std::string{"0."} + ::std::string(50, '0'));

        // Very long inputs exceed the bigint digit limit; the dropped non-zero
        // tail must still break an exact midpoint upward, while an all-zero tail
        // leaves the tie to even.
        check_parse_matches_std_from_chars<double>("9007199254740993." + ::std::string(800, '0') + "1");
        check_parse_matches_std_from_chars<double>("9007199254740993." + ::std::string(800, '0'));
        check_parse_matches_std_from_chars<float>("16777217." + ::std::string(120, '0') + "1");
        check_parse_matches_std_from_chars<float>("16777217." + ::std::string(120, '0'));
        check_parse_matches_std_from_chars<double>("1." + ::std::string(900, '3'));
        check_parse_matches_std_from_chars<float>("1." + ::std::string(900, '3'));

        // Exact subnormal ties and their immediate decimal neighbours.
        auto const double_tie =
            halve_fractional_decimal(std_fixed_precision(numeric_limits<double>::denorm_min(), 1075));
        check_parse_matches_std_from_chars<double>(double_tie);
        auto double_above = double_tie;
        ++double_above.back();
        check_parse_matches_std_from_chars<double>(double_above);
        auto double_below = double_tie;
        --double_below.back();
        check_parse_matches_std_from_chars<double>(double_below);
        auto const float_tie = halve_fractional_decimal(std_fixed_precision(numeric_limits<float>::denorm_min(), 150));
        check_parse_matches_std_from_chars<float>(float_tie);
        auto float_above = float_tie;
        ++float_above.back();
        check_parse_matches_std_from_chars<float>(float_above);
        auto float_below = float_tie;
        --float_below.back();
        check_parse_matches_std_from_chars<float>(float_below);

        // Exact overflow thresholds: max finite plus half an ulp. The tie rounds
        // to infinity, while one decimal unit below stays finite.
        auto const double_max = std_fixed_precision(numeric_limits<double>::max(), 0);
        auto const double_threshold = add_decimal_integers(double_max, decimal_pow2(970));
        check_parse_matches_std_from_chars<double>(double_max);
        check_parse_matches_std_from_chars<double>(double_threshold);
        check_parse_matches_std_from_chars<double>(decrement_decimal_integer(double_threshold));
        auto const float_max = std_fixed_precision(numeric_limits<float>::max(), 0);
        auto const float_threshold = add_decimal_integers(float_max, decimal_pow2(103));
        check_parse_matches_std_from_chars<float>(float_max);
        check_parse_matches_std_from_chars<float>(float_threshold);
        check_parse_matches_std_from_chars<float>(decrement_decimal_integer(float_threshold));

        // Exactly at and just beyond the bigint digit limits.
        check_parse_matches_std_from_chars<double>("9007199254740993." + ::std::string(753, '0'));
        check_parse_matches_std_from_chars<double>("9007199254740993." + ::std::string(754, '0'));
        check_parse_matches_std_from_chars<double>("9007199254740993." + ::std::string(753, '0') + "1");
        check_parse_matches_std_from_chars<float>("16777217." + ::std::string(106, '0'));
        check_parse_matches_std_from_chars<float>("16777217." + ::std::string(107, '0'));
        check_parse_matches_std_from_chars<float>("16777217." + ::std::string(106, '0') + "1");
    }

    TEST_CASE("try-parse-decimal-long-random-matches-std-from-chars") {
        using ::pltxt2htm_test::format_floating_details::check_parse_matches_std_from_chars;

        ::std::uint64_t state{0x243f6a8885a308d3ull};
        for (::std::size_t i{}; i < 1000; ++i) {
            state = state * 6364136223846793005ull + 1442695040888963407ull;
            ::std::string text{};
            if (i % 5 == 0) {
                text.append(1 + static_cast<::std::size_t>(state % 8), '0');
            }
            auto const integer_digits = 1 + static_cast<::std::size_t>((state >> 8) % 60);
            for (::std::size_t d{}; d < integer_digits; ++d) {
                state = state * 6364136223846793005ull + 1442695040888963407ull;
                text.push_back(static_cast<char>('0' + static_cast<int>((state >> 32) % 10)));
            }
            if (i % 3 != 0) {
                text.push_back('.');
                auto const fraction_digits = 1 + static_cast<::std::size_t>((state >> 16) % 320);
                for (::std::size_t d{}; d < fraction_digits; ++d) {
                    state = state * 6364136223846793005ull + 1442695040888963407ull;
                    text.push_back(static_cast<char>('0' + static_cast<int>((state >> 32) % 10)));
                }
            }
            check_parse_matches_std_from_chars<double>(text);
            check_parse_matches_std_from_chars<float>(text);
        }
    }
}

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
