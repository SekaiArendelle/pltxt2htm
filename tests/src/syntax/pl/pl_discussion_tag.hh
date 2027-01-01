#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("pl_discussion_tag") {
    TEST_CASE("uppercase-payload-is-folded") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=642CF37A494746375AAE306A>x</discussion>");
        auto const& answer = u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" internal>x</a>";
        CHECK(html == answer);
    }

    TEST_CASE("short-payload-stays-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=abc>x</discussion>");
        auto const& answer = u8"&lt;discussion=abc&gt;x&lt;/discussion&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("basic-discussion-link") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=642cf37a494746375aae306a>physicsLab</discussion>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" "
            u8"internal>physicsLab</a>";
        CHECK(html == answer);
    }

    TEST_CASE("mixed-case-with-spaces") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<dIscUssion=642cf37a494746375aae306a      >physicsLab</DISCUSSION      >");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" "
            u8"internal>physicsLab</a>";
        CHECK(html == answer);
    }

    TEST_CASE("newline-in-content") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8R"(
<dIscUssion=642cf37a494746375aae306a      >te
 xt</DISCUSSION      >
)");
        auto const& answer =
            u8"<br><a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" "
            u8"internal>te<br>&nbsp;xt</a><br>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-id-flattened") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<Discussion=642cf37a494746375aae306a><discussion=642cf37a494746375aae306a>physicsLab</discussion></"
            u8"Discussion>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" "
            u8"internal>physicsLab</a>";
        CHECK(html == answer);
    }

    TEST_CASE("outer-id-wins") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<Discussion=642cf37a494746375aae306b><discussion=642cf37a494746375aae306a>physicsLab</discussion></Discussion>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306b\" "
            u8"internal>&lt;discussion=642cf37a494746375aae306a&gt;physicsLab</a>&lt;/Discussion&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-id-keeps-tail") {
        auto const& input =
            u8"<discussion=642cf37a494746375aae306a>x<discussion=642cf37a494746375aae306a>"
            u8"<discussion=642CF37A494746375AAE306A><b>y</b></discussion></discussion>z</discussion>!";
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" internal>x<strong>y</strong>z</a>!";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == answer);
        CHECK(::pltxt2htm_test::inline_pltxt4unittest(input) == answer);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == u8"x<strong>y</strong>z!");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) ==
              u8"<discussion=642cf37a494746375aae306a>x<b>y</b>z</discussion>!");
    }

    TEST_CASE("nested-other-id-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<discussion=642cf37a494746375aae306a>physics<discussion=642cf37a494746375aae306b>L</Discussion>ab</discussion>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" "
            u8"internal>physics&lt;discussion=642cf37a494746375aae306b&gt;L</a>ab&lt;/discussion&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-no-content") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test<DIScussion=642cf37a494746375aae306a>");
        auto const& answer = u8"test";
        CHECK(html == answer);
    }

    TEST_CASE("incomplete-attribute-literal") {
        // test invalid tag
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test<Discussion=");
        auto const& answer = u8"test&lt;Discussion=";
        CHECK(html == answer);
    }

    TEST_CASE("empty-discussion-dropped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"t<discussion=642cf37a494746375aae306a></discussion>t");
        auto const& answer = u8"tt";
        CHECK(html == answer);
    }

    TEST_CASE("empty-value-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=>t");
        auto const& answer = u8"&lt;discussion=&gt;t";
        CHECK(html == answer);
    }

    TEST_CASE("unterminated-close-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=642cf37a494746375aae306b></discussion");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306b\" internal>&lt;/discussion</a>";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-verbatim") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<discussion=642cf37a494746375aae306a>text</discussion>");
        auto const& answer = u8"<discussion=642cf37a494746375aae306a>text</discussion>";
        CHECK(html == answer);
    }

    TEST_CASE("host-with-injected-markup") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=642cf37a494746375aae306a>dis</discussion>",
                                                   u8"localhost:5173\" onclick=\"alert(1)<img src=x onerror=alert(2)>",
                                                   u8"project", u8"visitor", u8"author", u8"coauthors");
        auto const& answer =
            u8"<a href=\"localhost:5173&quot; onclick=&quot;alert(1)&lt;img src=x "
            u8"onerror=alert(2)&gt;/p/Discussion/642cf37a494746375aae306a\" internal>dis</a>";
        CHECK(html == answer);
    }
}
