#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("pl_experiment_tag") {
    TEST_CASE("uppercase-payload-is-folded") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642CF37A494746375AAE306A>x</experiment>");
        auto const& answer = u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" internal>x</a>";
        CHECK(html == answer);
    }

    TEST_CASE("mixed-case-tag-with-uppercase-payload") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<eXpEriMent=642CF37A494746375AAE306A>x</expERIMENT>");
        auto const& answer = u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" internal>x</a>";
        CHECK(html == answer);
    }

    TEST_CASE("all-digit-payload-parses") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=000000000000000000000000>x</experiment>");
        auto const& answer = u8"<a href=\"localhost:5173/p/Experiment/000000000000000000000000\" internal>x</a>";
        CHECK(html == answer);
    }

    TEST_CASE("short-payload-stays-literal") {
        // ObjectId carries no check digits, so a payload that is not 24 digits is not an id at all.
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=expid>x</experiment>");
        auto const& answer = u8"&lt;experiment=expid&gt;x&lt;/experiment&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("over-long-payload-stays-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a0>x</experiment>");
        auto const& answer = u8"&lt;experiment=642cf37a494746375aae306a0&gt;x&lt;/experiment&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("non-hex-payload-stays-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306g>x</experiment>");
        auto const& answer = u8"&lt;experiment=642cf37a494746375aae306g&gt;x&lt;/experiment&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("basic-experiment-link") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a>physicsLab</experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>physicsLab</a>";
        CHECK(html == answer);
    }

    TEST_CASE("mixed-case-with-spaces") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<expEriMent=642cf37a494746375aae306a      >physicsLab</EXPERIMENT      >");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>physicsLab</a>";
        CHECK(html == answer);
    }

    TEST_CASE("newline-in-content") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8R"(
<Experiment=642cf37a494746375aae306a      >te
 xt</EXPERIMENT      >
)");
        auto const& answer =
            u8"<br><a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>te<br>&nbsp;xt</a><br>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-id-flattened") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<Experiment=642cf37a494746375aae306a><experiment=642cf37a494746375aae306a>physicsLab</experiment></"
            u8"experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>physicsLab</a>";
        CHECK(html == answer);
    }

    TEST_CASE("outer-id-wins") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<Experiment=642cf37a494746375aae306b><experiment=642cf37a494746375aae306a>physicsLab</experiment></Experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306b\" "
            u8"internal>&lt;experiment=642cf37a494746375aae306a&gt;physicsLab</a>&lt;/Experiment&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-no-content") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test<eXperiment=642cf37a494746375aae306a>");
        auto const& answer = u8"test";
        CHECK(html == answer);
    }

    TEST_CASE("empty-tag-spliced-text") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"te<eXperiment=642cf37a494746375aae306a></experiment>st");
        auto const& answer = u8"test";
        CHECK(html == answer);
    }

    // test invalid tag
    TEST_CASE("incomplete-attribute-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"test<experiment=");
        auto const& answer = u8"test&lt;experiment=";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-id-keeps-tail") {
        auto const& input =
            u8"<experiment=642cf37a494746375aae306a>x<experiment=642cf37a494746375aae306a>"
            u8"<experiment=642CF37A494746375AAE306A><b>y</b></experiment></experiment>z</experiment>!";
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" internal>x<strong>y</strong>z</a>!";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == answer);
        CHECK(::pltxt2htm_test::inline_pltxt4unittest(input) == answer);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(input) == u8"x<strong>y</strong>z!");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) ==
              u8"<experiment=642cf37a494746375aae306a>x<b>y</b>z</experiment>!");
    }

    TEST_CASE("nested-id-mismatch-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<experiment=642cf37a494746375aae306a>physics<experiment=642cf37a494746375aae306b>L</experiment>ab</experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" internal>physics"
            u8"&lt;experiment=642cf37a494746375aae306b&gt;L</a>ab&lt;/experiment&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-tag-auto-closed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a>physicsLab");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>physicsLab</a>";
        CHECK(html == answer);
    }

    TEST_CASE("empty-element-dropped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"t<experiment=642cf37a494746375aae306a></experiment>t");
        auto const& answer = u8"tt";
        CHECK(html == answer);
    }

    TEST_CASE("empty-value-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=>t");
        auto const& answer = u8"&lt;experiment=&gt;t";
        CHECK(html == answer);
    }

    TEST_CASE("unterminated-close-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a></experiment");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>&lt;/experiment</a>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-different-id-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a>t<experiment=642cf37a494746375aae306b>ex</experiment>t</experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>t&lt;experiment=642cf37a494746375aae306b&gt;ex</a>t&lt;/experiment&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("nested-inside-italic-literal") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a><i><experiment=642cf37a494746375aae306b>c</experiment></i></experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal><em>&lt;experiment=642cf37a494746375aae306b&gt;c&lt;/experiment&gt;</em></a>";
        CHECK(html == answer);
    }

    TEST_CASE("angle-bracket-value-escaped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=<>test</experiment>");
        auto const& answer = u8"&lt;experiment=&lt;&gt;test&lt;/experiment&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("discussion-inside-experiment-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a>t<discussion=642cf37a494746375aae306b>ex</discussion>t</experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal>t&lt;discussion=642cf37a494746375aae306b&gt;ex&lt;/discussion&gt;t</a>";
        CHECK(html == answer);
    }

    TEST_CASE("discussion-inside-italic-literal") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<experiment=642cf37a494746375aae306a><i>t<discussion=642cf37a494746375aae306b>ex</discussion>t</i></experiment>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Experiment/642cf37a494746375aae306a\" "
            u8"internal><em>t&lt;discussion=642cf37a494746375aae306b&gt;ex&lt;/discussion&gt;t</em></a>";
        CHECK(html == answer);
    }

    TEST_CASE("experiment-inside-discussion-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=642cf37a494746375aae306a>t<experiment=642cf37a494746375aae306b>ex</experiment>t</discussion>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" "
            u8"internal>t&lt;experiment=642cf37a494746375aae306b&gt;ex&lt;/experiment&gt;t</a>";
        CHECK(html == answer);
    }

    TEST_CASE("experiment-inside-italic-literal") {
        auto html =
            ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<discussion=642cf37a494746375aae306a><i>t<experiment=642cf37a494746375aae306b>ex</experiment>t</i></discussion>");
        auto const& answer =
            u8"<a href=\"localhost:5173/p/Discussion/642cf37a494746375aae306a\" "
            u8"internal><em>t&lt;experiment=642cf37a494746375aae306b&gt;ex&lt;/experiment&gt;t</em></a>";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-verbatim") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<experiment=642cf37a494746375aae306a>text</experiment>");
        auto const& answer = u8"<experiment=642cf37a494746375aae306a>text</experiment>";
        CHECK(html == answer);
    }

    TEST_CASE("host-with-injected-markup") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(
            u8"<experiment=642cf37a494746375aae306a>exp</experiment>", u8"localhost:5173\" onclick=\"alert(1)<img src=x onerror=alert(2)>",
            u8"project", u8"visitor", u8"author", u8"coauthors");
        auto const& answer =
            u8"<a href=\"localhost:5173&quot; onclick=&quot;alert(1)&lt;img src=x "
            u8"onerror=alert(2)&gt;/p/Experiment/642cf37a494746375aae306a\" internal>exp</a>";
        CHECK(html == answer);
    }
}
