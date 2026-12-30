#pragma once

#include <limits>
#include <type_traits>
#include <doctest_config.hh>
#include <pltxt2htm/ast/voffset_value.hh>
#include <pltxt2htm/ast/ast.hh>

TEST_SUITE("voffset_value") {
    TEST_CASE("unit domain and accessors") {
        using ::pltxt2htm::VoffsetUnit;
        using ::pltxt2htm::VoffsetValue;
        static_assert(VoffsetValue::is_supported_unit(VoffsetUnit::px));
        static_assert(VoffsetValue::is_supported_unit(VoffsetUnit::em));
        static_assert(::std::is_constructible_v<VoffsetValue, ::std::ptrdiff_t, ::pltxt2htm::Unit> == false);
        static_assert(::std::is_same_v<decltype(VoffsetValue{5}.get_unit()), VoffsetUnit>);
        static_assert(VoffsetValue::try_init(5, static_cast<VoffsetUnit>(2)).has_value() == false);
        static_assert(VoffsetValue::try_init(-5, VoffsetUnit::em).value() == VoffsetValue{-5, VoffsetUnit::em});
        static_assert(VoffsetValue{5}.get_value() == 5);
        static_assert(VoffsetValue{5}.get_unit() == VoffsetUnit::px);
        static_assert(VoffsetValue{5} != VoffsetValue{5, VoffsetUnit::em});
        static_assert(VoffsetValue{5} != VoffsetValue{-5});
        CHECK(VoffsetValue::try_init(0).value() == VoffsetValue{0});
        CHECK(VoffsetValue::try_init(0, VoffsetUnit::em).value() == VoffsetValue{0, VoffsetUnit::em});
    }

    TEST_CASE("parse signed prefixes and leave delimiters") {
        using ::pltxt2htm::VoffsetUnit;
        using ::pltxt2htm::VoffsetValue;
        static_assert(VoffsetValue::try_parse(u8"5>").value().value == VoffsetValue{5});
        static_assert(VoffsetValue::try_parse(u8"5>").value().end == 1);
        static_assert(VoffsetValue::try_parse(u8"-05px;").value().value == VoffsetValue{-5});
        static_assert(VoffsetValue::try_parse(u8"-05px;").value().end == 5);
        static_assert(VoffsetValue::try_parse(u8"5em ").value().value == VoffsetValue{5, VoffsetUnit::em});
        static_assert(VoffsetValue::try_parse(u8"5em ").value().end == 3);
        static_assert(VoffsetValue::try_parse(u8"-5em\"").value().value == VoffsetValue{-5, VoffsetUnit::em});

        ::pltxt2htm::container::U8StringView const inputs[]{u8"12rem", u8"12ex", u8"12e", u8"12EM"};
        for (auto const input : inputs) {
            CAPTURE(input);
            auto const parsed = VoffsetValue::try_parse(input);
            REQUIRE(parsed.has_value());
            CHECK(parsed.value().end == 2);
            CHECK(parsed.value().value == VoffsetValue{12});
        }
        CHECK(VoffsetValue::try_parse(u8"12pxfoo").value().end == 4);
        CHECK(VoffsetValue::try_parse(u8"12emfoo").value().end == 4);
    }

    TEST_CASE("reject zero percent malformed input and overflow") {
        using ::pltxt2htm::VoffsetValue;
        ::pltxt2htm::container::U8StringView const inputs[]{u8"",
                                                            u8"-",
                                                            u8"+5",
                                                            u8" 5",
                                                            u8"px",
                                                            u8"0",
                                                            u8"00",
                                                            u8"-0",
                                                            u8"0px",
                                                            u8"-00em",
                                                            u8"5%",
                                                            u8"-5%",
                                                            u8"5p",
                                                            u8"5pt",
                                                            u8"999999999999999999999999",
                                                            u8"-999999999999999999999999"};
        for (auto const input : inputs) {
            CAPTURE(input);
            CHECK_FALSE(VoffsetValue::try_parse(input).has_value());
        }
        static_assert(VoffsetValue::try_parse(u8"0").has_value() == false);
        static_assert(VoffsetValue::try_parse(u8"5%").has_value() == false);
    }

    TEST_CASE("append explicit units without replacing existing text") {
        using ::pltxt2htm::VoffsetUnit;
        using ::pltxt2htm::VoffsetValue;
        auto result = ::pltxt2htm::container::U8String{u8"offset:"};
        VoffsetValue{0}.append_to(result);
        CHECK(result == u8"offset:0px");
        result.push_back(u8' ');
        VoffsetValue{-5}.append_to(result);
        CHECK(result == u8"offset:0px -5px");
        result.push_back(u8' ');
        VoffsetValue{5, VoffsetUnit::em}.append_to(result);
        result.push_back(u8' ');
        VoffsetValue{-5, VoffsetUnit::em}.append_to(result);
        CHECK(result == u8"offset:0px -5px 5em -5em");
    }

    TEST_CASE("signed integer boundaries roundtrip in both units") {
        using ::pltxt2htm::VoffsetUnit;
        using ::pltxt2htm::VoffsetValue;
        ::std::ptrdiff_t constexpr values[]{::std::numeric_limits<::std::ptrdiff_t>::min(),
                                            ::std::numeric_limits<::std::ptrdiff_t>::max()};
        VoffsetUnit constexpr units[]{VoffsetUnit::px, VoffsetUnit::em};
        for (auto const value : values) {
            for (auto const unit : units) {
                auto const offset = VoffsetValue::try_init(value, unit);
                REQUIRE(offset.has_value());
                auto text = ::pltxt2htm::container::U8String{};
                offset.value().append_to(text);
                auto const parsed = VoffsetValue::try_parse(text);
                REQUIRE(parsed.has_value());
                CHECK(parsed.value().end == text.size());
                CHECK(parsed.value().value == offset.value());
            }
        }
    }

    TEST_CASE("nodes preserve the offset including manually constructed zero") {
        using ::pltxt2htm::VoffsetUnit;
        using ::pltxt2htm::VoffsetValue;
        auto const offset = VoffsetValue{-5, VoffsetUnit::em};
        auto const node = ::pltxt2htm::UnityVoffset{::pltxt2htm::Ast{}, offset};
        CHECK(node.get_value() == offset);
        auto const zero = ::pltxt2htm::UnityVoffset{::pltxt2htm::Ast{}, VoffsetValue{0}};
        CHECK(zero.get_value() == VoffsetValue{0});
        auto const zero_em = ::pltxt2htm::UnityVoffset{::pltxt2htm::Ast{}, VoffsetValue{0, VoffsetUnit::em}};
        CHECK(zero_em.get_value() == VoffsetValue{0, VoffsetUnit::em});
    }
}
