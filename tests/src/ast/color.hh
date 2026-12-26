#pragma once

#include <pltxt2htm/ast/color.hh>
#include <pltxt2htm/details/parser/try_parse.hh>

#include <doctest_config.hh>

TEST_SUITE("color") {
    TEST_CASE("color-init-parses-prefix-and-returns-relative-size") {
        auto value = ::pltxt2htm::Color::try_parse(::pltxt2htm::container::U8StringView{u8"red>tail"});
        REQUIRE(value.has_value());
        CHECK(value.value().advance_count == 3);
        CHECK(value.value().color.get_rgba() == 0xFF0000FFU);
    }

    TEST_CASE("parser-tag-result-contains-color-and-total-length") {
        auto tag =
            ::pltxt2htm::details::try_parse_color_tag(::pltxt2htm::container::U8StringView{u8"olor=#1234  >tail"});
        REQUIRE(tag.has_value());
        CHECK(tag.value().tag_len == 13);
        CHECK(tag.value().color.get_rgba() == 0x11223344U);
    }

    TEST_CASE("parser-rejects-invalid-color-tag-suffix") {
        CHECK_FALSE(::pltxt2htm::details::try_parse_color_tag(::pltxt2htm::container::U8StringView{u8"olor=red$x>"})
                        .has_value());
    }

    TEST_CASE("named-colors-are-normalized") {
        auto const darkseagreen = ::pltxt2htm::Color::try_parse(u8"DarkSeaGreen");
        REQUIRE(darkseagreen.has_value());
        CHECK(darkseagreen.value().color.get_rgba() == 0x8FBC8FFFU);
        auto const green_hex = darkseagreen.value().color.to_hex_string();
        CHECK(::pltxt2htm::container::U8StringView{green_hex} == u8"#8FBC8F");
        auto const red_hex = ::pltxt2htm::Color::try_parse(u8"red").value().color.to_hex_string();
        CHECK(::pltxt2htm::container::U8StringView{red_hex} == u8"#FF0000");

        auto const css_alias = ::pltxt2htm::Color::try_parse(u8"cyan");
        auto const canonical_name = ::pltxt2htm::Color::try_parse(u8"aqua");
        REQUIRE(css_alias.has_value());
        REQUIRE(canonical_name.has_value());
        CHECK(css_alias.value().color == canonical_name.value().color);
    }

    TEST_CASE("hexadecimal-colors-support-all-css-short-and-long-forms") {
        CHECK(::pltxt2htm::Color::try_parse(u8"#123").value().color.get_rgba() == 0x112233FFU);
        CHECK(::pltxt2htm::Color::try_parse(u8"#1234").value().color.get_rgba() == 0x11223344U);
        CHECK(::pltxt2htm::Color::try_parse(u8"#123456").value().color.get_rgba() == 0x123456FFU);
        auto const alpha = ::pltxt2htm::Color::try_parse(u8"#12345678");
        REQUIRE(alpha.has_value());
        CHECK(alpha.value().color.get_rgba() == 0x12345678U);
        auto const alpha_hex = alpha.value().color.to_hex_string();
        CHECK(::pltxt2htm::container::U8StringView{alpha_hex} == u8"#12345678");
    }

    TEST_CASE("invalid-colors-are-rejected") {
        CHECK_FALSE(::pltxt2htm::Color::try_parse(u8"").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_parse(u8"unknown").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_parse(u8"#12").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_parse(u8"#12345").has_value());
        CHECK_FALSE(::pltxt2htm::Color::try_parse(u8"#12GG56").has_value());
    }

    TEST_CASE("transparent-and-rgb-factories") {
        auto const transparent = ::pltxt2htm::Color::try_parse(u8"transparent");
        REQUIRE(transparent.has_value());
        CHECK(transparent.value().color.get_rgba() == 0);
        auto const transparent_hex = transparent.value().color.to_hex_string();
        CHECK(::pltxt2htm::container::U8StringView{transparent_hex} == u8"#00000000");

        CHECK(::pltxt2htm::Color::from_rgb(0x12, 0x34, 0x56).get_rgba() == 0x123456FFU);
        CHECK(::pltxt2htm::Color::from_rgba(0x12, 0x34, 0x56, 0x78).get_rgba() == 0x12345678U);
    }

    TEST_CASE("constexpr-evaluation") {
        constexpr auto darkseagreen = ::pltxt2htm::Color::try_parse(u8"darkseagreen");
        static_assert(darkseagreen.has_value());
        constexpr auto hex = darkseagreen.value().color.to_hex_string();
        static_assert(::pltxt2htm::container::U8StringView{hex} == u8"#8FBC8F");
        static_assert(darkseagreen.value().color.get_rgba() == 0x8FBC8FFFU);
        static_assert(::pltxt2htm::Color::try_parse(u8"unknown").has_value() == false);
    }
}
