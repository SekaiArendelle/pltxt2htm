#pragma once

#include "doctest_config.hh"

TEST_SUITE("html_img_tag") {
    TEST_CASE("alt-controls-normalized") {
        auto const& source =
            u8"<img src=\"https://example.com/image.png\" alt=\"a\t\n\r\x7F&#9;&#10;&Tab;&NewLine;b\">";
        auto const html = ::pltxt2htm_test::pltxt2fixedadv_htmld(source);
        auto const& expected =
            u8"<img src=\"https://example.com/image.png\" "
            u8"alt=\"a&nbsp;&nbsp;&nbsp;&nbsp;\uFFFD\uFFFD\uFFFD&nbsp;&nbsp;&nbsp;&nbsp;\uFFFD&nbsp;&nbsp;&nbsp;&nbsp;"
            u8"\uFFFDb\">";
        CHECK(html == expected);
        auto const second_pass =
            ::pltxt2htm_test::pltxt4htmlunittest(::pltxt2htm::container::U8StringView{html.data(), html.size()});
        CHECK(second_pass == html);

        auto const unity = ::pltxt2htm_test::pltxt2plunity_introduction(source);
        CHECK(unity ==
              u8"<size=20>\uff1c</size>img src=\"https://example.com/image.png\" "
              u8"alt=\"a\t\uFFFD\uFFFD\uFFFD\t\uFFFD\t\uFFFDb\"<size=20>\uff1e</size>");
    }

    TEST_CASE("alt-space-normalized") {
        // A space in HTML alt text shares the Markdown spelling: it becomes a no-break space, not a literal space.
        auto const& pltext = u8"<img src=\"https://example.com/image.png\" alt=\"  a b\">";
        auto const html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& expected = u8"<img src=\"https://example.com/image.png\" alt=\"&nbsp;&nbsp;a&nbsp;b\">";
        CHECK(html == expected);
        auto const second_pass =
            ::pltxt2htm_test::pltxt4htmlunittest(::pltxt2htm::container::U8StringView{html.data(), html.size()});
        CHECK(second_pass == html);
    }

    TEST_CASE("alt-space-matches-markdown") {
        auto const& markdown_source = u8"![a b](https://example.com/i.png)";
        auto const& html_source = u8"<img src=\"https://example.com/i.png\" alt=\"a b\">";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(markdown_source) ==
              ::pltxt2htm_test::pltxt2fixedadv_htmld(html_source));
        auto const plunity = ::pltxt2htm_test::pltxt2plunity_introduction(html_source);
        auto const& plunity_answer =
            u8"<size=20>\uff1c</size>img src=\"https://example.com/i.png\" alt=\"a\u00A0b\"<size=20>\uff1e</size>";
        CHECK(plunity == plunity_answer);
    }

    TEST_CASE("valid-attribute-passthrough") {
        auto const& pltext = u8"<img src=\"https://example.com/image.png\" alt=\"description\">";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"description\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<size=20>\uff1c</size>img src=\"https://example.com/image.png\" alt=\"description\""
            u8"<size=20>\uff1e</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("attribute-reorder-src-alt") {
        auto const& pltext = u8"<img alt=\"description\" src=\"https://example.com/image.png\">";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"description\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<size=20>\uff1c</size>img src=\"https://example.com/image.png\" alt=\"description\""
            u8"<size=20>\uff1e</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("self-closing-normalized") {
        auto const& pltext = u8"<img src=\"https://example.com/image.png\" alt=\"description\"/>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"description\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<size=20>\uff1c</size>img src=\"https://example.com/image.png\" alt=\"description\""
            u8"<size=20>\uff1e</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("alt-entity-preserved") {
        auto const& pltext = u8"<img src=\"https://example.com/image.png\" alt=\"alt&amp;text\">";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"alt&amp;text\">";
        CHECK(html == answer);
    }

    TEST_CASE("entity-decode-and-escape") {
        auto const& pltext = u8"<img src=\"https://example.com/?a=1&amp;b=2\" alt=\"&quot;&bogus;&copy;\">";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/?a=1&amp;b=2\" alt=\"&quot;&amp;bogus;©\">";
        CHECK(html == answer);
    }

    TEST_CASE("alt-nbsp-entities-canonicalized") {
        auto const& pltext =
            u8"<img src=\"https://example.com/image.png\" alt=\"a&nbsp;&#160;&#xA0;&NonBreakingSpace;b\">";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"a&nbsp;&nbsp;&nbsp;&nbsp;b\">";
        CHECK(html == answer);
    }

    TEST_CASE("alt-character-references-decoded-once") {
        auto const& source = u8"<img src=\"https://example.com/image.png\" alt=\"&amp;nbsp;&NotEqualTilde;&bogus;\">";
        auto const html = ::pltxt2htm_test::pltxt2fixedadv_htmld(source);
        CHECK(html == u8"<img src=\"https://example.com/image.png\" alt=\"&amp;nbsp;\u2242\u0338&amp;bogus;\">");
        auto const second_pass =
            ::pltxt2htm_test::pltxt4htmlunittest(::pltxt2htm::container::U8StringView{html.data(), html.size()});
        CHECK(second_pass == html);
    }

    TEST_CASE("alt-invalid-utf8-replaced") {
        auto pltext = ::pltxt2htm::container::U8String{u8"<img src=\"https://example.com/image.png\" alt=\""};
        pltext.push_back(char8_t{0x80});
        pltext.append(u8"\">");
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(::pltxt2htm::container::U8StringView{pltext.data(), pltext.size()});
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"�\">";
        CHECK(html == answer);
    }

    TEST_CASE("inline-surrounding-text") {
        auto const& pltext = u8"前<img src=\"a.jpg\" alt=\"中间\">后";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"前<img src=\"a.jpg\" alt=\"中间\">后";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"前<size=20>\uff1c</size>img src=\"a.jpg\" alt=\"中间\"<size=20>\uff1e</size>后";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("missing-attributes-escaped") {
        auto const& pltext = u8"<img>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"&lt;img&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("relative-url-rejected") {
        auto const& pltext = u8"<img src=\"a.jpg\">";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"&lt;img&nbsp;src=&quot;a.jpg&quot;&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("htmld-drops-tag") {
        auto html =
            ::pltxt2htm_test::pltxt2common_htmld(u8"<img src=\"https://example.com/image.png\" alt=\"description\">");
        auto const& answer = u8"";
        CHECK(html == answer);
    }

    TEST_CASE("class-attr-url-autolink") {
        auto const& pltext = u8"<img src=\"https://example.com/image.png\" alt=\"description\" class=\"cls\"/>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"&lt;img&nbsp;src=&quot;<a "
            u8"href=\"https://example.com/image.png\">https://example.com/image.png</"
            u8"a>&quot;&nbsp;alt=&quot;description&quot;&nbsp;class=&quot;cls&quot;/&gt;";
        CHECK(html == answer);
    }
}
