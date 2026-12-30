#pragma once

#include <limits>

#include <pltxt2htm/ast/font_size.hh>

#include <doctest_config.hh>

TEST_SUITE("font_size") {
    TEST_CASE("domain-boundaries") {
        using ::pltxt2htm::FontSize;
        using ::pltxt2htm::Unit;

        CHECK(FontSize::min_value == 0);
        CHECK(FontSize::max_value == 1000000);

        CHECK(FontSize::is_representable(0));
        CHECK(FontSize::is_representable(-0.0));
        CHECK(FontSize::is_representable(FontSize::max_value));
        CHECK_FALSE(FontSize::is_representable(-1.0));
        CHECK_FALSE(FontSize::is_representable(FontSize::max_value + 1));
        CHECK_FALSE(FontSize::is_representable(::std::numeric_limits<double>::infinity()));
        CHECK_FALSE(FontSize::is_representable(::std::numeric_limits<double>::quiet_NaN()));

        CHECK(FontSize::try_init(12.5, Unit::px).has_value());
        CHECK(FontSize::try_init(FontSize::min_value, Unit::px).has_value());
        CHECK(FontSize::try_init(FontSize::max_value, Unit::px).has_value());
        CHECK_FALSE(FontSize::try_init(-1.0, Unit::px).has_value());
        CHECK_FALSE(FontSize::try_init(FontSize::max_value + 1, Unit::px).has_value());
        CHECK_FALSE(FontSize::try_init(::std::numeric_limits<double>::infinity(), Unit::px).has_value());
        CHECK_FALSE(FontSize::try_init(::std::numeric_limits<double>::quiet_NaN(), Unit::px).has_value());
    }

    TEST_CASE("accessors") {
        using ::pltxt2htm::FontSize;
        using ::pltxt2htm::Unit;

        auto const font_size = FontSize::try_init(12.5, Unit::em).value();
        CHECK(font_size.get_value() == 12.5);
        CHECK(font_size.get_unit() == Unit::em);

        auto const default_font_size = FontSize{};
        CHECK(default_font_size.get_value() == 0);
        CHECK(default_font_size.get_unit() == Unit::px);
    }

    TEST_CASE("parse-unitless-prefix") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"12.5>");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 4);
        CHECK(parsed.value().value.get_value() == 12.5);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-explicit-pixels") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"007px;");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 5);
        CHECK(parsed.value().value.get_value() == 7);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-percent") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"25.5%");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 5);
        CHECK(parsed.value().value.get_value() == 25.5);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::percent);
    }

    TEST_CASE("parse-em") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"1.25em rest");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 6);
        CHECK(parsed.value().value.get_value() == 1.25);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::em);
    }

    TEST_CASE("parse-zero") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"0");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 1);
        CHECK(parsed.value().value.get_value() == 0);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-zero-percent") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"0%");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 2);
        CHECK(parsed.value().value.get_value() == 0);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::percent);
    }

    TEST_CASE("parse-long-zero-fraction") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"0.00000000000000000000em");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 24);
        CHECK(parsed.value().value.get_value() == 0);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::em);
    }

    TEST_CASE("parse-domain-maximum") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"1000000px");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 9);
        CHECK(parsed.value().value.get_value() == 1000000);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-small-positive-decimal") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"0.000000000000000001px");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 22);
        CHECK(parsed.value().value.get_value() == 1e-18);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-rounded-maximum") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"999999.999999999999999999999px");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 30);
        CHECK(parsed.value().value.get_value() == 1000000);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-unrecognized-suffix-prefix") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"12e3");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 2);
        CHECK(parsed.value().value.get_value() == 12);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-reject-empty") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"").has_value());
    }

    TEST_CASE("parse-reject-negative") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"-1px").has_value());
    }

    TEST_CASE("parse-reject-positive-sign") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"+1px").has_value());
    }

    TEST_CASE("parse-reject-leading-space") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8" 1px").has_value());
    }

    TEST_CASE("parse-reject-leading-dot") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8".5em").has_value());
    }

    TEST_CASE("parse-reject-trailing-dot") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"1.px").has_value());
    }

    TEST_CASE("parse-reject-incomplete-px") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"1p").has_value());
    }

    TEST_CASE("parse-reject-invalid-px") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"1pt").has_value());
    }

    TEST_CASE("parse-reject-nan") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"NaN").has_value());
    }

    TEST_CASE("parse-reject-infinity") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"inf").has_value());
    }

    TEST_CASE("parse-reject-above-maximum") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(u8"1000001").has_value());
    }

    TEST_CASE("parse-tiny-positive-decimal") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"0.0000000000000000001em");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 23);
        CHECK(parsed.value().value.get_value() == 1e-19);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::em);
    }

    TEST_CASE("parse-tiny-decimal-rounding-up") {
        auto const parsed = ::pltxt2htm::FontSize::try_parse(u8"0.00000000000000000099999999999999999999%");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == 41);
        CHECK(parsed.value().value.get_value() == 1e-18);
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::percent);
    }

    TEST_CASE("parse-smallest-positive-subnormal") {
        auto const& input =
            u8"0.000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"000005px";
        auto const parsed = ::pltxt2htm::FontSize::try_parse(input);
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().end == sizeof(input) / sizeof(char8_t) - 1);
        CHECK(parsed.value().value.get_value() == ::std::numeric_limits<double>::denorm_min());
        CHECK(parsed.value().value.get_unit() == ::pltxt2htm::Unit::px);
    }

    TEST_CASE("parse-reject-nonzero-rounding-to-zero") {
        CHECK_FALSE(::pltxt2htm::FontSize::try_parse(
                        u8"0.000000000000000000000000000000000000000000000000000000000000000000000000000000"
                        u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
                        u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
                        u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
                        u8"000001px")
                        .has_value());
    }

    TEST_CASE("parse-constexpr") {
        constexpr auto parsed = ::pltxt2htm::FontSize::try_parse(u8"12.5em;");
        static_assert(parsed.has_value());
        static_assert(parsed.value().end == 6);
        static_assert(parsed.value().value == ::pltxt2htm::FontSize{12.5, ::pltxt2htm::Unit::em});
        static_assert(::pltxt2htm::FontSize::try_parse(u8"1000001px").has_value() == false);
        static_assert(::pltxt2htm::FontSize::try_parse(u8"0em").value().value.get_value() == 0);
        static_assert(::pltxt2htm::FontSize::try_parse(u8"0.0000000000000000001").value().value.get_value() == 1e-19);
    }

    TEST_CASE("constexpr-evaluation") {
        using ::pltxt2htm::FontSize;
        using ::pltxt2htm::Unit;

        constexpr auto font_size = FontSize::try_init(12.5, Unit::px);
        static_assert(font_size.has_value());
        static_assert(font_size.value().get_value() == 12.5);
        static_assert(font_size.value().get_unit() == Unit::px);
        static_assert(FontSize::try_init(FontSize::max_value + 1, Unit::px).has_value() == false);
    }
}
