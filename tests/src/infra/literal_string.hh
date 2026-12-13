#pragma once

#include <pltxt2htm/details/literal_string.hh>
#include <pltxt2htm/details/utils.hh>
#include <doctest_config.hh>

TEST_SUITE("literal_string") {
    template<pltxt2htm::details::U8LiteralString test>
    struct X {};

    consteval void test_use_in_template() noexcept {
        [[maybe_unused]] auto _ = X<pltxt2htm::details::U8LiteralString{u8"test"}>{};
    }

    consteval void test_init_and_concat() noexcept {
        constexpr auto str1 = pltxt2htm::details::U8LiteralString{u8"test"};
        constexpr auto str2 = pltxt2htm::details::U8LiteralString{u8"test"};
        constexpr auto str3 = pltxt2htm::details::U8LiteralString{u8"text"};

        constexpr auto concat_str = ::pltxt2htm::details::concat(str1, str2, str3);
        constexpr auto answer = pltxt2htm::details::U8LiteralString{u8"testtesttext"};
        static_assert(concat_str == answer);
    }

    consteval void test_index() noexcept {
        constexpr auto str = pltxt2htm::details::U8LiteralString{u8"test"};
        static_assert(str[1] == u8'e');
    }

    consteval void test_uint_to_literal_string() noexcept {
        constexpr auto str = ::pltxt2htm::details::uint_to_literal_string<42>();
        constexpr auto answer = pltxt2htm::details::U8LiteralString{u8"42"};
        static_assert(str.size() == 2);
        static_assert(str == answer);

        // Zero used to render as an empty literal string.
        constexpr auto zero = ::pltxt2htm::details::uint_to_literal_string<0>();
        constexpr auto zero_answer = pltxt2htm::details::U8LiteralString{u8"0"};
        static_assert(zero.size() == 1);
        static_assert(zero == zero_answer);

        // Ten digits is the widest a 32-bit unsigned needs.
        constexpr auto wide = ::pltxt2htm::details::uint_to_literal_string<1000000000U>();
        constexpr auto wide_answer = pltxt2htm::details::U8LiteralString{u8"1000000000"};
        static_assert(wide.size() == 10);
        static_assert(wide == wide_answer);
    }

    consteval void test_for_loop() noexcept {
        constexpr auto str = pltxt2htm::details::U8LiteralString{u8"test"};
        for ([[maybe_unused]] auto&& _ : str) {
        }
    }

    static_assert((test_use_in_template(), true));
    static_assert((test_init_and_concat(), true));
    static_assert((test_index(), true));
    static_assert((test_uint_to_literal_string(), true));
    static_assert((test_for_loop(), true));

    TEST_CASE("case-insensitive prefix matching") {
        {
            constexpr auto str = pltxt2htm::details::U8LiteralString{u8"test"};
            CHECK(::pltxt2htm::details::is_prefix_match<str>(::pltxt2htm::container::U8StringView{u8"test"}));
            CHECK(::pltxt2htm::details::is_prefix_match<str>(::pltxt2htm::container::U8StringView{u8"TEST"}));
            CHECK_FALSE(::pltxt2htm::details::is_prefix_match<str>(::pltxt2htm::container::U8StringView{u8"kksk"}));
        }

        {
            constexpr auto str = pltxt2htm::details::U8LiteralString{u8"te-1"};
            CHECK(::pltxt2htm::details::is_prefix_match<str>(u8"TE-1"));
            CHECK_FALSE(::pltxt2htm::details::is_prefix_match<str>(u8"TE_1"));
        }
        {
            constexpr auto str = pltxt2htm::details::U8LiteralString{u8"a"};
            CHECK_FALSE(::pltxt2htm::details::is_prefix_match<str>(u8"b"));
        }
        {
            constexpr auto str = pltxt2htm::details::U8LiteralString{u8"-"};
            CHECK_FALSE(::pltxt2htm::details::is_prefix_match<str>(u8"_"));
        }
        {
            constexpr auto str = pltxt2htm::details::U8LiteralString{u8"-"};
            CHECK(::pltxt2htm::details::is_prefix_match<str>(u8"-"));
        }
    }

    TEST_CASE("integer string conversion") {
        CHECK(::pltxt2htm::details::size_t2str(0) == u8"0");
        CHECK(::pltxt2htm::details::size_t2str(42) == u8"42");
    }
}
