#pragma once

#include <benchmark/benchmark.h>
#include <pltxt2htm/ast/ast.hh>
#include <pltxt2htm/parser.hh>
#include "bench_inputs.hh"

// Helper: convert range(0) to std::size_t
inline auto as_size(::benchmark::State const& state) -> ::std::size_t {
    return static_cast<::std::size_t>(state.range(0));
}

// -------------------------------------------------------------------
// Parse fixtures — stores input string
// -------------------------------------------------------------------
struct PlainTextParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_plain_text(as_size(state));
    }
};

struct RichMarkdownParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_rich_markdown(as_size(state));
    }
};

struct PlTagsNestedParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_pl_tags_nested(as_size(state));
    }
};

struct PlTagsMixedParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_pl_tags_mixed(as_size(state));
    }
};

struct LatexHeavyParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_latex_heavy(as_size(state));
    }
};

struct StressLongLineParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_stress_long_line(as_size(state));
    }
};

struct StressManyLinesParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_stress_many_lines(as_size(state));
    }
};

struct AdversarialUnclosedParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_adversarial_unclosed(as_size(state));
    }
};

struct LargeTableParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_large_table(as_size(state));
    }
};

struct EscapeEntityAutoLinkParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_escape_entity_autolink(as_size(state));
    }
};

struct Utf8MixedParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_utf8_mixed(as_size(state));
    }
};

struct RedundantColorParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_redundant_color_nesting(as_size(state));
    }
};

struct AdjacentTextParseFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_adjacent_text_nodes(as_size(state));
    }
};

// -------------------------------------------------------------------
// End2End fixtures — stores input string
// -------------------------------------------------------------------
struct FullDocE2EFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_full_document(as_size(state));
    }
};

struct TerseDocE2EFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_terse_document(as_size(state));
    }
};

struct PlainDocE2EFixture : ::benchmark::Fixture {
    ::pltxt2htm::container::U8String input;

    void SetUp(::benchmark::State& state) override {
        input = make_plain_document(as_size(state));
    }
};

// -------------------------------------------------------------------
// AST builder helpers — construct ASTs directly for optimizer benches
// -------------------------------------------------------------------

inline auto build_nested_color_ast(::std::size_t depth) -> ::pltxt2htm::Ast {
    auto inner = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't');
    for (::std::size_t i = 0; i < depth; ++i) {
        ::pltxt2htm::Ast sub;
        sub.push_back(::std::move(inner));
        inner = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(sub), ::pltxt2htm::Color::try_init(u8"red").value().color);
    }
    ::pltxt2htm::Ast ast;
    ast.push_back(::std::move(inner));
    return ast;
}

inline auto build_adjacent_color_ast(::std::size_t count) -> ::pltxt2htm::Ast {
    ::pltxt2htm::Ast ast;
    for (::std::size_t i = 0; i < count; ++i) {
        ::pltxt2htm::Ast sub;
        sub.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));
        ast.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
            ::std::move(sub), ::pltxt2htm::Color::try_init(u8"red").value().color));
    }
    return ast;
}

inline auto build_mixed_redundant_ast(::std::size_t depth) -> ::pltxt2htm::Ast {
    auto inner = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't');
    for (::std::size_t i = 0; i < depth; ++i) {
        {
            ::pltxt2htm::Ast sub;
            sub.push_back(::std::move(inner));
            inner = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityI>(::std::move(sub));
        }
        {
            ::pltxt2htm::Ast sub;
            sub.push_back(::std::move(inner));
            inner = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityB>(::std::move(sub));
        }
        {
            ::pltxt2htm::Ast sub;
            sub.push_back(::std::move(inner));
            inner = ::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::UnityColor>(
                ::std::move(sub), ::pltxt2htm::Color::try_init(u8"red").value().color);
        }
    }
    ::pltxt2htm::Ast ast;
    ast.push_back(::std::move(inner));
    return ast;
}

inline auto build_html_span_ast(::std::size_t count) -> ::pltxt2htm::Ast {
    ::pltxt2htm::Ast ast;
    for (::std::size_t i = 0; i < count; ++i) {
        ::pltxt2htm::Ast sub;
        sub.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::Text>(u8't'));
        ast.push_back(::pltxt2htm::PlTxtNode::template emplace<::pltxt2htm::HtmlSpan>(
            ::std::move(sub),
            ::pltxt2htm::container::Optional<::pltxt2htm::Color>{::pltxt2htm::Color::try_init(u8"red").value().color},
            ::pltxt2htm::container::Optional<::pltxt2htm::FontSize>{::pltxt2htm::container::nullopt},
            ::pltxt2htm::container::Optional<::pltxt2htm::VerticalAlignValue>{::pltxt2htm::container::nullopt}));
    }
    return ast;
}
