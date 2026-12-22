#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>

#include <pltxt2htm/format/impl/parse_integer.hh>

#include <doctest_config.hh>
#include <format/details/support.hh>

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

namespace pltxt2htm_test::parse_integer_details {

template<typename T>
concept CanParse = requires { ::pltxt2htm::format::try_parse_decimal<T>(u8"0"); };

static_assert(!CanParse<bool>);
static_assert(!CanParse<double>);
static_assert(::pltxt2htm::format::try_parse_decimal<int>(u8"-12.5").value().value == -12);
static_assert(::pltxt2htm::format::try_parse_decimal<int>(u8"-12.5").value().consumed == 3);
static_assert(::pltxt2htm::format::try_parse_decimal<int>(u8"-0").value().value == 0);
static_assert(::pltxt2htm::format::try_parse_decimal<::std::int64_t>(u8"-9223372036854775808").value().value ==
              ::std::numeric_limits<::std::int64_t>::min());
static_assert(::pltxt2htm::format::try_parse_decimal<::std::uint64_t>(u8"18446744073709551615").value().value ==
              ::std::numeric_limits<::std::uint64_t>::max());
static_assert(!::pltxt2htm::format::try_parse_decimal<::std::int64_t>(u8"-9223372036854775809").has_value());
static_assert(!::pltxt2htm::format::try_parse_decimal<::std::uint64_t>(u8"18446744073709551616").has_value());
static_assert(!::pltxt2htm::format::try_parse_decimal<int>(u8"-").has_value());
static_assert(!::pltxt2htm::format::try_parse_decimal<unsigned>(u8"-0").has_value());

template<typename T>
inline void check_parse(::pltxt2htm::container::U8StringView const text, ::std::size_t const consumed, T const value) {
    auto const result = ::pltxt2htm::format::try_parse_decimal<T>(text);
    REQUIRE(result.has_value());
    CHECK(result.value().consumed == consumed);
    CHECK(result.value().value == value);
}

} // namespace pltxt2htm_test::parse_integer_details

TEST_SUITE("parse_integer") {
    TEST_CASE("grammar-and-prefix") {
        using ::pltxt2htm_test::parse_integer_details::check_parse;
        check_parse(u8"0", 1, 0);
        check_parse(u8"-0", 2, 0);
        check_parse(u8"00000000000000000000000000000000000000000042px", 44, 42);
        check_parse(u8"-0012px", 5, -12);
        check_parse(u8"12.5", 2, 12);
        check_parse(u8"12e3", 2, 12);
        check_parse(u8"12+3", 2, 12);
        check_parse(u8"12-3", 2, 12);
        check_parse(u8"12 3", 2, 12);
        check_parse(u8"12\u00b0", 2, 12);
        constexpr char8_t embedded_null[]{u8'1', u8'2', u8'\0', u8'3'};
        check_parse(::pltxt2htm::container::U8StringView{embedded_null, 4}, 2, 12);
        ::pltxt2htm::container::U8StringView const invalid_inputs[]{
            u8"", u8"-", u8"+1", u8" 1", u8"\t1", u8".5", u8"--1", u8"-+1", u8"- 1", u8"a1", u8"\uff11"};
        for (auto const text : invalid_inputs) {
            CHECK(!::pltxt2htm::format::try_parse_decimal<int>(text).has_value());
        }
        CHECK(!::pltxt2htm::format::try_parse_decimal<int>(::pltxt2htm::container::U8StringView{}).has_value());
        CHECK(!::pltxt2htm::format::try_parse_decimal<unsigned>(u8"-1").has_value());
    }

    TEST_CASE_TEMPLATE("type-boundaries", T, char, signed char, unsigned char, short, unsigned short, int, unsigned,
                       long, unsigned long, long long, unsigned long long, wchar_t, char8_t, char16_t, char32_t) {
        using ::pltxt2htm_test::parse_integer_details::check_parse;
        auto const maximum = ::pltxt2htm_test::format_details::oracle_int2str(
            static_cast<::std::uintmax_t>(::std::numeric_limits<T>::max()));
        auto const maximum_view = ::pltxt2htm::container::U8StringView{maximum.data(), maximum.size()};
        check_parse(maximum_view, maximum.size(), ::std::numeric_limits<T>::max());
        auto overflow = maximum;
        overflow.push_back(u8'0');
        CHECK(!::pltxt2htm::format::try_parse_decimal<T>(
                   ::pltxt2htm::container::U8StringView{overflow.data(), overflow.size()})
                   .has_value());
        if constexpr (::std::signed_integral<T>) {
            auto const minimum = ::pltxt2htm_test::format_details::oracle_int2str(
                static_cast<::std::intmax_t>(::std::numeric_limits<T>::min()));
            check_parse(::pltxt2htm::container::U8StringView{minimum.data(), minimum.size()}, minimum.size(),
                        ::std::numeric_limits<T>::min());
            auto underflow = minimum;
            underflow.push_back(u8'0');
            CHECK(!::pltxt2htm::format::try_parse_decimal<T>(
                       ::pltxt2htm::container::U8StringView{underflow.data(), underflow.size()})
                       .has_value());
        }
    }

    TEST_CASE("exhaustive-small-types") {
        for (int value{-300}; value <= 300; ++value) {
            auto const text = ::pltxt2htm_test::format_details::oracle_int2str(value);
            auto const view = ::pltxt2htm::container::U8StringView{text.data(), text.size()};
            auto const signed_result = ::pltxt2htm::format::try_parse_decimal<::std::int8_t>(view);
            bool const signed_fits = value >= -128 && value <= 127;
            REQUIRE(signed_result.has_value() == signed_fits);
            if (signed_fits) {
                CHECK(signed_result.value().value == value);
                CHECK(signed_result.value().consumed == text.size());
            }
            auto const unsigned_result = ::pltxt2htm::format::try_parse_decimal<::std::uint8_t>(view);
            bool const unsigned_fits = value >= 0 && value <= 255;
            REQUIRE(unsigned_result.has_value() == unsigned_fits);
            if (unsigned_fits) {
                CHECK(unsigned_result.value().value == value);
                CHECK(unsigned_result.value().consumed == text.size());
            }
        }
    }

    TEST_CASE("64-bit-overflow") {
        CHECK(!::pltxt2htm::format::try_parse_decimal<::std::int64_t>(u8"9223372036854775808").has_value());
        CHECK(!::pltxt2htm::format::try_parse_decimal<::std::int64_t>(u8"-9223372036854775809").has_value());
        CHECK(!::pltxt2htm::format::try_parse_decimal<::std::uint64_t>(u8"18446744073709551616px").has_value());
        CHECK(!::pltxt2htm::format::try_parse_decimal<::std::uint64_t>(u8"999999999999999999999999999999").has_value());
    }
}

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
