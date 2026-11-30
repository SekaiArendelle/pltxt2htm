#pragma once

#include <algorithm>
#include <concepts>
#include <cstddef>
#include <iterator>
#include <ranges>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include <pltxt2htm/container/array.hh>
#include <pltxt2htm/container/deque.hh>
#include <pltxt2htm/container/span.hh>
#include <pltxt2htm/container/string.hh>
#include <pltxt2htm/container/vector.hh>
#include <pltxt2htm/details/concepts.hh>

#include "doctest_config.hh"
#include "details/concepts.hh"

using IntSpan = ::pltxt2htm::container::Span<int>;
using StaticIntSpan = ::pltxt2htm::container::Span<int, 3>;
using ConstIntSpan = ::pltxt2htm::container::Span<int const>;
using U8Span = ::pltxt2htm::container::Span<char8_t const>;

struct SpanTestBase {
    int base_value;
};

struct SpanTestDerived : SpanTestBase {
    int derived_value;
};

static_assert(::pltxt2htm::details::qualification_convertible_to<int, int>);
static_assert(::pltxt2htm::details::qualification_convertible_to<int, int const>);
static_assert(::pltxt2htm::details::qualification_convertible_to<int, int volatile>);
static_assert(::pltxt2htm::details::qualification_convertible_to<int const, int const volatile>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<int const, int>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<int volatile, int>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<int, long>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<SpanTestDerived, SpanTestBase>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<SpanTestDerived, SpanTestBase const>);
static_assert(::pltxt2htm::details::qualification_convertible_to<int*, int const* const>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<int*, int const*>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<void, int>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<int, void>);
static_assert(!::pltxt2htm::details::qualification_convertible_to<int&, int>);

struct SpanTestSentinel {
    int* base;
    ::std::ptrdiff_t count;

    [[nodiscard]]
    friend constexpr auto operator==(int* position, SpanTestSentinel sentinel) noexcept -> bool {
        return position == sentinel.base + sentinel.count;
    }

    [[nodiscard]]
    friend constexpr auto operator-(SpanTestSentinel sentinel, int* position) noexcept -> ::std::ptrdiff_t {
        return sentinel.count - (position - sentinel.base);
    }

    [[nodiscard]]
    friend constexpr auto operator-(int* position, SpanTestSentinel sentinel) noexcept -> ::std::ptrdiff_t {
        return (position - sentinel.base) - sentinel.count;
    }
};

struct SpanTestSizeSentinel : SpanTestSentinel {
    [[nodiscard]]
    constexpr operator ::std::size_t() const noexcept {
        return 2;
    }
};

struct SpanTestThrowingEqualitySentinel {
    int* end;

    [[nodiscard]]
    friend constexpr auto operator==(int*, SpanTestThrowingEqualitySentinel) -> bool {
        throw 1;
    }

    [[nodiscard]]
    friend constexpr auto operator-(SpanTestThrowingEqualitySentinel sentinel, int* position) noexcept
        -> ::std::ptrdiff_t {
        return sentinel.end - position;
    }

    [[nodiscard]]
    friend constexpr auto operator-(int* position, SpanTestThrowingEqualitySentinel sentinel) noexcept
        -> ::std::ptrdiff_t {
        return position - sentinel.end;
    }
};

static_assert(::pltxt2htm::container::dynamic_extent == ::std::dynamic_extent);
static_assert(::std::is_trivially_copyable_v<IntSpan>);
static_assert(::std::is_standard_layout_v<IntSpan>);
static_assert(::std::is_trivially_copyable_v<StaticIntSpan>);
static_assert(::std::is_standard_layout_v<StaticIntSpan>);
static_assert(sizeof(StaticIntSpan) == sizeof(int*));
static_assert(sizeof(::pltxt2htm::container::Span<int, 0>) == sizeof(int*));
static_assert(sizeof(IntSpan) == sizeof(::std::span<int>));
static_assert(::std::is_trivially_copy_assignable_v<StaticIntSpan>);
static_assert(::std::same_as<IntSpan::element_type, int>);
static_assert(::std::same_as<IntSpan::value_type, int>);
static_assert(::std::same_as<IntSpan::pointer, int*>);
static_assert(::std::same_as<IntSpan::iterator, int*>);
#if __cpp_lib_ranges_as_const >= 202207L
static_assert(::std::same_as<IntSpan::const_iterator, ::std::const_iterator<IntSpan::iterator>>);
static_assert(::std::same_as<IntSpan::const_reverse_iterator, ::std::const_iterator<IntSpan::reverse_iterator>>);
#else
static_assert(::std::same_as<IntSpan::const_iterator, int const*>);
static_assert(::std::same_as<IntSpan::const_reverse_iterator, ::std::reverse_iterator<int const*>>);
#endif
static_assert(::std::contiguous_iterator<IntSpan::const_iterator>);
static_assert(::std::random_access_iterator<IntSpan::const_reverse_iterator>);
static_assert(::std::same_as<::std::iter_reference_t<IntSpan::const_iterator>, int const&>);
static_assert(::std::same_as<::std::iter_reference_t<IntSpan::const_reverse_iterator>, int const&>);
static_assert(::std::same_as<::std::iter_reference_t<ConstIntSpan::const_iterator>, int const&>);
static_assert(::std::same_as<::std::iter_reference_t<ConstIntSpan::const_reverse_iterator>, int const&>);
static_assert(::std::same_as<ConstIntSpan::element_type, int const>);
static_assert(::std::same_as<ConstIntSpan::value_type, int>);
static_assert(::std::same_as<ConstIntSpan::reference, int const&>);
static_assert(IntSpan::extent == ::pltxt2htm::container::dynamic_extent);
static_assert(StaticIntSpan::extent == 3);
static_assert(::pltxt2htm::container::is_span<IntSpan>);
static_assert(::pltxt2htm::container::is_span<StaticIntSpan const&>);
static_assert(!::pltxt2htm::container::is_span<int>);
static_assert(!::pltxt2htm::container::is_span<int*>);
// A derived-to-base element conversion would make end() and pointer arithmetic
// over a Derived[] array invalid, so all constructors reject it, as std::span does.
static_assert(
    !::std::is_constructible_v<::pltxt2htm::container::Span<SpanTestBase>, SpanTestDerived*, SpanTestDerived*>);
static_assert(!::std::is_constructible_v<::pltxt2htm::container::Span<SpanTestBase>,
                                         ::pltxt2htm::container::Array<SpanTestDerived, 2>&>);
static_assert(!::std::is_constructible_v<::pltxt2htm::container::Span<SpanTestBase>,
                                         ::pltxt2htm::container::Vector<SpanTestDerived>&>);
static_assert(!::std::is_constructible_v<::pltxt2htm::container::Span<SpanTestBase>, SpanTestDerived (&)[2]>);
static_assert(!::std::is_constructible_v<::pltxt2htm::container::Span<SpanTestBase>, SpanTestDerived*, ::std::size_t>);
static_assert(!::std::is_constructible_v<::std::span<SpanTestBase>, SpanTestDerived*, ::std::size_t>);
static_assert(::std::ranges::contiguous_range<IntSpan&>);
static_assert(::std::ranges::sized_range<IntSpan&>);
static_assert(::std::ranges::contiguous_range<IntSpan const&>);
static_assert(::std::ranges::borrowed_range<IntSpan>);
static_assert(::std::ranges::borrowed_range<StaticIntSpan>);
static_assert(::std::ranges::view<IntSpan>);
static_assert(::std::ranges::view<StaticIntSpan>);
static_assert(!::std::equality_comparable<IntSpan>);

using DeducedArraySpan = decltype(::pltxt2htm::container::Span{::std::declval<int (&)[3]>()});
using DeducedArrayAndSizeSpan = decltype(::pltxt2htm::container::Span{::std::declval<int (&)[4]>(), 4});
using DeducedIteratorSpan = decltype(::pltxt2htm::container::Span{::std::declval<int*>(), ::std::declval<int*>()});
using DeducedPointerSizeSpan =
    decltype(::pltxt2htm::container::Span{::std::declval<int*>(), ::std::declval<::std::size_t>()});
using DeducedRangeSpan = decltype(::pltxt2htm::container::Span{::std::declval<::pltxt2htm::container::Vector<int>&>()});
using DeducedConstRangeSpan =
    decltype(::pltxt2htm::container::Span{::std::declval<::pltxt2htm::container::Vector<int> const&>()});
using DeducedProjectArraySpan =
    decltype(::pltxt2htm::container::Span{::std::declval<::pltxt2htm::container::Array<int, 3>&>()});
using DeducedConstProjectArraySpan =
    decltype(::pltxt2htm::container::Span{::std::declval<::pltxt2htm::container::Array<int, 3> const&>()});

static_assert(::std::same_as<DeducedArraySpan, StaticIntSpan>);
static_assert(::std::same_as<DeducedArrayAndSizeSpan, IntSpan>);
static_assert(::std::same_as<DeducedIteratorSpan, IntSpan>);
static_assert(::std::same_as<DeducedPointerSizeSpan, IntSpan>);
static_assert(::std::same_as<DeducedRangeSpan, IntSpan>);
static_assert(::std::same_as<DeducedConstRangeSpan, ConstIntSpan>);
static_assert(::std::same_as<DeducedProjectArraySpan, StaticIntSpan>);
static_assert(::std::same_as<DeducedConstProjectArraySpan, ::pltxt2htm::container::Span<int const, 3>>);
static_assert(::std::is_default_constructible_v<IntSpan>);
static_assert(::std::is_default_constructible_v<::pltxt2htm::container::Span<int, 0>>);
static_assert(!::std::is_default_constructible_v<StaticIntSpan>);
static_assert(!can_call_empty<IntSpan>);
static_assert(can_call_is_empty<IntSpan>);
static_assert(::std::is_constructible_v<IntSpan, int*, ::std::size_t>);
static_assert(::std::is_constructible_v<IntSpan, int*, int*>);
static_assert(::std::is_constructible_v<IntSpan, int*, SpanTestSentinel>);
static_assert(::std::is_nothrow_constructible_v<IntSpan, int*, SpanTestSentinel>);
static_assert(::std::sized_sentinel_for<SpanTestSizeSentinel, int*>);
static_assert(::std::sized_sentinel_for<SpanTestThrowingEqualitySentinel, int*>);
static_assert(::std::is_nothrow_constructible_v<IntSpan, int*, SpanTestThrowingEqualitySentinel>);
static_assert(::std::is_constructible_v<IntSpan, ::std::vector<int>::iterator, ::std::size_t>);
static_assert(::std::is_constructible_v<ConstIntSpan, ::std::vector<int>::const_iterator, ::std::size_t>);
static_assert(!::std::is_constructible_v<IntSpan, ::std::vector<int>::const_iterator, ::std::size_t>);
static_assert(::std::is_constructible_v<IntSpan, int (&)[4]>);
static_assert(::std::is_constructible_v<StaticIntSpan, int (&)[3]>);
static_assert(!::std::is_constructible_v<StaticIntSpan, int (&)[4]>);
static_assert(::std::is_constructible_v<IntSpan, ::pltxt2htm::container::Array<int, 3>&>);
static_assert(!::std::is_constructible_v<IntSpan, ::pltxt2htm::container::Array<int, 3>>);
static_assert(::std::is_constructible_v<ConstIntSpan, ::pltxt2htm::container::Array<int, 3>>);
static_assert(::std::is_convertible_v<::pltxt2htm::container::Array<int, 3>&, StaticIntSpan>);
static_assert(!::std::is_constructible_v<StaticIntSpan, ::pltxt2htm::container::Array<int, 4>&>);
static_assert(!::std::is_constructible_v<::pltxt2htm::container::Span<int const, 3>,
                                         ::pltxt2htm::container::Array<int, 4> const&>);
static_assert(::std::is_constructible_v<IntSpan, ::pltxt2htm::container::Vector<int>&>);
static_assert(!::std::is_constructible_v<IntSpan, ::pltxt2htm::container::Vector<int> const&>);
static_assert(::std::is_constructible_v<ConstIntSpan, ::pltxt2htm::container::Vector<int> const&>);
static_assert(!::std::is_constructible_v<IntSpan, ::std::vector<int>>);
static_assert(::std::is_constructible_v<ConstIntSpan, ::std::vector<int>>);
static_assert(::std::is_constructible_v<IntSpan, ::std::span<int>>);
static_assert(::std::is_constructible_v<IntSpan, ::std::ranges::subrange<int*>>);
static_assert(::std::is_constructible_v<U8Span, ::pltxt2htm::container::U8String&>);
static_assert(!::std::is_constructible_v<IntSpan, ::pltxt2htm::container::Deque<int>&>);
static_assert(::std::is_constructible_v<ConstIntSpan, IntSpan>);
static_assert(::std::is_convertible_v<IntSpan, ConstIntSpan>);
static_assert(::std::is_convertible_v<StaticIntSpan, IntSpan>);
static_assert(!::std::is_convertible_v<IntSpan, StaticIntSpan>);
static_assert(::std::is_constructible_v<StaticIntSpan, IntSpan>);
static_assert(!::std::is_constructible_v<StaticIntSpan, ::pltxt2htm::container::Span<int, 4>>);
static_assert(::std::is_constructible_v<::pltxt2htm::container::Span<int const, 3>, StaticIntSpan>);
static_assert(!::std::is_constructible_v<StaticIntSpan, ::pltxt2htm::container::Span<int const, 3>>);
static_assert(!::std::is_constructible_v<IntSpan, ::pltxt2htm::container::Span<long>>);

static_assert(
    ::std::same_as<decltype(::std::declval<StaticIntSpan>().first<2>()), ::pltxt2htm::container::Span<int, 2>>);
static_assert(
    ::std::same_as<decltype(::std::declval<StaticIntSpan>().last<2>()), ::pltxt2htm::container::Span<int, 2>>);
static_assert(
    ::std::same_as<decltype(::std::declval<StaticIntSpan>().subspan<1>()), ::pltxt2htm::container::Span<int, 2>>);
static_assert(
    ::std::same_as<decltype(::std::declval<StaticIntSpan>().subspan<1, 1>()), ::pltxt2htm::container::Span<int, 1>>);
static_assert(
    ::std::same_as<decltype(::std::declval<StaticIntSpan>().subspan<3>()), ::pltxt2htm::container::Span<int, 0>>);
static_assert(::std::same_as<decltype(::std::declval<IntSpan>().subspan<1>()), IntSpan>);
static_assert(
    ::std::same_as<decltype(::std::declval<IntSpan>().subspan<1, 2>()), ::pltxt2htm::container::Span<int, 2>>);
static_assert(::std::same_as<decltype(::std::declval<IntSpan>().first<2>()), ::pltxt2htm::container::Span<int, 2>>);
static_assert(
    ::std::same_as<decltype(::std::declval<ConstIntSpan>().last<2>()), ::pltxt2htm::container::Span<int const, 2>>);
static_assert(::std::same_as<decltype(::std::declval<StaticIntSpan>().first(2)), IntSpan>);
static_assert(::std::same_as<decltype(::std::declval<StaticIntSpan>().last(2)), IntSpan>);
static_assert(::std::same_as<decltype(::std::declval<StaticIntSpan>().subspan(1)), IntSpan>);

template<typename View>
concept can_make_writable_span_bytes = requires(View view) { ::pltxt2htm::container::as_writable_bytes(view); };

static_assert(can_make_writable_span_bytes<IntSpan>);
static_assert(can_make_writable_span_bytes<StaticIntSpan>);
static_assert(!can_make_writable_span_bytes<ConstIntSpan>);

TEST_SUITE("container_span") {
    template<::std::size_t Offset, ::std::size_t Count>
    consteval auto test_template_subspan() noexcept -> bool {
        int values[]{1, 2, 3};
        StaticIntSpan const fixed{values};
        IntSpan const dynamic{values};
        ::std::span<int, 3> const standard_fixed{values};
        ::std::span<int> const standard_dynamic{values};
        auto const fixed_slice = fixed.subspan<Offset, Count>();
        auto const dynamic_slice = dynamic.subspan<Offset, Count>();
        auto const expected_fixed = standard_fixed.subspan<Offset, Count>();
        auto const expected_dynamic = standard_dynamic.subspan<Offset, Count>();
        static_assert(decltype(fixed_slice)::extent == decltype(expected_fixed)::extent);
        static_assert(decltype(dynamic_slice)::extent == decltype(expected_dynamic)::extent);
        return fixed_slice.data() == expected_fixed.data() && fixed_slice.size() == expected_fixed.size() &&
               dynamic_slice.data() == expected_dynamic.data() && dynamic_slice.size() == expected_dynamic.size();
    }

    template<::std::size_t Offset, ::std::size_t... Counts>
    consteval auto test_template_subspans(::std::index_sequence<Counts...>) noexcept -> bool {
        return (test_template_subspan<Offset, Counts>() && ...) &&
               test_template_subspan<Offset, ::pltxt2htm::container::dynamic_extent>();
    }

    static_assert(test_template_subspans<0>(::std::make_index_sequence<4>{}));
    static_assert(test_template_subspans<1>(::std::make_index_sequence<3>{}));
    static_assert(test_template_subspans<2>(::std::make_index_sequence<2>{}));
    static_assert(test_template_subspans<3>(::std::make_index_sequence<1>{}));

    consteval auto test_constexpr_span() noexcept -> bool {
        IntSpan const empty{};
        if (!empty.is_empty() || empty.size() != 0 || empty.data() != nullptr || empty.begin() != empty.end() ||
            empty.cbegin() != empty.cend() || empty.crbegin() != empty.crend() || empty.size_bytes() != 0) {
            return false;
        }

        if (!empty.subspan(0).is_empty() || !empty.first(0).is_empty() || !empty.last(0).is_empty()) {
            return false;
        }
        if (!empty.subspan<0>().is_empty() || !empty.subspan<0, 0>().is_empty() || !empty.first<0>().is_empty() ||
            !empty.last<0>().is_empty()) {
            return false;
        }

        int three_values[]{1, 2, 3};
        StaticIntSpan const static_view{three_values};
        if (static_view.data() != three_values || static_view.size() != 3 ||
            static_view.size_bytes() != 3 * sizeof(int) || static_view[1] != 2 || static_view.front() != 1 ||
            static_view.back() != 3) {
            return false;
        }

        int values[]{1, 2, 3, 4};
        IntSpan const view{values, 4};
        if (view.size() != 4 || view.end() - view.begin() != 4) {
            return false;
        }

        IntSpan const from_iterators{values + 1, values + 3};
        if (from_iterators.size() != 2 || from_iterators.data() != values + 1 || from_iterators[0] != 2 ||
            from_iterators[1] != 3) {
            return false;
        }

        SpanTestSentinel const sentinel{values + 1, 2};
        IntSpan const from_sentinel{values + 1, sentinel};
        if (from_sentinel.size() != 2 || from_sentinel.data() != values + 1 || from_sentinel.back() != 3) {
            return false;
        }

        ::pltxt2htm::container::Span<int, 0> const zero_extent{};
        if (!zero_extent.is_empty() || zero_extent.size() != 0 || zero_extent.begin() != zero_extent.end() ||
            !zero_extent.subspan(0).is_empty() || !zero_extent.first(0).is_empty() || !zero_extent.last(0).is_empty()) {
            return false;
        }
        if (!zero_extent.subspan<0>().is_empty() || !zero_extent.first<0>().is_empty() ||
            !zero_extent.last<0>().is_empty()) {
            return false;
        }

        int zero_values[]{0};
        ::pltxt2htm::container::Span<int, 0> const zero_from_pointer{zero_values, 0};
        if (!zero_from_pointer.is_empty() || zero_from_pointer.data() != zero_values) {
            return false;
        }

        StaticIntSpan const from_dynamic{view.first(3)};
        if (from_dynamic.size() != 3 || from_dynamic.data() != values || from_dynamic.back() != 3) {
            return false;
        }

        if (static_view.first<2>().data() != three_values || static_view.first<2>().size() != 2 ||
            static_view.last<2>().data() != three_values + 1 || static_view.last<2>().size() != 2 ||
            view.first<2>().data() != values || view.first<2>().size() != 2 || view.last<2>().data() != values + 2 ||
            view.last<2>().size() != 2 || static_view.first<0>().data() != three_values ||
            static_view.last<0>().data() != three_values + 3 || static_view.first<3>().data() != three_values ||
            static_view.last<3>().data() != three_values) {
            return false;
        }

        // Const-qualifying the view does not make the referenced elements read-only.
        view[0] = 10;
        if (values[0] != 10) {
            return false;
        }

        auto const middle = view.subspan(1, 2);
        if (middle.size() != 2 || middle.data() != values + 1 || middle[0] != 2 || middle[1] != 3) {
            return false;
        }

        auto const tail = view.subspan(2);
        if (tail.size() != 2 || tail.data() != values + 2) {
            return false;
        }

        auto const head = view.first(2);
        auto const last_two = view.last(2);
        if (head.size() != 2 || head.data() != values || last_two.size() != 2 || last_two.data() != values + 2) {
            return false;
        }

        ConstIntSpan const const_view{view};
        if (const_view.data() != values || const_view.size() != 4 || *const_view.cbegin() != 10 ||
            *const_view.crbegin() != 4) {
            return false;
        }

        IntSpan const same{values, 4};
        auto const reversed = view.rbegin();
        if (!::std::ranges::equal(view, same) || ::std::ranges::equal(view, view.first(2)) || reversed == view.rend() ||
            *reversed != 4) {
            return false;
        }

        if (view.cbegin() != view.begin() || view.cend() != view.end() || view.crbegin() == view.crend() ||
            *view.crbegin() != 4) {
            return false;
        }

        auto const empty_tail = view.subspan(4);
        auto const empty_tail_zero = view.subspan(4, 0);
        auto const empty_head = view.first(0);
        auto const empty_last = view.last(0);
        if (!empty_tail.is_empty() || !empty_tail_zero.is_empty() || !empty_head.is_empty() || !empty_last.is_empty() ||
            empty_head.data() != values || empty_tail.data() != values + 4 || empty_last.data() != values + 4) {
            return false;
        }

        ::pltxt2htm::container::Span<int, 3> const first_three{three_values};
        ::pltxt2htm::container::Span<int, 4> const first_four{values};
        if (::std::ranges::equal(first_three, first_four)) {
            return false;
        }

        ::pltxt2htm::container::Array<int, 3> array_values{{7, 8, 9}};
        IntSpan const from_array{array_values};
        if (from_array.data() != array_values.data() || from_array.size() != 3 || from_array[2] != 9) {
            return false;
        }

        ::pltxt2htm::container::Span const deduced{array_values};
        ::pltxt2htm::container::Span const deduced_const{::std::as_const(array_values)};
        if (deduced.size() != 3 || deduced.data() != array_values.data() ||
            deduced_const.data() != array_values.data()) {
            return false;
        }

        IntSpan const borrowed{::std::ranges::subrange{values, values + 4}};
        if (borrowed.data() != values || borrowed.size() != 4) {
            return false;
        }

        StaticIntSpan assigned{three_values};
        assigned = from_dynamic;
        if (assigned.data() != values || assigned.size() != 3) {
            return false;
        }

        U8Span const literal{u8"abc"};
        if (literal.size() != 4 || literal[0] != u8'a' || literal[3] != char8_t{0}) {
            return false;
        }

        int const const_values[]{5, 6};
        ConstIntSpan const read_only{const_values};
        return read_only.size() == 2 && read_only.front() == 5 && read_only.back() == 6;
    }

    static_assert(test_constexpr_span());

    TEST_CASE("sentinel-convertible-to-size-selects-count-constructor") {
        int values[]{1, 2, 3};
        SpanTestSizeSentinel const sentinel{{values, 3}};
        IntSpan const view{values, sentinel};
        ::std::span<int> const expected{values, sentinel};
        CHECK(view.size() == 2);
        CHECK(view.size() == expected.size());
    }

    TEST_CASE("sentinel-construction-only-subtracts") {
        int values[]{1, 2, 3};
        IntSpan const view{values, SpanTestThrowingEqualitySentinel{values + 3}};
        CHECK(view.data() == values);
        CHECK(view.size() == 3);
    }

    TEST_CASE("construct-from-vector") {
        ::pltxt2htm::container::Vector<int> values{};
        values.push_back(1);
        values.push_back(2);
        values.push_back(3);

        IntSpan const view{values};
        CHECK(view.data() == values.data());
        CHECK(view.size() == values.size());
        CHECK(view[0] == 1);
        CHECK(view.back() == 3);

        StaticIntSpan const fixed{values};
        CHECK(fixed.data() == values.data());
        CHECK(fixed.size() == 3);

        view[1] = 20;
        CHECK(values[1] == 20);
    }

    TEST_CASE("construct-from-u8-string") {
        ::pltxt2htm::container::U8String text{u8"pltxt2htm"};
        U8Span const view{text};
        CHECK(view.data() == text.data());
        CHECK(view.size() == text.size());
        CHECK(view.size_bytes() == text.size() * sizeof(char8_t));
        CHECK(view[0] == u8'p');
        CHECK(view.back() == u8'm');
    }

    TEST_CASE("construct-from-iterator-and-size") {
        ::std::vector<int> values{1, 2, 3, 4};

        IntSpan const view{values.begin(), 3};
        CHECK(view.data() == values.data());
        CHECK(view.size() == 3);
        CHECK(view.front() == 1);
        CHECK(view.back() == 3);

        ConstIntSpan const read_only{values.cbegin(), 2};
        CHECK(read_only.data() == values.data());
        CHECK(read_only.size() == 2);
        CHECK(read_only.back() == 2);
    }

    TEST_CASE("static-extent-view-from-array") {
        int values[]{4, 5, 6};
        StaticIntSpan const view{values};
        CHECK(view.size() == 3);
        CHECK(view.front() == 4);
        CHECK(view.back() == 6);
        CHECK(view.subspan(1).size() == 2);
    }

    TEST_CASE("copy-and-convert") {
        int values[]{7, 8, 9};
        StaticIntSpan const source{values};
        IntSpan const copy{source};
        ConstIntSpan const read_only{copy};
        CHECK(copy.data() == source.data());
        CHECK(read_only.data() == source.data());
        CHECK(::std::ranges::equal(copy, source));
        CHECK(::std::ranges::equal(read_only, copy));
    }

    TEST_CASE("byte-views-preserve-extent-and-storage") {
        int values[]{1, 2, 3};
        StaticIntSpan const fixed{values};
        IntSpan const dynamic{values};
        auto const fixed_bytes = ::pltxt2htm::container::as_bytes(fixed);
        auto const dynamic_bytes = ::pltxt2htm::container::as_bytes(dynamic);
        auto const writable_bytes = ::pltxt2htm::container::as_writable_bytes(fixed);
        auto const expected = ::std::as_bytes(::std::span{values});
        static_assert(decltype(fixed_bytes)::extent == 3 * sizeof(int));
        static_assert(decltype(dynamic_bytes)::extent == ::pltxt2htm::container::dynamic_extent);
        static_assert(decltype(writable_bytes)::extent == 3 * sizeof(int));
        static_assert(::std::same_as<decltype(fixed_bytes)::element_type, ::std::byte const>);
        static_assert(::std::same_as<decltype(writable_bytes)::element_type, ::std::byte>);
        CHECK(fixed_bytes.data() == expected.data());
        CHECK(fixed_bytes.size() == expected.size());
        CHECK(dynamic_bytes.data() == expected.data());
        CHECK(dynamic_bytes.size() == expected.size());
        CHECK(writable_bytes.data() == ::std::as_writable_bytes(::std::span{values}).data());
        CHECK(writable_bytes.size() == expected.size());

        // Mutating an existing representation byte avoids assumptions about endianness.
        auto const original_byte = expected[0];
        writable_bytes[0] ^= ::std::byte{1};
        CHECK(expected[0] == (original_byte ^ ::std::byte{1}));

        auto const const_bytes = ::pltxt2htm::container::as_bytes(ConstIntSpan{fixed});
        CHECK(const_bytes.data() == expected.data());
        CHECK(const_bytes.size() == expected.size());

        auto const empty_bytes = ::pltxt2htm::container::as_bytes(IntSpan{});
        CHECK(empty_bytes.is_empty());
        CHECK(empty_bytes.data() == nullptr);
    }
}
