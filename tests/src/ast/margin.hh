#pragma once

#include <doctest_config.hh>
#include <pltxt2htm/ast/margin.hh>
#include <pltxt2htm/ast/ast.hh>

TEST_SUITE("margin") {
    TEST_CASE("parse a single side and leave the tag delimiter") {
        using ::pltxt2htm::MarginValue;
        using ::pltxt2htm::Unit;
        static_assert(MarginValue::try_parse(u8"0").value().value == MarginValue{0, Unit::px});
        static_assert(MarginValue::try_parse(u8"12px;").value().end == 4);
        static_assert(MarginValue::try_parse(u8"12px").value().value == MarginValue{12});
        static_assert(MarginValue::try_parse(u8"2em>").value().value == MarginValue{2, Unit::em});
        static_assert(MarginValue::try_parse(u8"30% ").value().value == MarginValue{30, Unit::percent});
        CHECK_FALSE(MarginValue::try_parse(u8"-1").has_value());
        CHECK_FALSE(MarginValue::try_parse(u8"1p").has_value());
        CHECK_FALSE(MarginValue::try_parse(u8"18446744073709551616px").has_value());
        CHECK_FALSE(MarginValue::try_init(1, static_cast<Unit>(4)).has_value());
    }

    TEST_CASE("both node kinds preserve asymmetric margins") {
        using ::pltxt2htm::MarginValue;
        using ::pltxt2htm::Unit;
        constexpr auto left = MarginValue{0, Unit::em};
        constexpr auto right = MarginValue{12, Unit::percent};
        constexpr auto margins = ::pltxt2htm::Margin{left, right};
        static_assert(margins.get_left().value() == left);
        static_assert(margins.get_right().value() == right);
        static_assert(margins != ::pltxt2htm::Margin{::pltxt2htm::container::nullopt, right});
        auto const div = ::pltxt2htm::HtmlDiv{::pltxt2htm::Ast{}, margins};
        auto const unity = ::pltxt2htm::UnityMargin{::pltxt2htm::Ast{}, margins};
        CHECK(div.get_margin() == margins);
        CHECK(unity.get_margin() == margins);
    }
}
