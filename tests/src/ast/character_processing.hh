#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

#include <cstddef>
#include <cstdint>
#include <ranges>
#include <pltxt2htm/container/array.hh>
#include <pltxt2htm/details/backend/for_plweb_text.hh>
#include <pltxt2htm/details/parser/character_reference.hh>
#include <pltxt2htm/details/parser/text_parsing.hh>
#include <pltxt2htm/details/parser/url_parsing.hh>
#include <pltxt2htm/details/utf8.hh>
#include <pltxt2htm/inline_parser.hh>
#include <pltxt2htm/parser.hh>

TEST_SUITE("character_processing") {
    inline void assert_decoded(::pltxt2htm::container::U8StringView text, ::std::size_t consumed_size,
                               char32_t first_code_point, char32_t second_code_point = char32_t{}) {
        auto const result = ::pltxt2htm::details::try_decode_character_reference(text);
        REQUIRE(result.has_value());
        auto const& decoded = result.value();
        CHECK(decoded.consumed_size == consumed_size);
        CHECK(decoded.first_code_point == first_code_point);
        CHECK(decoded.second_code_point == second_code_point);
        CHECK(decoded.has_second_code_point() == (second_code_point != char32_t{}));
    }

    inline void assert_not_decoded(::pltxt2htm::container::U8StringView text) {
        CHECK_FALSE(::pltxt2htm::details::try_decode_character_reference(text).has_value());
    }

    constexpr auto entity_decoder_is_constexpr() -> bool {
        auto const result = ::pltxt2htm::details::try_decode_character_reference(u8"&amp;");
        return result.has_value() && result.value().first_code_point == U'&';
    }

    constexpr auto utf8_helpers_are_constexpr() noexcept -> bool {
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(u8"\U0001F600");
        auto const encoded = ::pltxt2htm::details::encode_utf8_code_point(char32_t{0x1F600});
        return decoded.valid && decoded.consumed_size == 4 && decoded.code_point == char32_t{0x1F600} &&
               encoded.size == 4 && encoded.code_units[0] == char8_t{0xF0} && encoded.code_units[1] == char8_t{0x9F} &&
               encoded.code_units[2] == char8_t{0x98} && encoded.code_units[3] == char8_t{0x80};
    }

    [[nodiscard]]
    constexpr auto parsed_url_scheme_size(::pltxt2htm::container::U8StringView text) noexcept -> ::std::size_t {
        auto const result = ::pltxt2htm::details::try_parse_url_scheme(text);
        if (result.has_value() == false) {
            return 0;
        }
        return result.value().get();
    }

    static_assert(entity_decoder_is_constexpr());
    static_assert(utf8_helpers_are_constexpr());
    static_assert(
        ::std::ranges::forward_range<decltype(::pltxt2htm::details::HtmlNamedCharacterReferenceTable::entries())>);
    static_assert(::pltxt2htm::details::is_unicode_scalar_value(char32_t{0x10FFFF}));
    static_assert(::pltxt2htm::details::is_unicode_scalar_value(char32_t{0xD800}) == false);
    static_assert(::pltxt2htm::details::is_unicode_scalar_value(char32_t{0x110000}) == false);
    static_assert(::pltxt2htm::details::is_ascii_control_code_point(char32_t{0x1F}));
    static_assert(::pltxt2htm::details::is_ascii_control_code_point(char32_t{0x7F}));
    static_assert(::pltxt2htm::details::is_ascii_control_code_point(U' ') == false);
    static_assert(parsed_url_scheme_size(u8"http://x") == 7);
    static_assert(parsed_url_scheme_size(u8"HTTPS://x") == 8);
    static_assert(parsed_url_scheme_size(u8"http:/") == 0);
    static_assert(parsed_url_scheme_size(u8"ftp://x") == 0);
    static_assert(::pltxt2htm::details::scan_plain_ascii_run(u8"plain text") == 5);
    static_assert(::pltxt2htm::details::scan_plain_ascii_run(u8"hello") == 5);
    static_assert(::pltxt2htm::details::scan_plain_ascii_run(u8"abchttps://example.com") == 3);
    static_assert(::pltxt2htm::details::scan_plain_ascii_run(u8"abcHTTPS://example.com") == 3);
    static_assert(::pltxt2htm::details::scan_plain_ascii_run(u8"abc*") == 3);
    static_assert(::pltxt2htm::details::scan_plain_ascii_run(u8"abc\u00E9") == 3);

    TEST_CASE("ast append text respects capacity") {
        constexpr auto text_capacity = ::pltxt2htm::Text::capacity();
        ::pltxt2htm::Ast ast{};
        ast.append_text(u8"abc");
        ::pltxt2htm::Ast expected{};
        for (auto const character : ::pltxt2htm::container::U8StringView{u8"abc"}) {
            expected.append_text(character);
        }
        ::pltxt2htm::container::U8String continuation{};
        for (::std::size_t index{}; index < text_capacity + 6; ++index) {
            continuation.push_back(u8'x');
        }
        ast.append_text(::pltxt2htm::container::U8StringView{continuation});
        for (auto const character : continuation) {
            expected.append_text(character);
        }
        CHECK(ast == expected);
        REQUIRE(ast.size() == 2);
        CHECK(ast[0].as_text().size() == text_capacity);
        CHECK(ast[1].as_text().size() == 9);
    }

    TEST_CASE("parse and inline parse split text by capacity") {
        constexpr auto text_capacity = ::pltxt2htm::Text::capacity();
        for (auto const size : ::pltxt2htm::container::to_array<::std::size_t>(
                 {0, 1, text_capacity - 1, text_capacity, text_capacity + 1, text_capacity * 2 + 1})) {
            CAPTURE(size);
            ::pltxt2htm::container::U8String input{};
            for (::std::size_t index{}; index < size; ++index) {
                input.push_back(u8'a');
            }
            auto const ast = ::pltxt2htm::parse_pltxt(::pltxt2htm::container::U8StringView{input});
            auto const inline_ast = ::pltxt2htm::inline_parse_pltxt(::pltxt2htm::container::U8StringView{input});
            auto const expected_nodes = size / text_capacity + static_cast<::std::size_t>(size % text_capacity != 0);
            CHECK(ast.size() == expected_nodes);
            CHECK(inline_ast == ast);
        }
    }

    TEST_CASE("plain ascii run stops at syntax starters") {
        constexpr auto syntax_starters = ::pltxt2htm::container::Array{
            u8'&', u8'\'', u8'"', u8'>', u8'\\', u8'{', u8'*', u8'_', u8'~', u8'`', u8'$', u8'[', u8'!', u8'<'};
        for (auto const starter : syntax_starters) {
            CAPTURE(static_cast<::std::uint_least32_t>(starter));
            ::pltxt2htm::container::U8String input{u8"abc"};
            input.push_back(starter);
            CHECK(::pltxt2htm::details::scan_plain_ascii_run(::pltxt2htm::container::U8StringView{input}) == 3);
        }
    }

    TEST_CASE("utf8 decode ascii") {
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(u8"A");
        CHECK(decoded.valid);
        CHECK(decoded.consumed_size == 1);
        CHECK(decoded.code_point == U'A');
    }

    TEST_CASE("utf8 decode multibyte sequence") {
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(u8"\u20AC");
        CHECK(decoded.valid);
        CHECK(decoded.consumed_size == 3);
        CHECK(decoded.code_point == char32_t{0x20AC});
    }

    TEST_CASE("utf8 decode rejects truncated sequence") {
        constexpr auto bytes = ::pltxt2htm::container::to_array<char8_t>({0xE2, 0x82});
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(
            ::pltxt2htm::container::U8StringView{bytes.data(), bytes.size()});
        CHECK_FALSE(decoded.valid);
        CHECK(decoded.consumed_size == 2);
    }

    TEST_CASE("utf8 decode rejects invalid continuation") {
        constexpr auto bytes = ::pltxt2htm::container::to_array<char8_t>({0xF0, 0x90, 'A'});
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(
            ::pltxt2htm::container::U8StringView{bytes.data(), bytes.size()});
        CHECK_FALSE(decoded.valid);
        CHECK(decoded.consumed_size == 2);
    }

    TEST_CASE("utf8 decode rejects surrogate sequence") {
        constexpr auto bytes = ::pltxt2htm::container::to_array<char8_t>({0xED, 0xA0, 0x80});
        auto const decoded = ::pltxt2htm::details::decode_utf8_code_point(
            ::pltxt2htm::container::U8StringView{bytes.data(), bytes.size()});
        CHECK_FALSE(decoded.valid);
        CHECK(decoded.consumed_size == 3);
    }

    TEST_CASE("utf8 encode rejects surrogates") {
        auto const encoded = ::pltxt2htm::details::encode_utf8_code_point(char32_t{0xD800});
        CHECK(encoded.size == 0);
    }

    TEST_CASE("append utf8 code points") {
        ::pltxt2htm::container::U8String encoded{};
        ::pltxt2htm::details::append_utf8_code_point(encoded, U'A');
        ::pltxt2htm::details::append_utf8_code_point(encoded, char32_t{0x20AC});
        ::pltxt2htm::details::append_utf8_code_point(encoded, char32_t{0x1F600});
        auto const& answer = u8"A\u20AC\U0001F600";
        CHECK(encoded == answer);
    }

    TEST_CASE("decode named character references") {
        assert_decoded(u8"&amp;", 5, U'&');
        assert_decoded(u8"&AMP;", 5, U'&');
        assert_decoded(u8"&#38;", 5, U'&');
        assert_decoded(u8"&#x26;", 6, U'&');
        assert_decoded(u8"&#X2A;", 6, U'*');
        assert_decoded(u8"&nbsp;", 6, char32_t{0xA0});
        assert_decoded(u8"&#32;", 5, U' ');
        assert_decoded(u8"&#160;", 6, char32_t{0xA0});
        assert_decoded(u8"&amp;rest", 5, U'&');
        assert_decoded(u8"&NotEqualTilde;", 15, char32_t{0x2242}, char32_t{0x338});
    }

    TEST_CASE("reject invalid character references") {
        assert_not_decoded(u8"amp;");
        assert_not_decoded(u8"&amp");
        assert_not_decoded(u8"&;");
        assert_not_decoded(u8"&#;");
        assert_not_decoded(u8"&#x;");
        assert_not_decoded(u8"&#xGG;");
        assert_not_decoded(u8"&#12a;");
        assert_not_decoded(u8"&a-b;");
        assert_not_decoded(u8"&bogus;");
        assert_not_decoded(u8"&notit;");
    }

    TEST_CASE("numeric character references follow html recovery rules") {
        // Numeric references use HTML's replacement and Windows-1252 recovery rules.
        assert_decoded(u8"&#0;", 4, char32_t{0xFFFD});
        assert_decoded(u8"&#xD800;", 8, char32_t{0xFFFD});
        assert_decoded(u8"&#1114112;", 10, char32_t{0xFFFD});
        assert_decoded(u8"&#999999999999999999999999;", 27, char32_t{0xFFFD});
        assert_decoded(u8"&#128;", 6, char32_t{0x20AC});
        assert_decoded(u8"&#1;", 4, char32_t{0x01});
        assert_decoded(u8"&#13;", 5, char32_t{0x0D});
        assert_decoded(u8"&#127;", 6, char32_t{0x7F});
    }

    TEST_CASE("decode character references in mixed text") {
        auto const decoded =
            ::pltxt2htm::details::decode_character_references(u8"a&amp;&bogus;&#1;&#127;&NotEqualTilde;&amp");
        auto const& answer = u8"a&&bogus;\uFFFD\uFFFD\u2242\u0338&amp";
        CHECK(decoded == answer);
    }

    TEST_CASE("decode character references replaces invalid utf8") {
        constexpr char8_t data[]{'A', 0x80, '&', 'a', 'm', 'p', ';', 0xE2, 0x82, 'A'};
        auto const decoded =
            ::pltxt2htm::details::decode_character_references(::pltxt2htm::container::U8StringView(data, sizeof(data)));
        auto const& answer = u8"A\uFFFD&\uFFFDA";
        CHECK(decoded == answer);
    }

    TEST_CASE("parser ast avoids raw ascii control bytes") {
        // Parser-produced ASTs never store raw ASCII control bytes in Text nodes.
        for (auto const code_point : ::pltxt2htm::container::to_array<char32_t>({0x01, 0x0D, 0x7F})) {
            CAPTURE(static_cast<::std::uint_least32_t>(code_point));
            ::pltxt2htm::Ast ast{};
            ast.append_code_point(code_point);
            REQUIRE(ast.size() == 1);
            CHECK(ast[0].get_node_kind() == ::pltxt2htm::NodeKind::invalid_utf8);
        }
    }

    TEST_CASE("all named references round trip") {
        // Every generated named reference round-trips through the decoder.
        for (auto const entity : ::pltxt2htm::details::HtmlNamedCharacterReferenceTable::entries()) {
            ::pltxt2htm::container::U8String spelling{u8"&"};
            spelling.append(entity.name);
            spelling.push_back(u8';');
            auto const decoded =
                ::pltxt2htm::details::try_decode_character_reference(::pltxt2htm::container::U8StringView{spelling});
            CAPTURE(spelling);
            REQUIRE(decoded.has_value());
            auto const& value = decoded.value();
            CHECK(value.consumed_size == spelling.size());
            CHECK(value.first_code_point == entity.reference.first_code_point);
            CHECK(value.second_code_point == entity.reference.second_code_point);
        }
    }

    TEST_CASE("attribute escaping does not treat input as pre-escaped html") {
        ::pltxt2htm::container::U8String escaped{};
        ::pltxt2htm::details::append_html_escaped_attribute_value(
            escaped, ::pltxt2htm::container::U8StringView{u8"&quot;&bogus;"});
        auto const& answer = u8"&amp;quot;&amp;bogus;";
        CHECK(escaped == answer);
    }

    TEST_CASE("web output normalizes from text semantics") {
        auto const& quote = u8"&quot;";
        auto const& amp = u8"&amp;";
        auto const& copyright = u8"\u00A9";
        auto const& not_equal_tilde = u8"\u2242\u0338";
        auto const& replacement = u8"\uFFFD\uFFFD\uFFFD";

        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&quot;") == quote);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&amp;") == amp);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&#38;") == amp);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&#x26;") == amp);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&QUOT;") == quote);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&copy;") == copyright);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&NotEqualTilde;") == not_equal_tilde);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&#1;&#13;&#127;") == replacement);
    }

    TEST_CASE("non-breaking space references render as spaces") {
        // Physics-Lab treats U+0020 and U+00A0 as the same space token, including references.
        auto const& pltext = u8"a \u00A0&nbsp;&NonBreakingSpace;&#32;&#x20;&#160;&#xA0;b";
        auto const& answer = u8"a&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;b";
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(pltext) == answer);
        CHECK(::pltxt2htm_test::pltxt4htmlunittest(pltext) == answer);
        CHECK(::pltxt2htm_test::pltxt2common_htmld(pltext) == answer);
    }

    TEST_CASE("non-breaking space references parse as space tokens") {
        auto const ast = ::pltxt2htm::parse_pltxt(u8" \u00A0&nbsp;&NonBreakingSpace;&#32;&#x20;&#160;&#xA0;");
        REQUIRE(ast.size() == 8);
        for (auto const& node : ast) {
            CHECK(node.get_node_kind() == ::pltxt2htm::NodeKind::space);
        }
    }

    TEST_CASE("unknown and unterminated references stay literal") {
        // Unknown and unterminated names remain literal text and cannot be reinterpreted by HTML.
        auto const& bogus = u8"&amp;bogus;";
        auto const& notit = u8"&amp;notit;";
        auto const& amp = u8"&amp;amp";
        auto const& semicolon = u8"&amp;;";

        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&bogus;") == bogus);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&notit;") == notit);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&amp") == amp);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&;") == semicolon);
        CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(u8"&") == u8"&amp;");
    }

    TEST_CASE("reparse quote html preserves text semantics") {
        // Rendering HTML and parsing it again preserves text semantics.
        auto const first_pass = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"\"");
        auto const& expected = u8"&quot;";
        CHECK(first_pass == expected);
        auto const first_pass_view = ::pltxt2htm::container::U8StringView{first_pass.data(), first_pass.size()};
        auto const second_pass = ::pltxt2htm_test::pltxt2fixedadv_htmld(first_pass_view);
        CHECK(second_pass == expected);
    }

    TEST_CASE("reparse less-than html preserves text semantics") {
        auto const first_pass = ::pltxt2htm_test::pltxt2fixedadv_htmld(u8"<");
        auto const& expected = u8"&lt;";
        CHECK(first_pass == expected);
        auto const first_pass_view = ::pltxt2htm::container::U8StringView{first_pass.data(), first_pass.size()};
        auto const second_pass = ::pltxt2htm_test::pltxt2fixedadv_htmld(first_pass_view);
        CHECK(second_pass == expected);
    }

    TEST_CASE("plunity introduction decodes text semantics") {
        // Unity receives the same decoded text semantics, with its own delimiter escaping.
        auto const& copyright = u8"\u00A9";
        auto const& less_than = u8"<size=20>\uFF1C</size>";
        auto const& greater_than = u8"<size=20>\uFF1E</size>";
        auto const& replacement = u8"\uFFFD\uFFFD\uFFFD";

        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&amp;") == u8"&");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&quot;") == u8"\"");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&copy;") == copyright);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#34;") == u8"\"");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#39;") == u8"'");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#60;") == less_than);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#62;") == greater_than);
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(
                  u8"a \u00A0&nbsp;&NonBreakingSpace;&#32;&#x20;&#160;&#xA0;b") ==
              u8"a\u00A0\u00A0\u00A0\u00A0\u00A0\u00A0\u00A0\u00A0b");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"a&#33;b") == u8"a!b");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#x1F600;") == u8"\U0001F600");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#1114112;") == u8"\uFFFD");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#xD800;") == u8"\uFFFD");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#128;") == u8"\u20AC");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&bogus;") == u8"&bogus;");
        CHECK(::pltxt2htm_test::pltxt2plunity_introduction(u8"&#1;&#13;&#127;") == replacement);
    }
}
