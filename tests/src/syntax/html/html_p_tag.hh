#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("html_p_tag") {
    TEST_CASE("basic-paragraph") {
        auto const& pltext = u8"<p>text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("uppercase-tag-whitespace") {
        auto const& pltext = u8"<P    >text</P  >";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("nested-color-span") {
        auto const& pltext = u8"<p><color=red>text</color></p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\"><span style=\"color:#FF0000;\">text</span></p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<color=#FF0000>text</color>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("mismatched-close-order") {
        auto const& pltext = u8"<p><color=red>text</p></color>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\"><span style=\"color:#FF0000;\">text&lt;/p&gt;</span></p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"<color=#FF0000>text<size=20>\uFF1C</size>/p<size=20>\uFF1E</size></color>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("nested-paragraph-literal") {
        auto const& pltext = u8"<p>text<p>text</p></p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">text&lt;p&gt;text</p>&lt;/p&gt;";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"text<size=20>\uFF1C</size>p<size=20>\uFF1E</size>text\n<size=20>\uFF1C</size>/p<size=20>\uFF1E</size>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("bare-unclosed-tag") {
        auto const& pltext = u8"<p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\"></p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("midline-tag-stays-literal") {
        auto const& pltext = u8"t<p></p>t";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"t&lt;p&gt;&lt;/p&gt;t";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"t<size=20>\uFF1C</size>p<size=20>\uFF1E</size><size=20>\uFF1C</size>/p<size=20>\uFF1E</size>t";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("unterminated-tag-literal") {
        auto const& pltext = u8"t<p></p";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"t&lt;p&gt;&lt;/p";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer =
            u8"t<size=20>\uFF1C</size>p<size=20>\uFF1E</size><size=20>\uFF1C</size>/p";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("newline-before-block") {
        auto const& pltext = u8"text\n<p>text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"text<br><p style=\"text-align:left\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text\ntext";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("existing-br-preserved") {
        auto const& pltext = u8"text<br><p>text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"text<br><p style=\"text-align:left\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text\ntext";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("html-parser-br-block") {
        auto const& pltext = u8"text<br><p>text</p>";
        auto html = ::pltxt2htm_test::pltxt4htmlunittest(pltext);
        auto const& answer = u8"text<br><p style=\"text-align:left\">text</p>";
        CHECK(html == answer);
    }

    // newline separates two block-level <p> tags
    TEST_CASE("single-newline-between-blocks") {
        auto const& pltext = u8"<p>a</p>\n<p>b</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">a</p><br><p style=\"text-align:left\">b</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"a\nb";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    // a blank line between two <p> tags renders as two <br>
    TEST_CASE("blank-line-between-blocks") {
        auto const& pltext = u8"<p>a</p>\n\n<p>b</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">a</p><br><br><p style=\"text-align:left\">b</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"a\n\nb";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    // multiple blank lines render as multiple <br>
    TEST_CASE("multiple-blank-lines-br") {
        auto const& pltext = u8"<p>a</p>\n\n\n<p>b</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">a</p><br><br><br><p style=\"text-align:left\">b</p>";
        CHECK(html == answer);
    }

    // trailing text after a closing </p> starts a new line
    TEST_CASE("trailing-text-newline") {
        auto const& pltext = u8"<p>a</p>text\n<p>b</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">a</p>text<br><p style=\"text-align:left\">b</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"a\ntext\nb";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    // a newline inside a <p> block renders as <br>
    TEST_CASE("newline-inside-block") {
        auto const& pltext = u8"<p>line1\nline2</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">line1<br>line2</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"line1\nline2";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    // a blank line inside a <p> block renders as two <br>
    TEST_CASE("blank-line-inside-block") {
        auto const& pltext = u8"<p>line1\n\nline3</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">line1<br><br>line3</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"line1\n\nline3";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    // text after a newline followed by a <p> block
    TEST_CASE("text-between-blocks") {
        auto const& pltext = u8"<p>a</p>\ntext\n<p>b</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">a</p><br>text<br><p style=\"text-align:left\">b</p>";
        CHECK(html == answer);
    }

    // a leading newline before a <p> block
    TEST_CASE("leading-newline-before-block") {
        auto const& pltext = u8"\n<p>a</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<br><p style=\"text-align:left\">a</p>";
        CHECK(html == answer);
    }

    // a trailing newline after a closing </p>
    TEST_CASE("trailing-newline-after-block") {
        auto const& pltext = u8"<p>a</p>\n";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">a</p><br>";
        CHECK(html == answer);
    }

    // an unclosed <p> at a line start still forms a block containing the newline
    TEST_CASE("unclosed-block-wraps-next") {
        auto const& pltext = u8"<p>a\n<p>b</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">a<br><p style=\"text-align:left\">b</p></p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"a\nb";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("trailing-text-same-line") {
        auto const& pltext = u8"<p>text</p>text";
        auto html = ::pltxt2htm_test::pltxt4htmlunittest(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">text</p>text";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text\ntext";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("center-text-alignment") {
        auto const& pltext = u8"<p style=\"text-align:center\">text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:center\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<align=center>text</align>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("right-text-alignment") {
        auto const& pltext = u8"<p style=\"text-align:right\">text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:right\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<align=right>text</align>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("justify-text-alignment") {
        auto const& pltext = u8"<p style=\"text-align:justify\">text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:justify\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<align=justified>text</align>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("extra-css-property-rejected") {
        // a style with an extra CSS property is not allowed; the tag is rejected
        auto const& pltext = u8"<p style=\"text-align:center;color:red\">text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"&lt;p&nbsp;style=&quot;text-align:center;color:red&quot;&gt;text&lt;/p&gt;";
        CHECK(html == answer);
    }

    // an extra non-style attribute is not allowed; the tag is rejected
    TEST_CASE("extra-attribute-rejected") {
        auto const& pltext = u8"<p id=\"x\" style=\"text-align:center\">text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"&lt;p&nbsp;id=&quot;x&quot;&nbsp;style=&quot;text-align:center&quot;&gt;text&lt;/p&gt;";
        CHECK(html == answer);
    }

    // a non-text-align style is rejected
    TEST_CASE("unsupported-style-rejected") {
        auto const& pltext = u8"<p style=\"color:red\">text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"&lt;p&nbsp;style=&quot;color:red&quot;&gt;text&lt;/p&gt;";
        CHECK(html == answer);
    }

    // left is the default, so no style attribute is emitted
    TEST_CASE("explicit-default-left-align") {
        auto const& pltext = u8"<p style=\"text-align:left\">text</p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">text</p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"text";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }

    TEST_CASE("bold-inside-centered-block") {
        auto const& pltext = u8"<p style=\"text-align:center\"><b>text</b></p>";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:center\"><strong>text</strong></p>";
        CHECK(html == answer);
        auto plunity_richtext = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_richtext_answer = u8"<align=center><b>text</b></align>";
        CHECK(plunity_richtext == plunity_richtext_answer);
    }
    TEST_CASE("unclosed-tag-closed-at-end-of-input") {
        // An open <p> that reaches the end of the input still closes around its text.
        auto const& pltext = u8"<p>text";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<p style=\"text-align:left\">text</p>";
        CHECK(html == answer);
    }
    TEST_CASE("nested-unclosed-tag-closed-at-end-of-input") {
        // A <p> nested in a blockquote is attached by the nested end-of-input path.
        auto const& pltext = u8"<blockquote><p>text";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<blockquote><p style=\"text-align:left\">text</p></blockquote>";
        CHECK(html == answer);
    }
}
