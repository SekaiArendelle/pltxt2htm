#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("html_span_tag") {
    TEST_CASE("color-style-conversion") {
        auto const& pltext = u8"<span style=\"color:red\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<color=#FF0000>text</color>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("alpha-hex-normalizes-and-survives-both-backends") {
        auto const& pltext = u8"<span style=\"color:#1234\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"color:#11223344;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<color=#11223344>text</color>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("font-size-px-richtext") {
        auto const& pltext = u8"<span style=\"font-size:20px\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"font-size:20px;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<size=40>text</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("plunity-font-size-px-saturates-at-font-size-max") {
        // plunity <size> counts two scale units per CSS px, so doubling must stay within
        // FontSize::max_value (1000000); larger px sizes saturate at the maximum.
        auto plunity_richtext =
            ::pltxt2htm_test::pltxt2plunity_introduction(u8"<span style=\"font-size:500000px\">text</span>");
        auto const& plunity_richtext_answer = u8"<size=1000000>text</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);

        plunity_richtext =
            ::pltxt2htm_test::pltxt2plunity_introduction(u8"<span style=\"font-size:1000000px\">text</span>");
        CHECK(plunity_richtext == plunity_richtext_answer);

        // Above the domain maximum the whole tag stays literal text.
        auto const html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:1000001px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:1000001px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-font-size-px-below-saturation-threshold") {
        auto const plunity_richtext =
            ::pltxt2htm_test::pltxt2plunity_introduction(u8"<span style=\"font-size:499999.5px\">text</span>");
        auto const& answer = u8"<size=999999>text</size>";
        CHECK(plunity_richtext == answer);
    }

    TEST_CASE("plunity-font-size-px-above-saturation-threshold") {
        auto const plunity_richtext =
            ::pltxt2htm_test::pltxt2plunity_introduction(u8"<span style=\"font-size:500000.5px\">text</span>");
        auto const& answer = u8"<size=1000000>text</size>";
        CHECK(plunity_richtext == answer);
    }

    TEST_CASE("combined-color-font-size") {
        auto const& pltext = u8"<span style=\"color:blue;font-size:16px\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"color:#0000FF;font-size:16px;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<color=#0000FF><size=32>text</size></color>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("style-whitespace-normalize") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\" ; color \t : \t red \t ; ; font-size : 20px ; \">text</span>");
        auto const& answer = u8"<span style=\"color:#FF0000;font-size:20px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("uppercase-style-attr-rejected") {
        // uppercase STYLE attribute is rejected (only lowercase "style" is allowed)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span STYLE=\"color:red\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;STYLE=&quot;color:red&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("uppercase-color-property-rejected") {
        // uppercase COLOR property is rejected (only lowercase "color" is allowed)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"COLOR:red\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;COLOR:red&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("tag-internal-whitespace") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span  style=\"color:red\"  >text</span  >");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("important-flag-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:red !important\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;color:red&nbsp;!important&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("hex-color-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:#FF0000\">text</span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unitless-font-size-px") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:20\">text</span>");
        auto const& answer = u8"<span style=\"font-size:20px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("trailing-semicolon-normalized") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:red;\">text</span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("class-attribute-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span class=\"foo\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;class=&quot;foo&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("unsupported-background-property") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"background:red\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;background:red&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("invalid-hex-color") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:#GGG\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;color:#GGG&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("em-unit-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:1em\">text</span>");
        auto const& answer = u8"<span style=\"font-size:1em;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("duplicate-color-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:red;color:blue\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;color:red;color:blue&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("duplicate-font-size-rejected") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:20px;font-size:30px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:20px;font-size:30px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("percent-font-size-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:80%\">text</span>");
        auto const& answer = u8"<span style=\"font-size:80%;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("color-with-percent-size") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:blue;font-size:80%\">text</span>");
        auto const& answer = u8"<span style=\"color:#0000FF;font-size:80%;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("mixed-unit-duplicate-size") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:80%;font-size:30px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:80%;font-size:30px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("styled-empty-tag-removed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"t<span style=\"color:red\"></span>t");
        auto const& answer = u8"tt";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-color-flatten") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red\"><span style=\"color:red\">text</span></span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("same-color-siblings-merge") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red\">a<span style=\"color:red\">b</span>c</span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">abc</span>";
        CHECK(html == answer);
    }

    TEST_CASE("inner-color-wins") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red\"><span style=\"color:blue\">text</span></span>");
        auto const& answer = u8"<span style=\"color:#0000FF;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-distinct-colors") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red\">a<span style=\"color:blue\">b</span></span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">a<span style=\"color:#0000FF;\">b</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("strong-preserves-inner-color") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<strong><span style=\"color:red\">text</span></strong>");
        auto const& answer = u8"<strong><span style=\"color:#FF0000;\">text</span></strong>";
        CHECK(html == answer);
    }

    TEST_CASE("anchor-without-url-dropped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<a><span style=\"color:red\">text</span></a>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("outer-color-fully-overridden") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=green><span style=\"color:red\">text</span></color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("matching-color-flattens") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>a<span style=\"color:red\">b</span>c</color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">abc</span>";
        CHECK(html == answer);
    }

    TEST_CASE("anchor-absorbed-into-color") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:#0000AA;\">a<a>b</a>c</span>");
        auto const& answer = u8"<span style=\"color:#0000AA;\">abc</span>";
        CHECK(html == answer);
    }

    TEST_CASE("anchor-color-merges-inner") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<a>a<span style=\"color:#0000AA;\">b</span>c</a>");
        auto const& answer = u8"<span style=\"color:#0000AA;\">abc</span>";
        CHECK(html == answer);
    }

    TEST_CASE("anchor-outer-inner-differ") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<a>a<span style=\"color:red;\">b</span>c</a>");
        auto const& answer = u8"<span style=\"color:#0000AA;\">a<span style=\"color:#FF0000;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("anchor-color-overrides-wrap") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:red\"><a>text</a></span>");
        auto const& answer = u8"<span style=\"color:#0000AA;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("inner-color-overrides-outer") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:red\"><color=blue>text</color></span>");
        auto const& answer = u8"<span style=\"color:#0000FF;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("matched-font-size-flatten") {
        // font-size matched nesting: should flatten
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:20px\"><span style=\"font-size:20px\">text</span></span>");
        auto const& answer = u8"<span style=\"font-size:20px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("matched-combined-style-flatten") {
        // color+font-size matched nesting: should flatten
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red;font-size:20px\"><span style=\"color:red;font-size:20px\">text</span></span>");
        auto const& answer = u8"<span style=\"color:#FF0000;font-size:20px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("differing-size-inner-wins") {
        // color+font-size, font-size different: should NOT flatten, inner wins
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red;font-size:20px\"><span style=\"color:red;font-size:16px\">text</span></span>");
        auto const& answer = u8"<span style=\"color:#FF0000;font-size:16px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unmatched-font-size-preserved") {
        // color=red wrapping font-size-only span with siblings: span preserved (no color to match)
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<color=red>a<span style=\"font-size:20px\">b</span>c</color>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">a<span style=\"font-size:20px;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("size-blocks-color-flatten") {
        // color=red wrapping span with matching color AND font-size: should NOT flatten
        // (flattening would lose the font-size)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<color=red>a<span style=\"color:red;font-size:20px\">b</span>c</color>");
        auto const& answer =
            u8"<span style=\"color:#FF0000;\">a<span style=\"color:#FF0000;font-size:20px;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unmatched-size-in-anchor") {
        // anchor wrapping font-size-only span with siblings: span preserved (no color to match)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<a>a<span style=\"font-size:20px\">b</span>c</a>");
        auto const& answer = u8"<span style=\"color:#0000AA;\">a<span style=\"font-size:20px;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("disjoint-attrs-merge") {
        // non-overlapping nested attrs: merge outer font-size with inner color
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:20px\"><span style=\"color:red\">text</span></span>");
        auto const& answer = u8"<span style=\"color:#FF0000;font-size:20px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("triple-nested-flatten") {
        // triple nested same color: should flatten to single span
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red\"><span style=\"color:red\"><span "
            u8"style=\"color:red\">text</span></span></span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("empty-nested-style-removed") {
        // empty same-color nested span: should remove both (nothing left)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red\"><span style=\"color:red\"></span></span>");
        auto const& answer = u8"";
        CHECK(html == answer);
    }

    TEST_CASE("anchor-size-blocks-flatten") {
        // anchor wrapping span with matching color AND font-size: should NOT flatten
        // (flattening would lose the font-size)
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<a>a<span style=\"color:#0000AA;font-size:20px\">b</span>c</a>");
        auto const& answer =
            u8"<span style=\"color:#0000AA;\">a<span style=\"color:#0000AA;font-size:20px;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-tag-autoclose") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:red\">text");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unterminated-tag-escaped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:red\"");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;color:red&quot;";
        CHECK(html == answer);
    }

    TEST_CASE("font-size-overflow") {
        // overflow font-size: span tag rejected, treated as literal text
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:99999999999999999999px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:99999999999999999999px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("single-quoted-attribute") {
        // single-quoted style attribute
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style='color:red'>text</span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("zero-font-size-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:0\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("zero-px-font-size-backends") {
        auto const& input = u8"<span style=\"font-size:0px\">text</span>";
        auto const& html = u8"<span style=\"font-size:0px;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == html);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) == u8"<size=0>text</size>");
        CHECK(::pltxt2htm_test::pltxt2roundtrip_htmld(input) == html);
    }

    TEST_CASE("zero-percent-font-size-backends") {
        auto const& input = u8"<span style=\"font-size:0%\">text</span>";
        auto const& html = u8"<span style=\"font-size:0%;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == html);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) == u8"<size=0%>text</size>");
        CHECK(::pltxt2htm_test::pltxt2roundtrip_htmld(input) == html);
    }

    TEST_CASE("long-zero-em-font-size-backends") {
        auto const& input = u8"<span style=\"font-size:0.00000000000000000000em\">text</span>";
        auto const& html = u8"<span style=\"font-size:0em;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == html);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) == u8"<size=0em>text</size>");
        CHECK(::pltxt2htm_test::pltxt2roundtrip_htmld(input) == html);
    }

    TEST_CASE("zero-font-size-keeps-content-and-nested-absolute-size") {
        auto const& input =
            u8"<span style=\"font-size:0px\">hidden"
            u8"<span style=\"font-size:16px\">visible</span>tail</span>";
        auto const& html =
            u8"<span style=\"font-size:0px;\">hidden"
            u8"<span style=\"font-size:16px;\">visible</span>tail</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == html);
        CHECK(::pltxt2htm_test::pltxt2roundtrip_htmld(input) == html);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) ==
              u8"<size=0>hidden<size=32>visible</size>tail</size>");
    }

    TEST_CASE("empty-style-rejected") {
        // empty style value rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("uppercase-px-unit-rejected") {
        // uppercase px unit rejected (lowercase "px" only)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:20PX\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:20PX&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("truncated-unit-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:20p\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:20p&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("unit-extra-char-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:20pxx\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:20pxx&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("mixed-case-color-accepted") {
        // Mixed-case CSS color names are accepted and serialized as uppercase hex.
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:Red\">text</span>");
        auto const& answer = u8"<span style=\"color:#FF0000;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("all-caps-color-accepted") {
        // Uppercase CSS color names are accepted and serialized as uppercase hex.
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"color:BLUE\">text</span>");
        auto const& answer = u8"<span style=\"color:#0000FF;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("negative-font-size-rejected") {
        // negative font-size rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:-20px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:-20px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("unrepresentable-size-literal") {
        // font-size that cannot be represented in double/std::size_t stays literal
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:18446744073709551614px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:18446744073709551614px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-px-accepted") {
        // fractional font-size accepted and round-tripped
        auto const& pltext = u8"<span style=\"font-size:12.5px\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"font-size:12.5px;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<size=25>text</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("decimal-rounding-exact-significand") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:0.010924504404784173px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.010924504404784173px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("decimal-rounding-long-fraction") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:175.002439047px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:175.002439047px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("decimal-rounding-small-fraction") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:0.0000000000000010855935740152218px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.0000000000000010855935740152218px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("decimal-rounding-trailing-zero") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:0.00000000000011875472369152510px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.0000000000001187547236915251px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("decimal-rounding-thirds") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:0.33333333333333331483px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.3333333333333333px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("decimal-rounding-sticky-tail-at-domain-maximum") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:999999.9999999999999999999999999999999999999995px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:1000000px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("decimal-rounding-long-dropped-tail") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:123456.7890123456789012345678901234567890123456789px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:123456.78901234567px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("small-positive-decimal-accepted") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:0.000000000000000001px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.000000000000000001px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("tiny-positive-decimal-accepted") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:0.0000000000000000001px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.0000000000000000001px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("smaller-positive-decimal-accepted") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:0.00000000000000000001px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.00000000000000000001px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("tiny-decimal-rounding-up-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:0.00000000000000000099999999999999999999px\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0.000000000000000001px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-em-accepted") {
        // fractional font-size with em unit
        auto const& pltext = u8"<span style=\"font-size:1.5em\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"font-size:1.5em;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<size=1.5em>text</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("fractional-percent-accepted") {
        // fractional font-size with percent unit
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:87.5%\">text</span>");
        auto const& answer = u8"<span style=\"font-size:87.5%;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("leading-dot-rejected") {
        // leading-dot font-size rejected (stays literal)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:.5px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:.5px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("trailing-dot-rejected") {
        // font-size with empty fractional part rejected (stays literal)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:12.px\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:12.px&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("vertical-align-baseline-css-value") {
        auto const& input = u8"<span style=\"vertical-align:baseline\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:baseline;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-sub-css-value") {
        auto const& input = u8"<span style=\"vertical-align:sub\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:sub;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-super-css-value") {
        auto const& input = u8"<span style=\"vertical-align:super\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:super;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-text-top-css-value") {
        auto const& input = u8"<span style=\"vertical-align:text-top\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:text-top;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-text-bottom-css-value") {
        auto const& input = u8"<span style=\"vertical-align:text-bottom\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:text-bottom;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-middle-css-value") {
        auto const& input = u8"<span style=\"vertical-align:middle\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:middle;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-top-css-value") {
        auto const& input = u8"<span style=\"vertical-align:top\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:top;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-bottom-css-value") {
        auto const& input = u8"<span style=\"vertical-align:bottom\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:bottom;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-zero-padded-offset-normalized") {
        auto const& input = u8"<span style=\"vertical-align:-005\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:-5px;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-pixel-offset") {
        auto const& input = u8"<span style=\"vertical-align:-5px\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:-5px;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-percent-offset") {
        auto const& input = u8"<span style=\"vertical-align:-20%\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:-20%;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-em-offset") {
        auto const& input = u8"<span style=\"vertical-align:-10em\">text</span>";
        auto const& expected = u8"<span style=\"vertical-align:-10em;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(input) == expected);
    }

    TEST_CASE("vertical-align-trailing-text-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:super-extra\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:super-extra&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("vertical-align-trailing-underscore-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:sub_\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:sub_&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("vertical-align-unsupported-unit-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:12rem\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:12rem&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("vertical-align-trailing-unit-text-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:12pxfoo\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:12pxfoo&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("vertical-align-fractional-pixel-offset-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:12.5px\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:12.5px&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("vertical-align-zero-pixel-offset-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:0px\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:0px&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("vertical-align-negative-zero-em-offset-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:-0em\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:-0em&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("vertical-align-zero-padded-percent-offset-stays-literal") {
        auto const& input = u8"<span style=\"vertical-align:00%\">text</span>";
        auto const& expected = u8"&lt;span&nbsp;style=&quot;vertical-align:00%&quot;&gt;text&lt;/span&gt;";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == expected);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == expected);
    }

    TEST_CASE("super-dropped-in-richtext") {
        auto const& pltext = u8"<span style=\"vertical-align:super\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"vertical-align:super;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("keyword-sub-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:sub\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:sub;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("keyword-baseline-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:baseline\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:baseline;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("keyword-text-top-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:text-top\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:text-top;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("keyword-text-bottom-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:text-bottom\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:text-bottom;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("keyword-middle-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:middle\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:middle;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("keyword-top-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:top\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:top;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("keyword-bottom-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:bottom\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:bottom;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-offset-maps-voffset") {
        auto const& pltext = u8"<span style=\"vertical-align:5px\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"vertical-align:5px;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<voffset=5>text</voffset>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("percent-offset-dropped") {
        auto const& pltext = u8"<span style=\"vertical-align:20%\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"vertical-align:20%;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("combined-color-size-align") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red;font-size:20px;vertical-align:super\">text</span>");
        auto const& answer = u8"<span style=\"color:#FF0000;font-size:20px;vertical-align:super;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("em-offset-dropped") {
        auto const& pltext = u8"<span style=\"vertical-align:10em\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"vertical-align:10em;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("uppercase-vertical-align-rejected") {
        // uppercase vertical-align property rejected (lowercase only)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"VERTICAL-ALIGN:super\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;VERTICAL-ALIGN:super&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("uppercase-keyword-rejected") {
        // uppercase keyword rejected (lowercase only)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:SUPER\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;vertical-align:SUPER&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("keyword-trailing-char-rejected") {
        // keyword with trailing alphanumeric rejected ("superx" is not a keyword)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:superx\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;vertical-align:superx&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("unknown-keyword-rejected") {
        // unknown keyword rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:foo\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;vertical-align:foo&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("zero-offset-rejected") {
        // zero length rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:0\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;vertical-align:0&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("negative-offset-accepted") {
        // negative length supported (vertical-align: -5px)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"vertical-align:-5px\">text</span>");
        auto const& answer = u8"<span style=\"vertical-align:-5px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("duplicate-align-rejected") {
        // duplicate vertical-align rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"vertical-align:super;vertical-align:sub\">text</span>");
        auto const& answer =
            u8"&lt;span&nbsp;style=&quot;vertical-align:super;vertical-align:sub&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("matched-align-preserves-nesting") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"vertical-align:super\"><span style=\"vertical-align:super\">text</span></span>");
        auto const& answer =
            u8"<span style=\"vertical-align:super;\"><span style=\"vertical-align:super;\">text</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("differing-align-preserves-nesting") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"vertical-align:super\"><span style=\"vertical-align:sub\">text</span></span>");
        auto const& answer =
            u8"<span style=\"vertical-align:super;\"><span style=\"vertical-align:sub;\">text</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("differing-offset-preserves-nesting") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"vertical-align:5px\"><span style=\"vertical-align:10px\">text</span></span>");
        auto const& answer =
            u8"<span style=\"vertical-align:5px;\"><span style=\"vertical-align:10px;\">text</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("matched-offset-preserves-nesting-with-siblings") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"vertical-align:5px\">a<span style=\"vertical-align:5px\">b</span>c</span>");
        auto const& answer =
            u8"<span style=\"vertical-align:5px;\">a<span style=\"vertical-align:5px;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("disjoint-color-align-merge") {
        // non-overlapping nested attrs: merge outer color with inner vertical-align
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"color:red\"><span style=\"vertical-align:super\">text</span></span>");
        auto const& answer = u8"<span style=\"color:#FF0000;vertical-align:super;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("align-blocks-color-flatten") {
        // span with matching color AND vertical-align inside <color=red> should NOT flatten
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<color=red>a<span style=\"color:red;vertical-align:super\">b</span>c</color>");
        auto const& answer =
            u8"<span style=\"color:#FF0000;\">a<span style=\"color:#FF0000;vertical-align:super;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("anchor-align-blocks-flatten") {
        // span with matching color AND vertical-align inside <a> should NOT flatten
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<a>a<span style=\"color:#0000AA;vertical-align:super\">b</span>c</a>");
        auto const& answer =
            u8"<span style=\"color:#0000AA;\">a<span style=\"color:#0000AA;vertical-align:super;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unity-combined-style-tags") {
        // color+font-size+px vertical-align combined in Unity output
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(
            u8"<span style=\"color:red;font-size:16px;vertical-align:5px\">text</span>");
        auto const& answer = u8"<color=#FF0000><size=32><voffset=5>text</voffset></size></color>";
        CHECK(html == answer);
    }

    TEST_CASE("em-font-size-supported") {
        // em font-size is supported
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:20em\">text</span>");
        auto const& answer = u8"<span style=\"font-size:20em;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("combined-color-em-size") {
        auto const& pltext = u8"<span style=\"color:blue;font-size:16em\">text</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<span style=\"color:#0000FF;font-size:16em;\">text</span>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<color=#0000FF><size=16em>text</size></color>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("relative-font-sizes-preserve-nesting") {
        auto const& pltext =
            u8"<span style=\"color:red;font-size:2em\">a<span style=\"color:#FF0000;font-size:2em\">b</span>c</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<span style=\"color:#FF0000;font-size:2em;\">a<span "
            u8"style=\"color:#FF0000;font-size:2em;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percentage-font-sizes-preserve-nesting") {
        auto const& pltext =
            u8"<span style=\"color:red;font-size:200%\">a<span style=\"color:#FF0000;font-size:200%\">b</span>c</span>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<span style=\"color:#FF0000;font-size:200%;\">a<span "
            u8"style=\"color:#FF0000;font-size:200%;\">b</span>c</span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-relative-font-size-preserves-nesting") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:2em\"><span style=\"font-size:2em\">text</span></span>");
        auto const& answer = u8"<span style=\"font-size:2em;\"><span style=\"font-size:2em;\">text</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("relative-font-size-identity-still-flattens") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:100%\"><span style=\"font-size:100%\">text</span></span>");
        auto const& answer = u8"<span style=\"font-size:100%;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("uppercase-em-unit-rejected") {
        // uppercase em unit rejected (lowercase "em" only)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:20EM\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:20EM&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("truncated-em-rejected") {
        // partial em rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:1e\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:1e&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("em-trailing-char-rejected") {
        // em with trailing character rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:1emx\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:1emx&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("duplicate-m-suffix-rejected") {
        // duplicate 'm' rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:1emm\">text</span>");
        auto const& answer = u8"&lt;span&nbsp;style=&quot;font-size:1emm&quot;&gt;text&lt;/span&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("zero-em-size-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<span style=\"font-size:0em\">text</span>");
        auto const& answer = u8"<span style=\"font-size:0em;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unity-em-size-mapping") {
        // em font-size maps to <size=Nem> in Unity output
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<span style=\"font-size:16em\">text</span>");
        auto const& answer = u8"<size=16em>text</size>";
        CHECK(html == answer);
    }

    TEST_CASE("em-font-size-roundtrip") {
        // em font-size roundtrip through the HTML parser
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<span style=\"font-size:16em\">text</span>");
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("em-offset-roundtrip") {
        // em vertical-align roundtrip through the HTML parser
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<span style=\"vertical-align:10em\">text</span>");
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("matched-em-size-flatten") {
        // matched nested em font-size: should flatten
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<span style=\"font-size:1em\"><span style=\"font-size:1em\">text</span></span>");
        auto const& answer = u8"<span style=\"font-size:1em;\">text</span>";
        CHECK(html == answer);
    }
}
