/**
 * @file parse.hh
 * @brief Language-specific fenced-code parsers that emit semantic code AST nodes.
 */

#pragma once

#include <cstddef>
#include <utility>
#include "../../../ast/code/ast.hh"
#include "../../contracts.hh"
#include "common.hh"
#include "syntax.hh"
#include "../../utils.hh"
#include "../../macros/push_contracts.hh"

namespace pltxt2htm::details {

constexpr void append_code_syntax_ast(::pltxt2htm::container::U8String& source,
                                      ::pltxt2htm::container::U8String& destination) noexcept {
    ::pltxt2htm::details::append_code_syntax_text(source, destination);
}

constexpr void append_code_syntax_ast(::pltxt2htm::container::U8String& source,
                                      ::pltxt2htm::HighlightedCodeAst& destination) noexcept;

constexpr void append_colored_code_syntax_ast(::pltxt2htm::container::U8String& token_ast, SyntaxTokenKind const kind,
                                              ::pltxt2htm::HighlightedCodeAst& destination) noexcept;

constexpr void append_code_syntax_kind(::pltxt2htm::container::U8String& text,
                                       ::pltxt2htm::CodeHighlightKind const kind,
                                       ::pltxt2htm::HighlightedCodeAst& destination) noexcept {
    destination.append(::pltxt2htm::container::U8StringView{text.data(), text.size()}, kind);
    text.clear();
}

constexpr void append_code_syntax_ast(::pltxt2htm::container::U8String& source,
                                      ::pltxt2htm::HighlightedCodeAst& destination) noexcept {
    ::pltxt2htm::details::append_code_syntax_kind(source, ::pltxt2htm::CodeHighlightKind::plain, destination);
}

constexpr void append_colored_code_syntax_ast(::pltxt2htm::container::U8String& token_ast, SyntaxTokenKind const kind,
                                              ::pltxt2htm::HighlightedCodeAst& destination) noexcept {
    auto const token_view = ::pltxt2htm::container::U8StringView{token_ast};
    ::std::size_t const token_size{token_ast.size()};
    ::std::size_t begin{};
    while (begin != token_size) {
        ::std::size_t end{begin};
        while (end != token_size && token_view[end] != u8'\n') {
            ++end;
        }
        if (begin != end) {
            ::pltxt2htm::container::U8String line{token_ast.data() + begin, token_ast.data() + end};
            ::pltxt2htm::details::append_code_syntax_kind(line, ::pltxt2htm::details::syntax_highlight_kind(kind),
                                                          destination);
        }
        if (end != token_size) {
            ::pltxt2htm::container::U8String newline{u8"\n"};
            ::pltxt2htm::details::append_code_syntax_ast(newline, destination);
            ++end;
        }
        begin = end;
    }
    token_ast.clear();
}

[[nodiscard]]
constexpr auto parse_plain_code_syntax(::pltxt2htm::container::U8StringView const content) noexcept
    -> ::pltxt2htm::HighlightedCodeAst {
    ::pltxt2htm::HighlightedCodeAst ast{};
    ast.reserve(content.size());
    ::std::size_t current_index{};
    ::pltxt2htm::container::U8String text{};
    while (current_index != content.size()) {
        current_index +=
            ::pltxt2htm::details::parse_code_syntax_unit(content.subview(current_index), text).advance_count;
    }
    ::pltxt2htm::details::append_code_syntax_ast(text, ast);
    return ast;
}

[[nodiscard]]
constexpr auto parse_c_style_code_syntax(::pltxt2htm::container::U8StringView const content,
                                         SyntaxLanguage const language) noexcept -> ::pltxt2htm::HighlightedCodeAst {
    ::pltxt2htm::container::U8StringView remaining{content};
    ::pltxt2htm::container::U8String lookahead_ast{};
    char8_t lookahead_ascii{};
    bool const has_regexp{language == SyntaxLanguage::javascript || language == SyntaxLanguage::typescript};
    bool expect_operand{true};
    bool control_parenthesis{};
    ::pltxt2htm::container::U8String regexp_parentheses{};
    ::pltxt2htm::HighlightedCodeAst ast{};
    ast.reserve(content.size());

    while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
        if (lookahead_ast.is_empty()) {
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
        }
        char8_t const chr{lookahead_ascii};

        if (chr == u8'/') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
            }
            if (lookahead_ast.is_empty()) {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
                continue;
            }
            if (lookahead_ascii == u8'/') {
                while (lookahead_ast.is_empty() == false && lookahead_ascii != u8'\n') {
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
                continue;
            }
            if (lookahead_ascii == u8'*') {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (remaining.is_empty() == false) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (language == SyntaxLanguage::kotlin) {
                    ::std::size_t depth{1};
                    while (lookahead_ast.is_empty() == false && depth != 0) {
                        char8_t const current{lookahead_ascii};
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        if (remaining.is_empty() == false) {
                            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(parsed.advance_count);
                            lookahead_ascii = parsed.ascii;
                        }
                        if (lookahead_ast.is_empty()) {
                            continue;
                        }
                        char8_t const after_current{lookahead_ascii};
                        if (current == u8'/' && after_current == u8'*') {
                            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                            ++depth;
                        }
                        else if (current == u8'*' && after_current == u8'/') {
                            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                            --depth;
                        }
                        else {
                            continue;
                        }
                        if (remaining.is_empty() == false) {
                            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(parsed.advance_count);
                            lookahead_ascii = parsed.ascii;
                        }
                    }
                }
                else {
                    while (lookahead_ast.is_empty() == false) {
                        char8_t const current{lookahead_ascii};
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        if (remaining.is_empty() == false) {
                            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(parsed.advance_count);
                            lookahead_ascii = parsed.ascii;
                        }
                        if (current != u8'*' || lookahead_ast.is_empty() || lookahead_ascii != u8'/') {
                            continue;
                        }
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        if (remaining.is_empty() == false) {
                            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(parsed.advance_count);
                            lookahead_ascii = parsed.ascii;
                        }
                        break;
                    }
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
                continue;
            }
            if (has_regexp && expect_operand && (lookahead_ascii == u8'"' || lookahead_ascii == u8'\'')) {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                bool in_character_class{};
                while (remaining.is_empty() == false) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    char8_t const current{parsed.ascii};
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (current == u8'\\' && remaining.is_empty() == false) {
                        auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(escaped.advance_count);
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        continue;
                    }
                    if (current == u8'[') {
                        in_character_class = true;
                    }
                    else if (current == u8']') {
                        in_character_class = false;
                    }
                    else if (current == u8'/' && in_character_class == false) {
                        break;
                    }
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
                expect_operand = false;
                continue;
            }
            ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            expect_operand = true;
            continue;
        }

        if (language == SyntaxLanguage::cpp && chr == u8'R' && remaining.is_empty() == false && remaining[0] == u8'"') {
            ::std::size_t opening_paren{remaining.size()};
            for (::std::size_t offset{1}; offset != remaining.size() && offset <= 17; ++offset) {
                char8_t const delimiter_char{remaining[offset]};
                if (delimiter_char == u8'(') {
                    opening_paren = offset;
                    break;
                }
                if (delimiter_char == u8' ' || delimiter_char == u8'\\' || delimiter_char == u8')' ||
                    delimiter_char == u8'\t' || delimiter_char == u8'\n' || delimiter_char == u8'\r') {
                    break;
                }
            }
            if (opening_paren != remaining.size()) {
                ::std::size_t const delimiter_size{opening_paren - 1};
                ::std::size_t raw_end{remaining.size()};
                for (::std::size_t offset{opening_paren + 1}; offset != remaining.size(); ++offset) {
                    if (remaining[offset] != u8')' || offset + delimiter_size + 1 >= remaining.size()) {
                        continue;
                    }
                    bool matches{true};
                    for (::std::size_t delimiter_offset{}; delimiter_offset != delimiter_size; ++delimiter_offset) {
                        if (remaining[offset + 1 + delimiter_offset] != remaining[1 + delimiter_offset]) {
                            matches = false;
                            break;
                        }
                    }
                    if (matches && remaining[offset + delimiter_size + 1] == u8'"') {
                        raw_end = offset + delimiter_size + 2;
                        break;
                    }
                }
                ::pltxt2htm::container::U8String token_ast{};
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                ::std::size_t consumed{};
                while (consumed != raw_end) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    consumed += parsed.advance_count;
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
                continue;
            }
        }

        bool csharp_prefixed_string{};
        bool csharp_verbatim_string{};
        if (language == SyntaxLanguage::csharp && (chr == u8'@' || chr == u8'$') && remaining.is_empty() == false) {
            char8_t const next{remaining[0]};
            csharp_prefixed_string = next == u8'\"';
            if (csharp_prefixed_string == false && remaining.size() > 1 &&
                ((chr == u8'@' && next == u8'$') || (chr == u8'$' && next == u8'@'))) {
                csharp_prefixed_string = remaining[1] == u8'\"';
            }
            csharp_verbatim_string = csharp_prefixed_string && (chr == u8'@' || next == u8'@');
        }
        if (chr == u8'\"' || chr == u8'\'' || csharp_prefixed_string ||
            ((language == SyntaxLanguage::go || language == SyntaxLanguage::javascript ||
              language == SyntaxLanguage::typescript) &&
             chr == u8'`')) {
            ::pltxt2htm::container::U8String token_ast{};
            char8_t quote{chr};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (csharp_prefixed_string) {
                auto parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                char8_t const prefix_or_quote{parsed.ascii};
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (prefix_or_quote != u8'\"') {
                    parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                }
                quote = u8'\"';
            }
            bool const supports_raw_string{quote == u8'\"' && csharp_verbatim_string == false &&
                                           (language == SyntaxLanguage::csharp || language == SyntaxLanguage::java ||
                                            language == SyntaxLanguage::kotlin)};
            ::std::size_t raw_quote_count{};
            if (supports_raw_string && remaining.size() > 1 && remaining[0] == quote && remaining[1] == quote) {
                raw_quote_count = 3;
                if (language == SyntaxLanguage::csharp) {
                    while (raw_quote_count - 1 < remaining.size() && remaining[raw_quote_count - 1] == quote) {
                        ++raw_quote_count;
                    }
                }
                for (::std::size_t count{1}; count != raw_quote_count; ++count) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                }
            }
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                char8_t const current{parsed.ascii};
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (language == SyntaxLanguage::java && raw_quote_count != 0 && current == u8'\\' &&
                    remaining.is_empty() == false) {
                    auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(escaped.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    continue;
                }
                bool closes_raw_string{raw_quote_count != 0 && current == quote &&
                                       remaining.size() >= raw_quote_count - 1};
                for (::std::size_t count{1}; closes_raw_string && count != raw_quote_count; ++count) {
                    closes_raw_string = remaining[count - 1] == quote;
                }
                if (closes_raw_string) {
                    for (::std::size_t count{1}; count != raw_quote_count; ++count) {
                        auto const closing = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(closing.advance_count);
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    }
                    break;
                }
                if (csharp_verbatim_string && current == quote) {
                    if (remaining.is_empty() == false && remaining[0] == quote) {
                        auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(escaped.advance_count);
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        continue;
                    }
                    break;
                }
                if (current == u8'\\' && remaining.is_empty() == false && raw_quote_count == 0 &&
                    csharp_verbatim_string == false && (language != SyntaxLanguage::go || quote != u8'`')) {
                    auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(escaped.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    continue;
                }
                if (raw_quote_count == 0 && (current == quote || (current == u8'\n' && quote == u8'\''))) {
                    break;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
            expect_operand = false;
            continue;
        }

        if ((language == SyntaxLanguage::csharp && chr == u8'@') ||
            (language == SyntaxLanguage::kotlin && chr == u8'`')) {
            ::pltxt2htm::container::U8String token_ast{};
            char8_t const terminator{language == SyntaxLanguage::kotlin ? u8'`' : char8_t{}};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                if (terminator == char8_t{} &&
                    ::pltxt2htm::details::syntax_is_identifier_continue(parsed.ascii) == false) {
                    lookahead_ascii = parsed.ascii;
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (terminator != char8_t{} && parsed.ascii == terminator) {
                    break;
                }
            }
            ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            continue;
        }

        if (::pltxt2htm::details::is_ascii_digit(chr)) {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false &&
                    lookahead_ascii != u8'.' && lookahead_ascii != u8'\'') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::number, ast);
            expect_operand = false;
            continue;
        }

        if ((language == SyntaxLanguage::c || language == SyntaxLanguage::cpp || language == SyntaxLanguage::csharp) &&
            chr == u8'#') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
                if (lookahead_ascii != u8' ' && lookahead_ascii != u8'\t') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false) {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::preprocessor, ast);
            continue;
        }

        if (::pltxt2htm::details::syntax_is_identifier_start(chr)) {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::container::U8String identifier{};
            identifier.push_back(chr);
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false) {
                    break;
                }
                identifier.push_back(lookahead_ascii);
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::container::U8String whitespace_ast{};
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (lookahead_ascii != u8' ' && lookahead_ascii != u8'\t') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, whitespace_ast);
            }
            ::pltxt2htm::container::U8StringView const identifier_view{identifier.data(), identifier.size()};
            bool is_keyword{};
            switch (language) {
            case SyntaxLanguage::c: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::c23_keywords) ||
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::cstdint_types);
                break;
            }
            case SyntaxLanguage::cpp: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::cpp_keywords) ||
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::cstdint_types);
                break;
            }
            case SyntaxLanguage::csharp: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::csharp_keywords);
                break;
            }
            case SyntaxLanguage::go: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::go_keywords);
                break;
            }
            case SyntaxLanguage::java: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::java_keywords);
                break;
            }
            case SyntaxLanguage::javascript: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::javascript_keywords);
                break;
            }
            case SyntaxLanguage::kotlin: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::kotlin_keywords);
                break;
            }
            case SyntaxLanguage::typescript: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::typescript_keywords);
                break;
            }
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected C-style syntax language");
                }
            }
            if (is_keyword) {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::keyword, ast);
            }
            else if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'(') {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::function, ast);
            }
            else {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            }
            ::pltxt2htm::details::append_code_syntax_ast(whitespace_ast, ast);
            if (has_regexp) {
                control_parenthesis = identifier_view == u8"if" || identifier_view == u8"while" ||
                                      identifier_view == u8"for" || identifier_view == u8"with" ||
                                      identifier_view == u8"switch" || identifier_view == u8"catch";
                expect_operand =
                    identifier_view == u8"return" || identifier_view == u8"throw" || identifier_view == u8"case" ||
                    identifier_view == u8"delete" || identifier_view == u8"typeof" || identifier_view == u8"void" ||
                    identifier_view == u8"new" || identifier_view == u8"yield" || identifier_view == u8"await" ||
                    identifier_view == u8"in" || identifier_view == u8"instanceof" || identifier_view == u8"else" ||
                    identifier_view == u8"do";
            }
            continue;
        }

        if (has_regexp && (chr == u8'+' || chr == u8'-') && expect_operand == false && remaining.is_empty() == false &&
            remaining[0] == chr) {
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, ast);
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, ast);
            control_parenthesis = false;
            continue;
        }
        if (has_regexp && chr != u8' ' && chr != u8'\t' && chr != u8'\n' && chr != u8'\r') {
            if (chr == u8'(') {
                regexp_parentheses.push_back(control_parenthesis ? u8's' : u8'e');
                expect_operand = true;
            }
            else if (chr == u8')') {
                // Control headers precede statements; calls and grouped operands end expressions.
                expect_operand = regexp_parentheses.is_empty() == false && regexp_parentheses.back() == u8's';
                if (regexp_parentheses.is_empty() == false) {
                    regexp_parentheses.pop_back();
                }
            }
            else {
                expect_operand = chr != u8']' && chr != u8'.' && chr != char8_t{};
            }
            control_parenthesis = false;
        }
        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, ast);
    }
    return ast;
}

[[nodiscard]]
constexpr auto parse_data_script_code_syntax(::pltxt2htm::container::U8StringView const content,
                                             SyntaxLanguage const language) noexcept
    -> ::pltxt2htm::HighlightedCodeAst {
    bool const has_hash_comment{language == SyntaxLanguage::bash || language == SyntaxLanguage::python ||
                                language == SyntaxLanguage::toml || language == SyntaxLanguage::yaml};
    bool const has_dash_comment{language == SyntaxLanguage::sql};
    bool const has_block_comment{language == SyntaxLanguage::css || language == SyntaxLanguage::sql};
    bool const only_double_quote{language == SyntaxLanguage::json};
    ::pltxt2htm::container::U8StringView remaining{content};
    ::pltxt2htm::container::U8String lookahead_ast{};
    char8_t lookahead_ascii{};
    ::pltxt2htm::HighlightedCodeAst ast{};
    ast.reserve(content.size());

    while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
        if (lookahead_ast.is_empty()) {
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
        }
        char8_t const chr{lookahead_ascii};
        if (language == SyntaxLanguage::yaml && chr == static_cast<char8_t>(0x27) &&
            remaining.data() != content.data() + 1) {
            char8_t const previous{remaining.data()[-2]};
            if (::pltxt2htm::details::syntax_is_identifier_continue(previous) || (previous & 0x80) != 0) {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, ast);
                continue;
            }
        }

        if (has_hash_comment && chr == u8'#') {
            ::pltxt2htm::container::U8String token_ast{};
            while (lookahead_ast.is_empty() == false && lookahead_ascii != u8'\n') {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (remaining.is_empty() == false) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
            continue;
        }

        if (has_dash_comment && chr == u8'-') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
            }
            if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'-') {
                while (lookahead_ast.is_empty() == false && lookahead_ascii != u8'\n') {
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
                continue;
            }
            ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            continue;
        }

        if (has_block_comment && chr == u8'/') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
            }
            if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'*') {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (remaining.is_empty() == false) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                while (lookahead_ast.is_empty() == false) {
                    char8_t const current{lookahead_ascii};
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                    if (current != u8'*' || lookahead_ast.is_empty() || lookahead_ascii != u8'/') {
                        continue;
                    }
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                    break;
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
                continue;
            }
            ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            continue;
        }

        bool const bash_ansi_c_string{language == SyntaxLanguage::bash && chr == u8'$' &&
                                      remaining.is_empty() == false && remaining[0] == u8'\''};
        if (chr == u8'\"' || (only_double_quote == false && chr == u8'\'') || bash_ansi_c_string) {
            ::pltxt2htm::container::U8String token_ast{};
            char8_t const quote{bash_ansi_c_string ? u8'\'' : chr};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (bash_ansi_c_string) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            bool const triple_quote{(language == SyntaxLanguage::python || language == SyntaxLanguage::toml) &&
                                    remaining.size() > 1 && remaining[0] == quote && remaining[1] == quote};
            if (triple_quote) {
                for (unsigned count{}; count != 2; ++count) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                }
            }
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                char8_t const current{parsed.ascii};
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (triple_quote && current == quote && remaining.size() > 1 && remaining[0] == quote &&
                    remaining[1] == quote) {
                    for (unsigned count{}; count != 2; ++count) {
                        auto const closing = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(closing.advance_count);
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    }
                    break;
                }
                if (current == u8'\\' && remaining.is_empty() == false &&
                    !(language == SyntaxLanguage::sql && quote == u8'\'') &&
                    !(language == SyntaxLanguage::toml && quote == u8'\'') &&
                    !(language == SyntaxLanguage::bash && quote == u8'\'' && bash_ansi_c_string == false) &&
                    !(language == SyntaxLanguage::yaml && quote == u8'\'')) {
                    auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(escaped.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    continue;
                }
                if (triple_quote == false && current == quote) {
                    if (language == SyntaxLanguage::sql && quote == u8'\'' && remaining.is_empty() == false) {
                        auto const next = remaining[0];
                        if (next == quote) {
                            auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(escaped.advance_count);
                            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                            continue;
                        }
                    }
                    break;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
            continue;
        }

        if (::pltxt2htm::details::is_ascii_digit(chr)) {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
                bool const exponent_sign{
                    language == SyntaxLanguage::sql && (lookahead_ascii == u8'-' || lookahead_ascii == u8'+') &&
                    (token_ast[token_ast.size() - 1] == u8'e' || token_ast[token_ast.size() - 1] == u8'E') &&
                    remaining.is_empty() == false && ::pltxt2htm::details::is_ascii_digit(remaining[0])};
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false &&
                    lookahead_ascii != u8'.' && lookahead_ascii != u8'_' && exponent_sign == false &&
                    (language == SyntaxLanguage::sql || lookahead_ascii != u8'-')) {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::number, ast);
            continue;
        }

        if (language == SyntaxLanguage::css && chr == u8'@') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false &&
                    lookahead_ascii != u8'-') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::keyword, ast);
            continue;
        }

        if (::pltxt2htm::details::syntax_is_identifier_start(chr)) {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::container::U8String identifier{};
            identifier.push_back(chr);
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false) {
                    break;
                }
                identifier.push_back(lookahead_ascii);
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::container::U8String whitespace_ast{};
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (lookahead_ascii != u8' ' && lookahead_ascii != u8'\t') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, whitespace_ast);
            }
            ::pltxt2htm::container::U8StringView const identifier_view{identifier.data(), identifier.size()};
            bool is_keyword{};
            switch (language) {
            case SyntaxLanguage::bash: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::bash_keywords);
                break;
            }
            case SyntaxLanguage::css: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::css_keywords);
                break;
            }
            case SyntaxLanguage::json: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::json_keywords);
                break;
            }
            case SyntaxLanguage::python: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::python_keywords);
                break;
            }
            case SyntaxLanguage::sql: {
                is_keyword = ::pltxt2htm::details::syntax_is_keyword_case_insensitive(
                    identifier_view, ::pltxt2htm::details::sql_keywords);
                break;
            }
            case SyntaxLanguage::toml: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::toml_keywords);
                break;
            }
            case SyntaxLanguage::yaml: {
                is_keyword =
                    ::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::yaml_keywords);
                break;
            }
            default:
                [[unlikely]] {
                    pltxt2htm_unreachable(u8"Unexpected data or script syntax language");
                }
            }
            if (is_keyword) {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::keyword, ast);
            }
            else if (language != SyntaxLanguage::json && language != SyntaxLanguage::toml &&
                     language != SyntaxLanguage::yaml && lookahead_ast.is_empty() == false &&
                     lookahead_ascii == u8'(') {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::function, ast);
            }
            else {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            }
            ::pltxt2htm::details::append_code_syntax_ast(whitespace_ast, ast);
            continue;
        }

        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, ast);
    }
    return ast;
}

/**
 * @brief Parse a Lua long-bracket opener and its content.
 * @details The current lookahead must be the first `[`. Tentatively consumed opener
 *          characters remain in token_ast when the opener is invalid.
 * @return true once a valid `[=*[` opener is found, including when it runs to EOF.
 */
[[nodiscard]]
constexpr bool parse_lua_long_bracket(::pltxt2htm::container::U8StringView& remaining,
                                      ::pltxt2htm::container::U8String& lookahead_ast, char8_t& lookahead_ascii,
                                      ::pltxt2htm::container::U8String& token_ast) noexcept {
    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
    ::std::size_t equals_count{};
    while (remaining.is_empty() == false) {
        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
        remaining = remaining.subview(parsed.advance_count);
        lookahead_ascii = parsed.ascii;
        if (lookahead_ascii != u8'=') {
            break;
        }
        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
        ++equals_count;
    }
    if (lookahead_ast.is_empty() || lookahead_ascii != u8'[') {
        return false;
    }
    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);

    while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
        if (lookahead_ast.is_empty()) {
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
        }
        char8_t const current{lookahead_ascii};
        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
        if (current != u8']') {
            continue;
        }

        ::std::size_t closing_equals{};
        while (closing_equals != equals_count && remaining.is_empty() == false) {
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
            if (lookahead_ascii != u8'=') {
                break;
            }
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            ++closing_equals;
        }
        if (closing_equals != equals_count) {
            continue;
        }
        if (lookahead_ast.is_empty()) {
            if (remaining.is_empty()) {
                break;
            }
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
        }
        if (lookahead_ascii != u8']') {
            continue;
        }
        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
        return true;
    }
    return true;
}

[[nodiscard]]
constexpr auto parse_lua_code_syntax(::pltxt2htm::container::U8StringView const content) noexcept
    -> ::pltxt2htm::HighlightedCodeAst {
    ::pltxt2htm::container::U8StringView remaining{content};
    ::pltxt2htm::container::U8String lookahead_ast{};
    char8_t lookahead_ascii{};
    ::pltxt2htm::HighlightedCodeAst ast{};
    ast.reserve(content.size());

    while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
        if (lookahead_ast.is_empty()) {
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
        }
        char8_t const chr{lookahead_ascii};

        if (chr == u8'-') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
            }
            if (lookahead_ast.is_empty() || lookahead_ascii != u8'-') {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
                continue;
            }
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
            }
            if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'[' &&
                ::pltxt2htm::details::parse_lua_long_bracket(remaining, lookahead_ast, lookahead_ascii, token_ast)) {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
                continue;
            }
            while (lookahead_ast.is_empty() == false && lookahead_ascii != u8'\n') {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (remaining.is_empty() == false) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
            continue;
        }

        if (chr == u8'\"' || chr == u8'\'') {
            ::pltxt2htm::container::U8String token_ast{};
            char8_t const quote{chr};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                char8_t const current{parsed.ascii};
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (current == u8'\\' && remaining.is_empty() == false) {
                    auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(escaped.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (escaped.ascii == u8'z') {
                        while (remaining.is_empty() == false &&
                               (remaining[0] == u8' ' || remaining[0] == u8'\t' || remaining[0] == u8'\n' ||
                                remaining[0] == u8'\r' || remaining[0] == u8'\v' || remaining[0] == u8'\f')) {
                            auto const whitespace =
                                ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(whitespace.advance_count);
                            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        }
                    }
                    continue;
                }
                if (current == quote || current == u8'\n') {
                    break;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
            continue;
        }

        if (chr == u8'[') {
            ::pltxt2htm::container::U8String token_ast{};
            if (::pltxt2htm::details::parse_lua_long_bracket(remaining, lookahead_ast, lookahead_ascii, token_ast)) {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
            }
            else {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            }
            continue;
        }

        if (::pltxt2htm::details::is_ascii_digit(chr)) {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false &&
                    lookahead_ascii != u8'.') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::number, ast);
            continue;
        }

        if (::pltxt2htm::details::syntax_is_identifier_start(chr)) {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::container::U8String identifier{};
            identifier.push_back(chr);
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false) {
                    break;
                }
                identifier.push_back(lookahead_ascii);
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::container::U8String whitespace_ast{};
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (lookahead_ascii != u8' ' && lookahead_ascii != u8'\t') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, whitespace_ast);
            }
            ::pltxt2htm::container::U8StringView const identifier_view{identifier.data(), identifier.size()};
            if (::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::lua_keywords)) {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::keyword, ast);
            }
            else if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'(') {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::function, ast);
            }
            else {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            }
            ::pltxt2htm::details::append_code_syntax_ast(whitespace_ast, ast);
            continue;
        }

        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, ast);
    }
    return ast;
}

[[nodiscard]]
constexpr auto parse_rust_code_syntax(::pltxt2htm::container::U8StringView const content) noexcept
    -> ::pltxt2htm::HighlightedCodeAst {
    ::pltxt2htm::container::U8StringView remaining{content};
    ::pltxt2htm::container::U8String lookahead_ast{};
    char8_t lookahead_ascii{};
    ::pltxt2htm::HighlightedCodeAst ast{};
    ast.reserve(content.size());

    while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
        if (lookahead_ast.is_empty()) {
            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
            remaining = remaining.subview(parsed.advance_count);
            lookahead_ascii = parsed.ascii;
        }
        char8_t const chr{lookahead_ascii};

        if (chr == u8'/') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            if (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
            }
            if (lookahead_ast.is_empty()) {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
                continue;
            }
            if (lookahead_ascii == u8'/') {
                while (lookahead_ast.is_empty() == false && lookahead_ascii != u8'\n') {
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
                continue;
            }
            if (lookahead_ascii == u8'*') {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (remaining.is_empty() == false) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                ::std::size_t depth{1};
                while (lookahead_ast.is_empty() == false && depth != 0) {
                    char8_t const current{lookahead_ascii};
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                    if (lookahead_ast.is_empty()) {
                        continue;
                    }
                    char8_t const after_current{lookahead_ascii};
                    if (current == u8'/' && after_current == u8'*') {
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        ++depth;
                    }
                    else if (current == u8'*' && after_current == u8'/') {
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        --depth;
                    }
                    else {
                        continue;
                    }
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                }
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::comment, ast);
                continue;
            }
            ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            continue;
        }

        if (chr == u8'\"') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                char8_t const current{parsed.ascii};
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (current == u8'\\' && remaining.is_empty() == false) {
                    auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(escaped.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    continue;
                }
                if (current == u8'\"') {
                    break;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
            continue;
        }

        if (chr == u8'\'') {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            bool has_identifier{};
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false &&
                    lookahead_ascii != char8_t{}) {
                    break;
                }
                has_identifier = true;
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            if (has_identifier && lookahead_ast.is_empty() == false && lookahead_ascii == u8'\'') {
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
                continue;
            }
            if (has_identifier) {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::keyword, ast);
                continue;
            }
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                char8_t const current{lookahead_ascii};
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                if (current == u8'\\' && remaining.is_empty() == false) {
                    auto const escaped = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(escaped.advance_count);
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    continue;
                }
                if (current == u8'\'' || current == u8'\n') {
                    break;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
            continue;
        }

        if (::pltxt2htm::details::is_ascii_digit(chr)) {
            ::pltxt2htm::container::U8String token_ast{};
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            while (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false &&
                    lookahead_ascii != u8'.' && lookahead_ascii != u8'\'') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::number, ast);
            continue;
        }

        ::pltxt2htm::container::U8String token_ast{};
        ::pltxt2htm::container::U8String identifier{};
        bool identifier_started{};
        bool const raw_byte_prefix{chr == u8'b' && remaining.is_empty() == false && remaining[0] == u8'r'};
        if (chr == u8'r' || raw_byte_prefix) {
            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            identifier.push_back(chr);
            identifier_started = true;
            if (raw_byte_prefix) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                identifier.push_back(u8'r');
            }
            if (remaining.is_empty() == false) {
                auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                remaining = remaining.subview(parsed.advance_count);
                lookahead_ascii = parsed.ascii;
            }
            if (lookahead_ast.is_empty() == false && (lookahead_ascii == u8'#' || lookahead_ascii == u8'\"')) {
                ::std::size_t hash_count{};
                while (lookahead_ast.is_empty() == false && lookahead_ascii == u8'#') {
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    ++hash_count;
                    if (remaining.is_empty() == false) {
                        auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                        remaining = remaining.subview(parsed.advance_count);
                        lookahead_ascii = parsed.ascii;
                    }
                }
                if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'\"') {
                    ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                        if (lookahead_ast.is_empty()) {
                            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(parsed.advance_count);
                            lookahead_ascii = parsed.ascii;
                        }
                        char8_t const current{lookahead_ascii};
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                        if (current != u8'\"') {
                            continue;
                        }
                        ::std::size_t closing_hashes{};
                        while (closing_hashes != hash_count && remaining.is_empty() == false) {
                            auto const hash = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(hash.advance_count);
                            lookahead_ascii = hash.ascii;
                            if (lookahead_ascii != u8'#') {
                                break;
                            }
                            ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                            ++closing_hashes;
                        }
                        if (closing_hashes == hash_count) {
                            break;
                        }
                    }
                    ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::string, ast);
                    continue;
                }
                if (raw_byte_prefix == false && hash_count == 1 && lookahead_ast.is_empty() == false &&
                    ::pltxt2htm::details::syntax_is_identifier_start(lookahead_ascii)) {
                    while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                        if (lookahead_ast.is_empty()) {
                            auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                            remaining = remaining.subview(parsed.advance_count);
                            lookahead_ascii = parsed.ascii;
                        }
                        if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false) {
                            break;
                        }
                        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
                    }
                }
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
                continue;
            }
        }

        if (identifier_started || ::pltxt2htm::details::syntax_is_identifier_start(chr)) {
            if (identifier_started == false) {
                identifier.push_back(chr);
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (::pltxt2htm::details::syntax_is_identifier_continue(lookahead_ascii) == false) {
                    break;
                }
                identifier.push_back(lookahead_ascii);
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, token_ast);
            }
            ::pltxt2htm::container::U8String whitespace_ast{};
            while (lookahead_ast.is_empty() == false || remaining.is_empty() == false) {
                if (lookahead_ast.is_empty()) {
                    auto const parsed = ::pltxt2htm::details::parse_code_syntax_unit(remaining, lookahead_ast);
                    remaining = remaining.subview(parsed.advance_count);
                    lookahead_ascii = parsed.ascii;
                }
                if (lookahead_ascii != u8' ' && lookahead_ascii != u8'\t') {
                    break;
                }
                ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, whitespace_ast);
            }
            ::pltxt2htm::container::U8StringView const identifier_view{identifier.data(), identifier.size()};
            if (::pltxt2htm::details::syntax_is_keyword(identifier_view, ::pltxt2htm::details::rust_keywords)) {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::keyword, ast);
            }
            else if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'!') {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::macro, ast);
            }
            else if (lookahead_ast.is_empty() == false && lookahead_ascii == u8'(') {
                ::pltxt2htm::details::append_colored_code_syntax_ast(token_ast, SyntaxTokenKind::function, ast);
            }
            else {
                ::pltxt2htm::details::append_code_syntax_ast(token_ast, ast);
            }
            ::pltxt2htm::details::append_code_syntax_ast(whitespace_ast, ast);
            continue;
        }

        ::pltxt2htm::details::append_code_syntax_ast(lookahead_ast, ast);
    }
    return ast;
}

[[nodiscard]]
constexpr bool syntax_has_prefix_at(::pltxt2htm::container::U8StringView const content, ::std::size_t const index,
                                    ::pltxt2htm::container::U8StringView const prefix) noexcept {
    if (index > content.size() || prefix.size() > content.size() - index) {
        return false;
    }
    for (::std::size_t offset{}; offset != prefix.size(); ++offset) {
        if (content[index + offset] != prefix[offset]) {
            return false;
        }
    }
    return true;
}

[[nodiscard]]
constexpr bool syntax_is_markup_name_start(char8_t const chr) noexcept {
    return ::pltxt2htm::details::is_ascii_alpha(chr) || chr == u8'_' || chr == u8':';
}

[[nodiscard]]
constexpr bool syntax_is_markup_name_continue(char8_t const chr) noexcept {
    return ::pltxt2htm::details::syntax_is_markup_name_start(chr) || ::pltxt2htm::details::is_ascii_digit(chr) ||
           chr == u8'-' || chr == u8'.';
}

[[nodiscard]]
constexpr char8_t syntax_ascii_lower(char8_t const chr) noexcept {
    if (chr >= u8'A' && chr <= u8'Z') {
        return static_cast<char8_t>(chr + (u8'a' - u8'A'));
    }
    return chr;
}

[[nodiscard]]
constexpr bool syntax_markup_name_equals(::pltxt2htm::container::U8StringView const content, ::std::size_t const begin,
                                         ::std::size_t const end,
                                         ::pltxt2htm::container::U8StringView const expected) noexcept {
    if (end - begin != expected.size()) {
        return false;
    }
    for (::std::size_t offset{}; offset != expected.size(); ++offset) {
        if (::pltxt2htm::details::syntax_ascii_lower(content[begin + offset]) != expected[offset]) {
            return false;
        }
    }
    return true;
}

[[nodiscard]]
constexpr bool syntax_is_html_raw_text_closer(::pltxt2htm::container::U8StringView const content,
                                              ::std::size_t const index, bool const script_tag) noexcept {
    if (::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"</") == false) {
        return false;
    }
    ::std::size_t const name_begin{index + 2};
    ::std::size_t const name_end{name_begin + (script_tag ? 6u : 5u)};
    if (name_end >= content.size()) {
        return false;
    }
    bool const name_matches{
        script_tag ? ::pltxt2htm::details::syntax_markup_name_equals(content, name_begin, name_end, u8"script")
                   : ::pltxt2htm::details::syntax_markup_name_equals(content, name_begin, name_end, u8"style")};
    if (name_matches == false) {
        return false;
    }
    char8_t const boundary{content[name_end]};
    return boundary == u8'>' || boundary == u8' ' || boundary == u8'\t' || boundary == u8'\r' || boundary == u8'\n';
}

constexpr void append_code_syntax_view(::pltxt2htm::container::U8StringView const content, ::std::size_t const begin,
                                       ::std::size_t const end, ::pltxt2htm::HighlightedCodeAst& ast) noexcept {
    if (begin == end) {
        return;
    }
    ::pltxt2htm::container::U8String parsed{};
    ::pltxt2htm::container::U8StringView remaining{content.subview(begin, end - begin)};
    while (remaining.is_empty() == false) {
        auto const unit = ::pltxt2htm::details::parse_code_syntax_unit(remaining, parsed);
        remaining = remaining.subview(unit.advance_count);
    }
    ::pltxt2htm::details::append_code_syntax_ast(parsed, ast);
}

constexpr void append_colored_code_syntax_view(::pltxt2htm::container::U8StringView const content,
                                               ::std::size_t const begin, ::std::size_t const end,
                                               SyntaxTokenKind const kind,
                                               ::pltxt2htm::HighlightedCodeAst& ast) noexcept {
    if (begin == end) {
        return;
    }
    ::pltxt2htm::container::U8String parsed{};
    ::pltxt2htm::container::U8StringView remaining{content.subview(begin, end - begin)};
    while (remaining.is_empty() == false) {
        auto const unit = ::pltxt2htm::details::parse_code_syntax_unit(remaining, parsed);
        remaining = remaining.subview(unit.advance_count);
    }
    ::pltxt2htm::details::append_colored_code_syntax_ast(parsed, kind, ast);
}

[[nodiscard]]
constexpr auto parse_markup_code_syntax(::pltxt2htm::container::U8StringView const content,
                                        SyntaxLanguage const language) noexcept -> ::pltxt2htm::HighlightedCodeAst {
    ::pltxt2htm::HighlightedCodeAst ast{};
    ast.reserve(content.size());
    ::std::size_t index{};
    ::std::size_t plain_begin{};
    while (index != content.size()) {
        if (content[index] != u8'<') {
            ++index;
            continue;
        }
        ::std::size_t const markup_begin{index};
        ::pltxt2htm::details::append_code_syntax_view(content, plain_begin, index, ast);
        plain_begin = markup_begin;

        if (::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"<!--")) {
            ::std::size_t const token_begin{index};
            index += 4;
            while (index != content.size() &&
                   ::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"-->") == false) {
                ++index;
            }
            if (index != content.size()) {
                index += 3;
            }
            ::pltxt2htm::details::append_colored_code_syntax_view(content, token_begin, index, SyntaxTokenKind::comment,
                                                                  ast);
            plain_begin = index;
            continue;
        }

        if (::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"<![CDATA[")) {
            ::std::size_t const token_begin{index};
            index += 9;
            while (index != content.size() &&
                   ::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"]]>") == false) {
                ++index;
            }
            if (index != content.size()) {
                index += 3;
            }
            ::pltxt2htm::details::append_colored_code_syntax_view(content, token_begin, index, SyntaxTokenKind::string,
                                                                  ast);
            plain_begin = index;
            continue;
        }

        if (::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"<!") ||
            ::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"<?")) {
            ::std::size_t const token_begin{index};
            bool const processing_instruction{::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"<?")};
            index += 2;
            if (processing_instruction) {
                while (index != content.size()) {
                    if (::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"?>")) {
                        index += 2;
                        break;
                    }
                    ++index;
                }
            }
            else {
                char8_t quote{};
                ::std::size_t bracket_depth{};
                while (index != content.size()) {
                    char8_t const current{content[index]};
                    if (quote != char8_t{}) {
                        if (current == quote) {
                            quote = char8_t{};
                        }
                    }
                    else if (::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"<!--") ||
                             ::pltxt2htm::details::syntax_has_prefix_at(content, index, u8"<?")) {
                        bool const dtd_comment{content[index + 1] == u8'!'};
                        auto const terminator = dtd_comment ? ::pltxt2htm::container::U8StringView{u8"-->"}
                                                            : ::pltxt2htm::container::U8StringView{u8"?>"};
                        index += dtd_comment ? 4 : 2;
                        while (index != content.size() &&
                               ::pltxt2htm::details::syntax_has_prefix_at(content, index, terminator) == false) {
                            ++index;
                        }
                        if (index != content.size()) {
                            index += terminator.size();
                        }
                        continue;
                    }
                    else if (current == u8'\"' || current == u8'\'') {
                        quote = current;
                    }
                    else if (current == u8'[') {
                        ++bracket_depth;
                    }
                    else if (current == u8']' && bracket_depth != 0) {
                        --bracket_depth;
                    }
                    else if (current == u8'>' && bracket_depth == 0) {
                        ++index;
                        break;
                    }
                    ++index;
                }
            }
            ::pltxt2htm::details::append_colored_code_syntax_view(content, token_begin, index,
                                                                  SyntaxTokenKind::preprocessor, ast);
            plain_begin = index;
            continue;
        }

        ++index;
        bool closing_tag{};
        if (index != content.size() && content[index] == u8'/') {
            closing_tag = true;
            ++index;
        }
        ::std::size_t const tag_begin{index};
        if (tag_begin == content.size() ||
            ::pltxt2htm::details::syntax_is_markup_name_start(content[tag_begin]) == false) {
            plain_begin = markup_begin;
            continue;
        }
        while (index != content.size() && ::pltxt2htm::details::syntax_is_markup_name_continue(content[index])) {
            ++index;
        }
        ::pltxt2htm::details::append_code_syntax_view(content, plain_begin, tag_begin, ast);
        ::pltxt2htm::details::append_colored_code_syntax_view(content, tag_begin, index, SyntaxTokenKind::keyword, ast);
        plain_begin = index;
        bool const script_tag{language == SyntaxLanguage::html && closing_tag == false &&
                              ::pltxt2htm::details::syntax_markup_name_equals(content, tag_begin, index, u8"script")};
        bool const style_tag{language == SyntaxLanguage::html && closing_tag == false &&
                             ::pltxt2htm::details::syntax_markup_name_equals(content, tag_begin, index, u8"style")};

        bool value_expected{};
        char8_t last_non_space{};
        while (index != content.size()) {
            char8_t const chr{content[index]};
            if (chr == u8'>') {
                ++index;
                break;
            }
            if (chr == u8'=') {
                value_expected = true;
                last_non_space = chr;
                ++index;
                continue;
            }
            if (chr == u8'\"' || chr == u8'\'') {
                ::pltxt2htm::details::append_code_syntax_view(content, plain_begin, index, ast);
                ::std::size_t const token_begin{index++};
                while (index != content.size() && content[index++] != chr) {
                }
                ::pltxt2htm::details::append_colored_code_syntax_view(content, token_begin, index,
                                                                      SyntaxTokenKind::string, ast);
                plain_begin = index;
                value_expected = false;
                last_non_space = chr;
                continue;
            }
            if (::pltxt2htm::details::syntax_is_markup_name_start(chr)) {
                ::pltxt2htm::details::append_code_syntax_view(content, plain_begin, index, ast);
                ::std::size_t const token_begin{index++};
                while (index != content.size() &&
                       ::pltxt2htm::details::syntax_is_markup_name_continue(content[index])) {
                    ++index;
                }
                ::pltxt2htm::details::append_colored_code_syntax_view(
                    content, token_begin, index, value_expected ? SyntaxTokenKind::string : SyntaxTokenKind::function,
                    ast);
                plain_begin = index;
                value_expected = false;
                last_non_space = content[index - 1];
                continue;
            }
            if (chr != u8' ' && chr != u8'\t' && chr != u8'\r' && chr != u8'\n') {
                last_non_space = chr;
            }
            ++index;
        }
        ::pltxt2htm::details::append_code_syntax_view(content, plain_begin, index, ast);
        plain_begin = index;
        if (last_non_space != u8'/' && (script_tag || style_tag)) {
            while (index != content.size() &&
                   ::pltxt2htm::details::syntax_is_html_raw_text_closer(content, index, script_tag) == false) {
                ++index;
            }
        }
    }
    ::pltxt2htm::details::append_code_syntax_view(content, plain_begin, content.size(), ast);
    return ast;
}

[[nodiscard]]
constexpr auto parse_code_fence_syntax(::pltxt2htm::container::U8StringView const content,
                                       SyntaxLanguage const language) noexcept -> ::pltxt2htm::HighlightedCodeAst {
    switch (language) /* -Werror=switch */ {
    case SyntaxLanguage::plain: {
        return ::pltxt2htm::details::parse_plain_code_syntax(content);
    }
    case SyntaxLanguage::bash: {
        return ::pltxt2htm::details::parse_data_script_code_syntax(content, language);
    }
    case SyntaxLanguage::c: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::cpp: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::csharp: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::css: {
        return ::pltxt2htm::details::parse_data_script_code_syntax(content, language);
    }
    case SyntaxLanguage::go: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::html: {
        return ::pltxt2htm::details::parse_markup_code_syntax(content, language);
    }
    case SyntaxLanguage::java: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::javascript: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::json: {
        return ::pltxt2htm::details::parse_data_script_code_syntax(content, language);
    }
    case SyntaxLanguage::kotlin: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::lua: {
        return ::pltxt2htm::details::parse_lua_code_syntax(content);
    }
    case SyntaxLanguage::python: {
        return ::pltxt2htm::details::parse_data_script_code_syntax(content, language);
    }
    case SyntaxLanguage::rust: {
        return ::pltxt2htm::details::parse_rust_code_syntax(content);
    }
    case SyntaxLanguage::sql: {
        return ::pltxt2htm::details::parse_data_script_code_syntax(content, language);
    }
    case SyntaxLanguage::toml: {
        return ::pltxt2htm::details::parse_data_script_code_syntax(content, language);
    }
    case SyntaxLanguage::typescript: {
        return ::pltxt2htm::details::parse_c_style_code_syntax(content, language);
    }
    case SyntaxLanguage::xml: {
        return ::pltxt2htm::details::parse_markup_code_syntax(content, language);
    }
    case SyntaxLanguage::yaml: {
        return ::pltxt2htm::details::parse_data_script_code_syntax(content, language);
    }
#ifdef PLTXT2HTM_ENABLE_RUNTIME_EXHAUSTIVE_SWITCH_CHECK
    default:
        [[unlikely]] {
            pltxt2htm_unreachable(u8"Unexpected syntax language");
        }
#endif
    }
    pltxt2htm_unreachable(u8"Unreachable code after exhaustive switch on syntax language");
}

} // namespace pltxt2htm::details

#include "../../macros/pop_contracts.hh"
