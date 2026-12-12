#pragma once

#include <concepts>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <ranges>
#include <string_view>
#include <type_traits>
#include <utility>
#include <vector>

#include <pltxt2htm/container/flat_map.hh>
#include <pltxt2htm/container/flat_set.hh>

#include <doctest_config.hh>
#include "details/concepts.hh"

using IntFlatMap = ::pltxt2htm::container::FlatMap<int, int>;
using IntFlatSet = ::pltxt2htm::container::FlatSet<int>;

struct FlatString {
    ::std::string_view value;

    constexpr FlatString() noexcept = default;

    constexpr FlatString(::std::string_view value_) noexcept
        : value{value_} {
    }
};

struct FlatStringCompare {
    using is_transparent = void;

    constexpr auto operator()(FlatString const& left, FlatString const& right) const noexcept -> bool {
        return left.value < right.value;
    }

    constexpr auto operator()(FlatString const& left, ::std::string_view right) const noexcept -> bool {
        return left.value < right;
    }

    constexpr auto operator()(::std::string_view left, FlatString const& right) const noexcept -> bool {
        return left < right.value;
    }
};

using StringFlatSet = ::pltxt2htm::container::FlatSet<FlatString, FlatStringCompare>;

struct UniquePtrCompare {
    constexpr auto operator()(::std::unique_ptr<int> const& left, ::std::unique_ptr<int> const& right) const noexcept
        -> bool {
        return *left < *right;
    }
};

struct FlatStatefulCompare {
    bool descending;

    constexpr explicit FlatStatefulCompare(bool descending_) noexcept
        : descending{descending_} {
    }

    FlatStatefulCompare() = delete;

    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return descending ? left > right : left < right;
    }

    friend constexpr void swap(FlatStatefulCompare& left, FlatStatefulCompare& right) noexcept {
        bool const descending{left.descending};
        left.descending = right.descending;
        right.descending = descending;
    }
};

struct FlatThrowingCopy {
    int value{};

    constexpr FlatThrowingCopy() noexcept = default;

    constexpr explicit FlatThrowingCopy(int value_) noexcept
        : value{value_} {
    }

    constexpr FlatThrowingCopy(FlatThrowingCopy const& other) noexcept(false)
        : value{other.value} {
    }

    constexpr FlatThrowingCopy(FlatThrowingCopy&&) noexcept = default;
    constexpr auto operator=(FlatThrowingCopy&&) noexcept -> FlatThrowingCopy& = default;

    friend constexpr auto operator<(FlatThrowingCopy const& left, FlatThrowingCopy const& right) noexcept -> bool {
        return left.value < right.value;
    }
};

struct FlatConstCompareOverloads {
    constexpr auto operator()(int&, int&) const noexcept -> bool {
        return false;
    }

    constexpr auto operator()(int const& left, int const& right) const noexcept -> bool {
        return left < right;
    }
};

struct FlatGenericCompare {
    template<typename Left, typename Right>
    constexpr auto operator()(Left const& left, Right const& right) const noexcept -> bool {
        return left < right;
    }
};

struct FlatBoolResult {
    bool value;

    constexpr explicit operator bool() const noexcept {
        return value;
    }

    friend bool operator==(FlatBoolResult, bool) = delete;
    friend bool operator==(bool, FlatBoolResult) = delete;
};

struct FlatBoolResultCompare {
    constexpr auto operator()(int left, int right) const noexcept -> FlatBoolResult {
        return {left < right};
    }
};

struct FlatInitializerSensitive {
    int value;

    constexpr FlatInitializerSensitive(int left, int right) noexcept
        : value{left * 10 + right} {
    }

    constexpr FlatInitializerSensitive(::std::initializer_list<int>) noexcept
        : value{100} {
    }

    friend constexpr auto operator<(FlatInitializerSensitive const& left,
                                    FlatInitializerSensitive const& right) noexcept -> bool {
        return left.value < right.value;
    }
};

struct FlatInitializerListCompare {
    bool descending{true};

    constexpr FlatInitializerListCompare() noexcept = default;
    constexpr FlatInitializerListCompare(FlatInitializerListCompare const&) noexcept = default;
    constexpr FlatInitializerListCompare(FlatInitializerListCompare&&) noexcept = default;

    constexpr FlatInitializerListCompare(::std::initializer_list<FlatInitializerListCompare>) noexcept(false)
        : descending{false} {
    }

    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return descending ? left > right : left < right;
    }
};

struct FlatExplicitCopyCompare {
    constexpr FlatExplicitCopyCompare() noexcept = default;
    constexpr explicit FlatExplicitCopyCompare(FlatExplicitCopyCompare const&) noexcept = default;
    constexpr FlatExplicitCopyCompare(FlatExplicitCopyCompare&&) noexcept = default;

    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return left > right;
    }
};

struct FlatExplicitMoveCompare {
    bool descending;

    constexpr explicit FlatExplicitMoveCompare(bool descending_) noexcept
        : descending{descending_} {
    }

    FlatExplicitMoveCompare(FlatExplicitMoveCompare const&) = delete;
    constexpr explicit FlatExplicitMoveCompare(FlatExplicitMoveCompare&&) noexcept = default;
    constexpr auto operator=(FlatExplicitMoveCompare&&) noexcept -> FlatExplicitMoveCompare& = default;

    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return descending ? left > right : left < right;
    }
};

template<typename T>
struct FlatAdlRange {
    enum {
        begin,
        end
    };

    T* first;
    T* last;

    [[nodiscard]]
    friend constexpr auto begin(FlatAdlRange& range) noexcept -> T* {
        return range.first;
    }

    [[nodiscard]]
    friend constexpr auto end(FlatAdlRange& range) noexcept -> T* {
        return range.last;
    }
};

struct FlatExplicitKey {
    int value;

    constexpr explicit FlatExplicitKey(int value_) noexcept
        : value{value_} {
    }

    friend constexpr auto operator<(FlatExplicitKey const& left, FlatExplicitKey const& right) noexcept -> bool {
        return left.value < right.value;
    }
};

template<typename T>
struct FlatMoveOnlyInputIterator {
    using value_type = T;
    using difference_type = ::std::ptrdiff_t;
    using iterator_concept = ::std::input_iterator_tag;

    T* current{};

    constexpr FlatMoveOnlyInputIterator() noexcept = default;

    constexpr explicit FlatMoveOnlyInputIterator(T* current_) noexcept
        : current{current_} {
    }

    FlatMoveOnlyInputIterator(FlatMoveOnlyInputIterator const&) = delete;
    constexpr FlatMoveOnlyInputIterator(FlatMoveOnlyInputIterator&&) noexcept = default;
    constexpr auto operator=(FlatMoveOnlyInputIterator&&) noexcept -> FlatMoveOnlyInputIterator& = default;

    [[nodiscard]]
    constexpr auto operator*() const noexcept -> T& {
        return *current;
    }

    constexpr auto operator++() noexcept -> FlatMoveOnlyInputIterator& {
        ++current;
        return *this;
    }

    constexpr void operator++(int) noexcept {
        ++*this;
    }
};

template<typename T>
struct FlatInputSentinel {
    T* end{};

    friend constexpr auto operator==(FlatMoveOnlyInputIterator<T> const& iterator,
                                     FlatInputSentinel const& sentinel) noexcept -> bool {
        return iterator.current == sentinel.end;
    }
};

struct FlatThrowingCopyCompare {
    constexpr FlatThrowingCopyCompare() noexcept = default;
    constexpr FlatThrowingCopyCompare(FlatThrowingCopyCompare const&) noexcept(false) = default;
    constexpr FlatThrowingCopyCompare(FlatThrowingCopyCompare&&) noexcept = default;

    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return left < right;
    }
};

struct FlatThrowingMoveCompare {
    constexpr FlatThrowingMoveCompare() noexcept = default;
    constexpr FlatThrowingMoveCompare(FlatThrowingMoveCompare const&) noexcept = default;
    constexpr FlatThrowingMoveCompare(FlatThrowingMoveCompare&&) noexcept(false) = default;

    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return left < right;
    }
};

struct FlatThrowingConversion {
    operator int() const noexcept(false) {
        return 1;
    }
};

struct FlatAdlSwapCompare {
    int order{};

    constexpr explicit FlatAdlSwapCompare(int order_) noexcept
        : order{order_} {
    }

    FlatAdlSwapCompare(FlatAdlSwapCompare const&) noexcept = default;
    FlatAdlSwapCompare(FlatAdlSwapCompare&&) noexcept = default;
    auto operator=(FlatAdlSwapCompare&&) -> FlatAdlSwapCompare& = delete;

    constexpr auto operator()(int left, int right) const noexcept -> bool {
        return order == 0 ? left < right : left > right;
    }

    friend constexpr void swap(FlatAdlSwapCompare& left, FlatAdlSwapCompare& right) noexcept {
        int const order{left.order};
        left.order = right.order;
        right.order = order;
    }
};

using StatefulFlatSet = ::pltxt2htm::container::FlatSet<int, FlatStatefulCompare>;
using StatefulFlatMap = ::pltxt2htm::container::FlatMap<int, int, FlatStatefulCompare>;
using ThrowingCopyFlatSet = ::pltxt2htm::container::FlatSet<FlatThrowingCopy>;
using ThrowingCopyFlatMap = ::pltxt2htm::container::FlatMap<int, FlatThrowingCopy>;
using ThrowingCopyCompareSet = ::pltxt2htm::container::FlatSet<int, FlatThrowingCopyCompare>;
using ThrowingMoveCompareMap = ::pltxt2htm::container::FlatMap<int, int, FlatThrowingMoveCompare>;
using AdlSwapFlatSet = ::pltxt2htm::container::FlatSet<int, FlatAdlSwapCompare>;
using AdlSwapFlatMap = ::pltxt2htm::container::FlatMap<int, int, FlatAdlSwapCompare>;
using ExplicitMoveFlatSet = ::pltxt2htm::container::FlatSet<int, FlatExplicitMoveCompare>;
using ExplicitMoveFlatMap = ::pltxt2htm::container::FlatMap<int, int, FlatExplicitMoveCompare>;

template<typename Container>
concept HasNothrowKeyComp = requires(Container const& container) {
    { container.key_comp() } noexcept;
};

template<typename Container>
concept HasNothrowValueComp = requires(Container const& container) {
    { container.value_comp() } noexcept;
};

template<typename Container>
concept CanFlatCopy = requires(Container const& container) { Container{container}; };

template<typename Container>
concept CanFlatSwap = requires(Container& left, Container& right) {
    { left.swap(right) } noexcept;
    { ::pltxt2htm::container::swap(left, right) } noexcept;
};

template<typename Container, typename Key>
concept CanFlatEmplace = requires(Container& container, Key&& key) {
    { container.emplace(::std::forward<Key>(key), 1) } noexcept;
};

template<typename Container, typename Range>
concept CanFlatInsertRange =
    requires(Container& container, Range&& range) { container.insert_range(::std::forward<Range>(range)); };

static_assert(!::std::is_default_constructible_v<StatefulFlatSet>);
static_assert(!::std::is_default_constructible_v<StatefulFlatMap>);
static_assert(::std::is_constructible_v<StatefulFlatSet, int const*, int const*, FlatStatefulCompare>);
static_assert(::std::is_constructible_v<StatefulFlatMap, ::std::pair<int, int> const*, ::std::pair<int, int> const*,
                                        FlatStatefulCompare>);
static_assert(!::std::is_constructible_v<ThrowingCopyFlatSet, FlatThrowingCopy const*, FlatThrowingCopy const*>);
static_assert(!::std::is_constructible_v<ThrowingCopyFlatMap, ::std::pair<int, FlatThrowingCopy> const*,
                                         ::std::pair<int, FlatThrowingCopy> const*>);
static_assert(!::std::is_constructible_v<ThrowingCopyFlatSet, ::pltxt2htm::container::sorted_unique_t,
                                         FlatThrowingCopy const*, FlatThrowingCopy const*>);
static_assert(
    !::std::is_constructible_v<ThrowingCopyFlatMap, ::pltxt2htm::container::sorted_unique_t,
                               ::std::pair<int, FlatThrowingCopy> const*, ::std::pair<int, FlatThrowingCopy> const*>);
static_assert(!CanFlatCopy<ThrowingCopyFlatSet>);
static_assert(!CanFlatCopy<ThrowingCopyFlatMap>);
static_assert(!HasNothrowKeyComp<ThrowingCopyCompareSet>);
static_assert(!HasNothrowValueComp<ThrowingCopyCompareSet>);
static_assert(HasNothrowKeyComp<ThrowingMoveCompareMap>);
static_assert(HasNothrowValueComp<ThrowingMoveCompareMap>);
static_assert(!CanFlatEmplace<IntFlatMap, FlatThrowingConversion>);
using ThrowingConversionRange = ::std::ranges::single_view<::std::pair<FlatThrowingConversion, int>>;
static_assert(!CanFlatInsertRange<IntFlatMap, ThrowingConversionRange>);
static_assert(::std::is_nothrow_swappable_v<AdlSwapFlatSet>);
static_assert(::std::is_nothrow_swappable_v<AdlSwapFlatMap>);
static_assert(::std::is_nothrow_swappable_v<FlatExplicitMoveCompare>);
static_assert(!::std::swappable<FlatExplicitMoveCompare>);
static_assert(!CanFlatSwap<ExplicitMoveFlatSet>);
static_assert(!CanFlatSwap<ExplicitMoveFlatMap>);
static_assert(!::std::is_move_assignable_v<ExplicitMoveFlatSet>);
static_assert(!::std::is_move_assignable_v<ExplicitMoveFlatMap>);
static_assert(::std::ranges::input_range<FlatAdlRange<int>>);
static_assert(::std::ranges::input_range<FlatAdlRange<::std::pair<int, int>>>);
static_assert(::std::is_constructible_v<::pltxt2htm::container::FlatSet<int, FlatBoolResultCompare>,
                                        ::pltxt2htm::container::sorted_unique_t, int const*, int const*>);
static_assert(::std::is_constructible_v<StatefulFlatSet, ::pltxt2htm::container::sorted_unique_t, int const*,
                                        int const*, FlatStatefulCompare>);
static_assert(
    ::std::is_constructible_v<StatefulFlatMap, ::pltxt2htm::container::sorted_unique_t, ::std::pair<int, int> const*,
                              ::std::pair<int, int> const*, FlatStatefulCompare>);
static_assert(::std::random_access_iterator<IntFlatMap::iterator>);
static_assert(::std::random_access_iterator<IntFlatMap::const_iterator>);
static_assert(::std::ranges::random_access_range<IntFlatMap>);
static_assert(::std::ranges::random_access_range<IntFlatSet>);
static_assert(!can_call_empty<IntFlatMap>);
static_assert(!can_call_empty<IntFlatSet>);
static_assert(!can_subscript<IntFlatMap>);
static_assert(noexcept(::std::declval<IntFlatMap&>().at(1)));
static_assert(::std::same_as<decltype(::std::declval<IntFlatMap&>().at(1)), int&>);
static_assert(::std::same_as<decltype(::std::declval<IntFlatMap const&>().at(1)), int const&>);
static_assert(::std::same_as<decltype(*::std::declval<IntFlatMap&>().begin()), ::std::pair<int const&, int&>>);
static_assert(
    ::std::same_as<decltype(::std::declval<IntFlatMap const&>().keys()), ::pltxt2htm::container::Span<int const>>);
static_assert(::std::same_as<decltype(::std::declval<IntFlatMap&>().values()), ::pltxt2htm::container::Span<int>>);

TEST_SUITE("container_flat_associative") {
    TEST_CASE("flat-associative-stateful-comparators-and-construction") {
        int ascending_values[] = {1, 2};
        int descending_values[] = {4, 3};
        StatefulFlatSet ascending{ascending_values, ascending_values + 2, FlatStatefulCompare{false}};
        StatefulFlatSet descending{descending_values, descending_values + 2, FlatStatefulCompare{true}};
        ascending = ::std::move(descending);
        CHECK(ascending.contains(4));
        CHECK(descending.contains(1));
        CHECK(!descending.contains(4));

        ::std::pair<int, int> ascending_pairs[] = {{1, 10}, {2, 20}};
        ::std::pair<int, int> descending_pairs[] = {{4, 40}, {3, 30}};
        StatefulFlatMap ascending_map{ascending_pairs, ascending_pairs + 2, FlatStatefulCompare{false}};
        StatefulFlatMap descending_map{descending_pairs, descending_pairs + 2, FlatStatefulCompare{true}};
        ascending_map = ::std::move(descending_map);
        CHECK(ascending_map.contains(4));
        CHECK(descending_map.contains(1));
        CHECK(!descending_map.contains(4));

        StatefulFlatSet initializer_set(::std::initializer_list<int>{4, 2}, FlatStatefulCompare{true});
        CHECK(initializer_set.begin()[0] == 4);
        CHECK(initializer_set.begin()[1] == 2);
        StatefulFlatMap initializer_map(::std::initializer_list<::std::pair<int, int>>{{4, 40}, {2, 20}},
                                        FlatStatefulCompare{true});
        CHECK(initializer_map.begin()->first == 4);
        CHECK(initializer_map.begin()->second == 40);

        int sorted_values[] = {4, 2};
        StatefulFlatSet sorted_set{::pltxt2htm::container::sorted_unique, sorted_values, sorted_values + 2,
                                   FlatStatefulCompare{true}};
        CHECK(sorted_set.begin()[0] == 4);
        ::std::pair<int, int> sorted_pairs[] = {{4, 40}, {2, 20}};
        StatefulFlatMap sorted_map{::pltxt2htm::container::sorted_unique, sorted_pairs, sorted_pairs + 2,
                                   FlatStatefulCompare{true}};
        CHECK(sorted_map.begin()->first == 4);
    }

    TEST_CASE("flat-associative-comparator-constness-and-adl-swap") {
        using ConstSet = ::pltxt2htm::container::FlatSet<int, FlatConstCompareOverloads>;
        using ConstMap = ::pltxt2htm::container::FlatMap<int, int, FlatConstCompareOverloads>;
        ConstSet set{};
        CHECK(set.insert(2).second);
        CHECK(set.insert(1).second);
        CHECK(set.size() == 2);
        CHECK(set.begin()[0] == 1);
        CHECK(set.contains(2));

        ConstMap map{};
        CHECK(map.try_emplace(2, 20).second);
        CHECK(map.try_emplace(1, 10).second);
        CHECK(map.size() == 2);
        CHECK(map.begin()->first == 1);
        CHECK(map.contains(2));

        using GenericMap = ::pltxt2htm::container::FlatMap<int, int, FlatGenericCompare>;
        GenericMap generic{};
        [[maybe_unused]] auto const one{generic.try_emplace(1, 10)};
        [[maybe_unused]] auto const two{generic.try_emplace(2, 20)};
        CHECK(generic.erase(generic.cbegin()) == generic.begin());
        CHECK(generic.size() == 1);
        CHECK(generic.erase(2) == 1);
        CHECK(generic.is_empty());

        AdlSwapFlatSet left{FlatAdlSwapCompare{0}};
        AdlSwapFlatSet right{FlatAdlSwapCompare{1}};
        CHECK(left.insert(1).second);
        CHECK(right.insert(2).second);
        left.swap(right);
        CHECK(left.contains(2));
        CHECK(right.contains(1));
        left = ::std::move(right);
        CHECK(left.contains(1));
        CHECK(right.contains(2));

        AdlSwapFlatMap left_map{FlatAdlSwapCompare{0}};
        AdlSwapFlatMap right_map{FlatAdlSwapCompare{1}};
        [[maybe_unused]] auto const left_entry{left_map.try_emplace(1, 10)};
        [[maybe_unused]] auto const right_entry{right_map.try_emplace(2, 20)};
        left_map.swap(right_map);
        CHECK(left_map.contains(2));
        CHECK(right_map.contains(1));
        left_map = ::std::move(right_map);
        CHECK(left_map.at(1) == 10);
        CHECK(right_map.at(2) == 20);
    }

    TEST_CASE("flat-associative-comparator-initialization") {
        using Set = ::pltxt2htm::container::FlatSet<int, FlatInitializerListCompare>;
        using Map = ::pltxt2htm::container::FlatMap<int, int, FlatInitializerListCompare>;
        int values[] = {3, 1};
        ::std::pair<int, int> pairs[] = {{3, 30}, {1, 10}};

        Set direct_set{FlatInitializerListCompare{}};
        CHECK(direct_set.key_comp()(3, 1));
        Set initializer_set(::std::initializer_list<int>{3, 1}, FlatInitializerListCompare{});
        CHECK(initializer_set.begin()[0] == 3);
        Set range_set{values, values + 2, FlatInitializerListCompare{}};
        CHECK(range_set.begin()[0] == 3);
        Set sorted_set{::pltxt2htm::container::sorted_unique, values, values + 2, FlatInitializerListCompare{}};
        CHECK(sorted_set.begin()[0] == 3);

        Map direct_map{FlatInitializerListCompare{}};
        CHECK(direct_map.key_comp()(3, 1));
        Map initializer_map(::std::initializer_list<::std::pair<int, int>>{{3, 30}, {1, 10}},
                            FlatInitializerListCompare{});
        CHECK(initializer_map.begin()->first == 3);
        Map range_map{pairs, pairs + 2, FlatInitializerListCompare{}};
        CHECK(range_map.begin()->first == 3);
        CHECK(range_map.value_comp()(*range_map.begin(), *(range_map.begin() + 1)));
        Map sorted_map{::pltxt2htm::container::sorted_unique, pairs, pairs + 2, FlatInitializerListCompare{}};
        CHECK(sorted_map.begin()->first == 3);
    }

    TEST_CASE("flat-associative-explicit-copy-comparator-accessors") {
        ::pltxt2htm::container::FlatSet<int, FlatExplicitCopyCompare> set{};
        CHECK(set.key_comp()(3, 1));
        CHECK(set.value_comp()(3, 1));
        ::pltxt2htm::container::FlatMap<int, int, FlatExplicitCopyCompare> map{};
        CHECK(map.key_comp()(3, 1));
        CHECK(map.try_emplace(1, 10).second);
        CHECK(map.try_emplace(3, 30).second);
        CHECK(map.value_comp()(*map.begin(), *(map.begin() + 1)));
    }

    TEST_CASE("flat-associative-range-access-cpos") {
        int values[] = {3, 1, 2};
        FlatAdlRange<int> set_range{values, values + 3};
        IntFlatSet set{};
        set.insert_range(set_range);
        CHECK(set.size() == 3);
        CHECK(set.begin()[0] == 1);
        CHECK(set.contains(3));

        ::std::pair<int, int> pairs[] = {{3, 30}, {1, 10}, {3, 300}};
        FlatAdlRange<::std::pair<int, int>> map_range{pairs, pairs + 3};
        IntFlatMap map{};
        map.insert_range(map_range);
        CHECK(map.size() == 2);
        CHECK(map.begin()->first == 1);
        CHECK(map.at(3) == 30);
    }

    TEST_CASE("flat-associative-move-only-range-boundaries-and-explicit-conversions") {
        ::std::pair<int, int> source_pairs[] = {{2, 20}, {1, 10}};
        using MoveOnlyPairIterator = FlatMoveOnlyInputIterator<::std::pair<int, int>>;
        using PairSentinel = FlatInputSentinel<::std::pair<int, int>>;
        static_assert(::std::input_iterator<MoveOnlyPairIterator>);
        static_assert(::std::sentinel_for<PairSentinel, MoveOnlyPairIterator>);
        ::pltxt2htm::container::FlatMap<int, int> moved_range_map{MoveOnlyPairIterator{source_pairs},
                                                                  PairSentinel{source_pairs + 2}};
        CHECK(moved_range_map.size() == 2);
        CHECK(moved_range_map.begin()->first == 1);
        CHECK(moved_range_map.at(2) == 20);

        ::std::pair<int, int> sorted_source_pairs[] = {{1, 10}, {2, 20}};
        ::pltxt2htm::container::FlatMap<int, int> moved_sorted_map{::pltxt2htm::container::sorted_unique,
                                                                   MoveOnlyPairIterator{sorted_source_pairs},
                                                                   PairSentinel{sorted_source_pairs + 2}};
        CHECK(moved_sorted_map.size() == 2);
        CHECK(moved_sorted_map.begin()->first == 1);

        using MoveOnlyValueIterator = FlatMoveOnlyInputIterator<int>;
        using ValueSentinel = FlatInputSentinel<int>;
        int sorted_source_values[] = {1, 2, 3};
        ::pltxt2htm::container::FlatSet<int> moved_sorted_set{::pltxt2htm::container::sorted_unique,
                                                              MoveOnlyValueIterator{sorted_source_values},
                                                              ValueSentinel{sorted_source_values + 3}};
        CHECK(moved_sorted_set.size() == 3);
        CHECK(moved_sorted_set.begin()[2] == 3);

        int source_values[] = {3, 1, 2};
        ::pltxt2htm::container::FlatSet<int> moved_range_set{MoveOnlyValueIterator{source_values},
                                                             ValueSentinel{source_values + 3}};
        CHECK(moved_range_set.size() == 3);
        CHECK(moved_range_set.begin()[0] == 1);

        ::std::pair<int, int> explicit_map_source[] = {{2, 20}, {1, 10}};
        ::pltxt2htm::container::FlatMap<FlatExplicitKey, int> explicit_map{explicit_map_source,
                                                                           explicit_map_source + 2};
        CHECK(explicit_map.begin()->first.value == 1);
        explicit_map.insert_range(::std::ranges::single_view<::std::pair<int, int>>{{3, 30}});
        CHECK(explicit_map.contains(FlatExplicitKey{3}));
        int explicit_set_source[] = {2, 1};
        ::pltxt2htm::container::FlatSet<FlatExplicitKey> explicit_set{explicit_set_source, explicit_set_source + 2};
        CHECK(explicit_set.begin()->value == 1);
    }

    TEST_CASE("flat-associative-emplacement-and-sorted-bool-results") {
        ::pltxt2htm::container::FlatSet<FlatInitializerSensitive> set{};
        auto const [set_position, set_inserted] = set.emplace(1, 2);
        CHECK(set_inserted);
        CHECK(set_position->value == 12);

        ::pltxt2htm::container::FlatMap<int, FlatInitializerSensitive> map{};
        auto const [map_position, map_inserted] = map.try_emplace(1, 2, 3);
        CHECK(map_inserted);
        CHECK(map_position->second.value == 23);

        int sorted_values[] = {1, 2};
        ::pltxt2htm::container::FlatSet<int, FlatBoolResultCompare> sorted_set{::pltxt2htm::container::sorted_unique,
                                                                               sorted_values, sorted_values + 2};
        CHECK(sorted_set.size() == 2);
        ::std::pair<int, int> sorted_pairs[] = {{1, 10}, {2, 20}};
        ::pltxt2htm::container::FlatMap<int, int, FlatBoolResultCompare> sorted_map{
            ::pltxt2htm::container::sorted_unique, sorted_pairs, sorted_pairs + 2};
        CHECK(sorted_map.size() == 2);
    }

    TEST_CASE("flat-map-pair-insertion-and-move-iteration") {
        IntFlatMap values{};
        CHECK(values.insert({2, 20}).second);
        CHECK(!values.insert({2, 200}).second);
        ::std::pair<int const, int> const const_pair{1, 10};
        CHECK(values.insert(const_pair).second);
        ::std::pair<int const, int> mutable_pair{3, 30};
        CHECK(values.insert(mutable_pair).second);
        ::std::pair<int, int> movable_pair{4, 40};
        CHECK(values.insert(::std::move(movable_pair)).second);

        using MoveOnlyValueMap = ::pltxt2htm::container::FlatMap<int, ::std::unique_ptr<int>>;
        MoveOnlyValueMap move_values{};
        [[maybe_unused]] auto const inserted{move_values.try_emplace(1, ::std::make_unique<int>(10))};
        auto const compare = move_values.value_comp();
        CHECK(compare(*move_values.begin(), *move_values.begin()) == false);
        auto&& moved_proxy{::std::ranges::iter_move(move_values.begin())};
        CHECK(moved_proxy.first == 1);
        CHECK(*moved_proxy.second == 10);
        auto const& const_move_values{move_values};
        auto&& const_moved_proxy{::std::ranges::iter_move(const_move_values.begin())};
        CHECK(const_moved_proxy.first == 1);
        CHECK(*const_moved_proxy.second == 10);
        ::std::vector<::std::pair<int const, ::std::unique_ptr<int>>> destination;
        ::std::ranges::move(move_values, ::std::back_inserter(destination));
        CHECK(destination.size() == 1);
        CHECK(destination[0].second != nullptr);
        CHECK(*destination[0].second == 10);
    }

    TEST_CASE("flat-set-sorted-unique-and-lookup") {
        IntFlatSet values{4, 2, 4, 1, 3};
        CHECK(values.size() == 4);
        CHECK(values.capacity() >= values.size());
        CHECK(values.contains(1));
        CHECK(values.count(4) == 1);
        CHECK(!values.contains(8));
        CHECK(values.lower_bound(2) == values.begin() + 1);
        CHECK(*values.rbegin() == 4);

        auto const [position, inserted] = values.insert(3);
        CHECK(!inserted);
        CHECK(*position == 3);

        auto const [new_position, new_inserted] = values.insert(5);
        CHECK(new_inserted);
        CHECK(*new_position == 5);
        CHECK(values.size() == 5);

        auto const erased = values.erase(2);
        CHECK(erased == 1);
        CHECK(values.erase(8) == 0);
        CHECK(values.size() == 4);
        CHECK(values.begin()[0] == 1);
        CHECK(values.begin()[1] == 3);
        CHECK(values.begin()[2] == 4);
        CHECK(values.begin()[3] == 5);
    }

    TEST_CASE("flat-set-ranges-transparent-lookup-and-sorted-input") {
        FlatString source[]{{"gamma"}, {"alpha"}, {"beta"}, {"alpha"}};
        StringFlatSet values{source, source + 4};
        CHECK(values.size() == 3);
        CHECK(values.contains(::std::string_view{"beta"}));
        CHECK(!values.contains(::std::string_view{"delta"}));

        FlatString sorted[]{{"alpha"}, {"beta"}, {"gamma"}};
        StringFlatSet checked{::pltxt2htm::container::sorted_unique, sorted, sorted + 3};
        CHECK(checked.size() == 3);
        CHECK(checked.begin()->value == "alpha");
        CHECK(checked.rbegin()->value == "gamma");

        values.insert_range(::std::ranges::single_view<FlatString>{FlatString{"delta"}});
        CHECK(values.contains(::std::string_view{"delta"}));
    }

    TEST_CASE("flat-map-ordered-lookup-and-safe-views") {
        IntFlatMap values{};
        auto const [first, first_inserted] = values.try_emplace(3, 30);
        CHECK(first_inserted);
        CHECK(first->first == 3);
        CHECK(first->second == 30);

        auto const [second, second_inserted] = values.try_emplace(1, 10);
        CHECK(second_inserted);
        CHECK(second->first == 1);
        CHECK(values.begin()->first == 1);
        CHECK(values.begin()->second == 10);

        auto const [duplicate, duplicate_inserted] = values.try_emplace(1, 999);
        CHECK(!duplicate_inserted);
        CHECK(duplicate->second == 10);

        auto const [assigned, was_inserted] = values.insert_or_assign(3, 33);
        CHECK(!was_inserted);
        CHECK(assigned->second == 33);
        CHECK(values.at(3) == 33);

        auto const key_view = values.keys();
        auto mapped_view = values.values();
        CHECK(key_view.size() == 2);
        CHECK(key_view[0] == 1);
        mapped_view[0] = 11;
        CHECK(values.at(1) == 11);
        CHECK(values.rbegin()->first == 3);

        auto [key, mapped] = *values.begin();
        CHECK(key == 1);
        mapped = 12;
        CHECK(values.at(1) == 12);
    }

    TEST_CASE("flat-map-ranges-erasure-and-sorted-input") {
        ::std::pair<int, int> source[]{{2, 20}, {1, 10}, {2, 200}};
        IntFlatMap values{source, source + 3};
        CHECK(values.size() == 2);
        CHECK(values.at(1) == 10);
        CHECK(values.at(2) == 20);
        CHECK(values.count(2) == 1);
        CHECK(!values.contains(9));
        CHECK(values.lower_bound(2)->first == 2);
        CHECK(values.upper_bound(1)->first == 2);
        CHECK(values.equal_range(1).second->first == 2);

        ::std::pair<int, int> sorted[]{{4, 40}, {8, 80}};
        IntFlatMap checked{::pltxt2htm::container::sorted_unique, sorted, sorted + 2};
        CHECK(checked.size() == 2);
        CHECK(checked.at(8) == 80);

        auto const next = values.erase(values.cbegin());
        CHECK(next->first == 2);
        CHECK(values.size() == 1);
        values.insert_range(::std::ranges::single_view<::std::pair<int, int>>{{3, 30}});
        CHECK(values.size() == 2);
        CHECK(values.at(3) == 30);
        CHECK(values.erase(2) == 1);
        CHECK(values.size() == 1);

        IntFlatMap empty{};
        CHECK(empty.erase(empty.cbegin(), empty.cend()) == empty.begin());
    }

    TEST_CASE("flat-map-move-only-values-and-keys") {
        using MoveOnlyMap =
            ::pltxt2htm::container::FlatMap<::std::unique_ptr<int>, ::std::unique_ptr<int>, UniquePtrCompare>;
        MoveOnlyMap values{};
        auto [position, inserted] = values.try_emplace(::std::make_unique<int>(2), ::std::make_unique<int>(20));
        CHECK(inserted);
        CHECK(*position->first == 2);
        CHECK(*position->second == 20);
        auto [earlier, earlier_inserted] = values.try_emplace(::std::make_unique<int>(1), ::std::make_unique<int>(10));
        CHECK(earlier_inserted);
        CHECK(*earlier->first == 1);
        CHECK(*values.begin()->second == 10);

        ::std::pair<::std::unique_ptr<int>, ::std::unique_ptr<int>> pair{::std::make_unique<int>(3),
                                                                         ::std::make_unique<int>(30)};
        auto [pair_position, pair_inserted] = values.insert(::std::move(pair));
        CHECK(pair_inserted);
        CHECK(*pair_position->first == 3);
        CHECK(*pair_position->second == 30);
        using MoveReference = decltype(::std::ranges::iter_move(values.begin()));
        static_assert(
            ::std::same_as<MoveReference, ::std::pair<::std::unique_ptr<int> const&, ::std::unique_ptr<int>&&>>);
        auto&& key_move_proxy{::std::ranges::iter_move(values.begin())};
        CHECK(*key_move_proxy.first == 1);
        CHECK(*key_move_proxy.second == 10);
    }
}
