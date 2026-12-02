#pragma once

#include "doctest_config.hh"

#include <pltxt2htm/ast/ast.hh>

TEST_SUITE("ast_operator_eq") {
    auto make_object_id(::pltxt2htm::container::U8StringView const text) -> ::pltxt2htm::PlObjectId {
        return ::pltxt2htm::PlObjectId::try_make(text).value();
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
            ::std::move(text_a), ::pltxt2htm::Url::try_make(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdLink>(
            ::std::move(text_b), ::pltxt2htm::Url::try_make(u8"https://example.com").value());
        CHECK(a == b);
    }

    // MdLink with different URL
    TEST_CASE("markdown-links-with-different-urls") {
        ::pltxt2htm::Ast text_a{};
        text_a.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        ::pltxt2htm::Ast text_b{};
        text_b.emplace_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8'a'));

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdLink>(
            ::std::move(text_a), ::pltxt2htm::Url::try_make(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdLink>(
            ::std::move(text_b), ::pltxt2htm::Url::try_make(u8"https://example.org").value());
        CHECK_FALSE(a == b);
    }

    // InlineText preserves valid UTF-8 for every code point.
    TEST_CASE("inline-text-preserves-valid-utf8") {
        ::pltxt2htm::InlineText text{};
        text.append_code_point(char32_t{0x10FFFF});
        text.append_code_point(char32_t{0xD800});
        text.append_code_point(char32_t{0x110000});
        auto const expected = ::pltxt2htm::container::U8String{u8"\U0010FFFF\uFFFD\uFFFD"};
        auto encoded = ::pltxt2htm::container::U8String{};
        text.append_utf8_to(encoded);
        CHECK(encoded == expected);
    }

    // InlineText preserves tab, rejects line feed, canonicalizes spaces to the no-break form, and replaces other
    // ASCII controls.
    TEST_CASE("inline-text-normalizes-controls-and-spaces") {
        auto const replacement = ::pltxt2htm::container::U8String{u8"\uFFFD"};
        for (char32_t control{}; control < char32_t{0x20}; ++control) {
            if (control == U'\t') {
                continue;
            }
            ::pltxt2htm::InlineText text{};
            text.append_code_point(control);
            auto encoded = ::pltxt2htm::container::U8String{};
            text.append_utf8_to(encoded);
            CHECK(encoded == replacement);
        }
        ::pltxt2htm::InlineText text{};
        text.append_code_point(char32_t{0x7F});
        auto encoded = ::pltxt2htm::container::U8String{};
        text.append_utf8_to(encoded);
        CHECK(encoded == replacement);

        ::pltxt2htm::InlineText boundaries{};
        boundaries.append_code_point(U'\t');
        boundaries.append_code_point(U'\n');
        boundaries.append_code_point(U' ');
        boundaries.append_code_point(U'~');
        boundaries.append_code_point(char32_t{0x80});
        auto const expected = ::pltxt2htm::container::U8String{u8"\t\uFFFD\u00A0~\u0080"};
        encoded.clear();
        boundaries.append_utf8_to(encoded);
        CHECK(encoded == expected);

        // U+0020 and U+00A0 are the same Physics-Lab space token, so both must be stored identically.
        ::pltxt2htm::InlineText ascii_space{};
        ascii_space.append_code_point(U' ');
        ::pltxt2htm::InlineText no_break_space{};
        no_break_space.append_code_point(char32_t{0xA0});
        auto ascii_space_text = ::pltxt2htm::container::U8String{};
        auto no_break_space_text = ::pltxt2htm::container::U8String{};
        ascii_space.append_utf8_to(ascii_space_text);
        no_break_space.append_utf8_to(no_break_space_text);
        CHECK(ascii_space_text == no_break_space_text);
        CHECK(ascii_space_text == ::pltxt2htm::container::U8String{u8"\u00A0"});
    }

    // UTF-8 appends consume one sequence and preserve invalid-prefix recovery.
    TEST_CASE("inline-text-appends-one-utf8-sequence") {
        ::pltxt2htm::InlineText text{};
        CHECK(text.append_first_utf8_code_point(u8"") == 0);
        auto encoded = ::pltxt2htm::container::U8String{};
        text.append_utf8_to(encoded);
        CHECK(encoded == ::pltxt2htm::container::U8String{});
        CHECK(text.append_first_utf8_code_point(u8"Ax") == 1);
        CHECK(text.append_first_utf8_code_point(u8"\u00A2x") == 2);
        CHECK(text.append_first_utf8_code_point(u8"\u20ACx") == 3);
        CHECK(text.append_first_utf8_code_point(u8"\U0001F600x") == 4);
        CHECK(text.append_first_utf8_code_point(u8"\t") == 1);
        CHECK(text.append_first_utf8_code_point(u8"\n") == 1);
        // Use explicit code units for malformed UTF-8: MSVC encodes hex escapes in
        // u8 literals as code points instead of preserving the raw bytes.
        constexpr char8_t incomplete_sequence[]{0xE2, 0x82, char8_t{'x'}, char8_t{0}};
        CHECK(text.append_first_utf8_code_point(incomplete_sequence) == 2);
        constexpr char8_t overlong_sequence[]{0xC0, 0xAF, char8_t{0}};
        CHECK(text.append_first_utf8_code_point(overlong_sequence) == 2);
        constexpr char8_t invalid_lead_byte[]{0xFF, char8_t{0}};
        CHECK(text.append_first_utf8_code_point(invalid_lead_byte) == 1);
        auto const expected = ::pltxt2htm::container::U8String{u8"A\u00A2\u20AC\U0001F600\t\uFFFD\uFFFD\uFFFD\uFFFD"};
        encoded.clear();
        text.append_utf8_to(encoded);
        CHECK(encoded == expected);
    }

    TEST_CASE("inline-text-character-references-share-code-point-semantics") {
        struct ReferenceCase {
            ::pltxt2htm::container::U8StringView source;
            char32_t code_point;
        };

        for (auto const& reference :
             ::pltxt2htm::container::to_array<ReferenceCase>({{u8"&amp;", U'&'},
                                                              {u8"&#38;", U'&'},
                                                              {u8"&quot;", U'\"'},
                                                              {u8"&apos;", U'\''},
                                                              {u8"&lt;", U'<'},
                                                              {u8"&gt;", U'>'},
                                                              {u8"&#32;", U' '},
                                                              {u8"&nbsp;", char32_t{0xA0}},
                                                              {u8"&NonBreakingSpace;", char32_t{0xA0}},
                                                              {u8"&#9;", U'\t'},
                                                              {u8"&Tab;", U'\t'},
                                                              {u8"&#10;", U'\n'},
                                                              {u8"&NewLine;", U'\n'},
                                                              {u8"&#13;", U'\r'},
                                                              {u8"&#1;", char32_t{1}},
                                                              {u8"&#0;", char32_t{}},
                                                              {u8"&#xD800;", char32_t{0xD800}},
                                                              {u8"&#1114112;", char32_t{0x110000}}})) {
            CAPTURE(reference.source);
            ::pltxt2htm::InlineText decoded{};
            auto const consumed = decoded.append_html_character_reference(reference.source);
            REQUIRE(consumed.has_value());
            CHECK(consumed.value() == reference.source.size());
            ::pltxt2htm::InlineText semantic{};
            semantic.append_code_point(reference.code_point);
            CHECK(decoded == semantic);
        }

        ::pltxt2htm::InlineText decoded{};
        REQUIRE(decoded.append_html_character_reference(u8"&NotEqualTilde;").has_value());
        ::pltxt2htm::InlineText semantic{};
        semantic.append_code_point(char32_t{0x2242});
        semantic.append_code_point(char32_t{0x0338});
        CHECK(decoded == semantic);
    }

    TEST_CASE("inline-text-invalid-reference-does-not-append") {
        ::pltxt2htm::InlineText text{};
        text.append_code_point(U'x');
        for (auto const source : ::pltxt2htm::container::to_array<::pltxt2htm::container::U8StringView>(
                 {u8"", u8"&bogus;", u8"&amp", u8"&#xGG;", u8"&#;", u8"plain"})) {
            CHECK_FALSE(text.append_html_character_reference(source).has_value());
            auto encoded = ::pltxt2htm::container::U8String{};
            text.append_utf8_to(encoded);
            CHECK(encoded == ::pltxt2htm::container::U8String{u8"x"});
        }
    }

    TEST_CASE("inline-text-decodes-once-and-stores-normalized-utf8") {
        ::pltxt2htm::InlineText text{};
        text.append_html_text(u8"A \t&amp;nbsp;&NotEqualTilde;&unknown;\n");
        auto const expected = ::pltxt2htm::container::U8String{u8"A\u00A0\t&nbsp;\u2242\u0338&unknown;\uFFFD"};
        ::pltxt2htm::container::U8String encoded{};
        text.append_utf8_to(encoded);
        CHECK(encoded == expected);
        CHECK(text.size() == expected.size());
        CHECK(::pltxt2htm::container::U8String{text.begin(), text.end()} == expected);

        auto attribute = ::pltxt2htm::container::U8String{};
        text.append_as_html_attribute(attribute);
        CHECK(attribute == u8"A&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&amp;nbsp;\u2242\u0338&amp;unknown;\uFFFD");
    }

    // MdImage with inline-text alt and URL
    TEST_CASE("equal-markdown-images") {
        ::pltxt2htm::InlineText alt_a{};
        alt_a.append_code_point(U'a');

        ::pltxt2htm::InlineText alt_b{};
        alt_b.append_code_point(U'a');

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdImage>(
            ::std::move(alt_a), ::pltxt2htm::Url::try_make(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::MdImage>(
            ::std::move(alt_b), ::pltxt2htm::Url::try_make(u8"https://example.com").value());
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

    // UnityColor (sub-AST + color string)
    TEST_CASE("equal-unity-colors") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_a), ::pltxt2htm::container::U8String{u8"red"});
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_b), ::pltxt2htm::container::U8String{u8"red"});
        CHECK(a == b);
    }

    TEST_CASE("different-unity-colors") {
        ::pltxt2htm::Ast ast_a{};
        ::pltxt2htm::Ast ast_b{};

        auto const a = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_a), ::pltxt2htm::container::U8String{u8"red"});
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(ast_b), ::pltxt2htm::container::U8String{u8"blue"});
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
            ::std::move(ast_a), ::pltxt2htm::Url::try_make(u8"https://example.com").value());
        auto const b = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::PlExternal>(
            ::std::move(ast_b), ::pltxt2htm::Url::try_make(u8"https://example.com").value());
        CHECK(a == b);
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
}
