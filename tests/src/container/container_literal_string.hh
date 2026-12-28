#pragma once

#include <cstddef>

#include <pltxt2htm/container/literal_string.hh>
#include <pltxt2htm/details/literal_string_match.hh>

#include <doctest_config.hh>

namespace pltxt2htm_test::literal_string {

using ::pltxt2htm::details::U8LiteralString;

template<::pltxt2htm::details::U8LiteralString test>
consteval auto template_parameter_works() noexcept -> bool {
    return test == U8LiteralString{u8"test"};
}

static_assert(template_parameter_works<U8LiteralString{u8"test"}>());

consteval auto init_and_concat_work() noexcept -> bool {
    constexpr auto str1 = U8LiteralString{u8"test"};
    constexpr auto str2 = U8LiteralString{u8"test"};
    constexpr auto str3 = U8LiteralString{u8"text"};

    constexpr auto concat_str = ::pltxt2htm::details::concat(str1, str2, str3);
    constexpr auto answer = U8LiteralString{u8"testtesttext"};
    return concat_str == answer;
}

static_assert(init_and_concat_work());

consteval auto indexing_works() noexcept -> bool {
    constexpr auto str = U8LiteralString{u8"test"};
    return str[1] == u8'e';
}

static_assert(indexing_works());

consteval auto uint_to_literal_string_works() noexcept -> bool {
    constexpr auto str = ::pltxt2htm::details::uint_to_literal_string<42>();
    constexpr auto answer = U8LiteralString{u8"42"};
    if (str.size() != 2 || !(str == answer)) {
        return false;
    }

    // Zero used to render as an empty literal string.
    constexpr auto zero = ::pltxt2htm::details::uint_to_literal_string<0>();
    constexpr auto zero_answer = U8LiteralString{u8"0"};
    if (zero.size() != 1 || !(zero == zero_answer)) {
        return false;
    }

    // Ten digits is the widest a 32-bit unsigned needs.
    constexpr auto wide = ::pltxt2htm::details::uint_to_literal_string<1000000000U>();
    constexpr auto wide_answer = U8LiteralString{u8"1000000000"};
    return wide.size() == 10 && wide == wide_answer;
}

static_assert(uint_to_literal_string_works());

consteval auto range_for_works() noexcept -> bool {
    constexpr auto str = U8LiteralString{u8"test"};
    ::std::size_t count{};
    for ([[maybe_unused]] auto&& character : str) {
        ++count;
    }
    return count == str.size();
}

static_assert(range_for_works());

consteval auto prefix_match_works() noexcept -> bool {
    using ::pltxt2htm::container::U8StringView;
    using ::pltxt2htm::details::is_prefix_match;

    constexpr auto test_str = U8LiteralString{u8"test"};
    if (!is_prefix_match<test_str>(U8StringView{u8"test"}) || !is_prefix_match<test_str>(U8StringView{u8"TEST"}) ||
        is_prefix_match<test_str>(U8StringView{u8"kksk"})) {
        return false;
    }

    constexpr auto hyphen_str = U8LiteralString{u8"te-1"};
    if (!is_prefix_match<hyphen_str>(u8"TE-1") || is_prefix_match<hyphen_str>(u8"TE_1")) {
        return false;
    }

    constexpr auto single_char = U8LiteralString{u8"a"};
    constexpr auto hyphen = U8LiteralString{u8"-"};
    return !is_prefix_match<single_char>(u8"b") && !is_prefix_match<hyphen>(u8"_") && is_prefix_match<hyphen>(u8"-");
}

static_assert(prefix_match_works());

TEST_SUITE("container_literal_string") {
    TEST_CASE("constexpr literal string operations") {
        CHECK(template_parameter_works<U8LiteralString{u8"test"}>());
        CHECK(init_and_concat_work());
        CHECK(indexing_works());
        CHECK(uint_to_literal_string_works());
        CHECK(range_for_works());
    }

    TEST_CASE("prefix matching") {
        CHECK(prefix_match_works());
    }
}

} // namespace pltxt2htm_test::literal_string
