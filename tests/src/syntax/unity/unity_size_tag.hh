#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("unity_size_tag") {
    TEST_CASE("size-ten-becomes-5px") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=10>hello</size>");
        auto const& answer = u8"<span style=\"font-size:5px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("size-one-becomes-1px") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=1>hello</size>");
        auto const& answer = u8"<span style=\"font-size:1px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("zero-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=0>hello</size>");
        auto const& answer = u8"<span style=\"font-size:0px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("leading-zero-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=00>hello</size>");
        auto const& answer = u8"<span style=\"font-size:0px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("zero-keeps-content-and-nested-absolute-size") {
        auto const& input = u8"<size=0>hidden<size=32>visible</size>tail</size>";
        auto const& html =
            u8"<span style=\"font-size:0px;\">hidden"
            u8"<span style=\"font-size:16px;\">visible</span>tail</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == html);
        CHECK(::pltxt2htm_test::pltxt2roundtrip_htmld(input) == html);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) == input);
    }

    TEST_CASE("roundtrip-size-one") {
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<size=1>hello</size>");
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("roundtrip-leading-zero") {
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<size=00>hello</size>");
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("roundtrip-at-domain-max") {
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<size=1000000>hello</size>");
        auto const& answer = u8"<span style=\"font-size:500000px;\">hello</span>";
        CHECK(html == answer);
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("above-domain-max-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=1000001>hello</size>");
        auto const& answer = u8"&lt;size=1000001&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("roundtrip-long-fraction-stays-stable") {
        // Regression: a formatter must only emit strings that the parser reads back to the same
        // value. A long fraction such as this one used to be emitted from an unverified
        // candidate, so the second pass produced a different decimal and the roundtrip drifted.
        auto const& pltext = u8"<size=175.002439047em>hello</size>";
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(pltext);
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("tiny-positive-em-accepted-and-roundtrips") {
        auto const& input = u8"<size=0.0000000000000000001em>text</size>";
        auto const& answer = u8"<span style=\"font-size:0.0000000000000000001em;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == answer);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(input) == input);
        auto const html = ::pltxt2htm_test::pltxt2roundtrip_htmld(input);
        CHECK(html == answer);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(html) == html);
    }

    TEST_CASE("smallest-positive-subnormal-unitless-becomes-1px") {
        auto const& input =
            u8"<size=0.000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"000000000005>text</size>";
        auto const& answer = u8"<span style=\"font-size:1px;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == answer);
        CHECK(::pltxt2htm_test::pltxt2roundtrip_htmld(input) == answer);
    }

    TEST_CASE("smallest-positive-subnormal-px-becomes-1px") {
        auto const& input =
            u8"<size=0.000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"00000000000000000000000000000000000000000000000000000000000000000000000000000000"
            u8"000000000005px>text</size>";
        auto const& answer = u8"<span style=\"font-size:1px;\">text</span>";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(input) == answer);
        CHECK(::pltxt2htm_test::pltxt2roundtrip_htmld(input) == answer);
    }

    TEST_CASE("size-eleven-becomes-6px") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=11>hello</size>");
        auto const& answer = u8"<span style=\"font-size:6px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("case-insensitive-with-spaces") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<SIZE=11   >hello</siZE  >");
        auto const& answer = u8"<span style=\"font-size:6px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-tag-auto-closed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=11>hello");
        auto const& answer = u8"<span style=\"font-size:6px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("unclosed-no-content") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"hello<size=11>");
        auto const& answer = u8"hello";
        CHECK(html == answer);
    }

    TEST_CASE("two-open-tags-inner-wins") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"hello<size=9><size=11>world");
        auto const& answer = u8"hello<span style=\"font-size:6px;\">world</span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-different-size") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=9>hello<size=11>world</size></size>");
        auto const& answer = u8"<span style=\"font-size:5px;\">hello<span style=\"font-size:6px;\">world</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-same-size-flattened") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=10>hello<size=10>world</size></size>");
        auto const& answer = u8"<span style=\"font-size:5px;\">helloworld</span>";
        CHECK(html == answer);
    }

    TEST_CASE("empty-element-dropped") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"t<size=10></size>t");
        auto const& answer = u8"tt";
        CHECK(html == answer);
    }

    TEST_CASE("unterminated-close-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=10></size");
        auto const& answer = u8"<span style=\"font-size:5px;\">&lt;/size</span>";
        CHECK(html == answer);
    }

    TEST_CASE("nested-italic") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=10><i>test</i></size>");
        auto const& answer = u8"<span style=\"font-size:5px;\"><em>test</em></span>";
        CHECK(html == answer);
    }

    TEST_CASE("empty-value-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=>text");
        auto const& answer = u8"&lt;size=&gt;text";
        CHECK(html == answer);
    }

    TEST_CASE("space-value-literal") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size= >text");
        auto const& answer = u8"&lt;size=&nbsp;&gt;text";
        CHECK(html == answer);
    }

    TEST_CASE("overflow-rejected") {
        if constexpr (sizeof(::std::size_t) <= 8) {
            auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=999999999999999999999999>hello</size>");
            auto const& answer = u8"&lt;size=999999999999999999999999&gt;hello&lt;/size&gt;";
            CHECK(html == answer);
        }
    }

    TEST_CASE("plunity-verbatim") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<size=12>text</size>");
        auto const& answer = u8"<size=12>text</size>";
        CHECK(html == answer);
    }

    TEST_CASE("px-unit") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7px>text</size>");
        auto const& answer = u8"<span style=\"font-size:4px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-fractional") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=12.5px>text</size>");
        auto const& answer = u8"<span style=\"font-size:7px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-case-insensitive-tag-with-spaces") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<SIZE=7px \t>text</siZE  >");
        auto const& answer = u8"<span style=\"font-size:4px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-unclosed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7px>text");
        auto const& answer = u8"<span style=\"font-size:4px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-nested-unitless-same-flattened") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7px>hello<size=7>world</size></size>");
        auto const& answer = u8"<span style=\"font-size:4px;\">helloworld</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-domain-maximum") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=1000000px>text</size>");
        auto const& answer = u8"<span style=\"font-size:500000px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-accept-0px") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=0px>text</size>");
        auto const& answer = u8"<span style=\"font-size:0px;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-1000001px") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=1000001px>text</size>");
        auto const& answer = u8"&lt;size=1000001px&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-7p") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7p>text</size>");
        auto const& answer = u8"&lt;size=7p&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-7PX") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7PX>text</size>");
        auto const& answer = u8"&lt;size=7PX&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-7pX") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7pX>text</size>");
        auto const& answer = u8"&lt;size=7pX&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-7Px") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7Px>text</size>");
        auto const& answer = u8"&lt;size=7Px&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-7pxx") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7pxx>text</size>");
        auto const& answer = u8"&lt;size=7pxx&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-7px%") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7px%>text</size>");
        auto const& answer = u8"&lt;size=7px%&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-reject-7empx") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7empx>text</size>");
        auto const& answer = u8"&lt;size=7empx&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("px-separated-unit-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=7 px>text</size>");
        auto const& answer = u8"&lt;size=7&nbsp;px&gt;text&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-px-normalized-to-unitless") {
        auto text = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<size=7px>text</size>");
        CHECK(text == u8"<size=7>text</size>");
        auto fractional = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<size=12.5px>text</size>");
        CHECK(fractional == u8"<size=12.5>text</size>");
    }

    TEST_CASE("roundtrip-px") {
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<size=7px>text</size>");
        CHECK(html == u8"<span style=\"font-size:4px;\">text</span>");
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("percent-unit") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=80%>hello</size>");
        auto const& answer = u8"<span style=\"font-size:80%;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-case-insensitive") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<SIZE=80%>hello</siZE>");
        auto const& answer = u8"<span style=\"font-size:80%;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-hundred") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=100%>hello</size>");
        auto const& answer = u8"<span style=\"font-size:100%;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-unclosed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=80%>hello");
        auto const& answer = u8"<span style=\"font-size:80%;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-zero-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=0%>hello</size>");
        auto const& answer = u8"<span style=\"font-size:0%;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-leading-zero-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=00%>hello</size>");
        auto const& answer = u8"<span style=\"font-size:0%;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-nested-same-flattened") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=80%>hello<size=80%>world</size></size>");
        auto const& answer = u8"<span style=\"font-size:80%;\">helloworld</span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-nested-different-kept") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=80%>hello<size=80>world</size></size>");
        auto const& answer =
            u8"<span style=\"font-size:80%;\">hello<span style=\"font-size:40px;\">world</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("percent-nested-italic") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=80%><i>test</i></size>");
        auto const& answer = u8"<span style=\"font-size:80%;\"><em>test</em></span>";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-percent") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<size=80%>text</size>");
        auto const& answer = u8"<size=80%>text</size>";
        CHECK(html == answer);
    }

    TEST_CASE("html-span-missing-semicolon") {
        auto html = ::pltxt2htm_test::pltxt4htmlunittest(u8"<span style=\"font-size:80%\">x</span>");
        auto const& answer = u8"<span style=\"font-size:80%;\">x</span>";
        CHECK(html == answer);
    }

    TEST_CASE("roundtrip-percent") {
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<size=80%>hello</size>");
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("em-unit") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=2em>hello</size>");
        auto const& answer = u8"<span style=\"font-size:2em;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("em-case-insensitive") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<SIZE=2em   >hello</siZE>");
        auto const& answer = u8"<span style=\"font-size:2em;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("em-unclosed") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=2em>hello");
        auto const& answer = u8"<span style=\"font-size:2em;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("em-zero-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=0em>hello</size>");
        auto const& answer = u8"<span style=\"font-size:0em;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("em-leading-zero-accepted") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=00em>hello</size>");
        auto const& answer = u8"<span style=\"font-size:0em;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("em-uppercase-rejected") {
        // uppercase em unit rejected (lowercase "em" only)
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=2EM>hello</size>");
        auto const& answer = u8"&lt;size=2EM&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("em-partial-rejected") {
        // partial em rejected
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=2e>hello</size>");
        auto const& answer = u8"&lt;size=2e&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("mixed-percent-em-nested") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=80%>hello<size=2em>world</size></size>");
        auto const& answer = u8"<span style=\"font-size:80%;\">hello<span style=\"font-size:2em;\">world</span></span>";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-em") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<size=2em>text</size>");
        auto const& answer = u8"<size=2em>text</size>";
        CHECK(html == answer);
    }

    TEST_CASE("roundtrip-em") {
        auto html = ::pltxt2htm_test::pltxt2roundtrip_htmld(u8"<size=2em>hello</size>");
        auto reparsed_html = ::pltxt2htm_test::pltxt4htmlunittest(html);
        CHECK(reparsed_html == html);
    }

    TEST_CASE("fractional-size") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=12.5>hello</size>");
        auto const& answer = u8"<span style=\"font-size:7px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-rounding-down") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=11.5>hello</size>");
        auto const& answer = u8"<span style=\"font-size:6px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-multi-digit") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=12.25>hello</size>");
        auto const& answer = u8"<span style=\"font-size:7px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-trailing-junk-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=12.5x>hello</size>");
        auto const& answer = u8"&lt;size=12.5x&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("leading-plus-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=+5>hello</size>");
        auto const& answer = u8"&lt;size=+5&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("negative-value-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=-5>hello</size>");
        auto const& answer = u8"&lt;size=-5&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("exponent-notation-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=1e5>hello</size>");
        auto const& answer = u8"&lt;size=1e5&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-domain-maximum-rejected-above-bound") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=1000000.5>hello</size>");
        auto const& answer = u8"&lt;size=1000000.5&gt;hello&lt;/size&gt;";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-fractional") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<size=12.5>text</size>");
        auto const& answer = u8"<size=12.5>text</size>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-percent") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=2.5%>hello</size>");
        auto const& answer = u8"<span style=\"font-size:2.5%;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-em") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=2.5em>hello</size>");
        auto const& answer = u8"<span style=\"font-size:2.5em;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-fractional-em") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"<size=2.5em>text</size>");
        auto const& answer = u8"<size=2.5em>text</size>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-below-one") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=0.5>hello</size>");
        auto const& answer = u8"<span style=\"font-size:1px;\">hello</span>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-em-below-one") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=0.8em>text</size>");
        auto const& answer = u8"<span style=\"font-size:0.8em;\">text</span>";
        CHECK(html == answer);
    }

    TEST_CASE("fractional-nested-same-flattened") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=12.5><size=12.5>world</size></size>");
        auto const& answer = u8"<span style=\"font-size:7px;\">world</span>";
        CHECK(html == answer);
    }

    TEST_CASE("trailing-dot-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=12.>text");
        auto const& answer = u8"&lt;size=12.&gt;text";
        CHECK(html == answer);
    }

    TEST_CASE("leading-dot-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=.5>text");
        auto const& answer = u8"&lt;size=.5&gt;text";
        CHECK(html == answer);
    }

    TEST_CASE("two-dots-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<size=12.5.6>text");
        auto const& answer = u8"&lt;size=12.5.6&gt;text";
        CHECK(html == answer);
    }
}
