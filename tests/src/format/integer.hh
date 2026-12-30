#pragma once

#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <type_traits>

#include <pltxt2htm/format/format.hh>

#include <doctest_config.hh>
#include <format/details/support.hh>

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

namespace pltxt2htm_test::format_integer_details {

template<::std::integral T>
[[nodiscard]]
inline auto format_to_string(T const value) -> ::pltxt2htm::container::U8String {
    ::pltxt2htm::container::U8String result{};
    ::pltxt2htm::format::append_decimal(result, value);
    return result;
}

template<::std::size_t N>
[[nodiscard]]
constexpr auto buffer_matches(char8_t const* begin, char8_t const* end, char8_t const (&expected)[N]) noexcept -> bool {
    if (static_cast<::std::size_t>(end - begin) != N - 1) {
        return false;
    }
    for (::std::size_t i{}; i + 1 < N; ++i) {
        if (begin[i] != expected[i]) {
            return false;
        }
    }
    return true;
}

[[nodiscard]]
consteval auto test_write_decimal_digits_backward() noexcept -> bool {
    constexpr ::std::size_t buffer_size = ::std::numeric_limits<::std::uintmax_t>::digits10 + 2;
    char8_t buffer[buffer_size]{};
    char8_t* const end = buffer + buffer_size;

    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{0}, end), end,
                        u8"0")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{7}, end), end,
                        u8"7")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{10}, end), end,
                        u8"10")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{42}, end), end,
                        u8"42")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{99}, end), end,
                        u8"99")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{100}, end), end,
                        u8"100")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{101}, end), end,
                        u8"101")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{999}, end), end,
                        u8"999")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{1000}, end), end,
                        u8"1000")) {
        return false;
    }
    if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(::std::uintmax_t{12345}, end), end,
                        u8"12345")) {
        return false;
    }
    if constexpr (::std::numeric_limits<::std::uintmax_t>::digits10 == 19) {
        if (!buffer_matches(::pltxt2htm::format::details::write_decimal_digits_backward(
                                ::std::numeric_limits<::std::uintmax_t>::max(), end),
                            end, u8"18446744073709551615")) {
            return false;
        }
    }
    return true;
}

[[nodiscard]]
constexpr auto test_append_boundaries() noexcept -> bool {
    ::pltxt2htm::container::U8String out{u8"prefix:"};
    ::pltxt2htm::format::append_decimal(out, ::std::numeric_limits<::std::int64_t>::min());
    ::pltxt2htm::format::append_decimal(out, ::std::uint8_t{0});
    ::pltxt2htm::format::append_decimal(out, ::std::int8_t{-128});
    return out == u8"prefix:-92233720368547758080-128" && out[out.size()] == u8'\0';
}

static_assert(test_append_boundaries());

} // namespace pltxt2htm_test::format_integer_details

static_assert(::pltxt2htm_test::format_integer_details::test_write_decimal_digits_backward());

TEST_SUITE("format_integer") {
    TEST_CASE("unsigned-boundaries") {
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{0}) == u8"0");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{1}) == u8"1");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{9}) == u8"9");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{10}) == u8"10");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{11}) == u8"11");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{42}) == u8"42");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{99}) == u8"99");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{100}) == u8"100");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{101}) == u8"101");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{110}) == u8"110");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{999}) == u8"999");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{1000}) == u8"1000");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{12345}) == u8"12345");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::uint64_t{1} << 32) == u8"4294967296");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(
                  ::std::numeric_limits<::std::uint64_t>::max()) == u8"18446744073709551615");
    }

    TEST_CASE("signed-boundaries") {
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{0}) == u8"0");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{1}) == u8"1");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{-1}) == u8"-1");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{9}) == u8"9");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{-9}) == u8"-9");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{10}) == u8"10");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{-10}) == u8"-10");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{99}) == u8"99");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{-99}) == u8"-99");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{100}) == u8"100");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{-100}) == u8"-100");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{101}) == u8"101");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{-101}) == u8"-101");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{12345}) == u8"12345");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(::std::ptrdiff_t{-12345}) == u8"-12345");
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(
                  ::std::numeric_limits<::std::ptrdiff_t>::max()) ==
              ::pltxt2htm_test::format_details::oracle_int2str(::std::numeric_limits<::std::ptrdiff_t>::max()));
        CHECK(::pltxt2htm_test::format_integer_details::format_to_string(
                  ::std::numeric_limits<::std::ptrdiff_t>::min()) ==
              ::pltxt2htm_test::format_details::oracle_int2str(::std::numeric_limits<::std::ptrdiff_t>::min()));
    }

    TEST_CASE("decimal widths at powers of ten") {
        CHECK(::pltxt2htm_test::format_integer_details::test_append_boundaries());
        ::std::uint64_t power{1};
        for (::std::size_t i{}; i < 20; ++i) {
            for (auto const value : {power - 1, power, power + 1}) {
                CAPTURE(value);
                CHECK(::pltxt2htm_test::format_integer_details::format_to_string(value) ==
                      ::pltxt2htm_test::format_details::oracle_int2str(value));
            }
            if (i < 19) {
                power *= 10;
            }
        }
    }

    TEST_CASE("exhaustive-oracle") {
        for (::std::uint64_t i{}; i <= 100000; ++i) {
            CHECK(::pltxt2htm_test::format_integer_details::format_to_string(i) ==
                  ::pltxt2htm_test::format_details::oracle_int2str(i));
        }
        for (::std::ptrdiff_t i{-100000}; i <= 100000; ++i) {
            CHECK(::pltxt2htm_test::format_integer_details::format_to_string(i) ==
                  ::pltxt2htm_test::format_details::oracle_int2str(i));
        }
    }

    TEST_CASE("append-decimal") {
        ::pltxt2htm::container::U8String out{};
        ::pltxt2htm::format::append_decimal(out, ::std::uint64_t{12});
        ::pltxt2htm::format::append_decimal(out, ::std::ptrdiff_t{-3});
        ::pltxt2htm::format::append_decimal(out, ::std::uint64_t{0});
        CHECK(out == u8"12-30");
    }
}

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
