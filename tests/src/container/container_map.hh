#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <tuple>
#include <type_traits>
#include <utility>

#include <pltxt2htm/container/map.hh>

#include <doctest_config.hh>
#include "details/ordered_test_support.hh"

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

namespace pltxt2htm_test::ordered_map {

namespace support = ::pltxt2htm_test::ordered_support;
using IntMap = ::pltxt2htm::container::Map<int, int>;
using DescendingMap = ::pltxt2htm::container::Map<int, int, support::DirectionCompare>;
using ProbeMap = ::pltxt2htm::container::Map<int, int, support::TransparentCompare>;

template<typename Container, typename Key, typename... Args>
concept CanTryEmplace = requires(Container& values, Key&& key, Args&&... args) {
    values.try_emplace(::std::forward<Key>(key), ::std::forward<Args>(args)...);
};

template<typename Container, typename Key, typename Value>
concept CanInsertOrAssign = requires(Container& values, Key&& key, Value&& value) {
    values.insert_or_assign(::std::forward<Key>(key), ::std::forward<Value>(value));
};

static_assert(::std::same_as<IntMap::key_type, int>);
static_assert(::std::same_as<IntMap::mapped_type, int>);
static_assert(::std::same_as<IntMap::value_type, ::std::pair<int const, int>>);
static_assert(::std::same_as<IntMap::key_compare, ::std::less<>>);
static_assert(::std::same_as<IntMap::allocator_type, ::fast_io::native_global_allocator>);
static_assert(::std::bidirectional_iterator<IntMap::iterator>);
static_assert(::std::bidirectional_iterator<IntMap::const_iterator>);
static_assert(!::std::random_access_iterator<IntMap::iterator>);
static_assert(::std::same_as<::std::iter_reference_t<IntMap::iterator>, IntMap::value_type&>);
static_assert(::std::same_as<::std::iter_reference_t<IntMap::const_iterator>, IntMap::value_type const&>);
static_assert(::std::same_as<decltype((::std::declval<IntMap::iterator>()->first)), int const&>);
static_assert(!::std::is_assignable_v<decltype((::std::declval<IntMap::iterator>()->first)), int>);
static_assert(::std::is_convertible_v<IntMap::iterator, IntMap::const_iterator>);
static_assert(!::std::is_convertible_v<IntMap::const_iterator, IntMap::iterator>);
static_assert(!support::HasEmpty<IntMap>);
static_assert(!support::HasAt<IntMap>);
static_assert(support::HasProbeLookup<ProbeMap>);
static_assert(!support::HasProbeLookup<IntMap>);
static_assert(::std::is_nothrow_default_constructible_v<IntMap>);
static_assert(::std::is_nothrow_copy_constructible_v<IntMap>);
static_assert(::std::is_nothrow_copy_assignable_v<IntMap>);
static_assert(::std::is_nothrow_move_constructible_v<IntMap>);
static_assert(::std::is_nothrow_move_assignable_v<IntMap>);
static_assert(::std::is_nothrow_destructible_v<IntMap>);
static_assert(::std::is_nothrow_constructible_v<DescendingMap, support::DirectionCompare const&>);
static_assert(!::std::is_convertible_v<support::DirectionCompare, DescendingMap>);
static_assert(::std::is_nothrow_constructible_v<IntMap, ::std::initializer_list<IntMap::value_type>>);
static_assert(::std::is_nothrow_constructible_v<IntMap, support::InputRange<IntMap::value_type>::Iterator,
                                                support::InputRange<IntMap::value_type>::Sentinel>);
static_assert(requires(IntMap& values, IntMap const& const_values, IntMap::value_type const& value,
                       IntMap::const_iterator position, int const& key) {
    { values[key] } noexcept -> ::std::same_as<int&>;
    { const_values[key] } noexcept -> ::std::same_as<int const&>;
    { values.begin() } noexcept -> ::std::same_as<IntMap::iterator>;
    { values.end() } noexcept -> ::std::same_as<IntMap::iterator>;
    { const_values.begin() } noexcept -> ::std::same_as<IntMap::const_iterator>;
    { const_values.end() } noexcept -> ::std::same_as<IntMap::const_iterator>;
    { const_values.cbegin() } noexcept -> ::std::same_as<IntMap::const_iterator>;
    { const_values.cend() } noexcept -> ::std::same_as<IntMap::const_iterator>;
    { values.rbegin() } noexcept -> ::std::same_as<IntMap::reverse_iterator>;
    { values.rend() } noexcept -> ::std::same_as<IntMap::reverse_iterator>;
    { const_values.rbegin() } noexcept -> ::std::same_as<IntMap::const_reverse_iterator>;
    { const_values.rend() } noexcept -> ::std::same_as<IntMap::const_reverse_iterator>;
    { const_values.crbegin() } noexcept -> ::std::same_as<IntMap::const_reverse_iterator>;
    { const_values.crend() } noexcept -> ::std::same_as<IntMap::const_reverse_iterator>;
    { const_values.is_empty() } noexcept -> ::std::same_as<bool>;
    { const_values.size() } noexcept -> ::std::same_as<IntMap::size_type>;
    { const_values.max_size() } noexcept -> ::std::same_as<IntMap::size_type>;
    { const_values.key_comp() } noexcept -> ::std::same_as<IntMap::key_compare>;
    { const_values.value_comp() } noexcept -> ::std::same_as<IntMap::value_compare>;
    { values.insert(value) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, bool>>;
    { values.insert(IntMap::value_type{1, 2}) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, bool>>;
    { values.emplace(1, 2) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, bool>>;
    { values.try_emplace(key, 2) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, bool>>;
    { values.try_emplace(1, 2) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, bool>>;
    { values.insert_or_assign(key, 2) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, bool>>;
    { values.insert_or_assign(1, 2) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, bool>>;
    { values.erase(position) } noexcept -> ::std::same_as<IntMap::iterator>;
    { values.erase(position, position) } noexcept -> ::std::same_as<IntMap::iterator>;
    { values.erase(key) } noexcept -> ::std::same_as<IntMap::size_type>;
    { values.find(key) } noexcept -> ::std::same_as<IntMap::iterator>;
    { const_values.find(key) } noexcept -> ::std::same_as<IntMap::const_iterator>;
    { const_values.contains(key) } noexcept -> ::std::same_as<bool>;
    { const_values.count(key) } noexcept -> ::std::same_as<IntMap::size_type>;
    { values.lower_bound(key) } noexcept -> ::std::same_as<IntMap::iterator>;
    { const_values.lower_bound(key) } noexcept -> ::std::same_as<IntMap::const_iterator>;
    { values.upper_bound(key) } noexcept -> ::std::same_as<IntMap::iterator>;
    { const_values.upper_bound(key) } noexcept -> ::std::same_as<IntMap::const_iterator>;
    { values.equal_range(key) } noexcept -> ::std::same_as<::std::pair<IntMap::iterator, IntMap::iterator>>;
    {
        const_values.equal_range(key)
    } noexcept -> ::std::same_as<::std::pair<IntMap::const_iterator, IntMap::const_iterator>>;
    { values.clear() } noexcept;
    { values.swap(values) } noexcept;
    { values = {value} } noexcept -> ::std::same_as<IntMap&>;
});

using ThrowingCopyMap = ::pltxt2htm::container::Map<int, support::ThrowingCopy>;
using ThrowingConstructionMap = ::pltxt2htm::container::Map<int, support::ThrowingConstruction>;
using ThrowingAssignmentMap = ::pltxt2htm::container::Map<int, support::ThrowingAssignment>;
static_assert(!::std::is_copy_constructible_v<ThrowingCopyMap>);
static_assert(!::std::is_copy_assignable_v<ThrowingCopyMap>);
static_assert(!support::CanInsert<ThrowingCopyMap, ThrowingCopyMap::value_type const&>);
static_assert(!CanTryEmplace<ThrowingConstructionMap, int, int>);
static_assert(!CanInsertOrAssign<ThrowingAssignmentMap, int, int>);
using ThrowingCompareMap = ::pltxt2htm::container::Map<int, int, support::ThrowingCompare>;
using MutableCompareMap = ::pltxt2htm::container::Map<int, int, support::MutableOnlyCompare>;
static_assert(!support::CanFind<ThrowingCompareMap>);
static_assert(!support::CanEmplace<ThrowingCompareMap, int, int>);
static_assert(!support::CanFind<MutableCompareMap>);
static_assert(!support::CanEmplace<MutableCompareMap, int, int>);

[[nodiscard]]
constexpr auto integration() noexcept -> bool {
    IntMap values{};
    if (!values.is_empty() || values.size() != 0 || values.max_size() == 0 || values.begin() != values.end() ||
        values.rbegin() != values.rend() || values.find(1) != values.end() || values.contains(1) ||
        values.count(1) != 0 || values.lower_bound(1) != values.end() || values.upper_bound(1) != values.end() ||
        values.equal_range(1) != ::std::pair{values.end(), values.end()}) {
        return false;
    }
    values = {{3, 30}, {1, 10}, {2, 20}, {1, 99}};
    IntMap::value_type const fourth{4, 40};
    auto const inserted = values.insert(fourth);
    auto const duplicate = values.insert(IntMap::value_type{2, 200});
    if (!inserted.second || inserted.first->first != 4 || duplicate.second || duplicate.first->second != 20) {
        return false;
    }
    values.emplace(5, 50);
    int const sixth{6};
    values.try_emplace(sixth, 60);
    values.try_emplace(7, 70);
    auto const assigned = values.insert_or_assign(sixth, 61);
    auto const added = values.insert_or_assign(8, 80);
    if (assigned.second || assigned.first->second != 61 || !added.second) {
        return false;
    }
    IntMap::value_type const more[]{{9, 90}, {1, 100}};
    support::InputRange input{more, more + 2};
    values.insert(input.begin(), input.end());
    values.insert({{10, 100}, {2, 200}});
    values[3] = 31;
    auto const& const_values = values;
    if (const_values[1] != 10 || const_values[3] != 31 || values.size() != 10 || !const_values.key_comp()(1, 2) ||
        !const_values.value_comp()({1, 100}, {2, 0}) || const_values.value_comp()({1, 0}, {1, 100})) {
        return false;
    }
    auto iterator = values.begin();
    if ((iterator++)->first != 1 || iterator->first != 2 || (--iterator)->first != 1 || (++iterator)->first != 2 ||
        (iterator--)->first != 2 || iterator != values.begin()) {
        return false;
    }
    int expected{1};
    for (auto const& entry : const_values) {
        if (entry.first != expected++) {
            return false;
        }
    }
    expected = 10;
    for (auto reverse = const_values.crbegin(); reverse != const_values.crend(); ++reverse) {
        if (reverse->first != expected--) {
            return false;
        }
    }
    auto last = values.end();
    if ((--last)->first != 10 || values.rbegin()->first != 10 || const_values.rbegin()->first != 10 ||
        const_values.cbegin() != values.begin()) {
        return false;
    }
    if (const_values.find(4)->second != 40 || !const_values.contains(4) || const_values.count(4) != 1 ||
        values.lower_bound(0) != values.begin() || const_values.upper_bound(10) != values.end() ||
        const_values.equal_range(4) != ::std::pair{const_values.find(4), const_values.find(5)}) {
        return false;
    }
    IntMap copied{values};
    IntMap assigned_copy{};
    assigned_copy = copied;
    assigned_copy[1] = -10;
    if (copied[1] != 10) {
        return false;
    }
    auto const stable = copied.find(4);
    auto const address = ::std::addressof(*stable);
    IntMap moved{::std::move(copied)};
    if (!copied.is_empty() || stable != moved.find(4) || ::std::addressof(*stable) != address) {
        return false;
    }
    IntMap target{{-1, -1}};
    auto const old_target = target.begin();
    target = ::std::move(moved);
    if (moved.size() != 1 || old_target != moved.begin() || old_target->first != -1 || stable != target.find(4)) {
        return false;
    }
    target.swap(assigned_copy);
    if (stable != assigned_copy.find(4) || assigned_copy.erase(2) != 1 || assigned_copy.erase(2) != 0) {
        return false;
    }
    auto const next = assigned_copy.erase(assigned_copy.cbegin());
    if (next->first != 3 || assigned_copy.erase(assigned_copy.find(3), assigned_copy.find(6))->first != 6) {
        return false;
    }
    if (assigned_copy.erase(assigned_copy.cbegin(), assigned_copy.cend()) != assigned_copy.end()) {
        return false;
    }
    assigned_copy.clear();
    return assigned_copy.is_empty();
}

static_assert(integration());

[[nodiscard]]
constexpr auto range_and_comparator() noexcept -> bool {
    IntMap::value_type const entries[]{{3, 30}, {1, 10}, {2, 20}, {1, 99}};
    support::InputRange input{entries, entries + 4};
    IntMap values{input.begin(), input.end()};
    support::InputRange descending_input{entries, entries + 4};
    DescendingMap descending{descending_input.begin(), descending_input.end(), support::DirectionCompare{true}};
    DescendingMap listed{{{1, 10}, {3, 30}, {2, 20}}, support::DirectionCompare{true}};
    DescendingMap explicit_compare{support::DirectionCompare{true}};
    explicit_compare.insert({{1, 10}, {3, 30}, {2, 20}});
    if (values.size() != 3 || values[1] != 10 || descending.size() != 3 || descending.begin()->first != 3 ||
        listed.begin()->first != 3 || explicit_compare.begin()->first != 3 || !descending.key_comp().descending ||
        !descending.value_comp()({3, 0}, {2, 100}) || descending.value_comp()({2, 0}, {2, 100})) {
        return false;
    }
    auto copied = descending;
    DescendingMap moved{::std::move(copied)};
    DescendingMap ascending{{{7, 70}, {8, 80}}, support::DirectionCompare{false}};
    moved.swap(ascending);
    if (moved.key_comp().descending || moved.begin()->first != 7 || !ascending.key_comp().descending ||
        ascending.begin()->first != 3 || ascending.lower_bound(2)->first != 2 || ascending.upper_bound(2)->first != 1) {
        return false;
    }
    moved = ascending;
    moved = {{4, 40}, {6, 60}, {5, 50}};
    if (!moved.key_comp().descending || moved.begin()->first != 6 || moved.rbegin()->first != 4) {
        return false;
    }
    DescendingMap destination{{{7, 70}, {8, 80}}, support::DirectionCompare{false}};
    auto const saved = moved.find(5);
    auto const old_destination = destination.begin();
    destination = ::std::move(moved);
    support::InputRange empty_input{entries, entries};
    IntMap empty_range{empty_input.begin(), empty_input.end()};
    return destination.key_comp().descending && !moved.key_comp().descending && destination.begin()->first == 6 &&
           moved.begin()->first == 7 && saved == destination.find(5) && old_destination == moved.begin() &&
           empty_range.is_empty();
}

static_assert(range_and_comparator());

[[nodiscard]]
constexpr auto comparator_copy_avoids_initializer_list() noexcept -> bool {
    using Map = ::pltxt2htm::container::Map<int, int, support::ListPreferringCompare>;
    Map source{};
    source.emplace(1, 10);
    source.emplace(2, 20);
    Map copy{source};
    Map moved{::std::move(copy)};
    Map explicit_compare{source.key_comp()};
    explicit_compare.emplace(1, 10);
    explicit_compare.emplace(2, 20);
    Map assigned{};
    assigned = source;
    assigned = {{1, 10}, {2, 20}};
    auto const compare = source.key_comp();
    auto const value_compare = source.value_comp();
    return !compare.descending && compare(1, 2) && value_compare({1, 0}, {2, 0}) && !copy.key_comp().descending &&
           !moved.key_comp().descending && moved.contains(1) && moved.contains(2) &&
           !explicit_compare.key_comp().descending && explicit_compare.begin()->first == 1 &&
           !assigned.key_comp().descending && assigned.contains(1) && assigned.contains(2);
}

static_assert(comparator_copy_avoids_initializer_list());

[[nodiscard]]
constexpr auto list_assignment_preserves_move_only_comparator() noexcept -> bool {
    using Map = ::pltxt2htm::container::Map<int, int, support::MoveOnlyCompare>;
    Map source{};
    source.try_emplace(1, 10);
    Map moved{::std::move(source)};
    source = {{2, 20}, {3, 30}};
    moved = {{4, 40}, {5, 50}};
    return source.begin()->first == 2 && source.contains(3) && moved.begin()->first == 5 && moved.contains(4);
}

static_assert(list_assignment_preserves_move_only_comparator());

[[nodiscard]]
constexpr auto immovable_mapped() noexcept -> bool {
    ::pltxt2htm::container::Map<int, support::Immovable> values{};
    auto const first =
        values.emplace(::std::piecewise_construct, ::std::forward_as_tuple(2), ::std::forward_as_tuple(20));
    int const key{1};
    auto const second = values.try_emplace(key, 10);
    auto const duplicate = values.try_emplace(2, 200);
    auto const address = ::std::addressof(first.first->second);
    values.try_emplace(3, 30);
    values.erase(key);
    auto const& const_values = values;
    return first.second && second.second && !duplicate.second && duplicate.first->second.value == 20 &&
           values[2].value == 20 && const_values[2].value == 20 &&
           ::std::addressof(values.find(2)->second) == address && values.size() == 2;
}

static_assert(immovable_mapped());

// Includes misses below, between and above keys, in both comparator directions.
constexpr void check_probe_lookup(bool descending) {
    ProbeMap values{support::TransparentCompare{descending}};
    values.insert({{10, 100}, {20, 200}, {40, 400}});
    ::std::map<int, int, support::DirectionCompare> reference{support::DirectionCompare{descending}};
    reference.insert({{10, 100}, {20, 200}, {40, 400}});
    auto const& const_values = values;
    for (int key : {5, 10, 15, 20, 30, 40, 45}) {
        CAPTURE(descending);
        CAPTURE(key);
        support::Probe const probe{key};
        CHECK(values.contains(probe) == reference.contains(key));
        CHECK(const_values.contains(probe) == reference.contains(key));
        CHECK(values.count(probe) == reference.count(key));
        CHECK(const_values.count(probe) == reference.count(key));
        CHECK(support::same_position(values.find(probe), values.end(), reference.find(key), reference.end()));
        CHECK(
            support::same_position(const_values.find(probe), const_values.end(), reference.find(key), reference.end()));
        CHECK(support::same_position(values.lower_bound(probe), values.end(), reference.lower_bound(key),
                                     reference.end()));
        CHECK(support::same_position(const_values.lower_bound(probe), const_values.end(), reference.lower_bound(key),
                                     reference.end()));
        CHECK(support::same_position(values.upper_bound(probe), values.end(), reference.upper_bound(key),
                                     reference.end()));
        CHECK(support::same_position(const_values.upper_bound(probe), const_values.end(), reference.upper_bound(key),
                                     reference.end()));
        auto const range = values.equal_range(probe);
        auto const const_range = const_values.equal_range(probe);
        auto const expected = reference.equal_range(key);
        CHECK(support::same_position(range.first, values.end(), expected.first, reference.end()));
        CHECK(support::same_position(range.second, values.end(), expected.second, reference.end()));
        CHECK(support::same_position(const_range.first, values.cend(), expected.first, reference.end()));
        CHECK(support::same_position(const_range.second, values.cend(), expected.second, reference.end()));
    }
}

TEST_SUITE("container_map") {
    TEST_CASE("constexpr-integration") {
        CHECK(integration());
        CHECK(range_and_comparator());
        CHECK(comparator_copy_avoids_initializer_list());
        CHECK(list_assignment_preserves_move_only_comparator());
        CHECK(immovable_mapped());
    }

    TEST_CASE("comparator-equivalence-defines-duplicates") {
        using Map = ::pltxt2htm::container::Map<support::BucketKey, int, support::BucketCompare>;
        Map values{};
        CHECK(values.emplace(support::BucketKey{11}, 100).second);
        auto const duplicate = values.emplace(support::BucketKey{19}, 900);
        REQUIRE(!duplicate.second);
        CHECK(duplicate.first->first.value == 11);
        CHECK(duplicate.first->second == 100);
        CHECK(values.find(support::BucketKey{15}) == values.begin());
        CHECK(values.count(support::BucketKey{18}) == 1);
        CHECK(!values.try_emplace(support::BucketKey{12}, 120).second);
        CHECK(!values.insert_or_assign(support::BucketKey{13}, 130).second);
        CHECK(values.begin()->first.value == 11);
        CHECK(values.begin()->second == 130);
        CHECK(values.erase(support::BucketKey{17}) == 1);
        CHECK(values.is_empty());
    }

    TEST_CASE("transparent-lookup") {
        check_probe_lookup(false);
        check_probe_lookup(true);
        ProbeMap empty{};
        support::Probe const probe{1};
        CHECK(empty.find(probe) == empty.end());
        CHECK(empty.lower_bound(probe) == empty.end());
        CHECK(empty.upper_bound(probe) == empty.end());
        CHECK((empty.equal_range(probe) == ::std::pair{empty.end(), empty.end()}));
    }

    TEST_CASE("try-emplace-duplicate-does-not-construct-or-consume") {
        using Map = ::pltxt2htm::container::Map<int, support::Tracked>;
        REQUIRE(support::Tracked::alive == 0);
        support::Tracked::reset_counts();
        {
            Map values{};
            values.try_emplace(1, 10);
            support::Tracked argument{20};
            int const lvalue_key{1};
            int const constructions = support::Tracked::constructions;
            auto const duplicate = values.try_emplace(lvalue_key, ::std::move(argument));
            REQUIRE(!duplicate.second);
            CHECK(argument.value == 20);
            CHECK(duplicate.first->second.value == 10);
            CHECK(support::Tracked::constructions == constructions);
            CHECK(support::Tracked::moves == 0);
            CHECK(!values.try_emplace(1, 999).second);
            CHECK(support::Tracked::constructions == constructions);
            CHECK(values.try_emplace(2, ::std::move(argument)).second);
            CHECK(argument.value == -1);
            CHECK(support::Tracked::moves == 1);
        }
        CHECK(support::Tracked::alive == 0);
        CHECK(support::Tracked::constructions == support::Tracked::destructions);
    }

    TEST_CASE("move-only-keys-and-mapped-values") {
        using Map =
            ::pltxt2htm::container::Map<support::MoveOnlyKey, ::std::unique_ptr<int>, support::MoveOnlyKeyCompare>;
        static_assert(!::std::is_copy_constructible_v<Map>);
        Map values{};
        support::MoveOnlyKey key{3};
        auto payload = ::std::make_unique<int>(30);
        auto const inserted = values.try_emplace(::std::move(key), ::std::move(payload));
        REQUIRE(inserted.second);
        CHECK(key.value == -1);
        CHECK(payload == nullptr);
        support::MoveOnlyKey duplicate_key{3};
        auto duplicate_payload = ::std::make_unique<int>(300);
        auto const duplicate = values.try_emplace(::std::move(duplicate_key), ::std::move(duplicate_payload));
        REQUIRE(!duplicate.second);
        CHECK(duplicate_key.value == 3);
        REQUIRE(duplicate_payload != nullptr);
        CHECK(*duplicate_payload == 300);
        auto const replacement = values.insert_or_assign(::std::move(duplicate_key), ::std::make_unique<int>(31));
        CHECK(!replacement.second);
        CHECK(duplicate_key.value == 3);
        CHECK(*replacement.first->second == 31);
        auto const added = values.insert_or_assign(support::MoveOnlyKey{4}, ::std::make_unique<int>(40));
        CHECK(added.second);
        Map moved{::std::move(values)};
        CHECK(values.is_empty());
        CHECK(moved.size() == 2);
        CHECK(*inserted.first->second == 31);

        ::pltxt2htm::container::Map<int, ::std::unique_ptr<int>> insert_values{};
        decltype(insert_values)::value_type value{1, ::std::make_unique<int>(10)};
        auto const result = insert_values.insert(::std::move(value));
        REQUIRE(result.second);
        CHECK(value.second == nullptr);
        CHECK(*result.first->second == 10);
    }

    TEST_CASE("iterators-survive-rotations-two-child-erasure-and-storage-transfer") {
        IntMap destination{{-1, -10}};
        IntMap::iterator saved{};
        IntMap::const_iterator saved_const{};
        IntMap::value_type* address{};
        {
            IntMap source{};
            for (int key : {4, 2, 6, 1, 3, 5, 7}) {
                source.emplace(key, key * 10);
            }
            saved = source.find(5);
            saved_const = saved;
            address = ::std::addressof(*saved);
            auto const other = source.find(3);
            auto const other_address = ::std::addressof(*other);
            for (int key{8}; key != 200; ++key) {
                source.emplace(key, key * 10);
            }
            REQUIRE(saved == source.find(5));
            REQUIRE(::std::addressof(*saved) == address);
            // 4 has two children in the original balanced insertion pattern.
            CHECK(source.erase(source.find(4)) == saved);
            CHECK(other == source.find(3));
            CHECK(::std::addressof(*other) == other_address);
            CHECK(::std::addressof(*saved) == address);
            auto const old_destination = destination.begin();
            source.swap(destination);
            CHECK(old_destination == source.begin());
            CHECK(saved == destination.find(5));
            IntMap moved{::std::move(destination)};
            CHECK(destination.is_empty());
            CHECK(saved == moved.find(5));
            destination = ::std::move(moved);
        }
        REQUIRE(saved == destination.find(5));
        CHECK(saved_const == destination.find(5));
        CHECK(::std::addressof(*saved) == address);
        CHECK(::std::next(saved)->first == 6);
        CHECK(::std::prev(saved)->first == 3);
        auto cursor = saved;
        for (int key{5}; key != 200; ++key, ++cursor) {
            REQUIRE(cursor != destination.end());
            REQUIRE(cursor->first == key);
        }
        CHECK(cursor == destination.end());
        auto last = destination.end();
        CHECK((--last)->first == 199);
        destination.swap(destination);
        CHECK(saved == destination.find(5));
    }

    TEST_CASE("erase-leaves-one-child-two-children-and-extremes") {
        IntMap empty{};
        CHECK(empty.erase(0) == 0);
        CHECK(empty.erase(empty.cbegin(), empty.cend()) == empty.end());
        for (auto const& order : ::std::array<::std::array<int, 7>, 3>{
                 {{4, 2, 6, 1, 3, 5, 7}, {1, 2, 3, 4, 5, 6, 7}, {7, 6, 5, 4, 3, 2, 1}}}) {
            IntMap values{};
            ::std::map<int, int> reference{};
            for (int key : order) {
                values.emplace(key, key * 10);
                reference.emplace(key, key * 10);
            }
            for (int key : {4, 1, 6, 7, 2, 5, 3}) {
                CAPTURE(key);
                auto const next = values.erase(values.find(key));
                auto const expected = reference.erase(reference.find(key));
                CHECK(support::same_position(next, values.end(), expected, reference.end()));
                REQUIRE(support::matches_reference(values, reference));
            }
            CHECK(values.is_empty());
            values.emplace(9, 90);
            CHECK(values.erase(values.cbegin()) == values.end());
        }
        IntMap values{{1, 10}, {2, 20}, {3, 30}, {4, 40}, {5, 50}};
        auto const survivor = values.find(5);
        CHECK(values.erase(values.find(2), values.find(2)) == values.find(2));
        CHECK(values.erase(values.find(2), values.find(5)) == survivor);
        CHECK(values.size() == 2);
        CHECK(values.erase(values.cbegin()) == survivor);
        CHECK(values.erase(values.cbegin(), values.cend()) == values.end());
        values.insert({{1, 1}, {2, 2}});
        values.clear();
        values.clear();
        CHECK(values.is_empty());
    }

    TEST_CASE("deterministic-differential-against-std-map") {
        IntMap values{};
        ::std::map<int, int> reference{};
        ::std::uint32_t state{0x6d617031u};
        for (int operation{}; operation != 8000; ++operation) {
            int const key{static_cast<int>(support::next_random(state) % 257) - 128};
            auto const choice = support::next_random(state) % 8;
            CAPTURE(operation);
            CAPTURE(key);
            CAPTURE(choice);
            switch (choice) {
            case 0:
            case 1: {
                auto const actual = values.emplace(key, operation);
                auto const expected = reference.emplace(key, operation);
                CHECK(actual.second == expected.second);
                CHECK(*actual.first == *expected.first);
                break;
            }
            case 2: {
                CHECK(values.erase(key) == reference.erase(key));
                break;
            }
            case 3: {
                auto const actual = values.insert_or_assign(key, operation);
                auto const expected = reference.insert_or_assign(key, operation);
                CHECK(actual.second == expected.second);
                CHECK(*actual.first == *expected.first);
                break;
            }
            case 4: {
                auto const actual = values.try_emplace(key, operation);
                auto const expected = reference.try_emplace(key, operation);
                CHECK(actual.second == expected.second);
                CHECK(*actual.first == *expected.first);
                break;
            }
            case 5: {
                if (!reference.empty()) {
                    auto const offset = static_cast<::std::ptrdiff_t>(support::next_random(state) % reference.size());
                    auto const actual = values.erase(::std::next(values.cbegin(), offset));
                    auto const expected = reference.erase(::std::next(reference.cbegin(), offset));
                    CHECK(support::same_position(actual, values.end(), expected, reference.end()));
                }
                break;
            }
            case 6: {
                // Short half-open ranges keep enough nodes alive to exercise rotations.
                int const upper{key + static_cast<int>(support::next_random(state) % 9)};
                auto const actual = values.erase(values.lower_bound(key), values.lower_bound(upper));
                auto const expected = reference.erase(reference.lower_bound(key), reference.lower_bound(upper));
                CHECK(support::same_position(actual, values.end(), expected, reference.end()));
                break;
            }
            case 7: {
                if (auto found = reference.find(key); found != reference.end()) {
                    values[key] = -operation;
                    found->second = -operation;
                }
                break;
            }
            }
            REQUIRE(support::matches_reference(values, reference));
            auto const& const_values = values;
            CHECK(values.contains(key) == reference.contains(key));
            CHECK(values.count(key) == reference.count(key));
            CHECK(support::same_position(values.find(key), values.end(), reference.find(key), reference.end()));
            CHECK(support::same_position(const_values.lower_bound(key), values.cend(), reference.lower_bound(key),
                                         reference.end()));
            CHECK(support::same_position(const_values.upper_bound(key), values.cend(), reference.upper_bound(key),
                                         reference.end()));
            auto const range = const_values.equal_range(key);
            auto const expected = reference.equal_range(key);
            CHECK(support::same_position(range.first, values.cend(), expected.first, reference.end()));
            CHECK(support::same_position(range.second, values.cend(), expected.second, reference.end()));
        }
        bool erase_minimum{true};
        while (!reference.empty()) {
            auto const position = erase_minimum ? reference.begin() : ::std::prev(reference.end());
            int const key = position->first;
            CHECK(values.erase(key) == 1);
            reference.erase(position);
            REQUIRE(support::matches_reference(values, reference));
            erase_minimum = !erase_minimum;
        }
    }

    TEST_CASE("sorted-insertion-and-lookup-comparison-budget") {
        constexpr int count{1024};
        for (bool reverse : {false, true}) {
            CAPTURE(reverse);
            ::std::size_t comparisons{};
            ::pltxt2htm::container::Map<int, int, support::CountingCompare> values{
                support::CountingCompare{::std::addressof(comparisons)}};
            for (int index{}; index != count; ++index) {
                int const key{reverse ? count - index - 1 : index};
                REQUIRE(values.emplace(key, key).second);
            }
            CHECK(comparisons < static_cast<::std::size_t>(count) * 40);
            comparisons = 0;
            for (int key{-1}; key <= count; ++key) {
                CHECK(values.contains(key) == (key >= 0 && key < count));
            }
            CHECK(comparisons < static_cast<::std::size_t>(count + 2) * 40);
            for (int key{}; key != count; ++key) {
                CHECK(values.erase(key) == 1);
            }
            CHECK(values.is_empty());
        }
    }

    TEST_CASE("lifetimes-and-custom-allocator") {
        using Map = ::pltxt2htm::container::Map<int, support::Tracked, ::std::less<>, support::CountingAllocator>;
        REQUIRE(support::Tracked::alive == 0);
        REQUIRE(support::CountingRawAllocator::live_blocks == 0);
        support::Tracked::reset_counts();
        support::CountingRawAllocator::reset_counts();
        {
            Map values{};
            for (int key{}; key != 64; ++key) {
                values.try_emplace(key, key * 10);
            }
            CHECK(support::Tracked::alive == 64);
            CHECK(support::Tracked::moves == 0);
            values.erase(values.lower_bound(8), values.lower_bound(56));
            CHECK(support::Tracked::alive == 16);
            Map copy{values};
            CHECK(support::Tracked::alive == 32);
            CHECK(support::Tracked::copies == 16);
            copy = values;
            CHECK(support::Tracked::alive == 32);
            auto const copies = support::Tracked::copies;
            Map moved{::std::move(copy)};
            Map target{};
            target.try_emplace(-1, -1);
            target = ::std::move(moved);
            CHECK(support::Tracked::alive == 33);
            CHECK(support::Tracked::copies == copies);
            CHECK(support::Tracked::moves == 0);
            CHECK(moved.size() == 1);
            values.swap(target);
            target.clear();
            CHECK(support::Tracked::alive == 17);
        }
        CHECK(support::Tracked::alive == 0);
        CHECK(support::Tracked::constructions == support::Tracked::destructions);
        CHECK(support::CountingRawAllocator::allocation_count > 0);
        CHECK(support::CountingRawAllocator::live_blocks == 0);
        CHECK(support::CountingRawAllocator::allocation_count == support::CountingRawAllocator::deallocation_count);
        CHECK(support::CountingRawAllocator::allocated_bytes == support::CountingRawAllocator::deallocated_bytes);
        CHECK(!support::CountingRawAllocator::mismatch);
    }
}

} // namespace pltxt2htm_test::ordered_map

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
