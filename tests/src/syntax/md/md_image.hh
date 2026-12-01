#pragma once

#include "doctest_config.hh"

TEST_SUITE("md_image") {
    TEST_CASE("alt-tab-preserved") {
        auto const& source = u8"![a\tb](https://example.com/image.png)";
        auto const html = ::pltxt2htm_test::pltxt2fixedadv_htmld(source);
        auto const& expected = u8"<img src=\"https://example.com/image.png\" alt=\"a&nbsp;&nbsp;&nbsp;&nbsp;b\">";
        CHECK(html == expected);
        auto const unity = ::pltxt2htm_test::pltxt2plunity_introduction(source);
        CHECK(unity == u8"![a\tb](https://example.com/image.png)");
    }

    TEST_CASE("basic") {
        auto const& pltext = u8"![alt text](https://example.com/image.png)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"alt&nbsp;text\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"![alt\u00A0text](https://example.com/image.png)";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("roundtrip-alt-space") {
        auto const first_pass = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"![ alt](https://example.com/image.png)");
        auto const& expected = u8"<img src=\"https://example.com/image.png\" alt=\"&nbsp;alt\">";
        CHECK(first_pass == expected);
        auto const second_pass = ::pltxt2htm_test::pltxt4htmlunittest(
            ::pltxt2htm::container::U8StringView{first_pass.data(), first_pass.size()});
        CHECK(second_pass == first_pass);
    }

    TEST_CASE("alt-invalid-utf8-replaced") {
        auto pltext = ::pltxt2htm::container::U8String{u8"!["};
        pltext.push_back(char8_t{0x80});
        pltext.append(u8"](https://example.com/image.png)");
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(::pltxt2htm::container::U8StringView{pltext.data(), pltext.size()});
        auto const& answer = u8"<img src=\"https://example.com/image.png\" alt=\"�\">";
        CHECK(html == answer);
    }

    TEST_CASE("relative-path-rejected") {
        auto const& pltext = u8"![logo](/images/logo.jpg)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"![logo](/images/logo.jpg)";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("unknown-tld-rejected") {
        auto const& pltext = u8"![alt](https://example.com/image.wtf)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/image.wtf\" alt=\"alt\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("empty-alt") {
        auto const& pltext = u8"![](https://example.com)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com\" alt=\"\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("space-in-alt") {
        auto const& pltext = u8"![text with spaces](image.gif)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"![text&nbsp;with&nbsp;spaces](image.gif)";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"![text\u00A0with\u00A0spaces](image.gif)";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("space-in-url-encoded") {
        auto const& pltext = u8"![special](https://example.com/path with spaces.jpg)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/path%20with%20spaces.jpg\" alt=\"special\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"![special](https://example.com/path%20with%20spaces.jpg)";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("already-encoded") {
        auto const& pltext = u8"![special](https://example.com/path%20with%20spaces.jpg)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/path%20with%20spaces.jpg\" alt=\"special\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("unclosed-paren") {
        auto const& pltext = u8"![text](url";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"![text](url";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("unclosed-bracket") {
        auto const& pltext = u8"![text";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"![text";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("empty-both") {
        auto const& pltext = u8"![]()";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"![]()";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("xss-alt-escaped") {
        // Avoid XSS Attack
        auto const& pltext = u8"![x\" onerror=\"alert('XSS')](example.com/image.jpg)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<img src=\"example.com/image.jpg\" alt=\"x&quot;&nbsp;onerror=&quot;alert(&apos;XSS&apos;)\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"![x\"\u00A0onerror=\"alert('XSS')](example.com/image.jpg)";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("alt-html-escaped") {
        // Escape HTML-sensitive characters in alt text.
        auto const& pltext = u8"![a&\"'<>](example.com/image.jpg)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"example.com/image.jpg\" alt=\"a&amp;&quot;&apos;&lt;&gt;\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("alt-backslash-escapes") {
        // Cover all markdown backslash escapes in alt text.
        auto const& pltext =
            u8R"(![\\\!\"\#\$\%\&\'\(\)\*\+\,\-\.\/\:\;\<\=\>\?\@\[\]\^\_\`\{\|\}\~](example.com/image.jpg))";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<img src=\"example.com/image.jpg\" alt=\"\\!&quot;#$%&amp;&apos;()*+,-./:;&lt;=&gt;?@[]^_`{|}~\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"![\\!\"#$%&'()*+,-./:;<=>?@[]^_`{|}~](example.com/image.jpg)";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("surrounded-by-text") {
        auto const& pltext = u8"text![text](example.com/image.jpg)text";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"text<img src=\"example.com/image.jpg\" alt=\"text\">text";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("newline-in-alt") {
        // test linkbreak inside alt text
        auto const& pltext = u8"![line\nbreak](example.com/image.jpg)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"![line<br>break](example.com/image.jpg)";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("query-and-ampersand") {
        auto const& pltext = u8"![img](example.com/a.png?x=1&y=2)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"example.com/a.png?x=1&amp;y=2\" alt=\"img\">";
        CHECK(html == answer);
    }

    TEST_CASE("cjk-path-encoded") {
        // Chinese characters in URL path are percent-encoded
        auto const& pltext = u8"![alt](https://example.com/中文路径)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://example.com/%E4%B8%AD%E6%96%87%E8%B7%AF%E5%BE%84\" alt=\"alt\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"![alt](https://example.com/%E4%B8%AD%E6%96%87%E8%B7%AF%E5%BE%84)";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("port-accepted") {
        auto const& pltext = u8"![alt](https://www.example.com:65535/image.png)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"https://www.example.com:65535/image.png\" alt=\"alt\">";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = pltext;
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("entity-in-query") {
        auto const& pltext = u8"![alt](example.com/image.png?x=1&amp;y=2)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<img src=\"example.com/image.png?x=1&amp;y=2\" alt=\"alt\">";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-entity-alt") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"![&amp;](https://example.com/image.png)");
        auto const& answer = u8"![&amp;](https://example.com/image.png)";
        CHECK(html == answer);
    }

    TEST_CASE("alt-character-references-stay-literal") {
        auto const& source = u8"![&nbsp;&#9;&#10;&amp;nbsp;](https://example.com/image.png)";
        auto const html = ::pltxt2htm_test::pltxt2fixedadv_htmld(source);
        CHECK(html ==
              u8"<img src=\"https://example.com/image.png\" alt=\"&amp;nbsp;&amp;#9;&amp;#10;&amp;amp;nbsp;\">");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(source) == source);
    }
}
