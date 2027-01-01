#pragma once

#include <algorithm>
#include <concepts>
#include <iterator>
#include <memory>
#include <ranges>
#include <type_traits>
#include <utility>

#include <fast_io/fast_io.h>
#include <fast_io/fast_io_dsal/string.h>

#include <pltxt2htm/container/string.hh>

#include <doctest_config.hh>
#include "details/concepts.hh"

using U8String = ::pltxt2htm::container::U8String;
using U8StringView = ::pltxt2htm::container::U8StringView;

static_assert(!can_call_empty<U8String>);

// Copies of this input iterator share the cursor; the sentinel is a distinct type.
template<typename Char, bool NothrowAccess = true, bool NothrowIteration = true>
struct StringAppendInputRange {
    Char const* current;
    Char const* last;

    struct Sentinel {
        Char const* last;
    };

    struct Iterator {
        using value_type = Char;
        using difference_type = ::std::ptrdiff_t;
        using iterator_concept = ::std::input_iterator_tag;

        Char const** current;

        constexpr auto operator*() const noexcept(NothrowIteration) -> Char const& {
            return **current;
        }

        constexpr auto operator++() noexcept(NothrowIteration) -> Iterator& {
            ++*current;
            return *this;
        }

        constexpr void operator++(int) noexcept(NothrowIteration) {
            ++*this;
        }

        friend constexpr auto operator==(Iterator iterator, Sentinel sentinel) noexcept(NothrowIteration) -> bool {
            return *iterator.current == sentinel.last;
        }
    };

    constexpr auto begin() noexcept(NothrowAccess) -> Iterator {
        return Iterator{::std::addressof(current)};
    }

    constexpr auto end() noexcept(NothrowAccess) -> Sentinel {
        return Sentinel{last};
    }
};

template<typename Char>
struct StringAppendSizedSentinel {
    Char const* last{};

    friend constexpr auto operator==(Char const* first, StringAppendSizedSentinel sentinel) noexcept -> bool {
        return first == sentinel.last;
    }

    friend constexpr auto operator-(StringAppendSizedSentinel sentinel, Char const* first) noexcept
        -> ::std::ptrdiff_t {
        return sentinel.last - first;
    }

    friend constexpr auto operator-(Char const* first, StringAppendSizedSentinel sentinel) noexcept
        -> ::std::ptrdiff_t {
        return first - sentinel.last;
    }
};

template<typename Char, bool NothrowConversion = true>
struct StringAppendCharacter {
    Char value;

    constexpr operator Char() const& noexcept(NothrowConversion) {
        return value;
    }

    operator Char() && = delete;
};

template<typename String, typename Range>
concept CanStringAppendRange = requires(String& string, Range&& range) {
    { string.append_range(::std::forward<Range>(range)) } noexcept -> ::std::same_as<void>;
};

template<typename String, typename Iterator, typename Sentinel>
concept CanStringAppendInput =
    requires(String& string, Iterator first, Sentinel last) { string.append(::std::move(first), ::std::move(last)); };

static_assert(::std::ranges::input_range<StringAppendInputRange<char>>);
static_assert(!::std::ranges::forward_range<StringAppendInputRange<char>>);
static_assert(!::std::same_as<::std::ranges::iterator_t<StringAppendInputRange<char>>,
                              ::std::ranges::sentinel_t<StringAppendInputRange<char>>>);
static_assert(CanStringAppendRange<U8String, StringAppendInputRange<char8_t>>);
static_assert(!CanStringAppendRange<U8String, StringAppendInputRange<char8_t, false>>);
static_assert(!CanStringAppendRange<U8String, StringAppendInputRange<char8_t, true, false>>);
static_assert(!CanStringAppendInput<U8String, StringAppendInputRange<char8_t, true, false>::Iterator,
                                    StringAppendInputRange<char8_t, true, false>::Sentinel>);
static_assert(CanStringAppendRange<U8String, StringAppendCharacter<char8_t> (&)[1]>);
static_assert(!CanStringAppendRange<U8String, StringAppendCharacter<char8_t, false> (&)[1]>);
static_assert(
    !CanStringAppendInput<U8String, StringAppendCharacter<char8_t, false>*, StringAppendCharacter<char8_t, false>*>);

template<typename Char>
[[nodiscard]]
constexpr auto test_string_append_range() noexcept -> bool {
    using String = ::pltxt2htm::container::BasicString<Char>;
    constexpr Char source[]{static_cast<Char>('a'), Char{}, static_cast<Char>('b'), Char{}};
    String string{};
    StringAppendInputRange<Char> empty{source, source};
    string.append_range(empty);
    string.append(source, source);
    string.append_range(::pltxt2htm::container::BasicStringView<Char>{source, 0});
    if (!string.is_empty() || string.c_str()[0] != Char{}) {
        return false;
    }
    string.append(source); // The array overload omits only the final null.
    if constexpr (::std::same_as<Char, char>) {
        string.append_range("a\0b");
    }
    else {
        string.append_range(u8"a\0b");
    }
    if (string.size() != 7 || string[1] != Char{} || string[3] != source[0] || string[4] != Char{} ||
        string[5] != source[2] || string[6] != Char{} || string[7] != Char{}) {
        return false;
    }
    string.clear();
    StringAppendInputRange<Char> input{source, source + 3};
    string.append_range(input);
    string.append_range(input); // A single-pass range stays consumed.
    if (input.current != input.last || string.size() != 3 || string[0] != source[0] || string[1] != Char{} ||
        string[2] != source[2] || string[3] != Char{}) {
        return false;
    }
    string.clear();
    StringAppendInputRange<Char> core_input{source, source + 3};
    string.append(core_input.begin(), core_input.end());
    if (string.size() != 3 || string[1] != Char{} || string[3] != Char{}) {
        return false;
    }
    StringAppendCharacter<Char> characters[]{{source[0]}, {source[2]}};
    string.append_range(::std::move(characters)); // Still dereferences to lvalues.
    return string.size() == 5 && string[3] == source[0] && string[4] == source[2] && string[5] == Char{};
}

template<typename Char>
[[nodiscard]]
constexpr auto test_string_append_contiguous_self() noexcept -> bool {
    using String = ::pltxt2htm::container::BasicString<Char>;
    String string{};
    string.push_back(static_cast<Char>('a'));
    while (string.size() < string.capacity()) {
        string.push_back(static_cast<Char>('b'));
    }
    auto old_size = string.size();
    // Mutable pointers must not be hijacked by a non-alias-safe generic loop.
    string.append(string.data(), string.data() + old_size);
    if (string.size() != old_size * 2 || string[old_size] != static_cast<Char>('a') ||
        string[string.size()] != Char{}) {
        return false;
    }
    while (string.size() < string.capacity()) {
        string.push_back(static_cast<Char>('b'));
    }
    old_size = string.size();
    string.append_range(::pltxt2htm::container::BasicStringView<Char>{string.data(), string.size()});
    if (string.size() != old_size * 2 || string[old_size] != static_cast<Char>('a') ||
        string[string.size()] != Char{}) {
        return false;
    }
    string.reserve(string.size() * 2 + 4);
    string.push_back(Char{});
    old_size = string.size();
    auto const storage = string.data();
    // Copy a self suffix containing an embedded null without growing.
    string.append(string.data() + old_size - 2, string.data() + old_size);
    if (string.data() != storage || string.size() != old_size + 2 || string[old_size + 1] != Char{} ||
        string[old_size + 2] != Char{}) {
        return false;
    }
    old_size = string.size();
    string.append(string.cbegin(), StringAppendSizedSentinel<Char>{string.cbegin() + 1});
    string.append_range(::pltxt2htm::container::BasicStringView<Char>{string.data(), 1});
    return string.data() == storage && string.size() == old_size + 2 && string[old_size] == static_cast<Char>('a') &&
           string[old_size + 1] == static_cast<Char>('a') && string[string.size()] == Char{};
}

static_assert(test_string_append_range<char>());
static_assert(test_string_append_range<char8_t>());
static_assert(test_string_append_contiguous_self<char>());
static_assert(test_string_append_contiguous_self<char8_t>());

[[nodiscard]]
constexpr auto test_assign_growth_and_range() noexcept -> bool {
    U8String string{};
    string.assign(U8StringView{u8"abcdef"});
    if (string != u8"abcdef" || string.c_str()[string.size()] != u8'\0') {
        return false;
    }
    string.assign(string.data() + 2, string.data() + 5);
    if (string != u8"cde" || string.c_str()[string.size()] != u8'\0') {
        return false;
    }
    constexpr char8_t source[]{u8"longer replacement"};
    string.assign(source, source + sizeof(source) / sizeof(char8_t) - 1);
    if (string != u8"longer replacement" || string.c_str()[string.size()] != u8'\0') {
        return false;
    }
    string.assign(source, source);
    if (!string.is_empty() || string.c_str()[0] != u8'\0') {
        return false;
    }
    string.assign(5, u8'x');
    if (string != u8"xxxxx" || string.c_str()[string.size()] != u8'\0') {
        return false;
    }
    string.assign(3, u8'y');
    if (string != u8"yyy" || string.c_str()[string.size()] != u8'\0') {
        return false;
    }
    U8String grown{};
    grown.assign(5, u8'z');
    if (grown != u8"zzzzz" || grown.c_str()[grown.size()] != u8'\0') {
        return false;
    }
    grown.assign(0, u8'x');
    return grown.is_empty() && grown.c_str()[0] == u8'\0';
}

static_assert(test_assign_growth_and_range());

class DirtyAllocator {
public:
    static constexpr auto allocate(::std::size_t size) noexcept -> void* {
        auto* const pointer{static_cast<unsigned char*>(::fast_io::c_malloc_allocator::allocate(size))};
        ::std::fill_n(pointer, size, static_cast<unsigned char>(0xA5));
        return pointer;
    }

    static constexpr auto allocate_zero(::std::size_t size) noexcept -> void* {
        return ::fast_io::c_malloc_allocator::allocate_zero(size);
    }

    static constexpr void deallocate(void* pointer) noexcept {
        ::fast_io::c_malloc_allocator::deallocate(pointer);
    }
};

static_assert(::std::same_as<U8String::value_type, char8_t>);
static_assert(!::std::is_constructible_v<U8StringView, U8String&&>);
static_assert(!::std::is_convertible_v<U8String&&, U8StringView>);
static_assert(can_subscript<U8String const>);
static_assert(requires(U8String& string, ::std::size_t position) {
    string[position];
    string[position] = u8'a';
});
static_assert(::fast_io::alias_scannable<U8String>);
static_assert(::fast_io::context_scannable<
              char8_t, ::std::remove_cvref_t<decltype(::fast_io::io_scan_alias(::std::declval<U8String&>()))>>);
static_assert(::fast_io::context_scannable<char8_t, decltype(::fast_io::mnp::line_get(::std::declval<U8String&>()))>);
static_assert(::fast_io::context_scannable<char8_t, decltype(::fast_io::mnp::whole_get(::std::declval<U8String&>()))>);

static_assert(::std::same_as<decltype(::std::declval<U8String&>().crbegin()), U8String::const_reverse_iterator>);
static_assert(::std::same_as<decltype(::std::declval<U8String&>().crend()), U8String::const_reverse_iterator>);

[[nodiscard]]
constexpr auto test_string_const_reverse_iterators() noexcept -> bool {
    U8String empty{};
    U8String const string{u8"abc\0abc"};
    return empty.crbegin() == empty.crend() && string.crend() - string.crbegin() == 7 && *string.crbegin() == u8'c' &&
           *(string.crend() - 1) == u8'a' && string.crbegin().base() == string.cend() &&
           string.crend().base() == string.cbegin();
}

static_assert(test_string_const_reverse_iterators());

[[nodiscard]]
constexpr auto test_string_terminator_access() noexcept -> bool {
    U8String empty{};
    U8String s{u8"a\0b"};
    U8String const& cs{s};
    if (empty[0] != u8'\0' || ::std::as_const(empty)[0] != u8'\0' || s[s.size()] != u8'\0' || cs[cs.size()] != u8'\0') {
        return false;
    }

    U8String moved{::std::move(s)};
    moved.clear();
    return s[0] == u8'\0' && cs[0] == u8'\0' && moved[0] == u8'\0' && ::std::as_const(moved)[0] == u8'\0';
}

static_assert(test_string_terminator_access());

static_assert(U8String{u8"Life is life!"}.subview(5) == u8"is life!");

[[nodiscard]]
constexpr auto test_string_slices() noexcept -> bool {
    U8String s{u8"abc\0def"};
    auto const copy = s.substr(2, 3);
    auto const view = s.subview(2, 3);
    s[2] = u8'x';
    return copy == u8"c\0d" && view == u8"x\0d" && view.data() == s.data() + 2 && s.substr(4, 99) == u8"def" &&
           s.subview(4, 99) == u8"def" && s.substr(s.size()).is_empty() && s.subview(s.size()).is_empty() &&
           s.substr() == s && s.subview().data() == s.data();
}

static_assert(test_string_slices());

[[nodiscard]]
constexpr auto test_string_resize_and_overwrite() noexcept -> bool {
    U8String string{};
    bool called{};
    string.resize_and_overwrite(0, [&called](char8_t* buffer, ::std::size_t count) noexcept {
        called = true;
        buffer[0] = u8'!';
        return count;
    });
    if (!called || !string.is_empty() || string.c_str()[0] != u8'\0') {
        return false;
    }
    string.resize_and_overwrite(50, [](char8_t* buffer, ::std::size_t count) noexcept {
        if (count != 50) {
            return 0;
        }
        buffer[0] = u8'a';
        buffer[1] = u8'\0';
        buffer[2] = u8'b';
        return 3;
    });
    if (string != u8"a\0b" || string.c_str()[3] != u8'\0') {
        return false;
    }
    auto const capacity = string.capacity();
    auto const data = string.data();
    string.resize_and_overwrite(2, [](char8_t* buffer, ::std::size_t count) noexcept {
        buffer[1] = u8'c';
        return count;
    });
    if (string != u8"ac" || string.c_str()[2] != u8'\0' || string.data() != data || string.capacity() != capacity) {
        return false;
    }
    string.resize_and_overwrite(capacity + 1, [](char8_t* buffer, ::std::size_t) noexcept {
        buffer[2] = u8'd';
        return 3;
    });
    if (string != u8"acd" || string.c_str()[3] != u8'\0') {
        return false;
    }
    string.resize_and_overwrite(0, [](char8_t*, ::std::size_t count) noexcept { return count; });
    return string.is_empty() && string.c_str()[0] == u8'\0';
}

static_assert(test_string_resize_and_overwrite());

[[nodiscard]]
constexpr auto test_string_queries() noexcept -> bool {
    U8String const string{u8"abc\0abc"};
    U8StringView const bc{u8"bc"};
    char8_t const* const pointer{u8"bcX"};
    if (!string.starts_with(U8StringView{u8"ab"}) || !string.starts_with(u8'a') || !string.ends_with(bc) ||
        !string.ends_with(u8'c') || !string.contains(bc) || !string.contains(u8'\0') || !string.contains(pointer + 3) ||
        string.contains(pointer)) {
        return false;
    }
    if (string.find(bc) != 1 || string.find(u8'a', 1) != 4 || string.find(u8"bc", 2) != 5 ||
        string.find(pointer, 2, 2) != 5 || string.rfind(bc) != 5 || string.rfind(u8'a') != 4 ||
        string.rfind(u8"bc", 4) != 1 || string.rfind(pointer, 4, 2) != 1) {
        return false;
    }
    if (string.find_first_of(bc) != 1 || string.find_first_of(u8'b', 2) != 5 || string.find_first_of(u8"bc", 2) != 2 ||
        string.find_first_of(pointer, 2, 1) != 5 || string.find_last_of(bc) != 6 ||
        string.find_last_of(u8'b', 4) != 1 || string.find_last_of(u8"bc", 4) != 2 ||
        string.find_last_of(pointer, 4, 1) != 1) {
        return false;
    }
    if (string.find_first_not_of(bc) != 0 || string.find_first_not_of(u8'a') != 1 ||
        string.find_first_not_of(u8"abc") != 3 || string.find_first_not_of(pointer, 1, 2) != 3 ||
        string.find_last_not_of(bc) != 4 || string.find_last_not_of(u8'c') != 5 ||
        string.find_last_not_of(u8"abc") != 3 || string.find_last_not_of(pointer, 6, 2) != 4) {
        return false;
    }
    U8String const empty{};
    U8StringView const empty_view{};
    return empty.starts_with(empty_view) && empty.ends_with(empty_view) && empty.contains(empty_view) &&
           !empty.starts_with(u8'a') && !empty.ends_with(u8'a') && !empty.contains(u8'a') &&
           empty.find(empty_view) == 0 && empty.rfind(empty_view) == 0 && empty.find_first_of(bc) == U8String::npos &&
           empty.find_last_of(bc) == U8String::npos && empty.find_first_not_of(bc) == U8String::npos &&
           empty.find_last_not_of(bc) == U8String::npos && string.find(bc, string.size()) == U8String::npos &&
           string.find(bc, U8String::npos) == U8String::npos &&
           string.find(empty_view, string.size()) == string.size() &&
           string.find(empty_view, U8String::npos) == U8String::npos && string.rfind(empty_view) == string.size() &&
           string.rfind(u8'z') == U8String::npos && string.find_first_of(empty_view) == U8String::npos &&
           string.find_last_of(empty_view) == U8String::npos && string.find_first_not_of(empty_view) == 0 &&
           string.find_last_not_of(empty_view) == 6;
}

static_assert(test_string_queries());

[[nodiscard]]
constexpr auto test_string_c_str_prefix_suffix() noexcept -> bool {
    U8String const string{u8"abc\0abc"};
    U8String const empty{};
    U8String const short_string{u8"abc"};
    char8_t const* const prefix{u8"ab"};
    char8_t const* const suffix{u8"bc"};
    char8_t const* const empty_c_str{u8""};
    char8_t const* const terminated{u8"abc\0ignored"};
    return string.starts_with(prefix) && string.ends_with(suffix) && !string.starts_with(suffix) &&
           !string.ends_with(prefix) && string.starts_with(empty_c_str) && string.ends_with(empty_c_str) &&
           empty.starts_with(empty_c_str) && empty.ends_with(empty_c_str) && !empty.starts_with(prefix) &&
           !empty.ends_with(suffix) && string.starts_with(terminated) && string.ends_with(terminated) &&
           string.starts_with(u8"ab") && string.ends_with(u8"bc") && short_string.starts_with(u8"abc\0ignored") &&
           short_string.ends_with(u8"abc\0ignored") && !short_string.starts_with(U8StringView{u8"abc\0ignored"}) &&
           !short_string.ends_with(U8StringView{u8"abc\0ignored"});
}

static_assert(test_string_c_str_prefix_suffix());

TEST_SUITE("container_string") {
    TEST_CASE("input append and append_range") {
        CHECK(test_string_append_range<char>());
        CHECK(test_string_append_range<char8_t>());
        CHECK(test_string_append_contiguous_self<char>());
        CHECK(test_string_append_contiguous_self<char8_t>());
    }

    TEST_CASE("overlapping mutable pointer append") {
        U8String string{u8"a"};
        string.reserve(8);
        auto const storage = string.data();
        string.append(string.data(), string.data() + 2); // Copy the old terminator too.
        CHECK(string.data() == storage);
        CHECK(string.size() == 3);
        CHECK(string[0] == u8'a');
        CHECK(string[1] == u8'a');
        CHECK(string[2] == u8'\0');
        CHECK(string[3] == u8'\0');
    }

    TEST_CASE("resize and overwrite") {
        CHECK(test_string_resize_and_overwrite());
    }

    TEST_CASE("overwrite invokes a move-only operation as an rvalue") {
        struct Operation {
            bool* called;

            constexpr explicit Operation(bool& flag) noexcept
                : called{::std::addressof(flag)} {
            }

            Operation(Operation const&) = delete;
            constexpr Operation(Operation&&) noexcept = default;

            constexpr auto operator()(char8_t* buffer, ::std::size_t count) && noexcept -> ::std::size_t {
                *called = count == 1;
                buffer[0] = u8'x';
                return 1;
            }
        };

        bool called{};
        U8String string{};
        string.resize_and_overwrite(1, Operation{called});
        CHECK(called);
        CHECK(string == u8"x");
        CHECK(string.c_str()[1] == u8'\0');
    }

    TEST_CASE("indexed access to the trailing null") {
        CHECK(test_string_terminator_access());
    }

    TEST_CASE("substr and subview") {
        CHECK(test_string_slices());
    }

    TEST_CASE("c string prefix and suffix") {
        CHECK(test_string_c_str_prefix_suffix());
    }

    TEST_CASE("queries") {
        CHECK(test_string_queries());
    }

    TEST_CASE("const reverse iterators") {
        CHECK(test_string_const_reverse_iterators());
    }
    consteval auto test_constexpr_string() noexcept -> bool {
        U8String empty_string;
        empty_string.clear();
        empty_string.assign(U8StringView{});
        empty_string.assign(0, u8'\0');
        U8String moved_empty_string{::std::move(empty_string)};
        if (!empty_string.is_empty() || empty_string.c_str()[0] != u8'\0' || !moved_empty_string.is_empty() ||
            moved_empty_string.c_str()[0] != u8'\0') {
            return false;
        }
        U8String assigned_empty_string{u8"not empty"};
        assigned_empty_string = ::std::move(moved_empty_string);
        if (!moved_empty_string.is_empty() || moved_empty_string.c_str()[0] != u8'\0' ||
            !assigned_empty_string.is_empty() || assigned_empty_string.c_str()[0] != u8'\0') {
            return false;
        }

        constexpr auto literal = ::pltxt2htm::details::U8LiteralString{u8"literal"};
        U8String const literal_string{literal};
        if (literal_string != u8"literal") {
            return false;
        }

        U8String const zero_string{16};
        if (!::std::all_of(zero_string.begin(), zero_string.end(),
                           [](char8_t character) { return character == u8'\0'; }) ||
            zero_string.c_str()[zero_string.size()] != u8'\0') {
            return false;
        }

        U8String string{u8"abc"};
        string.push_back(u8'd');
        string.append(u8"ef");
        string.insert(string.begin(), U8StringView{u8"0"});
        if (string != u8"0abcdef" || string.size() != 7 || string.c_str()[string.size()] != u8'\0') {
            return false;
        }

        U8String unchecked_string{};
        unchecked_string.push_back(u8'a');
        unchecked_string.append(u8"bc");
        if (unchecked_string != u8"abc") {
            return false;
        }

        U8String copy{string};
        U8String moved{::std::move(copy)};
        if (!copy.is_empty() || moved != string) {
            return false;
        }

        moved.pop_back();
        moved.assign(U8StringView{u8"xy"});
        if (moved != u8"xy" || moved.front() != u8'x' || moved.back() != u8'y') {
            return false;
        }

        U8String self_append{u8"abc"};
        self_append.reserve(16);
        self_append.append(U8StringView{self_append.data() + 1, 2});
        if (self_append != u8"abcbc") {
            return false;
        }

        U8String self_assign{u8"abcdef"};
        self_assign.assign(U8StringView{self_assign.data() + 2, 3});
        if (self_assign != u8"cde") {
            return false;
        }

        U8String self_insert{u8"abcdef"};
        self_insert.reserve(16);
        self_insert.insert(self_insert.begin() + 3, U8StringView{self_insert.data() + 1, 4});
        return self_insert == u8"abcbcdedef";
    }

    static_assert(test_constexpr_string());

    TEST_CASE("assign-growth-and-range") {
        CHECK(test_assign_growth_and_range());
    }

    constexpr auto test_string_resize() noexcept -> bool {
        U8String text;
        text.resize(0);
        text.resize(3, u8'a');
        text.resize(3, u8'b');
        if (text != u8"aaa" || text.c_str()[3] != u8'\0') {
            return false;
        }
        auto const count = text.capacity() + 1;
        text.resize(count);
        if (text.size() != count || text[2] != u8'a' || text.c_str()[count] != u8'\0') {
            return false;
        }
        for (::std::size_t index{3}; index < count; ++index) {
            if (text[index] != u8'\0') {
                return false;
            }
        }
        auto const capacity = text.capacity();
        text.resize(1, u8'x');
        if (text != u8"a" || text.c_str()[1] != u8'\0' || text.capacity() != capacity) {
            return false;
        }
        text.resize(3, u8'b');
        if (text != u8"abb" || text.c_str()[3] != u8'\0') {
            return false;
        }
        text.resize(0);
        return text.is_empty() && text.c_str()[0] == u8'\0' && text.capacity() == capacity;
    }

    static_assert(test_string_resize());

    TEST_CASE("resize") {
        CHECK(test_string_resize());
    }

    TEST_CASE("empty-string-state") {
        U8String empty_string;
        CHECK(empty_string.data() == ::fast_io::null_terminated_c_str_v<char8_t>);
        CHECK(empty_string.capacity() == 0);
        empty_string.clear();
        empty_string.assign(U8StringView{});
        empty_string.assign(0, u8'\0');
        U8String moved_empty_string{::std::move(empty_string)};
        U8String assigned_empty_string{u8"not empty"};
        assigned_empty_string = ::std::move(moved_empty_string);
        CHECK(empty_string.data() == ::fast_io::null_terminated_c_str_v<char8_t>);
        CHECK(moved_empty_string.data() == ::fast_io::null_terminated_c_str_v<char8_t>);
        CHECK(assigned_empty_string.data() == ::fast_io::null_terminated_c_str_v<char8_t>);
    }

    TEST_CASE("fast-io-output") {
        U8String const string{u8"abc"};
        auto const printed = ::fast_io::u8concat_fast_io(string, 123);
        CHECK(printed == u8"abc123");
    }

    TEST_CASE("fast-io-scanning") {
        char8_t const token_input[]{u8"  first second"};
        ::fast_io::u8ibuffer_view token_buffer{token_input, token_input + sizeof(token_input) / sizeof(char8_t) - 1};
        U8String scanned_token{u8"old value"};
        ::fast_io::io::scan(token_buffer, scanned_token);
        CHECK(scanned_token == u8"first");
        ::fast_io::io::scan(token_buffer, scanned_token);
        CHECK(scanned_token == u8"second");

        char8_t const line_input[]{u8"first line\nsecond line"};
        ::fast_io::u8ibuffer_view line_buffer{line_input, line_input + sizeof(line_input) / sizeof(char8_t) - 1};
        U8String scanned_line{u8"old value"};
        ::fast_io::io::scan(line_buffer, ::fast_io::mnp::line_get(scanned_line));
        CHECK(scanned_line == u8"first line");
        ::fast_io::io::scan(line_buffer, ::fast_io::mnp::line_get(scanned_line));
        CHECK(scanned_line == u8"second line");

        char8_t const whole_input[]{u8"whole input\nwith spaces"};
        ::fast_io::u8ibuffer_view whole_buffer{whole_input, whole_input + sizeof(whole_input) / sizeof(char8_t) - 1};
        U8String scanned_whole{u8"old value"};
        ::fast_io::io::scan(whole_buffer, ::fast_io::mnp::whole_get(scanned_whole));
        CHECK(scanned_whole == u8"whole input\nwith spaces");

        char8_t const empty_input[]{u8""};
        ::fast_io::u8ibuffer_view empty_buffer{empty_input, empty_input};
        U8String scanned_empty{u8"old value"};
        ::fast_io::io::scan(empty_buffer, ::fast_io::mnp::whole_get(scanned_empty));
        CHECK(scanned_empty.is_empty());
    }

    TEST_CASE("zero-initialization") {
        U8String zero_string{1024};
        for (char8_t const character : zero_string) {
            REQUIRE(character == u8'\0');
        }
        CHECK(zero_string.c_str()[zero_string.size()] == u8'\0');

        ::pltxt2htm::container::BasicString<char8_t, DirtyAllocator> dirty_allocator_zero_string{1024};
        for (char8_t const character : dirty_allocator_zero_string) {
            REQUIRE(character == u8'\0');
        }
    }

    TEST_CASE("self-referential-append") {
        U8String self_append{u8"abc"};
        while (self_append.size() < self_append.capacity()) {
            self_append.push_back(u8'x');
        }
        ::std::size_t const append_old_size{self_append.size()};
        self_append.append(U8StringView{self_append.data(), 3});
        REQUIRE(self_append.size() == append_old_size + 3);
        CHECK(self_append[append_old_size] == u8'a');
        CHECK(self_append[append_old_size + 1] == u8'b');
        CHECK(self_append[append_old_size + 2] == u8'c');
    }

    TEST_CASE("self-referential-insert") {
        U8String self_insert_after_source{u8"abcdef"};
        self_insert_after_source.reserve(16);
        self_insert_after_source.insert(self_insert_after_source.begin() + 4,
                                        U8StringView{self_insert_after_source.data() + 1, 2});
        CHECK(self_insert_after_source == u8"abcdbcef");

        U8String self_insert_before_source{u8"abcdef"};
        self_insert_before_source.reserve(16);
        self_insert_before_source.insert(self_insert_before_source.begin() + 1,
                                         U8StringView{self_insert_before_source.data() + 3, 2});
        CHECK(self_insert_before_source == u8"adebcdef");

        U8String self_insert_overlapping{u8"abcdef"};
        self_insert_overlapping.reserve(16);
        self_insert_overlapping.insert(self_insert_overlapping.begin() + 3,
                                       U8StringView{self_insert_overlapping.data() + 1, 4});
        CHECK(self_insert_overlapping == u8"abcbcdedef");
    }

    TEST_CASE("self-referential-assign") {
        U8String self_assign{u8"abcdef"};
        self_assign.assign(U8StringView{self_assign.data() + 2, 3});
        CHECK(self_assign == u8"cde");
    }

    TEST_CASE("self-insert-reallocate") {
        U8String self_insert_reallocate{u8"abc"};
        while (self_insert_reallocate.size() < self_insert_reallocate.capacity()) {
            self_insert_reallocate.push_back(u8'x');
        }
        ::std::size_t const insert_old_size{self_insert_reallocate.size()};
        self_insert_reallocate.insert(self_insert_reallocate.begin() + 1,
                                      U8StringView{self_insert_reallocate.data(), 3});
        REQUIRE(self_insert_reallocate.size() == insert_old_size + 3);
        CHECK(self_insert_reallocate[0] == u8'a');
        CHECK(self_insert_reallocate[1] == u8'a');
        CHECK(self_insert_reallocate[2] == u8'b');
        CHECK(self_insert_reallocate[3] == u8'c');
        CHECK(self_insert_reallocate[4] == u8'b');
        CHECK(self_insert_reallocate[5] == u8'c');
    }

    TEST_CASE("reserve-preserves-contents") {
        U8String reserved{u8"reserve keeps contents"};
        reserved.reserve(reserved.capacity() + 1024);
        CHECK(reserved == u8"reserve keeps contents");
        CHECK(reserved.c_str()[reserved.size()] == u8'\0');
    }
}
