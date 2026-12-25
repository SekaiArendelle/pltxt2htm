#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("auto_link") {
    TEST_CASE("basic-https") {
        auto const& pltext = u8"https://example.com";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com\">https://example.com</a>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<external=https://example.com>https://example.com</external>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }
    TEST_CASE("case-insensitive-scheme") {
        auto const& pltext = u8"HTTPS://example.com";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"HTTPS://example.com\">HTTPS://example.com</a>";
        CHECK(html == answer);
    }
    TEST_CASE("surrounded-by-text") {
        auto const& pltext = u8"visit https://example.com now";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"visit&nbsp;<a href=\"https://example.com\">https://example.com</a>&nbsp;now";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"visit\u00A0<external=https://example.com>https://example.com</external>\u00A0now";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }
    TEST_CASE("query-and-ampersand") {
        auto const& pltext = u8"https://example.com/path?query=1&foo=bar";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<a "
            u8"href=\"https://example.com/path?query=1&amp;foo=bar\">https://example.com/path?query=1&amp;foo=bar</a>";
        CHECK(html == answer);
    }
    TEST_CASE("entity-in-query") {
        auto const& pltext = u8"https://example.com/?a=1&amp;b=2";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com/?a=1&amp;b=2\">https://example.com/?a=1&amp;b=2</a>";
        CHECK(html == answer);
    }
    TEST_CASE("fragment") {
        auto const& pltext = u8"https://example.com/path#fragment";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com/path#fragment\">https://example.com/path#fragment</a>";
        CHECK(html == answer);
    }
    TEST_CASE("port") {
        auto const& pltext = u8"https://example.com:8080/path";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com:8080/path\">https://example.com:8080/path</a>";
        CHECK(html == answer);
    }
    TEST_CASE("http-scheme") {
        auto const& pltext = u8"http://example.com";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"http://example.com\">http://example.com</a>";
        CHECK(html == answer);
    }
    TEST_CASE("space-delimited") {
        auto const& pltext = u8"prefix https://example.com suffix";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"prefix&nbsp;<a href=\"https://example.com\">https://example.com</a>&nbsp;suffix";
        CHECK(html == answer);
    }
    TEST_CASE("plain-text-not-linked") {
        auto const& pltext = u8"not-a-url";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"not-a-url";
        CHECK(html == answer);
    }
    TEST_CASE("inside-code-span") {
        auto const& pltext = u8"`https://example.com`";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<code>https://example.com</code>";
        CHECK(html == answer);
    }
    TEST_CASE("markdown-link-wins") {
        auto const& pltext = u8"[click](https://example.com)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com\">click</a>";
        CHECK(html == answer);
    }
    TEST_CASE("cjk-excluded-from-link") {
        // Chinese chars after the path are excluded from the auto-link
        auto const& pltext = u8"https://example.com/\u4E2D\u6587";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com/\">https://example.com/</a>\u4E2D\u6587";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<external=https://example.com/>https://example.com/</external>\u4E2D\u6587";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }
    TEST_CASE("cjk-prefix-only-linked") {
        // non-ASCII is not auto-linked: only the ASCII prefix becomes a link
        auto const& pltext = u8"x https://x.com/中文 y";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"x&nbsp;<a href=\"https://x.com/\">https://x.com/</a>中文&nbsp;y";
        CHECK(html == answer);
    }
    TEST_CASE("space-ends-link") {
        // Space in the URL is treated as end of the auto-link
        auto const& pltext = u8"https://example.com/a b";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com/a\">https://example.com/a</a>&nbsp;b";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<external=https://example.com/a>https://example.com/a</external>\u00A0b";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }
    TEST_CASE("localhost-rejected") {
        auto const& pltext = u8"https://localhost";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://localhost";
        CHECK(html == answer);
    }
    TEST_CASE("localhost-with-port-rejected") {
        auto const& pltext = u8"https://localhost:8080";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://localhost:8080";
        CHECK(html == answer);
    }
    TEST_CASE("loopback-ip-rejected") {
        auto const& pltext = u8"https://127.0.0.1";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://127.0.0.1";
        CHECK(html == answer);
    }
    TEST_CASE("loopback-ip-with-port-rejected") {
        auto const& pltext = u8"https://127.0.0.1:8080";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://127.0.0.1:8080";
        CHECK(html == answer);
    }
    TEST_CASE("unknown-tld-rejected") {
        auto const& pltext = u8"https://www.example.wtf";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://www.example.wtf";
        CHECK(html == answer);
    }
    TEST_CASE("wg21-link") {
        auto const& pltext = u8"https://wg21.link/p3655";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://wg21.link/p3655\">https://wg21.link/p3655</a>";
        CHECK(html == answer);
    }
    TEST_CASE("newer-gtlds") {
        auto const& pltext = u8"https://vitejs.dev/guide https://bit.ly/3abc https://foo.page/docs";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<a href=\"https://vitejs.dev/guide\">https://vitejs.dev/guide</a>&nbsp;<a href=\"https://bit.ly/"
            u8"3abc\">https://bit.ly/3abc</a>&nbsp;<a href=\"https://foo.page/docs\">https://foo.page/docs</a>";
        CHECK(html == answer);
    }
    TEST_CASE("common-cctlds") {
        auto const& pltext = u8"https://www.debian.org https://kernel.org https://example.de https://podcast.fm";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<a href=\"https://www.debian.org\">https://www.debian.org</a>&nbsp;<a href=\"https://kernel.org\">"
            u8"https://kernel.org</a>&nbsp;<a href=\"https://example.de\">https://example.de</a>&nbsp;<a "
            u8"href=\"https://podcast.fm\">https://podcast.fm</a>";
        CHECK(html == answer);
    }
    TEST_CASE("javascript-not-linked") {
        auto const& pltext = u8"javascript:alert(1)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"javascript:alert(1)";
        CHECK(html == answer);
    }
    TEST_CASE("trailing-colon-rejected") {
        auto const& pltext = u8"https://example.com:";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://example.com:";
        CHECK(html == answer);
    }
    TEST_CASE("port-followed-by-javascript") {
        auto const& pltext = u8"https://example.com:80javascript:alert(1)";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://example.com:80javascript:alert(1)";
        CHECK(html == answer);
    }
    TEST_CASE("userinfo-truncated") {
        auto const& pltext = u8"https://example.com@evil.invalid/path";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://example.com\">https://example.com</a>@evil.invalid/path";
        CHECK(html == answer);
    }
    TEST_CASE("video-url") {
        auto const& pltext = u8"https://www.bilibili.com/video/BV1df421f7WB";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer =
            u8"<a "
            u8"href=\"https://www.bilibili.com/video/BV1df421f7WB\">https://www.bilibili.com/video/BV1df421f7WB</a>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<external=https://www.bilibili.com/video/BV1df421f7WB>https://www.bilibili.com/video/BV1df421f7WB</"
            u8"external>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }
    TEST_CASE("max-port-accepted") {
        auto const& pltext = u8"https://www.example.com:65535";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<a href=\"https://www.example.com:65535\">https://www.example.com:65535</a>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<external=https://www.example.com:65535>https://www.example.com:65535</external>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }
    TEST_CASE("port-out-of-range-rejected") {
        auto const& pltext = u8"https://www.example.com:65536";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://www.example.com:65536";
        CHECK(html == answer);
    }
    TEST_CASE("port-too-long-rejected") {
        auto const& pltext = u8"https://www.example.com:123456";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://www.example.com:123456";
        CHECK(html == answer);
    }
    TEST_CASE("leading-hyphen-rejected") {
        auto const& pltext = u8"https://-example.com/a/path";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://-example.com/a/path";
        CHECK(html == answer);
    }
    TEST_CASE("trailing-hyphen-rejected") {
        auto const& pltext = u8"https://example-.com/a/path";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"https://example-.com/a/path";
        CHECK(html == answer);
    }
}
