#pragma once

#include <pltxt2htm/ast/impl/url_node_decl.hh>
#include <pltxt2htm/details/parser/try_parse.hh>
#include <type_traits>

#include "doctest_config.hh"

static_assert(::std::is_aggregate_v<::pltxt2htm::UrlTryParseResult>);

// Clang 23 and earlier can reject implicit constexpr destructors in anonymous unions.
// https://github.com/llvm/llvm-project/pull/197416
#if !defined(__clang__) || __clang_major__ > 23
[[nodiscard]]
constexpr auto url_parse_is_constexpr() noexcept -> bool {
    auto const parsed = ::pltxt2htm::Url::try_parse_unicode(u8"x.cc");
    auto const initialized = ::pltxt2htm::Url::try_init_unicode(u8"x.cc");
    return parsed.has_value() && parsed.value().advance_count == 4 &&
           ::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} == u8"x.cc" &&
           initialized.has_value() && ::pltxt2htm::container::U8StringView{initialized.value().as_string()} == u8"x.cc";
}

static_assert(url_parse_is_constexpr());
#endif

TEST_SUITE("url") {
    TEST_CASE("parse-prefix-and-count-original-bytes") {
        constexpr auto prefix = ::pltxt2htm::container::U8StringView{u8"https://example.com/\u4E2D&amp;x"};
        auto const parsed = ::pltxt2htm::Url::try_parse_unicode(u8"https://example.com/\u4E2D&amp;x rest");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().advance_count == prefix.size());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} ==
              u8"https://example.com/%E4%B8%AD&x");
    }

    TEST_CASE("ascii-prefix-stops-before-non-ascii") {
        constexpr auto prefix = ::pltxt2htm::container::U8StringView{u8"https://example.com/"};
        auto const parsed = ::pltxt2htm::Url::try_parse_ascii(u8"https://example.com/\u4E2D&amp;x rest");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().advance_count == prefix.size());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} == u8"https://example.com/");
        CHECK_FALSE(::pltxt2htm::Url::try_init_ascii(u8"https://example.com/\u4E2D").has_value());
        CHECK(::pltxt2htm::Url::try_init_ascii(u8"https://example.com/a").has_value());
    }

    TEST_CASE("schemeless-urls-and-invalid-components") {
        constexpr auto input = ::pltxt2htm::container::U8StringView{u8"example.com:65535/path'quote"};
        auto const parsed = ::pltxt2htm::Url::try_init_unicode(input);
        REQUIRE(parsed.has_value());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().as_string()} == u8"example.com:65535/path%27quote");
        CHECK_FALSE(::pltxt2htm::Url::try_init_unicode(u8"").has_value());
        CHECK_FALSE(::pltxt2htm::Url::try_init_unicode(u8"https://example.invalid").has_value());
        CHECK_FALSE(::pltxt2htm::Url::try_init_unicode(u8"https://example.com:65536/").has_value());
        CHECK_FALSE(::pltxt2htm::Url::try_init_unicode(u8"https://example.com:80x/").has_value());
        auto const prefix = ::pltxt2htm::Url::try_parse_unicode(u8"https://example.com/path>tail");
        REQUIRE(prefix.has_value());
        CHECK(prefix.value().advance_count ==
              ::pltxt2htm::container::U8StringView{u8"https://example.com/path"}.size());
        CHECK_FALSE(::pltxt2htm::Url::try_init_unicode(u8"https://example.com/path>tail").has_value());
    }

    TEST_CASE("auto-links-stop-before-non-ascii-path-bytes") {
        auto const parsed = ::pltxt2htm::details::try_parse_auto_url(u8"https://example.com/a\u4E2D");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().advance_count == ::pltxt2htm::container::U8StringView{u8"https://example.com/a"}.size());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} == u8"https://example.com/a");
        CHECK_FALSE(::pltxt2htm::details::try_parse_auto_url(u8"example.com/a").has_value());
        auto const with_port = ::pltxt2htm::details::try_parse_auto_url(u8"https://example.com:80/a\u4E2D");
        REQUIRE(with_port.has_value());
        CHECK(::pltxt2htm::container::U8StringView{with_port.value().url.as_string()} == u8"https://example.com:80/a");
        CHECK_FALSE(::pltxt2htm::details::try_parse_auto_url(u8"https://example.com:80\u4E2D").has_value());
    }

    TEST_CASE("port-prefix-requires-a-path-delimiter-or-end-of-input") {
        auto const parsed = ::pltxt2htm::Url::try_parse_unicode(u8"https://example.com:80/path rest");
        REQUIRE(parsed.has_value());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} == u8"https://example.com:80/path");
        CHECK_FALSE(::pltxt2htm::Url::try_parse_unicode(u8"https://example.com:80 rest").has_value());
    }

    TEST_CASE("markdown-destination-uses-original-length-after-encoding") {
        auto const parsed = ::pltxt2htm::details::try_parse_md_url(u8"example.com/a b)tail");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().advance_count == ::pltxt2htm::container::U8StringView{u8"example.com/a b"}.size());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} == u8"example.com/a%20b");
        CHECK_FALSE(::pltxt2htm::details::try_parse_md_url(u8"example.com/a").has_value());
    }
}
