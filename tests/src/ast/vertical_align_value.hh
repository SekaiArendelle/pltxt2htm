#pragma once

#include <pltxt2htm/ast/vertical_align_value.hh>
#include <limits>
#include <doctest_config.hh>

TEST_SUITE("vertical_align_value") {
    using ::pltxt2htm::Unit;
    using ::pltxt2htm::VerticalAlignKeyword;
    using ::pltxt2htm::VerticalAlignKind;
    using ::pltxt2htm::VerticalAlignValue;
    using Length = ::pltxt2htm::ValueWithUnit<::std::ptrdiff_t>;

    TEST_CASE("all keywords parse and append their CSS spelling") {
        struct KeywordCase {
            VerticalAlignKeyword keyword;
            ::pltxt2htm::container::U8StringView spelling;
        };

        constexpr KeywordCase cases[]{
            {VerticalAlignKeyword::baseline, u8"baseline"},
            {VerticalAlignKeyword::sub, u8"sub"},
            {VerticalAlignKeyword::super, u8"super"},
            {VerticalAlignKeyword::text_top, u8"text-top"},
            {VerticalAlignKeyword::text_bottom, u8"text-bottom"},
            {VerticalAlignKeyword::middle, u8"middle"},
            {VerticalAlignKeyword::top, u8"top"},
            {VerticalAlignKeyword::bottom, u8"bottom"},
        };
        for (auto const& entry : cases) {
            CAPTURE(entry.spelling);
            auto input = ::pltxt2htm::container::U8String{entry.spelling};
            input.push_back(u8';');
            auto const parsed = VerticalAlignValue::try_parse(input);
            REQUIRE(parsed.has_value());
            CHECK(parsed.value().end == entry.spelling.size());
            CHECK(parsed.value().value.get_kind() == VerticalAlignKind::keyword);
            CHECK(parsed.value().value.get_keyword() == entry.keyword);
            CHECK(parsed.value().value == VerticalAlignValue{entry.keyword});
            auto result = ::pltxt2htm::container::U8String{u8"vertical-align:"};
            parsed.value().value.append_css_to(result);
            auto expected = ::pltxt2htm::container::U8String{u8"vertical-align:"};
            expected.append(entry.spelling);
            CHECK(result == expected);
        }
        static_assert(VerticalAlignValue::try_parse(u8"super\"").value().value ==
                      VerticalAlignValue{VerticalAlignKeyword::super});
        static_assert(VerticalAlignValue::try_parse(u8"text-bottom ").value().end == 11);
    }

    TEST_CASE("signed lengths parse and append explicit units") {
        struct LengthCase {
            ::pltxt2htm::container::U8StringView input;
            ::std::size_t end;
            Length length;
            ::pltxt2htm::container::U8StringView output;
        };

        constexpr LengthCase cases[]{
            {u8"5;", 1, {5, Unit::px}, u8"5px"},         {u8"-005px\"", 6, {-5, Unit::px}, u8"-5px"},
            {u8"20% ", 3, {20, Unit::percent}, u8"20%"}, {u8"-20%;", 4, {-20, Unit::percent}, u8"-20%"},
            {u8"10em;", 4, {10, Unit::em}, u8"10em"},    {u8"-10em;", 5, {-10, Unit::em}, u8"-10em"},
        };
        for (auto const& entry : cases) {
            CAPTURE(entry.input);
            auto const parsed = VerticalAlignValue::try_parse(entry.input);
            REQUIRE(parsed.has_value());
            CHECK(parsed.value().end == entry.end);
            CHECK(parsed.value().value.get_kind() == VerticalAlignKind::length);
            CHECK(parsed.value().value.get_length() == entry.length);
            CHECK(parsed.value().value == VerticalAlignValue{entry.length});
            auto result = ::pltxt2htm::container::U8String{};
            parsed.value().value.append_css_to(result);
            CHECK(result == entry.output);
        }
        static_assert(VerticalAlignValue::try_parse(u8"-5em;").value().value ==
                      VerticalAlignValue{Length{-5, Unit::em}});
        static_assert(VerticalAlignValue::try_parse(u8"-5em;").value().end == 4);
    }

    TEST_CASE("reject malformed values keyword continuations zero and overflow") {
        ::pltxt2htm::container::U8StringView constexpr inputs[]{u8"",
                                                                u8"-",
                                                                u8"+5",
                                                                u8" 5",
                                                                u8"px",
                                                                u8"SUPER",
                                                                u8"unknown",
                                                                u8"superx",
                                                                u8"superX",
                                                                u8"sub2",
                                                                u8"text-top1",
                                                                u8"baselineX",
                                                                u8"0",
                                                                u8"00",
                                                                u8"-0",
                                                                u8"0px",
                                                                u8"-00em",
                                                                u8"0%",
                                                                u8"5p",
                                                                u8"5pt",
                                                                u8"999999999999999999999999",
                                                                u8"-999999999999999999999999"};
        for (auto const input : inputs) {
            CAPTURE(input);
            CHECK_FALSE(VerticalAlignValue::try_parse(input).has_value());
        }
        static_assert(VerticalAlignValue::try_parse(u8"sub2").has_value() == false);
        static_assert(VerticalAlignValue::try_parse(u8"0em").has_value() == false);
    }

    TEST_CASE("leave other suffixes for the enclosing grammar") {
        ::pltxt2htm::container::U8StringView constexpr numeric_inputs[]{u8"12rem", u8"12ex", u8"12e", u8"12PX",
                                                                        u8"12.5",  u8"12;",  u8"12>"};
        for (auto const input : numeric_inputs) {
            CAPTURE(input);
            auto const parsed = VerticalAlignValue::try_parse(input);
            REQUIRE(parsed.has_value());
            CHECK(parsed.value().end == 2);
            CHECK(parsed.value().value == VerticalAlignValue{Length{12, Unit::px}});
        }
        CHECK(VerticalAlignValue::try_parse(u8"12pxfoo").value().end == 4);
        CHECK(VerticalAlignValue::try_parse(u8"12emfoo").value().end == 4);
        CHECK(VerticalAlignValue::try_parse(u8"12%%").value().end == 3);
        CHECK(VerticalAlignValue::try_parse(u8"super-extra").value().end == 5);
        CHECK(VerticalAlignValue::try_parse(u8"super_").value().end == 5);
    }

    TEST_CASE("manual zero lengths retain their units") {
        constexpr Unit units[]{Unit::px, Unit::percent, Unit::em};
        ::pltxt2htm::container::U8StringView constexpr outputs[]{u8"0px", u8"0%", u8"0em"};
        for (::std::size_t index{}; index < 3; ++index) {
            auto const value = VerticalAlignValue{Length{0, units[index]}};
            CHECK(value.get_length() == Length{0, units[index]});
            auto result = ::pltxt2htm::container::U8String{};
            value.append_css_to(result);
            CHECK(result == outputs[index]);
            CHECK_FALSE(VerticalAlignValue::try_parse(result).has_value());
        }
        CHECK(VerticalAlignValue{Length{0, Unit::px}} != VerticalAlignValue{VerticalAlignKeyword::baseline});
        CHECK(VerticalAlignValue{Length{0, Unit::px}} != VerticalAlignValue{Length{0, Unit::em}});
    }

    TEST_CASE("signed integer boundaries roundtrip in every unit") {
        ::std::ptrdiff_t constexpr values[]{::std::numeric_limits<::std::ptrdiff_t>::min(),
                                            ::std::numeric_limits<::std::ptrdiff_t>::max()};
        Unit constexpr units[]{Unit::px, Unit::percent, Unit::em};
        for (auto const value : values) {
            for (auto const unit : units) {
                auto const expected = VerticalAlignValue{Length{value, unit}};
                auto text = ::pltxt2htm::container::U8String{};
                expected.append_css_to(text);
                auto const parsed = VerticalAlignValue::try_parse(text);
                REQUIRE(parsed.has_value());
                CHECK(parsed.value().end == text.size());
                CHECK(parsed.value().value == expected);
            }
        }
    }
}
