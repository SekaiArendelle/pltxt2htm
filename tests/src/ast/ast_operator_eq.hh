#pragma once

#include <doctest_config.hh>

#include <pltxt2htm/ast/ast.hh>

TEST_SUITE("ast_operator_eq") {
    auto make_object_id(::pltxt2htm::container::U8StringView const text) -> ::pltxt2htm::PlObjectId {
        return ::pltxt2htm::PlObjectId::try_init(text).value();
    }

    // Empty/stateless nodes
    TEST_CASE("equal-line-break-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::LineBreak>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::LineBreak>();
        CHECK(a == b);
    }

    TEST_CASE("equal-space-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Space>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Space>();
        CHECK(a == b);
    }

    TEST_CASE("equal-html-break-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlBr>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlBr>();
        CHECK(a == b);
    }

    TEST_CASE("equal-html-rule-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlHr>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlHr>();
        CHECK(a == b);
    }

    TEST_CASE("equal-table-column-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableCol>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableCol>();
        CHECK(a == b);
    }

    TEST_CASE("equal-markdown-rule-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdHr>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdHr>();
        CHECK(a == b);
    }

    TEST_CASE("equal-project-macro-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlMacroProject>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlMacroProject>();
        CHECK(a == b);
    }

    TEST_CASE("equal-invalid-utf8-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::InvalidUtf8>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::InvalidUtf8>();
        CHECK(a == b);
    }

    // Different empty types should NOT be equal
    TEST_CASE("different-empty-node-types") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::LineBreak>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Space>();
        CHECK_FALSE(a == b);
    }

    TEST_CASE("different-html-node-types") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlBr>();
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlHr>();
        CHECK_FALSE(a == b);
    }

    // Text with same/different values
    TEST_CASE("equal-text-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A');
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A');
        CHECK(a == b);
    }

    TEST_CASE("different-text-nodes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A');
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'B');
        CHECK_FALSE(a == b);
    }

    // Group with empty sub-AST
    TEST_CASE("equal-empty-groups") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_b));
        CHECK(a == b);
    }

    // Group with non-empty sub-AST
    TEST_CASE("equal-groups-with-children") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'i'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'i'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_b));
        CHECK(a == b);
    }

    // Group with different sub-AST content
    TEST_CASE("different-group-children") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'i'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'o'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    // Group with different sub-AST size
    TEST_CASE("different-group-sizes") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'i'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    // HtmlH1 with sub-AST
    TEST_CASE("equal-html-heading-children") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'X'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'X'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_b));
        CHECK(a == b);
    }

    TEST_CASE("different-html-heading-children") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'X'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'Y'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    // HtmlBlockquote with nested sub-AST
    TEST_CASE("equal-nested-blockquotes") {
        ::pltxt2htm::Ast inner_a{};
        inner_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast outer_a{};
        outer_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(inner_a)));

        ::pltxt2htm::Ast inner_b{};
        inner_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast outer_b{};
        outer_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(inner_b)));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlBlockquote>(::std::move(outer_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlBlockquote>(::std::move(outer_b));
        CHECK(a == b);
    }

    // CodeFence without language
    TEST_CASE("equal-markdown-code-fences-without-language") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a),
            ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(::pltxt2htm::container::nullopt));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b),
            ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(::pltxt2htm::container::nullopt));
        CHECK(a == b);
    }

    // CodeFence with same language
    TEST_CASE("equal-markdown-code-fences-with-same-language") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        CHECK(a == b);
    }

    // CodeFence with different languages
    TEST_CASE("different-markdown-code-fence-languages") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"python"}));
        CHECK_FALSE(a == b);
    }

    // CodeFence: one has language, the other does not
    TEST_CASE("code-fence-language-presence-differs") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b),
            ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(::pltxt2htm::container::nullopt));
        CHECK_FALSE(a == b);
    }

    // CodeFence without language
    TEST_CASE("equal-html-pre-nodes-without-language") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a),
            ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(::pltxt2htm::container::nullopt));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b),
            ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(::pltxt2htm::container::nullopt));
        CHECK(a == b);
    }

    // CodeFence with same language
    TEST_CASE("equal-html-pre-nodes-with-same-language") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        CHECK(a == b);
    }

    // CodeFence with different languages
    TEST_CASE("different-html-pre-languages") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"python"}));
        CHECK_FALSE(a == b);
    }

    // CodeFence: one has language, the other does not
    TEST_CASE("html-pre-language-presence-differs") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_b),
            ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(::pltxt2htm::container::nullopt));
        CHECK_FALSE(a == b);
    }

    // MdLink with sub-AST and URL
    TEST_CASE("equal-markdown-links") {
        ::pltxt2htm::Ast text_a{};
        text_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast text_b{};
        text_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdLink>(
            ::std::move(text_a), ::pltxt2htm::Url::try_init(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdLink>(
            ::std::move(text_b), ::pltxt2htm::Url::try_init(u8"https://example.com").value());
        CHECK(a == b);
    }

    // MdLink with different URL
    TEST_CASE("markdown-links-with-different-urls") {
        ::pltxt2htm::Ast text_a{};
        text_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast text_b{};
        text_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdLink>(
            ::std::move(text_a), ::pltxt2htm::Url::try_init(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdLink>(
            ::std::move(text_b), ::pltxt2htm::Url::try_init(u8"https://example.org").value());
        CHECK_FALSE(a == b);
    }

    // MdImage with plain-text alt and URL
    TEST_CASE("equal-markdown-images") {
        ::pltxt2htm::PlainText alt_a{};
        alt_a.append_code_point(U'a');

        ::pltxt2htm::PlainText alt_b{};
        alt_b.append_code_point(U'a');

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdImage>(
            ::std::move(alt_a), ::pltxt2htm::Url::try_init(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdImage>(
            ::std::move(alt_b), ::pltxt2htm::Url::try_init(u8"https://example.com").value());
        CHECK(a == b);
    }

    // ListLiCheckbox (sub-AST + bool checked)
    TEST_CASE("equal-checked-list-items") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::ListLiCheckbox>(::std::move(ast_a), true);
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::ListLiCheckbox>(::std::move(ast_b), true);
        CHECK(a == b);
    }

    TEST_CASE("different-list-item-checkboxes") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::ListLiCheckbox>(::std::move(ast_a), true);
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::ListLiCheckbox>(::std::move(ast_b), false);
        CHECK_FALSE(a == b);
    }

    // TableTh / TableTd (sub-AST + TableAlign)
    TEST_CASE("equal-table-headers") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'h'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'h'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableTh>(::std::move(ast_a),
                                                                                      ::pltxt2htm::TableAlign::center);
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableTh>(::std::move(ast_b),
                                                                                      ::pltxt2htm::TableAlign::center);
        CHECK(a == b);
    }

    TEST_CASE("different-table-header-alignments") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'h'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'h'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableTh>(::std::move(ast_a),
                                                                                      ::pltxt2htm::TableAlign::left);
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableTh>(::std::move(ast_b),
                                                                                      ::pltxt2htm::TableAlign::center);
        CHECK_FALSE(a == b);
    }

    TEST_CASE("equal-table-cells") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'd'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'd'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableTd>(::std::move(ast_a),
                                                                                      ::pltxt2htm::TableAlign::right);
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::TableTd>(::std::move(ast_b),
                                                                                      ::pltxt2htm::TableAlign::right);
        CHECK(a == b);
    }

    // UnityColor (sub-AST + typed color)
    TEST_CASE("equal-unity-colors") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_a), ::pltxt2htm::Color::try_parse(u8"red").value().color);
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_b), ::pltxt2htm::Color::try_parse(u8"#FF0000").value().color);
        CHECK(a == b);
    }

    TEST_CASE("different-unity-colors") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_a), ::pltxt2htm::Color::try_parse(u8"red").value().color);
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_b), ::pltxt2htm::Color::try_parse(u8"blue").value().color);
        CHECK_FALSE(a == b);
    }

    // PlExperiment (sub-AST + ObjectId)
    TEST_CASE("equal-experiments") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlExperiment>(
            ::std::move(ast_a), make_object_id(u8"642cf37a494746375aae306a"));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlExperiment>(
            ::std::move(ast_b), make_object_id(u8"642cf37a494746375aae306a"));
        CHECK(a == b);
    }

    TEST_CASE("experiments-with-different-ids") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlExperiment>(
            ::std::move(ast_a), make_object_id(u8"642cf37a494746375aae306a"));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlExperiment>(
            ::std::move(ast_b), make_object_id(u8"642cf37a494746375aae306b"));
        CHECK_FALSE(a == b);
    }

    // UnitySize (sub-AST + FontSize)
    TEST_CASE("equal-unity-sizes") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnitySize>(
            ::std::move(ast_a), ::pltxt2htm::FontSize{14, ::pltxt2htm::Unit::px});
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnitySize>(
            ::std::move(ast_b), ::pltxt2htm::FontSize{14, ::pltxt2htm::Unit::px});
        CHECK(a == b);
    }

    TEST_CASE("different-unity-size-units") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnitySize>(
            ::std::move(ast_a), ::pltxt2htm::FontSize{14, ::pltxt2htm::Unit::px});
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnitySize>(
            ::std::move(ast_b), ::pltxt2htm::FontSize{16, ::pltxt2htm::Unit::px});
        CHECK_FALSE(a == b);
    }

    TEST_CASE("different-unity-size-values") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnitySize>(
            ::std::move(ast_a), ::pltxt2htm::FontSize{14, ::pltxt2htm::Unit::px});
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnitySize>(
            ::std::move(ast_b), ::pltxt2htm::FontSize{14, ::pltxt2htm::Unit::percent});
        CHECK_FALSE(a == b);
    }

    // PlExternal (sub-AST + Url)
    TEST_CASE("equal-external-nodes") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlExternal>(
            ::std::move(ast_a), ::pltxt2htm::Url::try_init(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlExternal>(
            ::std::move(ast_b), ::pltxt2htm::Url::try_init(u8"https://example.com").value());
        CHECK(a == b);
    }

    // MdEscape with same/different escaped characters
    TEST_CASE("equal-backslash-escapes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdEscape>(u8'\\');
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdEscape>(u8'\\');
        CHECK(a == b);
        CHECK(a.as_md_escape().get_character() == u8'\\');
    }

    TEST_CASE("equal-asterisk-escapes") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdEscape>(u8'*');
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdEscape>(u8'*');
        CHECK(a == b);
    }

    TEST_CASE("different-escape-characters") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdEscape>(u8'\\');
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdEscape>(u8'*');
        CHECK_FALSE(a == b);
    }

    // UnityI (sub-AST only)
    TEST_CASE("equal-unity-inline-nodes") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityI>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityI>(::std::move(ast_b));
        CHECK(a == b);
    }

    // UnityB (sub-AST only)
    TEST_CASE("equal-unity-block-nodes") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityB>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityB>(::std::move(ast_b));
        CHECK(a == b);
    }

    // Cross-type: same sub-AST, different wrapper type
    TEST_CASE("different-wrapper-types-with-same-content") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'i'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'i'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    TEST_CASE("different-wrapper-types-with-equal-empty-content") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'X'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'X'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlBlockquote>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    TEST_CASE("different-wrapper-types-with-same-child-node") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityI>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityB>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    TEST_CASE("different-wrapper-types-with-different-child-nodes") {
        ::pltxt2htm::Ast ast_a{};

        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::CodeFence>(
            ::std::move(ast_a), ::pltxt2htm::container::Optional<::pltxt2htm::container::U8String>(
                                    ::pltxt2htm::container::U8String{u8"cpp"}));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    // Sub-AST count mismatch
    TEST_CASE("different-sub-ast-item-counts") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'i'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'!'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'H'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Group>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    TEST_CASE("different-sub-ast-item-values") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'B'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_a));
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlH1>(::std::move(ast_b));
        CHECK_FALSE(a == b);
    }

    // Ast-level comparison (empty)
    TEST_CASE("equal-empty-asts") {
        ::pltxt2htm::Ast const ast_a{};
        ::pltxt2htm::Ast const ast_b{};
        CHECK(ast_a == ast_b);
    }

    // Ast-level comparison (single matching elements)
    TEST_CASE("equal-single-node-asts") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));

        CHECK(ast_a == ast_b);
    }

    // Ast-level comparison (multiple matching elements)
    TEST_CASE("equal-multi-node-asts") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'B'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'B'));

        CHECK(ast_a == ast_b);
    }

    // Ast-level comparison (different elements)
    TEST_CASE("different-ast-elements") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'B'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'C'));

        CHECK_FALSE(ast_a == ast_b);
    }

    // Ast-level comparison (different sizes)
    TEST_CASE("different-ast-sizes") {
        ::pltxt2htm::Ast ast_a{};
        ast_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));

        ::pltxt2htm::Ast ast_b{};
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A'));
        ast_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'B'));

        CHECK_FALSE(ast_a == ast_b);
    }

    // C++20 operator!= auto-generation
    TEST_CASE("text-inequality-operator") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A');
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'B');
        CHECK(a != b);
    }

    TEST_CASE("inequality-operator-for-equal-text") {
        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A');
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'A');
        CHECK_FALSE(a != b);
    }
}
