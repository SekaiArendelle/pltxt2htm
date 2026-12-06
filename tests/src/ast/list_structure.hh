#pragma once

#include "doctest_config.hh"

#include <pltxt2htm/details/parser/html_parser.hh>
#include <pltxt2htm/pltxt2htm.hh>

TEST_SUITE("list_structure") {
    void check_nested_item_ownership(::pltxt2htm::Ast const& ast) {
        REQUIRE(ast.size() == 1);
        REQUIRE(ast[0].get_node_kind() == ::pltxt2htm::NodeKind::list_ul);
        auto const& items = ast[0].as_list_ul().get_subast();
        REQUIRE(items.size() == 2);
        REQUIRE(items[0].get_node_kind() == ::pltxt2htm::NodeKind::list_li);
        REQUIRE(items[1].get_node_kind() == ::pltxt2htm::NodeKind::list_li);
        auto const& first_body = items[0].as_list_li().get_subast();
        REQUIRE(first_body.size() == 2);
        CHECK(first_body[0].get_node_kind() == ::pltxt2htm::NodeKind::text);
        REQUIRE(first_body[1].get_node_kind() == ::pltxt2htm::NodeKind::list_ul);
        auto const& nested_items = first_body[1].as_list_ul().get_subast();
        REQUIRE(nested_items.size() == 1);
        CHECK(nested_items[0].get_node_kind() == ::pltxt2htm::NodeKind::list_li);
        CHECK(items[1].as_list_li().get_subast().size() == 1);
    }

    TEST_CASE("nested-list-belongs-to-item-in-each-frontend") {
        constexpr auto html =
            ::pltxt2htm::container::U8StringView{u8"<ul><li>a<ul><li>b</li></ul></li><li>c</li></ul>"};
        ::pltxt2htm::Ast asts[]{
            ::pltxt2htm::parse_pltxt(u8"- a\n  - b\n- c"),
            ::pltxt2htm::parse_pltxt(html),
            ::pltxt2htm::details::parse_pltxt_html(html),
        };
        for (auto& ast : asts) {
            check_nested_item_ownership(ast);
            ::pltxt2htm::optimize_ast(ast);
            check_nested_item_ownership(ast);
        }
    }

    void check_checkbox_sublists(::pltxt2htm::Ast const& ast) {
        REQUIRE(ast.size() == 1);
        REQUIRE(ast[0].get_node_kind() == ::pltxt2htm::NodeKind::list_ul);
        auto const& items = ast[0].as_list_ul().get_subast();
        REQUIRE(items.size() == 2);
        REQUIRE(items[0].get_node_kind() == ::pltxt2htm::NodeKind::list_li_checkbox);
        CHECK(items[0].as_list_li_checkbox().is_checked());
        REQUIRE(items[1].get_node_kind() == ::pltxt2htm::NodeKind::list_li);
        auto const& body = items[0].as_list_li_checkbox().get_subast();
        REQUIRE(body.size() == 3);
        CHECK(body[0].get_node_kind() == ::pltxt2htm::NodeKind::text);
        REQUIRE(body[1].get_node_kind() == ::pltxt2htm::NodeKind::list_ol);
        CHECK(body[1].as_list_ol().get_start() == 7);
        auto const& ordered_items = body[1].as_list_ol().get_subast();
        REQUIRE(ordered_items.size() == 1);
        CHECK(ordered_items[0].get_node_kind() == ::pltxt2htm::NodeKind::list_li);
        REQUIRE(body[2].get_node_kind() == ::pltxt2htm::NodeKind::list_ul);
        auto const& unordered_items = body[2].as_list_ul().get_subast();
        REQUIRE(unordered_items.size() == 1);
        CHECK(unordered_items[0].get_node_kind() == ::pltxt2htm::NodeKind::list_li);
    }

    TEST_CASE("consecutive-mixed-sublists-share-their-checkbox-owner") {
        constexpr auto html = ::pltxt2htm::container::U8StringView{
            u8"<ul><li><input type=\"checkbox\" disabled checked>a<ol start=\"7\"><li>b</li></ol>"
            u8"<ul><li>c</li></ul></li><li>d</li></ul>"};
        ::pltxt2htm::Ast asts[]{
            // Dedenting from four spaces to two closes the ordered sublist.
            ::pltxt2htm::parse_pltxt(u8"- [x] a\n    7. b\n  - c\n- d"),
            ::pltxt2htm::parse_pltxt(html),
            ::pltxt2htm::details::parse_pltxt_html(html),
        };
        for (auto& ast : asts) {
            check_checkbox_sublists(ast);
            ::pltxt2htm::optimize_ast(ast);
            check_checkbox_sublists(ast);
        }
    }

    TEST_CASE("rendering-without-optimization-preserves-item-whitespace-and-breaks") {
        ::pltxt2htm::container::U8StringView const inputs[]{
            u8"- a \t\n  - b",
            u8"<ul><li>a&#32;&#9;<ul><li>b</li></ul></li></ul>",
        };
        for (auto const input : inputs) {
            auto html = ::pltxt2htm::pltxt2fixedadv_html<false>(input, {}, {}, {}, {}, {});
            CHECK(html == u8"<ul><li>a&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<ul><li>b</li></ul></li></ul>");
            auto plunity = ::pltxt2htm::pltxt2plunity_introduction<false>(input, {}, {}, {}, {});
            CHECK(plunity == u8"\u2022 a\u00A0\t\n  \u2218 b\n");
        }
    }

    TEST_CASE("nested-list-is-outside-unclosed-item-formatting") {
        auto ast = ::pltxt2htm::parse_pltxt(u8"- <b>a\n  - b");
        ::pltxt2htm::optimize_ast(ast);
        REQUIRE(ast.size() == 1);
        auto const& items = ast[0].as_list_ul().get_subast();
        REQUIRE(items.size() == 1);
        auto const& body = items[0].as_list_li().get_subast();
        REQUIRE(body.size() == 2);
        REQUIRE(body[0].get_node_kind() == ::pltxt2htm::NodeKind::unity_b);
        CHECK(body[0].as_unity_b().get_subast().size() == 1);
        CHECK(body[1].get_node_kind() == ::pltxt2htm::NodeKind::list_ul);
    }

    TEST_CASE("empty-parent-item-owns-its-nested-list") {
        constexpr auto html = ::pltxt2htm::container::U8StringView{u8"<ul><li><ul><li>x</li></ul></li></ul>"};
        ::pltxt2htm::Ast asts[]{
            ::pltxt2htm::parse_pltxt(u8"- \n  - x"),
            ::pltxt2htm::parse_pltxt(html),
            ::pltxt2htm::details::parse_pltxt_html(html),
        };
        for (auto& ast : asts) {
            ::pltxt2htm::optimize_ast(ast);
            REQUIRE(ast.size() == 1);
            auto const& items = ast[0].as_list_ul().get_subast();
            REQUIRE(items.size() == 1);
            auto const& body = items[0].as_list_li().get_subast();
            REQUIRE(body.size() == 1);
            CHECK(body[0].get_node_kind() == ::pltxt2htm::NodeKind::list_ul);
        }
    }
}
