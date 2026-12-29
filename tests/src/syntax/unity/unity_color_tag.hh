#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("unity_color_tag") {
    TEST_CASE("case-insensitive-tag") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<cOLOr=red>text</color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("extra-spaces") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=#66CcFf      >text</color   >");
        auto const& answer = u8"<span style=\"color:#66CCFF;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("newline-in-content") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8R"(
<color=#66CcFf>te
 xt</color>
)");
        auto const& answer = u8"<br><span style=\"color:#66CCFF;\">te<br>&nbsp;xt</span><br>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-color-flattened") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red><Color=red>text</color></color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("inner-color-wins") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red><Color=#66CcFf>text</color></color>");
        auto const& answer = u8"<span style=\"color:#66CCFF;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-color-text") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>text<Color=red>text</color></color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">texttext</span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-color-split") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>t<Color=red>ex</color>t</color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("different-color-nested") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>text<Color=#66ccff>text</color></color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text<span style=\"color:#66CCFF;\">text</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-no-content") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test<Color=#66CcFf>");
        auto const& answer = u8"test";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-tag-auto-closed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test<Color=#66CcFf>text");
        auto const& answer = u8"test<span style=\"color:#66CCFF;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("malformed-tag-literal") {
        // test invalid tag
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test<Color=#66CcFf  $");
        auto const& answer = u8"test&lt;Color=#66CcFf&nbsp;&nbsp;$";
        CHECK(html == answer);
    }

    TEST_CASE("incomplete-tag-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=");
        auto const& answer = u8"&lt;color=";
        CHECK(html == answer);
    }

    TEST_CASE("unterminated-close-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>test</color");
        auto const& answer = u8"<span style=\"color:#FF0000;\">test&lt;/color</span>";
        CHECK(html == answer);
    }

    TEST_CASE("empty-element-dropped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"t<color=red></color>t");
        auto const& answer = u8"tt";
        CHECK(html == answer);
    }

    TEST_CASE("invalid-value-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=$>test");
        auto const& answer = u8"&lt;color=$&gt;test";
        CHECK(html == answer);
    }

    TEST_CASE("mismatched-close-still-renders") {
        // https://github.com/SekaiArendelle/pltxt2htm/issues/20
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>test</a>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">test</span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-a-tag-wins") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red><a>test</a></color>");
        auto const& answer = u8"<span style=\"color:#0000AA;\">test</span>";
        CHECK(html == answer);
    }

    TEST_CASE("invalid-hex-length") {
        // invalid hex length should be rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=#12345>test</color>");
        auto const& answer = u8"&lt;color=#12345&gt;test&lt;/color&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("hex-lengths-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<color=#123>a</color><color=#1234>b</color><color=#12345678>c</color>");
        auto const& answer =
            u8"<span style=\"color:#112233;\">a</span><span style=\"color:#11223344;\">b</span><span "
            u8"style=\"color:#12345678;\">c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("trailing-dollars-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red$>test</color>");
        auto const& answer = u8"&lt;color=red$&gt;test&lt;/color&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("style-injection-rejected") {
        // block style injection / XSS payload in color value
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red;background:urljavascriptalert1>test</color>");
        auto const& answer = u8"&lt;color=red;background:urljavascriptalert1&gt;test&lt;/color&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("nested-italic") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red><i>test</i></color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\"><em>test</em></span>";
        CHECK(html == answer);
    }

    TEST_CASE("named-color-works-in-both-backends") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=darkseagreen>text</color>");
        auto unity = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<color=darkseagreen>text</color>");
        CHECK(html == u8"<span style=\"color:#8FBC8F;\">text</span>");
        CHECK(unity == u8"<color=#8FBC8F>text</color>");
    }

    TEST_CASE("unknown-named-color-is-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=unknown>text</color>");
        CHECK(html == u8"&lt;color=unknown&gt;text&lt;/color&gt;");
    }

    TEST_CASE("equal-colors-with-different-spellings-flatten") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>a<color=#FF0000>b</color>c</color>");
        CHECK(html == u8"<span style=\"color:#FF0000;\">abc</span>");
    }

    TEST_CASE("hex-alpha-is-preserved-in-unity-output") {
        auto unity = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<color=#1234>a</color><color=#12345678>b</color>");
        CHECK(unity == u8"<color=#11223344>a</color><color=#12345678>b</color>");
    }

    TEST_CASE("plunity-uses-hex-colors") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<color=red>text</color>");
        auto const& answer = u8"<color=#FF0000>text</color>";
        CHECK(html == answer);
    }
}
