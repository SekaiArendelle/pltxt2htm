#pragma once

#include <pltxt2htm/ast/plain_text.hh>

#include <doctest_config.hh>

TEST_SUITE("plain_text") {
    TEST_CASE("from-utf8-normalizes-the-whole-view") {
        using ::pltxt2htm::PlainText;
        using ::pltxt2htm::container::U8String;

        CHECK(PlainText::from_utf8(u8"") == PlainText{});
        auto const text = PlainText::from_utf8(u8"\u4E2D \u00A0\t\n\r\x7F&amp;\\]");
        CHECK(text.as_string() == U8String{u8"\u4E2D\u00A0\u00A0\t\n\uFFFD\uFFFD&amp;\\]"});
    }

    TEST_CASE("from-utf8-recovers-after-invalid-sequences") {
        constexpr char8_t input[]{0xE2, 0x82, u8'x', 0, 0xFF, u8'y', 0xE2, 0x82};
        auto const view = ::pltxt2htm::container::U8StringView{input, sizeof(input)};
        auto const text = ::pltxt2htm::PlainText::from_utf8(view);
        CHECK(text.as_string() == ::pltxt2htm::container::U8String{u8"\uFFFDx\uFFFD\uFFFDy\uFFFD"});
    }

    // PlainText preserves valid UTF-8 for every code point.
    TEST_CASE("plain-text-preserves-valid-utf8") {
        ::pltxt2htm::PlainText text{};
        text.append_code_point(char32_t{0x10FFFF});
        text.append_code_point(char32_t{0xD800});
        text.append_code_point(char32_t{0x110000});
        auto const expected = ::pltxt2htm::container::U8String{u8"\U0010FFFF\uFFFD\uFFFD"};
        CHECK(text.as_string() == expected);
    }

    // PlainText preserves tab and line feed, canonicalizes spaces to the no-break form, and replaces other ASCII
    // controls.
    TEST_CASE("plain-text-normalizes-controls-and-spaces") {
        auto const replacement = ::pltxt2htm::container::U8String{u8"\uFFFD"};
        for (char32_t control{}; control < char32_t{0x20}; ++control) {
            if (control == U'\t' || control == U'\n') {
                continue;
            }
            ::pltxt2htm::PlainText text{};
            text.append_code_point(control);
            CHECK(text.as_string() == replacement);
        }
        ::pltxt2htm::PlainText text{};
        text.append_code_point(char32_t{0x7F});
        CHECK(text.as_string() == replacement);

        ::pltxt2htm::PlainText boundaries{};
        boundaries.append_code_point(U'\t');
        boundaries.append_code_point(U'\n');
        boundaries.append_code_point(U' ');
        boundaries.append_code_point(U'~');
        boundaries.append_code_point(char32_t{0x80});
        auto const expected = ::pltxt2htm::container::U8String{u8"\t\n\u00A0~\u0080"};
        CHECK(boundaries.as_string() == expected);

        // U+0020 and U+00A0 are the same Physics-Lab space token, so both must be stored identically.
        ::pltxt2htm::PlainText ascii_space{};
        ascii_space.append_code_point(U' ');
        ::pltxt2htm::PlainText no_break_space{};
        no_break_space.append_code_point(char32_t{0xA0});
        CHECK(ascii_space.as_string() == no_break_space.as_string());
        CHECK(ascii_space.as_string() == ::pltxt2htm::container::U8String{u8"\u00A0"});
    }

    // UTF-8 appends consume one sequence and preserve invalid-prefix recovery.
    TEST_CASE("plain-text-appends-one-utf8-sequence") {
        ::pltxt2htm::PlainText text{};
        CHECK(text.append_first_utf8_code_point(u8"") == 0);
        CHECK(text.as_string() == ::pltxt2htm::container::U8String{});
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
        auto const expected = ::pltxt2htm::container::U8String{u8"A\u00A2\u20AC\U0001F600\t\n\uFFFD\uFFFD\uFFFD"};
        CHECK(text.as_string() == expected);
    }
}
