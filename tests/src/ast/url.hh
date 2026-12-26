#pragma once

#include <doctest_config.hh>
#include <pltxt2htm/ast/impl/url_node_decl.hh>
#include <pltxt2htm/details/parser/try_parse.hh>

TEST_SUITE("url") {
    // Clang 23 and earlier can reject implicit constexpr destructors in anonymous unions.
    // https://github.com/llvm/llvm-project/pull/197416
#if !defined(__clang__) || __clang_major__ > 23
    [[nodiscard]]
    constexpr auto url_init_is_constexpr() noexcept -> bool {
        auto const url = ::pltxt2htm::Url::try_init(u8"x.cc");
        return url.has_value() && ::pltxt2htm::container::U8StringView{url.value().as_string()} == u8"x.cc";
    }
    static_assert(url_init_is_constexpr());
#endif

    TEST_CASE("init-requires-a-complete-url") {
        auto const url = ::pltxt2htm::Url::try_init(u8"example.com:65535/path'quote");
        REQUIRE(url.has_value());
        CHECK(::pltxt2htm::container::U8StringView{url.value().as_string()} == u8"example.com:65535/path%27quote");
        CHECK_FALSE(::pltxt2htm::Url::try_init(u8"").has_value());
        CHECK_FALSE(::pltxt2htm::Url::try_init(u8"https://example.invalid").has_value());
        CHECK_FALSE(::pltxt2htm::Url::try_init(u8"https://example.com:80x/").has_value());
        CHECK_FALSE(::pltxt2htm::Url::try_init(u8"https://example.com/path>tail").has_value());
    }

    TEST_CASE("auto-links-stop-before-non-ascii-path-bytes") {
        auto const parsed = ::pltxt2htm::details::try_parse_auto_url(u8"https://example.com:80/a\u4E2D");
        REQUIRE(parsed.has_value());
        constexpr auto prefix = ::pltxt2htm::container::U8StringView{u8"https://example.com:80/a"};
        CHECK(parsed.value().consumed_size == prefix.size());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} == prefix);
        CHECK_FALSE(::pltxt2htm::details::try_parse_auto_url(u8"example.com/a").has_value());
        CHECK_FALSE(::pltxt2htm::details::try_parse_auto_url(u8"https://example.com:80\u4E2D").has_value());
    }

    TEST_CASE("markdown-destination-uses-original-length-after-encoding") {
        auto const parsed = ::pltxt2htm::details::try_parse_md_url(u8"example.com/a b\u4E2D&amp;amp;)tail");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().consumed_size ==
              ::pltxt2htm::container::U8StringView{u8"example.com/a b\u4E2D&amp;amp;"}.size());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} ==
              u8"example.com/a%20b%E4%B8%AD&amp;");
        CHECK_FALSE(::pltxt2htm::details::try_parse_md_url(u8"example.com/a").has_value());
    }

    TEST_CASE("markdown-destination-encodes-only-disallowed-bytes") {
        auto const parsed = ::pltxt2htm::details::try_parse_md_url(u8"example.com/\u4E2D<\"\t>%20)tail");
        REQUIRE(parsed.has_value());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} ==
              u8"example.com/%E4%B8%AD%3C%22%09%3E%20");
        auto const trailing = ::pltxt2htm::details::try_parse_md_url(u8"example.com/a )tail");
        REQUIRE(trailing.has_value());
        CHECK(trailing.value().consumed_size == ::pltxt2htm::container::U8StringView{u8"example.com/a "}.size());
        CHECK(::pltxt2htm::container::U8StringView{trailing.value().url.as_string()} == u8"example.com/a%20");
        CHECK_FALSE(::pltxt2htm::details::try_parse_md_url(u8"example.com/a b").has_value());
        CHECK_FALSE(::pltxt2htm::details::try_parse_md_url(u8"https://example.invalid/a)").has_value());
        CHECK_FALSE(::pltxt2htm::details::try_parse_md_url(u8"https://example.com:65536/a b)").has_value());
    }

    TEST_CASE("markdown-destination-decodes-references-once") {
        auto const parsed = ::pltxt2htm::details::try_parse_md_url(u8"example.com/\u4E2D&amp;amp;)tail");
        REQUIRE(parsed.has_value());
        CHECK(parsed.value().consumed_size ==
              ::pltxt2htm::container::U8StringView{u8"example.com/\u4E2D&amp;amp;"}.size());
        CHECK(::pltxt2htm::container::U8StringView{parsed.value().url.as_string()} == u8"example.com/%E4%B8%AD&amp;");
    }
}
