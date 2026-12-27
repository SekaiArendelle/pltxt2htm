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
        using ::pltxt2htm::Unit;
        using Side = ::pltxt2htm::ValueWithUnit<::std::size_t>;
        constexpr auto left = Side{.value = 0, .unit = Unit::em};
        constexpr auto right = Side{.value = 12, .unit = Unit::percent};
        auto const div = ::pltxt2htm::HtmlDiv{::pltxt2htm::Ast{}, left, right};
        auto const unity = ::pltxt2htm::UnityMargin{::pltxt2htm::Ast{}, left, right};
        CHECK(div.get_left().value() == left);
        CHECK(div.get_right().value() == right);
        CHECK(unity.get_left().value() == left);
        CHECK(unity.get_right().value() == right);
    }
}
