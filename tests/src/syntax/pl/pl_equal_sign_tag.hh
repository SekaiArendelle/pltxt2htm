#pragma once

#include <doctest_config.hh>
#include <precompile.hh>

TEST_SUITE("pl_equal_sign_tag") {
    TEST_CASE("escaped-tag-values-roundtrip") {
        using ::pltxt2htm::container::U8String;
        using ::pltxt2htm::container::U8StringView;

        constexpr U8StringView tags[]{u8"trigger", u8"internal", u8"experiments", u8"discussions"};

        struct ValueCase {
            U8StringView source;
            U8StringView html;
            U8StringView semantic;
        };

        constexpr ValueCase values[]{
            {u8"a&nbsp;b", u8"a&nbsp;b", u8"a\u00A0b"},
            {u8"a&#160;b", u8"a&nbsp;b", u8"a\u00A0b"},
            {u8"a&#xA0;b", u8"a&nbsp;b", u8"a\u00A0b"},
            {u8"a&NonBreakingSpace;b", u8"a&nbsp;b", u8"a\u00A0b"},
            {u8"a&#32;b", u8"a&nbsp;b", u8"a b"},
            {u8"a&#x20;b", u8"a&nbsp;b", u8"a b"},
            {u8"a&amp;b", u8"a&amp;b", u8"a&b"},
            {u8"a&amp;nbsp;b", u8"a&amp;nbsp;b", u8"a&nbsp;b"},
            {u8"a&amp;#32;b", u8"a&amp;#32;b", u8"a&#32;b"},
            {u8"a&quot;&apos;&lt;&gt;b", u8"a&quot;&apos;&lt;&gt;b", u8"a\"'<>b"},
        };

        for (auto const tag : tags) {
            for (auto const& value : values) {
                CAPTURE(tag);
                CAPTURE(value.source);

                U8String source{u8"<"};
                source.append(tag);
                source.push_back(u8'=');
                source.append(value.source);
                source.append(u8">x</");
                source.append(tag);
                source.push_back(u8'>');

                U8String expected{u8"&lt;"};
                expected.append(tag);
                expected.push_back(u8'=');
                expected.append(value.html);
                expected.append(u8"&gt;x&lt;/");
                expected.append(tag);
                expected.append(u8"&gt;");

                CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(source) == expected);
                CHECK(::pltxt2htm_test::inline_pltxt4unittest(source) == expected);
                auto const first_pass = ::pltxt2htm_test::pltxt2roundtrip_htmld(source);
                CHECK(first_pass == expected);
                CHECK(::pltxt2htm_test::pltxt4htmlunittest(first_pass) == first_pass);

                // Display normalization must not change the semantic parameter sent to Unity.
                U8String expected_unity{u8"<"};
                expected_unity.append(tag);
                expected_unity.push_back(u8'=');
                expected_unity.append(value.semantic);
                expected_unity.append(u8">x</");
                expected_unity.append(tag);
                expected_unity.push_back(u8'>');
                CHECK(::pltxt2htm_test::pltxt2plunity_introduction(source) == expected_unity);
            }
        }
    }

    TEST_CASE("invalid-utf8-value-roundtrip") {
        using ::pltxt2htm::container::U8String;
        using ::pltxt2htm::container::U8StringView;

        constexpr char8_t value_bytes[]{'a', 0x80, 'b'};
        U8StringView const value{value_bytes, sizeof(value_bytes)};
        constexpr U8StringView tags[]{u8"experiments", u8"discussions"};

        for (auto const tag : tags) {
            CAPTURE(tag);
            U8String source{u8"<"};
            source.append(tag);
            source.push_back(u8'=');
            source.append(value);
            source.append(u8">x</");
            source.append(tag);
            source.push_back(u8'>');

            U8String expected{u8"&lt;"};
            expected.append(tag);
            expected.append(u8"=a\uFFFDb&gt;x&lt;/");
            expected.append(tag);
            expected.append(u8"&gt;");
            CHECK(::pltxt2htm_test::pltxt2fixedadv_htmld(source) == expected);
            CHECK(::pltxt2htm_test::inline_pltxt4unittest(source) == expected);
            auto const first_pass = ::pltxt2htm_test::pltxt2roundtrip_htmld(source);
            CHECK(first_pass == expected);
            CHECK(::pltxt2htm_test::pltxt4htmlunittest(first_pass) == first_pass);

            U8String expected_unity{u8"<"};
            expected_unity.append(tag);
            expected_unity.append(u8"=a\uFFFDb>x</");
            expected_unity.append(tag);
            expected_unity.push_back(u8'>');
            CHECK(::pltxt2htm_test::pltxt2plunity_introduction(source) == expected_unity);
        }
    }
}
