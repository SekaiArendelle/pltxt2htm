#pragma once

#include <charconv>
#include <cstdint>
#include <limits>
#include <type_traits>
#include <pltxt2htm/details/utils.hh>
#include <doctest_config.hh>

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

TEST_SUITE("int2str") {
    namespace {

    /**
     * @brief Convert an integer through the standard library for use as an independent
     *        oracle in the exhaustive cross-checks.
     */
    template<typename Integer>
        requires (::std::is_integral_v<Integer>)
    [[nodiscard]]
    auto oracle_int2str(Integer value) noexcept -> ::pltxt2htm::container::U8String {
        // digits10 + 1 covers the largest magnitude; one more character covers a sign.
        char buffer[::std::numeric_limits<Integer>::digits10 + 3];
        auto const conversion = ::std::to_chars(buffer, buffer + sizeof(buffer), value);

        ::pltxt2htm::container::U8String result{};
        for (auto ptr = buffer; ptr != conversion.ptr; ++ptr) {
            result.push_back(static_cast<char8_t>(*ptr));
        }
        return result;
    }

    template<::std::size_t N>
    [[nodiscard]]
    constexpr auto buffer_matches(char8_t const* begin, char8_t const* end, char8_t const (&expected)[N]) noexcept
        -> bool {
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

    } // namespace

    [[nodiscard]]
    consteval auto test_decimal_digit_pairs() noexcept -> bool {
        for (::std::size_t i{}; i < 100; ++i) {
            if (::pltxt2htm::details::decimal_digit_pairs[i * 2] != static_cast<char8_t>(u8'0' + i / 10) ||
                ::pltxt2htm::details::decimal_digit_pairs[i * 2 + 1] != static_cast<char8_t>(u8'0' + i % 10)) {
                return false;
            }
        }
        return true;
    }

    static_assert(::pltxt2htm::details::decimal_digit_pairs.size() == 200);
    static_assert(test_decimal_digit_pairs());

    [[nodiscard]]
    consteval auto test_write_decimal_digits_backward() noexcept -> bool {
        constexpr ::std::size_t buffer_size = ::std::numeric_limits<::std::uintmax_t>::digits10 + 2;
        char8_t buffer[buffer_size]{};
        char8_t* const end = buffer + buffer_size;

        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{0}, end), end,
                            u8"0")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{7}, end), end,
                            u8"7")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{9}, end), end,
                            u8"9")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{10}, end), end,
                            u8"10")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{42}, end), end,
                            u8"42")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{99}, end), end,
                            u8"99")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{100}, end), end,
                            u8"100")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{101}, end), end,
                            u8"101")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{999}, end), end,
                            u8"999")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{1000}, end), end,
                            u8"1000")) {
            return false;
        }
        if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(::std::uintmax_t{12345}, end), end,
                            u8"12345")) {
            return false;
        }
        if constexpr (::std::numeric_limits<::std::uintmax_t>::digits10 == 19) {
            if (!buffer_matches(::pltxt2htm::details::write_decimal_digits_backward(
                                    ::std::numeric_limits<::std::uintmax_t>::max(), end),
                                end, u8"18446744073709551615")) {
                return false;
            }
        }
        return true;
    }

    static_assert(test_write_decimal_digits_backward());

    TEST_CASE("double conversion") {
        CHECK_EQ(::pltxt2htm::details::double2str(0.0), u8"0");
        CHECK_EQ(::pltxt2htm::details::double2str(12.0), u8"12");
        CHECK_EQ(::pltxt2htm::details::double2str(12.5), u8"12.5");
        CHECK_EQ(::pltxt2htm::details::double2str(0.125), u8"0.125");
        CHECK_EQ(::pltxt2htm::details::double2str(0.03125), u8"0.03125");
        CHECK_EQ(::pltxt2htm::details::double2str(1.0625), u8"1.0625");
        // 2^63 is representable as double but not as ptrdiff_t; it must take the unsigned
        // fallback path instead of relying on an out-of-range signed conversion.
        if constexpr (sizeof(::std::size_t) == 8) {
            CHECK_EQ(::pltxt2htm::details::double2str(9223372036854775808.0),
                     ::pltxt2htm::container::U8StringView{u8"9223372036854775808"});
        }
    }

    TEST_CASE("size_t conversion around decimal digit transitions") {
        CHECK_EQ(::pltxt2htm::details::size_t2str(0), ::pltxt2htm::container::U8StringView{u8"0"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(1), ::pltxt2htm::container::U8StringView{u8"1"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(9), ::pltxt2htm::container::U8StringView{u8"9"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(10), ::pltxt2htm::container::U8StringView{u8"10"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(11), ::pltxt2htm::container::U8StringView{u8"11"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(42), ::pltxt2htm::container::U8StringView{u8"42"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(99), ::pltxt2htm::container::U8StringView{u8"99"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(100), ::pltxt2htm::container::U8StringView{u8"100"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(101), ::pltxt2htm::container::U8StringView{u8"101"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(110), ::pltxt2htm::container::U8StringView{u8"110"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(999), ::pltxt2htm::container::U8StringView{u8"999"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(1000), ::pltxt2htm::container::U8StringView{u8"1000"});
        CHECK_EQ(::pltxt2htm::details::size_t2str(12345), ::pltxt2htm::container::U8StringView{u8"12345"});
    }

    TEST_CASE("ptrdiff_t conversion around decimal digit transitions") {
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(0), ::pltxt2htm::container::U8StringView{u8"0"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(1), ::pltxt2htm::container::U8StringView{u8"1"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(-1), ::pltxt2htm::container::U8StringView{u8"-1"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(9), ::pltxt2htm::container::U8StringView{u8"9"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(-9), ::pltxt2htm::container::U8StringView{u8"-9"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(10), ::pltxt2htm::container::U8StringView{u8"10"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(-10), ::pltxt2htm::container::U8StringView{u8"-10"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(99), ::pltxt2htm::container::U8StringView{u8"99"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(-99), ::pltxt2htm::container::U8StringView{u8"-99"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(100), ::pltxt2htm::container::U8StringView{u8"100"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(-100), ::pltxt2htm::container::U8StringView{u8"-100"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(101), ::pltxt2htm::container::U8StringView{u8"101"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(-101), ::pltxt2htm::container::U8StringView{u8"-101"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(12345), ::pltxt2htm::container::U8StringView{u8"12345"});
        CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(-12345), ::pltxt2htm::container::U8StringView{u8"-12345"});
    }

    TEST_CASE("integer limits including unsigned negation of PTRDIFF_MIN") {
        if constexpr (sizeof(::std::size_t) == 8) {
            CHECK_EQ(::pltxt2htm::details::size_t2str(::std::numeric_limits<::std::size_t>::max()),
                     ::pltxt2htm::container::U8StringView{u8"18446744073709551615"});
            CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(::std::numeric_limits<::std::ptrdiff_t>::max()),
                     ::pltxt2htm::container::U8StringView{u8"9223372036854775807"});
            CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(::std::numeric_limits<::std::ptrdiff_t>::min()),
                     ::pltxt2htm::container::U8StringView{u8"-9223372036854775808"});
        }
        else {
            CHECK_EQ(::pltxt2htm::details::size_t2str(::std::numeric_limits<::std::size_t>::max()),
                     ::pltxt2htm::container::U8StringView{u8"4294967295"});
            CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(::std::numeric_limits<::std::ptrdiff_t>::max()),
                     ::pltxt2htm::container::U8StringView{u8"2147483647"});
            CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(::std::numeric_limits<::std::ptrdiff_t>::min()),
                     ::pltxt2htm::container::U8StringView{u8"-2147483648"});
        }
    }

    TEST_CASE("size_t conversion agrees with std::to_chars") {
        for (::std::size_t i{}; i <= 100000; ++i) {
            CAPTURE(i);
            CHECK_EQ(::pltxt2htm::details::size_t2str(i), oracle_int2str(i));
        }
    }

    TEST_CASE("ptrdiff_t conversion agrees with std::to_chars") {
        for (::std::ptrdiff_t i{-100000}; i <= 100000; ++i) {
            CAPTURE(i);
            CHECK_EQ(::pltxt2htm::details::ptrdiff_t2str(i), oracle_int2str(i));
        }
    }
}

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
