#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("html_ul_and_li_tag") {
    TEST_CASE("valid-two-item-list") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>item1</li><li>item2</li></ul>");
        auto const& answer = u8"<ul><li>item1</li><li>item2</li></ul>";
        CHECK(html == answer);
    }

    TEST_CASE("uppercase-tag-normalization") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<UL    ><LI>item1</LI><LI>item2</LI></UL  >");
        auto const& answer = u8"<ul><li>item1</li><li>item2</li></ul>";
        CHECK(html == answer);
    }

    TEST_CASE("color-inside-item") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li><color=red>item1</color></li><li>item2</li></ul>");
        auto const& answer = u8"<ul><li><span style=\"color:#FF0000;\">item1</span></li><li>item2</li></ul>";
        CHECK(html == answer);
    }

    TEST_CASE("color-close-after-list") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li><color=red>item1</li></ul></color>");
        auto const& answer = u8"<ul><li><span style=\"color:#FF0000;\">item1</span></li></ul>&lt;/color&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("nested-list-in-item") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>item1<ul><li>item2</li></ul></li></ul>");
        auto const& answer = u8"<ul><li>item1<ul><li>item2</li></ul></li></ul>";
        CHECK(html == answer);
    }

    TEST_CASE("lone-open-tag") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul>");
        auto const& answer = u8"&lt;ul&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("mid-text-list-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"t<ul></ul>t");
        auto const& answer = u8"t&lt;ul&gt;&lt;/ul&gt;t";
        CHECK(html == answer);
    }

    TEST_CASE("incomplete-tag-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"t<li");
        auto const& answer = u8"t&lt;li";
        CHECK(html == answer);
    }

    TEST_CASE("stray-inline-literalizes") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>item1</li><del>test</del></ul>");
        auto const& answer = u8"&lt;ul&gt;&lt;li&gt;item1&lt;/li&gt;<del>test</del>&lt;/ul&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("standalone-item-fullwidth") {
        auto plrichtext = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<li>test</li>");
        auto const& answer = u8"<size=20>＜</size>li<size=20>＞</size>test<size=20>＜</size>/li<size=20>＞</size>";
        CHECK(plrichtext == answer);
    }

    TEST_CASE("nested-empty-parent") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<ul><li><ul><li>xxx</li></ul></li></ul>");
        auto const& answer = u8"\u2022 \n  \u2218 xxx\n";
        CHECK(html == answer);
    }

    TEST_CASE("nested-parent-text") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<ul><li>text<ul><li>sub</li></ul></li></ul>");
        auto const& answer = u8"\u2022 text\n  \u2218 sub\n";
        CHECK(html == answer);
    }

    TEST_CASE("not-parsed-as-underline") {
        // <ul> without <li> must not be parsed as the <u> underline tag
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul>t</ul>");
        auto const& answer = u8"&lt;ul&gt;t&lt;/ul&gt;";
        CHECK(html == answer);
    }

    // ---- block-level lists: whitespace/newlines inside <ul> are ignored ----
    TEST_CASE("block-newlines-ignored") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul>\n<li>a</li>\n<li>b</li>\n</ul>");
        auto const& answer = u8"<ul><li>a</li><li>b</li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("inline-whitespace-ignored") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul> <li>a</li>\t<li>b</li> </ul>");
        auto const& answer = u8"<ul><li>a</li><li>b</li></ul>";
        CHECK(html == answer);
    }
    // ---- a list after a line break is still a block ----
    TEST_CASE("list-after-line-break") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"a\n<ul><li>b</li></ul>");
        auto const& answer = u8"a<br><ul><li>b</li></ul>";
        CHECK(html == answer);
    }
    // ---- non-<li> interior content makes the whole list literal ----
    TEST_CASE("interior-text-breaks-list") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>a</li> text <li>b</li></ul>");
        auto const& answer = u8"&lt;ul&gt;&lt;li&gt;a&lt;/li&gt;&nbsp;text&nbsp;&lt;li&gt;b&lt;/li&gt;&lt;/ul&gt;";
        CHECK(html == answer);
    }
    // ---- <li> outside a list context is literal ----
    TEST_CASE("standalone-item-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<li>a</li>");
        auto const& answer = u8"&lt;li&gt;a&lt;/li&gt;";
        CHECK(html == answer);
    }
    // ---- whitespace/newlines inside items are HTML formatting, not content ----
    TEST_CASE("formatting-whitespace-stripped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>\n<ol>\n  <li>text</li></ol></li></ul>");
        auto const& answer = u8"<ul><li><ol><li>text</li></ol></li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("leading-whitespace-trimmed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>\n  text</li></ul>");
        auto const& answer = u8"<ul><li>text</li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("mid-item-newline-preserved") {
        // a newline in the middle of the item text is real content
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>first\nsecond</li></ul>");
        auto const& answer = u8"<ul><li>first<br>second</li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("trailing-newline-trimmed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>text\n</li></ul>");
        auto const& answer = u8"<ul><li>text</li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("newline-only-item-empty") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>\n</li></ul>");
        auto const& answer = u8"<ul><li></li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("sibling-nested-lists") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>text<ul><li>text</li></ul><ul><li>text</li></ul></li></ul>");
        auto const& answer = u8"<ul><li>text<ul><li>text</li></ul><ul><li>text</li></ul></li></ul>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-list-line-breaks-preserved-in-plunity") {
        auto const& pltext = u8"<ul><li>a<br><ol start=\"7\"><li>b</li></ol><ul><li>c</li></ul></li><li>d</li></ul>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<ul><li>a<br><ol start=\"7\"><li>b</li></ol><ul><li>c</li></ul></li><li>d</li></ul>";
        CHECK(html == answer);
        auto plunity = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_answer = u8"\u2022 a\n\n  7. b\n  \u2218 c\n\u2022 d\n";
        CHECK(plunity == plunity_answer);
    }

    TEST_CASE("item-entity-whitespace-before-consecutive-sublists") {
        auto const& pltext =
            u8"<ol start=\"3\"><li><input type=\"checkbox\" disabled>a&#32;&#9;<ul><li>b</li></ul>"
            u8"<ol start=\"7\"><li>c</li></ol></li></ol>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<ol start=\"3\"><li><input type=\"checkbox\" disabled>a<ul><li>b</li></ul>"
            u8"<ol start=\"7\"><li>c</li></ol></li></ol>";
        CHECK(html == answer);
        auto plunity = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_answer = u8"3. \u2610 a\n  \u2218 b\n  7. c\n";
        CHECK(plunity == plunity_answer);
    }

    // ---- list-item text is parsed with the inline-only parser ----
    TEST_CASE("inline-only-item-parsing") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>before\n# **heading**</li><li>after\n- *item*</li></ul>");
        auto const& answer =
            u8"<ul><li>before<br>#&nbsp;<strong>heading</strong></li><li>after<br>-&nbsp;<em>item</em></li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("unclosed-inline-item-boundary") {
        // An unclosed inline tag must stop at the current list-item frame.
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li><b>first</li><li>second</li></ul>");
        auto const& answer = u8"<ul><li><strong>first</strong></li><li>second</li></ul>";
        CHECK(html == answer);
    }

    // ---- mismatched closing tag makes the list literal ----
    TEST_CASE("mismatched-close-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>a</li></ol>");
        auto const& answer = u8"&lt;ul&gt;&lt;li&gt;a&lt;/li&gt;&lt;/ol&gt;";
        CHECK(html == answer);
    }

    // ---- empty lists (no <li> items) are malformed and fall back to literal text ----
    TEST_CASE("empty-list-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul></ul>");
        auto const& answer = u8"&lt;ul&gt;&lt;/ul&gt;";
        CHECK(html == answer);
    }
    TEST_CASE("empty-list-with-newline") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul>\n</ul>");
        auto const& answer = u8"&lt;ul&gt;<br>&lt;/ul&gt;";
        CHECK(html == answer);
    }
    TEST_CASE("nested-empty-list-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li>a<ul></ul></li></ul>");
        auto const& answer = u8"&lt;ul&gt;&lt;li&gt;a&lt;ul&gt;&lt;/ul&gt;&lt;/li&gt;&lt;/ul&gt;";
        CHECK(html == answer);
    }
    TEST_CASE("empty-item-still-valid") {
        // an empty <li> item is still a valid list
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<ul><li></li></ul>");
        auto const& answer = u8"<ul><li></li></ul>";
        CHECK(html == answer);
    }
    // ---- regression: empty lists must not panic the backends (fuzzer crash) ----
    TEST_CASE("empty-list-no-panic") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<ul></ul>");
        auto const& answer = u8"<size=20>＜</size>ul<size=20>＞</size><size=20>＜</size>/ul<size=20>＞</size>";
        CHECK(html == answer);
    }
    TEST_CASE("empty-list-backend-plain") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<ul>\n</ul>");
        auto const& answer = u8"<size=20>＜</size>ul<size=20>＞</size>\n<size=20>＜</size>/ul<size=20>＞</size>";
        CHECK(html == answer);
    }
    TEST_CASE("checkbox-list-item") {
        // An HTML list item whose text starts with a disabled checkbox input keeps the input in its
        // rendered form.
        auto const& pltext = u8"<ul><li><input type=\"checkbox\" disabled>a</li></ul>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<ul><li><input type=\"checkbox\" disabled>a</li></ul>";
        CHECK(html == answer);
    }
}
