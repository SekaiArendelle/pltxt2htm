#pragma once

#include <pltxt2htm/ast/color.hh>

#include "doctest_config.hh"

TEST_SUITE("color") {
    TEST_CASE("named-colors-are-normalized") {
        auto const darkseagreen = ::pltxt2htm::Color::try_init(u8"DarkSeaGreen");
        REQUIRE(darkseagreen.has_value());
        CHECK(darkseagreen.value().get_rgba() == 0x8FBC8FFFU);
        CHECK(darkseagreen.value().to_css_string() == ::pltxt2htm::container::U8String{u8"darkseagreen"});
        CHECK(darkseagreen.value().to_unity_string() == ::pltxt2htm::container::U8String{u8"#8FBC8F"});
        CHECK(::pltxt2htm::Color::try_init(u8"red").value().to_unity_string() ==
              ::pltxt2htm::container::U8String{u8"#FF0000"});

        auto const css_alias = ::pltxt2htm::Color::try_init(u8"cyan");
        auto const canonical_name = ::pltxt2htm::Color::try_init(u8"aqua");
        REQUIRE(css_alias.has_value());
        REQUIRE(canonical_name.has_value());
        CHECK(css_alias.value() == canonical_name.value());
    }

    TEST_CASE("hexadecimal-colors-support-all-css-short-and-long-forms") {
        CHECK(::pltxt2htm::Color::try_init(u8"#123").value().get_rgba() == 0x112233FFU);
        CHECK(::pltxt2htm::Color::try_init(u8"#1234").value().get_rgba() == 0x11223344U);
        CHECK(::pltxt2htm::Color::try_init(u8"#123456").value().get_rgba() == 0x123456FFU);
        auto const alpha = ::pltxt2htm::Color::try_init(u8"#12345678");
        REQUIRE(alpha.has_value());
        CHECK(alpha.value().get_rgba() == 0x12345678U);
        CHECK(alpha.value().to_hex_string() == ::pltxt2htm::container::U8String{u8"#12345678"});
    }

    TEST_CASE("invalid-colors-are-rejected") {
        CHECK_FALSE(::pltxt2htm::Color::try_init(u8"").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_init(u8"unknown").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_init(u8"#12").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_init(u8"#12345").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_init(u8"#12GG56").has_value());
    }

    TEST_CASE("transparent-and-rgb-factories") {
        auto const transparent = ::pltxt2htm::Color::try_init(u8"transparent");
        REQUIRE(transparent.has_value());
        CHECK(transparent.value().get_rgba() == 0);
        CHECK(transparent.value().to_css_string() == ::pltxt2htm::container::U8String{u8"transparent"});
        CHECK(transparent.value().to_unity_string() == ::pltxt2htm::container::U8String{u8"#00000000"});

        CHECK(::pltxt2htm::Color::from_rgb(0x12, 0x34, 0x56).get_rgba() == 0x123456FFU);
        CHECK(::pltxt2htm::Color::from_rgba(0x12, 0x34, 0x56, 0x78).get_rgba() == 0x12345678U);
    }

    TEST_CASE("constexpr-evaluation") {
        constexpr auto darkseagreen = ::pltxt2htm::Color::try_init(u8"darkseagreen");
        static_assert(darkseagreen.has_value());
        static_assert(darkseagreen.value().get_rgba() == 0x8FBC8FFFU);
        static_assert(::pltxt2htm::Color::try_init(u8"unknown").has_value() == false);
    }
}
