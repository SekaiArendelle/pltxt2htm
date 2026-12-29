#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("md_checkbox") {
    // ---- unchecked checkbox ----
    TEST_CASE("unchecked") {
        auto const& pltext = u8"- [ ] task";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<ul><li><input type=\"checkbox\" disabled>task</li></ul>";
        CHECK(html == answer);
        auto plunity = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_answer = u8"• ☐ task\n";
        CHECK(plunity == plunity_answer);
    }
    // ---- checked checkbox ----
    TEST_CASE("checked") {
        auto const& pltext = u8"- [x] done";
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(pltext);
        auto const& answer = u8"<ul><li><input type=\"checkbox\" disabled checked>done</li></ul>";
        CHECK(html == answer);
        auto plunity = ::pltxt2htm_test::pltxt2plunity_introduction(pltext);
        auto const& plunity_answer = u8"• ☑ done\n";
        CHECK(plunity == plunity_answer);
    }
    // ---- uppercase X ----
    TEST_CASE("uppercase-x") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"- [X] done");
        auto const& answer = u8"<ul><li><input type=\"checkbox\" disabled checked>done</li></ul>";
        CHECK(html == answer);
    }
    // ---- nested checkboxes ----
    TEST_CASE("nested") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"- [ ] parent\n  - [x] child");
        auto const& answer =
            u8"<ul><li><input type=\"checkbox\" disabled>parent<ul><li><input type=\"checkbox\" disabled "
            u8"checked>child</li></ul></li></ul>";
        CHECK(html == answer);
    }
    // ---- checkbox in mixed list ----
    TEST_CASE("mixed-with-normal-item") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"- [ ] task\n- normal");
        auto const& answer = u8"<ul><li><input type=\"checkbox\" disabled>task</li><li>normal</li></ul>";
        CHECK(html == answer);
    }
    // ---- [ ] without following space is not a checkbox ----
    TEST_CASE("missing-space-rejected") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"- [] not a checkbox");
        auto const& answer = u8"<ul><li>[]&nbsp;not&nbsp;a&nbsp;checkbox</li></ul>";
        CHECK(html == answer);
    }
    // ---- [x] without following space is not a checkbox ----
    TEST_CASE("missing-space-after-checked") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"- [x]not a checkbox");
        auto const& answer = u8"<ul><li>[x]not&nbsp;a&nbsp;checkbox</li></ul>";
        CHECK(html == answer);
    }
    TEST_CASE("plunity-ordered-checked") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"1. [x] item");
        auto const& answer = u8"1. ☑ item\n";
        CHECK(html == answer);
    }
    TEST_CASE("plunity-ordered-unchecked") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"1. [ ] item");
        auto const& answer = u8"1. ☐ item\n";
        CHECK(html == answer);
    }

    TEST_CASE("plunity-nested") {
        auto html = ::pltxt2htm_test::pltxt2plunity_introduction(u8"- parent\n  - [x] child");
        auto const& answer = u8"• parent\n  ∘ ☑ child\n";
        CHECK(html == answer);
    }

    TEST_CASE("heading-after-checkbox") {
        auto html = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"- [x] # **done**");
        auto const& answer =
            u8"<ul><li><input type=\"checkbox\" disabled checked>#&nbsp;<strong>done</strong></li></ul>";
        CHECK(html == answer);
    }
}
