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
    }

    TEST_CASE("append explicit units without replacing existing text") {
        using ::pltxt2htm::MarginValue;
        using ::pltxt2htm::Unit;
        auto result = ::pltxt2htm::container::U8String{u8"margin:"};
        MarginValue{0}.append_to(result);
        CHECK(result == u8"margin:0px");
        result.push_back(u8' ');
        MarginValue{12, Unit::px}.append_to(result);
        CHECK(result == u8"margin:0px 12px");
        result.push_back(u8' ');
        MarginValue{2, Unit::em}.append_to(result);
        CHECK(result == u8"margin:0px 12px 2em");
        result.push_back(u8' ');
        MarginValue{30, Unit::percent}.append_to(result);
        CHECK(result == u8"margin:0px 12px 2em 30%");
    }

    TEST_CASE("both node kinds preserve asymmetric margins") {
        using ::pltxt2htm::Unit;
        using Side = ::pltxt2htm::MarginValue;
        constexpr auto left = Side{0, Unit::em};
        constexpr auto right = Side{12, Unit::percent};
        auto const div = ::pltxt2htm::HtmlDiv{::pltxt2htm::Ast{}, left, right};
        auto const unity = ::pltxt2htm::UnityMargin{::pltxt2htm::Ast{}, left, right};
        CHECK(div.get_left().value() == left);
        CHECK(div.get_right().value() == right);
        CHECK(unity.get_left().value() == left);
        CHECK(unity.get_right().value() == right);
    }
}
