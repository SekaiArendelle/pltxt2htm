#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("pl_icofont") {
    TEST_CASE("embedded-adjacent-and-mixed-colons") {
        auto const& source = u8"abc:heart::star\uFF1A\uFF1Aaddress-book:xyz";
        auto const& expected = u8"abc\uEF45\uF000\uEEA1xyz";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(source) == expected);
        CHECK(::pltxt2htm_test::inline_pltxt4unittest(source) == expected);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(source) == expected);
    }

    TEST_CASE("colored-glyphs") {
        auto const& source = u8"\uFF1Aheart,#FF0000\uFF1A";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(source) == u8"<span style=\"color:#FF0000;\">\uEF45</span>");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(source) == u8"<color=#FF0000>\uEF45</color>");
        CHECK(::pltxt2htm_test::inline_pltxt4unittest(u8":star,red:") ==
              u8"<span style=\"color:#FF0000;\">\uF000</span>");
    }

    TEST_CASE("name-and-length-boundaries") {
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8":2checkout::zipped:") == u8"\uECBD\uF02E");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8":close-line-squared-alt,#FF0000:") ==
              u8"<color=#FF0000>\uEEDF</color>");
        constexpr ::pltxt2htm::container::U8StringView literals[]{u8":Heart:",
                                                                  u8":no-such-icon:",
                                                                  u8":heart,:",
                                                                  u8":heart,redx:",
                                                                  u8":star,red,blue:",
                                                                  u8":heart",
                                                                  u8":close-line-squared-alt,#FF0000FF:"};
        for (auto source : literals) {
            CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(source) == source);
        }
    }

    TEST_CASE("non-overlapping-matches") {
        CHECK(::pltxt2htm_test::pltxt2common_htmld(u8":unknown:heart:") == u8":unknown:heart:");
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8":unknown::heart:") == u8":unknown:\uEF45");
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"see:https://example.com") ==
              u8"see:<a href=\"https://example.com\">https://example.com</a>");
    }

    TEST_CASE("literal-contexts") {
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"\\:heart:") == u8":heart:");
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"`:heart:`") == u8"<code>:heart:</code>");
    }
}
