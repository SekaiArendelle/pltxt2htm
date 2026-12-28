#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("pl_macro") {
    TEST_CASE("project-macro") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test{Project}test");
        auto const& answer = u8"test$PROJECTtest";
        CHECK(html == answer);
    }

    TEST_CASE("visitor-macro") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test{Visitor}test");
        auto const& answer = u8"test$VISITORtest";
        CHECK(html == answer);
    }

    TEST_CASE("author-macro") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test{Author}test");
        auto const& answer = u8"test$AUTHORtest";
        CHECK(html == answer);
    }

    TEST_CASE("coauthors-macro") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test{CoAuthors}test");
        auto const& answer = u8"test$CO_AUTHORStest";
        CHECK(html == answer);
    }

    TEST_CASE("apostrophe-escaping") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"{Project}", u8"localhost", u8"'", u8"", u8"", u8"");
        auto const& answer = u8"&apos;";
        CHECK(html == answer);
    }

    TEST_CASE("macro-values-roundtrip") {
        using ::pltxt2htm::container::U8String;
        using ::pltxt2htm::container::U8StringView;

        constexpr U8StringView macros[]{u8"{Project}", u8"{Visitor}", u8"{Author}", u8"{CoAuthors}"};

        struct ValueCase {
            U8StringView semantic;
            U8StringView html;
        };

        constexpr ValueCase values[]{
            {u8"", u8""},
            {u8"a b", u8"a&nbsp;b"},
            {u8" a  b ", u8"&nbsp;a&nbsp;&nbsp;b&nbsp;"},
            {u8"a\u00A0b", u8"a&nbsp;b"},
            {u8" a\u00A0 b ", u8"&nbsp;a&nbsp;&nbsp;b&nbsp;"},
            {u8"a&b\"'<>c", u8"a&amp;b&quot;&apos;&lt;&gt;c"},
            {u8"a&nbsp;b", u8"a&amp;nbsp;b"},
            {u8"a&#32;b", u8"a&amp;#32;b"},
            {u8"a&#xA0;b", u8"a&amp;#xA0;b"},
            {u8"a&amp;nbsp;b", u8"a&amp;amp;nbsp;b"},
            {u8"\u4E2D \U0001F600", u8"\u4E2D&nbsp;\U0001F600"},
        };

        for (::std::size_t macro_index{}; macro_index < 4; ++macro_index) {
            auto const macro = macros[macro_index];
            for (auto const& value : values) {
                CAPTURE(macro);
                CAPTURE(value.semantic);

                U8StringView parameters[]{u8"unused-project", u8"unused-visitor", u8"unused-author",
                                          u8"unused-coauthors"};
                parameters[macro_index] = value.semantic;

                U8String source{u8"before"};
                source.append(macro);
                source.append(u8"after");
                U8String expected{u8"before"};
                expected.append(value.html);
                expected.append(u8"after");

                CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(source, u8"localhost:5173", parameters[0], parameters[1],
                                                             parameters[2], parameters[3]) == expected);
                auto const first_pass = ::pltxt2htm_test::pltxt2roundtrip_htmld(
                    source, u8"localhost:5173", parameters[0], parameters[1], parameters[2], parameters[3]);
                CHECK(first_pass == expected);
                CHECK(::pltxt2htm_test::pltxt4htmlunittest(first_pass) == first_pass);

                U8String expected_unity{u8"before"};
                expected_unity.append(value.semantic);
                expected_unity.append(u8"after");
                CHECK(::pltxt2htm_test::pltxt2plunity_introduction(source, parameters[0], parameters[1], parameters[2],
                                                                   parameters[3]) == expected_unity);
            }
        }
    }

    TEST_CASE("all-macros-mixed") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"{Project}{Visitor}{Author}{CoAuthors}", u8"project",
                                                                 u8"visitor", u8"author", u8"coauthors");
        auto const& answer = u8"projectvisitorauthorcoauthors";
        CHECK(html == answer);
    }

    TEST_CASE("project-placeholder-escaped") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"{project}", u8"localhost:5173", u8"<img src=x onerror=alert(1)>",
                                                   u8"visitor", u8"author", u8"coauthors");
        auto const& answer = u8"&lt;img&nbsp;src=x&nbsp;onerror=alert(1)&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("author-placeholders-escaped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"{visitor}{author}{coauthors}", u8"localhost:5173", u8"project", u8"<svg/onload=alert(2)>",
            u8"<script>alert(3)</script>", u8"<iframe src=javascript:alert(4)></iframe>");
        auto const& answer =
            u8"&lt;svg/onload=alert(2)&gt;&lt;script&gt;alert(3)&lt;/script&gt;&lt;iframe&nbsp;"
            u8"src=javascript:alert(4)&gt;&lt;/iframe&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("all-placeholders-escaped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"{project}{visitor}{author}{coauthors}", u8"localhost:5173", u8"<svg/onload=alert(1)>",
            u8"<img src=x onerror=alert(2)>", u8"<script>alert(3)</script>", u8"<a href=javascript:alert(4)>x</a>");
        auto const& answer =
            u8"&lt;svg/onload=alert(1)&gt;&lt;img&nbsp;src=x&nbsp;onerror=alert(2)&gt;&lt;script&gt;alert(3)&lt;/"
            u8"script&gt;&lt;a&nbsp;"
            u8"href=javascript:alert(4)&gt;x&lt;/a&gt;";
        CHECK(html == answer);
    }
}
