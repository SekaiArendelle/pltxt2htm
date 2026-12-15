#pragma once

#include <array>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <set>
#include <type_traits>
#include <utility>

#include <pltxt2htm/container/set.hh>

#include <doctest_config.hh>
#include "details/ordered_test_support.hh"

#include <pltxt2htm/details/macros/push_macro_hygiene.hh>

namespace pltxt2htm_test::ordered_set {

namespace support = ::pltxt2htm_test::ordered_support;
using IntSet = ::pltxt2htm::container::Set<int>;
using DescendingSet = ::pltxt2htm::container::Set<int, support::DirectionCompare>;
using ProbeSet = ::pltxt2htm::container::Set<int, support::TransparentCompare>;

static_assert(::std::same_as<IntSet::key_type, int>);
static_assert(::std::same_as<IntSet::value_type, int>);
static_assert(::std::same_as<IntSet::key_compare, ::std::less<>>);
static_assert(::std::same_as<IntSet::value_compare, IntSet::key_compare>);
static_assert(::std::same_as<IntSet::allocator_type, ::fast_io::native_global_allocator>);
static_assert(::std::bidirectional_iterator<IntSet::iterator>);
static_assert(::std::bidirectional_iterator<IntSet::const_iterator>);
static_assert(!::std::random_access_iterator<IntSet::iterator>);
static_assert(::std::same_as<::std::iter_reference_t<IntSet::iterator>, int const&>);
static_assert(::std::same_as<::std::iter_reference_t<IntSet::const_iterator>, int const&>);
static_assert(!::std::is_assignable_v<::std::iter_reference_t<IntSet::iterator>, int>);
static_assert(::std::is_convertible_v<IntSet::iterator, IntSet::const_iterator>);
static_assert(!support::HasEmpty<IntSet>);
static_assert(!support::HasSubscript<IntSet>);
static_assert(!support::HasAt<IntSet>);
static_assert(support::HasProbeLookup<ProbeSet>);
static_assert(!support::HasProbeLookup<IntSet>);
static_assert(::std::is_nothrow_default_constructible_v<IntSet>);
static_assert(::std::is_nothrow_copy_constructible_v<IntSet>);
static_assert(::std::is_nothrow_copy_assignable_v<IntSet>);
static_assert(::std::is_nothrow_move_constructible_v<IntSet>);
static_assert(::std::is_nothrow_move_assignable_v<IntSet>);
static_assert(::std::is_nothrow_destructible_v<IntSet>);
static_assert(::std::is_nothrow_constructible_v<DescendingSet, support::DirectionCompare const&>);
static_assert(!::std::is_convertible_v<support::DirectionCompare, DescendingSet>);
static_assert(::std::is_nothrow_constructible_v<IntSet, ::std::initializer_list<int>>);
static_assert(
    ::std::is_nothrow_constructible_v<IntSet, support::InputRange<int>::Iterator, support::InputRange<int>::Sentinel>);
static_assert(requires(IntSet& values, IntSet const& const_values, IntSet::const_iterator position, int const& key) {
    { values.begin() } noexcept -> ::std::same_as<IntSet::iterator>;
    { values.end() } noexcept -> ::std::same_as<IntSet::iterator>;
    { const_values.begin() } noexcept -> ::std::same_as<IntSet::const_iterator>;
    { const_values.end() } noexcept -> ::std::same_as<IntSet::const_iterator>;
    { const_values.cbegin() } noexcept -> ::std::same_as<IntSet::const_iterator>;
    { const_values.cend() } noexcept -> ::std::same_as<IntSet::const_iterator>;
    { values.rbegin() } noexcept -> ::std::same_as<IntSet::reverse_iterator>;
    { values.rend() } noexcept -> ::std::same_as<IntSet::reverse_iterator>;
    { const_values.rbegin() } noexcept -> ::std::same_as<IntSet::const_reverse_iterator>;
    { const_values.rend() } noexcept -> ::std::same_as<IntSet::const_reverse_iterator>;
    { const_values.crbegin() } noexcept -> ::std::same_as<IntSet::const_reverse_iterator>;
    { const_values.crend() } noexcept -> ::std::same_as<IntSet::const_reverse_iterator>;
    { const_values.is_empty() } noexcept -> ::std::same_as<bool>;
    { const_values.size() } noexcept -> ::std::same_as<IntSet::size_type>;
    { const_values.max_size() } noexcept -> ::std::same_as<IntSet::size_type>;
    { const_values.key_comp() } noexcept -> ::std::same_as<IntSet::key_compare>;
    { const_values.value_comp() } noexcept -> ::std::same_as<IntSet::value_compare>;
    { values.insert(key) } noexcept -> ::std::same_as<::std::pair<IntSet::iterator, bool>>;
    { values.insert(1) } noexcept -> ::std::same_as<::std::pair<IntSet::iterator, bool>>;
    { values.emplace(1) } noexcept -> ::std::same_as<::std::pair<IntSet::iterator, bool>>;
    { values.erase(position) } noexcept -> ::std::same_as<IntSet::iterator>;
    { values.erase(position, position) } noexcept -> ::std::same_as<IntSet::iterator>;
    { values.erase(key) } noexcept -> ::std::same_as<IntSet::size_type>;
    { values.find(key) } noexcept -> ::std::same_as<IntSet::iterator>;
    { const_values.find(key) } noexcept -> ::std::same_as<IntSet::const_iterator>;
    { const_values.contains(key) } noexcept -> ::std::same_as<bool>;
    { const_values.count(key) } noexcept -> ::std::same_as<IntSet::size_type>;
    { values.lower_bound(key) } noexcept -> ::std::same_as<IntSet::iterator>;
    { const_values.lower_bound(key) } noexcept -> ::std::same_as<IntSet::const_iterator>;
    { values.upper_bound(key) } noexcept -> ::std::same_as<IntSet::iterator>;
    { const_values.upper_bound(key) } noexcept -> ::std::same_as<IntSet::const_iterator>;
    { values.equal_range(key) } noexcept -> ::std::same_as<::std::pair<IntSet::iterator, IntSet::iterator>>;
    {
        const_values.equal_range(key)
    } noexcept -> ::std::same_as<::std::pair<IntSet::const_iterator, IntSet::const_iterator>>;
    { values.clear() } noexcept;
    { values.swap(values) } noexcept;
    { values = {key} } noexcept -> ::std::same_as<IntSet&>;
});

using ThrowingCopySet = ::pltxt2htm::container::Set<support::ThrowingCopy, support::ThrowingCopyCompare>;
using ThrowingConstructionSet =
    ::pltxt2htm::container::Set<support::ThrowingConstruction, support::ConstructionCompare>;
static_assert(!::std::is_copy_constructible_v<ThrowingCopySet>);
static_assert(!::std::is_copy_assignable_v<ThrowingCopySet>);
static_assert(!support::CanInsert<ThrowingCopySet, support::ThrowingCopy const&>);
static_assert(!support::CanEmplace<ThrowingConstructionSet, int>);
using ThrowingCompareSet = ::pltxt2htm::container::Set<int, support::ThrowingCompare>;
using MutableCompareSet = ::pltxt2htm::container::Set<int, support::MutableOnlyCompare>;
static_assert(!support::CanFind<ThrowingCompareSet>);
static_assert(!support::CanEmplace<ThrowingCompareSet, int>);
static_assert(!support::CanFind<MutableCompareSet>);
static_assert(!support::CanEmplace<MutableCompareSet, int>);

[[nodiscard]]
constexpr auto integration() noexcept -> bool {
    IntSet values{};
    if (!values.is_empty() || values.size() != 0 || values.max_size() == 0 || values.begin() != values.end() ||
        values.rbegin() != values.rend() || values.find(1) != values.end() || values.contains(1) ||
        values.count(1) != 0 || values.lower_bound(1) != values.end() || values.upper_bound(1) != values.end() ||
        values.equal_range(1) != ::std::pair{values.end(), values.end()}) {
        return false;
    }
    values = {3, 1, 2, 1};
    int const fourth{4};
    auto const inserted = values.insert(fourth);
    auto const duplicate = values.insert(2);
    if (!inserted.second || *inserted.first != 4 || duplicate.second || *duplicate.first != 2) {
        return false;
    }
    values.emplace(5);
    int const more[]{6, 1, 7};
    support::InputRange input{more, more + 3};
    values.insert(input.begin(), input.end());
    values.insert({8, 2, 9, 10});
    auto const& const_values = values;
    if (values.size() != 10 || !const_values.key_comp()(1, 2) || !const_values.value_comp()(1, 2)) {
        return false;
    }
    auto iterator = values.begin();
    if (*iterator++ != 1 || *iterator != 2 || *--iterator != 1 || *++iterator != 2 || *iterator-- != 2 ||
        iterator != values.begin()) {
        return false;
    }
    int expected{1};
    for (int key : const_values) {
        if (key != expected++) {
            return false;
        }
    }
    expected = 10;
    for (auto reverse = const_values.crbegin(); reverse != const_values.crend(); ++reverse) {
        if (*reverse != expected--) {
            return false;
        }
    }
    auto last = values.end();
    if (*--last != 10 || *values.rbegin() != 10 || *const_values.rbegin() != 10 ||
        const_values.cbegin() != values.begin()) {
        return false;
    }
    if (*const_values.find(4) != 4 || !const_values.contains(4) || const_values.count(4) != 1 ||
        values.lower_bound(0) != values.begin() || const_values.upper_bound(10) != values.end() ||
        const_values.equal_range(4) != ::std::pair{const_values.find(4), const_values.find(5)}) {
        return false;
    }
    IntSet copied{values};
    IntSet assigned_copy{};
    assigned_copy = copied;
    assigned_copy.erase(1);
    if (!copied.contains(1)) {
        return false;
    }
    auto const stable = copied.find(4);
    auto const address = ::std::addressof(*stable);
    IntSet moved{::std::move(copied)};
    if (!copied.is_empty() || stable != moved.find(4) || ::std::addressof(*stable) != address) {
        return false;
    }
    IntSet target{-1};
    auto const old_target = target.begin();
    target = ::std::move(moved);
    if (moved.size() != 1 || old_target != moved.begin() || *old_target != -1 || stable != target.find(4)) {
        return false;
    }
    target.swap(assigned_copy);
    if (stable != assigned_copy.find(4) || assigned_copy.erase(2) != 1 || assigned_copy.erase(2) != 0) {
        return false;
    }
    auto const next = assigned_copy.erase(assigned_copy.cbegin());
    if (*next != 3 || *assigned_copy.erase(assigned_copy.find(3), assigned_copy.find(6)) != 6) {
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
    int const entries[]{3, 1, 2, 1};
    support::InputRange input{entries, entries + 4};
    IntSet values{input.begin(), input.end()};
    support::InputRange descending_input{entries, entries + 4};
    DescendingSet descending{descending_input.begin(), descending_input.end(), support::DirectionCompare{true}};
    DescendingSet listed{{1, 3, 2}, support::DirectionCompare{true}};
    DescendingSet explicit_compare{support::DirectionCompare{true}};
    explicit_compare.insert({1, 3, 2});
    if (values.size() != 3 || *values.begin() != 1 || descending.size() != 3 || *descending.begin() != 3 ||
        *listed.begin() != 3 || *explicit_compare.begin() != 3 || !descending.key_comp().descending ||
        !descending.value_comp()(3, 2) || descending.value_comp()(2, 2)) {
        return false;
    }
    auto copied = descending;
    DescendingSet moved{::std::move(copied)};
    DescendingSet ascending{{7, 8}, support::DirectionCompare{false}};
    moved.swap(ascending);
    if (moved.key_comp().descending || *moved.begin() != 7 || !ascending.key_comp().descending ||
        *ascending.begin() != 3 || *ascending.lower_bound(2) != 2 || *ascending.upper_bound(2) != 1) {
        return false;
    }
    moved = ascending;
    moved = {4, 6, 5};
    if (!moved.key_comp().descending || *moved.begin() != 6 || *moved.rbegin() != 4) {
        return false;
    }
    DescendingSet destination{{7, 8}, support::DirectionCompare{false}};
    auto const saved = moved.find(5);
    auto const old_destination = destination.begin();
    destination = ::std::move(moved);
    support::InputRange empty_input{entries, entries};
    IntSet empty_range{empty_input.begin(), empty_input.end()};
    return destination.key_comp().descending && !moved.key_comp().descending && *destination.begin() == 6 &&
           *moved.begin() == 7 && saved == destination.find(5) && old_destination == moved.begin() &&
           empty_range.is_empty();
}

static_assert(range_and_comparator());

[[nodiscard]]
constexpr auto comparator_copy_avoids_initializer_list() noexcept -> bool {
    using Set = ::pltxt2htm::container::Set<int, support::ListPreferringCompare>;
    Set source{};
    source.emplace(1);
    source.emplace(2);
    Set copy{source};
    Set moved{::std::move(copy)};
    Set explicit_compare{source.key_comp()};
    explicit_compare.emplace(1);
    explicit_compare.emplace(2);
    Set assigned{};
    assigned = source;
    assigned = {1, 2};
    auto const compare = source.key_comp();
    return !compare.descending && compare(1, 2) && source.value_comp()(1, 2) && !copy.key_comp().descending &&
           !moved.key_comp().descending && moved.contains(1) && moved.contains(2) &&
           !explicit_compare.key_comp().descending && *explicit_compare.begin() == 1 &&
           !assigned.key_comp().descending && assigned.contains(1) && assigned.contains(2);
}

static_assert(comparator_copy_avoids_initializer_list());

[[nodiscard]]
constexpr auto list_assignment_preserves_move_only_comparator() noexcept -> bool {
    using Set = ::pltxt2htm::container::Set<int, support::MoveOnlyCompare>;
    Set source{};
    source.emplace(1);
    Set moved{::std::move(source)};
    source = {2, 3};
    moved = {4, 5};
    return *source.begin() == 2 && source.contains(3) && *moved.begin() == 5 && moved.contains(4);
}

static_assert(list_assignment_preserves_move_only_comparator());

[[nodiscard]]
constexpr auto immovable_keys() noexcept -> bool {
    ::pltxt2htm::container::Set<support::Immovable, support::ImmovableCompare> values{};
    auto const first = values.emplace(2);
    auto const second = values.emplace(1);
    auto const duplicate = values.emplace(2);
    auto const address = ::std::addressof(*first.first);
    values.emplace(3);
    if (!first.second || !second.second || duplicate.second || duplicate.first != first.first ||
        ::std::addressof(*values.find(support::Immovable{2})) != address) {
        return false;
    }
    values.erase(second.first);
    auto const& const_values = values;
    return const_values.begin()->value == 2 && const_values.rbegin()->value == 3 && values.size() == 2;
}

static_assert(immovable_keys());

constexpr void check_probe_lookup(bool descending) {
    ProbeSet values{support::TransparentCompare{descending}};
    values.insert({10, 20, 40});
    ::std::set<int, support::DirectionCompare> reference{support::DirectionCompare{descending}};
    reference.insert({10, 20, 40});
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

TEST_SUITE("container_set") {
    TEST_CASE("constexpr-integration") {
        CHECK(integration());
        CHECK(range_and_comparator());
        CHECK(comparator_copy_avoids_initializer_list());
        CHECK(list_assignment_preserves_move_only_comparator());
        CHECK(immovable_keys());
    }

    TEST_CASE("comparator-equivalence-defines-duplicates") {
        using Set = ::pltxt2htm::container::Set<support::BucketKey, support::BucketCompare>;
        Set values{};
        CHECK(values.emplace(support::BucketKey{11}).second);
        auto const duplicate = values.insert(support::BucketKey{19});
        REQUIRE(!duplicate.second);
        CHECK(duplicate.first->value == 11);
        CHECK(values.size() == 1);
        CHECK(values.find(support::BucketKey{15}) == values.begin());
        CHECK(values.count(support::BucketKey{18}) == 1);
        CHECK(values.lower_bound(support::BucketKey{12}) == values.begin());
        CHECK(values.upper_bound(support::BucketKey{12}) == values.end());
        CHECK(values.erase(support::BucketKey{17}) == 1);
        CHECK(values.is_empty());
    }

    TEST_CASE("transparent-lookup") {
        check_probe_lookup(false);
        check_probe_lookup(true);
        ProbeSet empty{};
        support::Probe const probe{1};
        CHECK(empty.find(probe) == empty.end());
        CHECK(empty.lower_bound(probe) == empty.end());
        CHECK(empty.upper_bound(probe) == empty.end());
        CHECK((empty.equal_range(probe) == ::std::pair{empty.end(), empty.end()}));
    }

    TEST_CASE("move-only-keys-and-rvalue-insertion") {
        using Set = ::pltxt2htm::container::Set<support::MoveOnlyKey, support::MoveOnlyKeyCompare>;
        static_assert(!::std::is_copy_constructible_v<Set>);
        Set values{};
        support::MoveOnlyKey key{3};
        auto const inserted = values.insert(::std::move(key));
        REQUIRE(inserted.second);
        CHECK(key.value == -1);
        auto const address = ::std::addressof(*inserted.first);
        values.emplace(2);
        values.emplace(4);
        auto const duplicate = values.emplace(3);
        CHECK(!duplicate.second);
        CHECK(duplicate.first == inserted.first);
        Set moved{::std::move(values)};
        CHECK(values.is_empty());
        CHECK(moved.size() == 3);
        CHECK(inserted.first == moved.find(support::MoveOnlyKey{3}));
        CHECK(::std::addressof(*inserted.first) == address);
        CHECK(moved.erase(support::MoveOnlyKey{3}) == 1);
        CHECK(moved.size() == 2);
    }

    TEST_CASE("iterators-survive-rotations-two-child-erasure-and-storage-transfer") {
        IntSet destination{-1};
        IntSet::iterator saved{};
        IntSet::const_iterator saved_const{};
        int const* address{};
        {
            IntSet source{4, 2, 6, 1, 3, 5, 7};
            saved = source.find(5);
            saved_const = saved;
            address = ::std::addressof(*saved);
            auto const other = source.find(3);
            auto const other_address = ::std::addressof(*other);
            for (int key{8}; key != 200; ++key) {
                source.emplace(key);
            }
            REQUIRE(saved == source.find(5));
            REQUIRE(::std::addressof(*saved) == address);
            CHECK(source.erase(source.find(4)) == saved);
            CHECK(other == source.find(3));
            CHECK(::std::addressof(*other) == other_address);
            CHECK(::std::addressof(*saved) == address);
            auto const old_destination = destination.begin();
            source.swap(destination);
            CHECK(old_destination == source.begin());
            CHECK(saved == destination.find(5));
            IntSet moved{::std::move(destination)};
            CHECK(destination.is_empty());
            CHECK(saved == moved.find(5));
            destination = ::std::move(moved);
        }
        REQUIRE(saved == destination.find(5));
        CHECK(saved_const == destination.find(5));
        CHECK(::std::addressof(*saved) == address);
        CHECK(*::std::next(saved) == 6);
        CHECK(*::std::prev(saved) == 3);
        auto cursor = saved;
        for (int key{5}; key != 200; ++key, ++cursor) {
            REQUIRE(cursor != destination.end());
            REQUIRE(*cursor == key);
        }
        CHECK(cursor == destination.end());
        auto last = destination.end();
        CHECK(*--last == 199);
        destination.swap(destination);
        CHECK(saved == destination.find(5));
    }

    TEST_CASE("erase-leaves-one-child-two-children-and-extremes") {
        IntSet empty{};
        CHECK(empty.erase(0) == 0);
        CHECK(empty.erase(empty.cbegin(), empty.cend()) == empty.end());
        for (auto const& order : ::std::array<::std::array<int, 7>, 3>{
                 {{4, 2, 6, 1, 3, 5, 7}, {1, 2, 3, 4, 5, 6, 7}, {7, 6, 5, 4, 3, 2, 1}}}) {
            IntSet values{order.begin(), order.end()};
            ::std::set<int> reference{order.begin(), order.end()};
            for (int key : {4, 1, 6, 7, 2, 5, 3}) {
                CAPTURE(key);
                auto const next = values.erase(values.find(key));
                auto const expected = reference.erase(reference.find(key));
                CHECK(support::same_position(next, values.end(), expected, reference.end()));
                REQUIRE(support::matches_reference(values, reference));
            }
            CHECK(values.is_empty());
            values.emplace(9);
            CHECK(values.erase(values.cbegin()) == values.end());
        }
        IntSet values{1, 2, 3, 4, 5};
        auto const survivor = values.find(5);
        CHECK(values.erase(values.find(2), values.find(2)) == values.find(2));
        CHECK(values.erase(values.find(2), values.find(5)) == survivor);
        CHECK(values.size() == 2);
        CHECK(values.erase(values.cbegin()) == survivor);
        CHECK(values.erase(values.cbegin(), values.cend()) == values.end());
        values.insert({1, 2});
        values.clear();
        values.clear();
        CHECK(values.is_empty());
    }

    TEST_CASE("deterministic-differential-against-std-set") {
        IntSet values{};
        ::std::set<int> reference{};
        ::std::uint32_t state{0x73657431u};
        for (int operation{}; operation != 8000; ++operation) {
            int const key{static_cast<int>(support::next_random(state) % 257) - 128};
            auto const choice = support::next_random(state) % 7;
            CAPTURE(operation);
            CAPTURE(key);
            CAPTURE(choice);
            switch (choice) {
            case 0:
            case 1:
            case 2: {
                auto const actual = values.emplace(key);
                auto const expected = reference.emplace(key);
                CHECK(actual.second == expected.second);
                CHECK(*actual.first == *expected.first);
                break;
            }
            case 3: {
                CHECK(values.erase(key) == reference.erase(key));
                break;
            }
            case 4: {
                if (!reference.empty()) {
                    auto const offset = static_cast<::std::ptrdiff_t>(support::next_random(state) % reference.size());
                    auto const actual = values.erase(::std::next(values.cbegin(), offset));
                    auto const expected = reference.erase(::std::next(reference.cbegin(), offset));
                    CHECK(support::same_position(actual, values.end(), expected, reference.end()));
                }
                break;
            }
            case 5: {
                int const upper{key + static_cast<int>(support::next_random(state) % 9)};
                auto const actual = values.erase(values.lower_bound(key), values.lower_bound(upper));
                auto const expected = reference.erase(reference.lower_bound(key), reference.lower_bound(upper));
                CHECK(support::same_position(actual, values.end(), expected, reference.end()));
                break;
            }
            case 6: {
                CHECK(values.contains(key) == reference.contains(key));
                break;
            }
            }
            REQUIRE(support::matches_reference(values, reference));
            auto const& const_values = values;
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
            int const key = *position;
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
            ::pltxt2htm::container::Set<int, support::CountingCompare> values{
                support::CountingCompare{::std::addressof(comparisons)}};
            for (int index{}; index != count; ++index) {
                int const key{reverse ? count - index - 1 : index};
                REQUIRE(values.emplace(key).second);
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
        using Set = ::pltxt2htm::container::Set<support::Tracked, support::TrackedCompare, support::CountingAllocator>;
        REQUIRE(support::Tracked::alive == 0);
        REQUIRE(support::CountingRawAllocator::live_blocks == 0);
        support::Tracked::reset_counts();
        support::CountingRawAllocator::reset_counts();
        {
            Set values{};
            for (int key{}; key != 64; ++key) {
                values.emplace(key);
            }
            CHECK(support::Tracked::alive == 64);
            CHECK(support::Tracked::moves == 0);
            values.erase(values.lower_bound(support::Tracked{8}), values.lower_bound(support::Tracked{56}));
            CHECK(support::Tracked::alive == 16);
            Set copy{values};
            CHECK(support::Tracked::alive == 32);
            CHECK(support::Tracked::copies == 16);
            copy = values;
            CHECK(support::Tracked::alive == 32);
            auto const copies = support::Tracked::copies;
            Set moved{::std::move(copy)};
            Set target{};
            target.emplace(-1);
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

} // namespace pltxt2htm_test::ordered_set

#include <pltxt2htm/details/macros/pop_macro_hygiene.hh>
